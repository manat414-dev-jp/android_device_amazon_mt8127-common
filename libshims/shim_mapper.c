#define LOG_TAG "libshim_mapper"

#include <dlfcn.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

#include <cutils/native_handle.h>
#include <hardware/gralloc.h>
#include <hardware/hardware.h>
#include <log/log.h>

/*
 * Compatibility shim for /system/vendor/lib/hw/android.hardware.graphics.mapper@2.0-impl.so.
 *
 * MTK's Lollipop gralloc.mt8127.so has two Android 8.1 Gralloc2-passthrough incompatibilities
 * for framebuffer handles (PRIV_FLAGS_FRAMEBUFFER = 1):
 *
 *   1. Allocates FB handles with numFds=1, numInts=22, data[0] (share_fd) = -1,
 *      data[1] (magic) = 0x03141592, data[2] (flags) = 1, and stores fb_fd at data[14] (0x44).
 *      Oreo GrallocMapper::importBuffer() calls native_handle_clone(), which does dup(-1)
 *      -> EBADF -> NULL -> Error::NO_RESOURCES (5).
 *      Fix: preserve data[0] = -1 (so HWC/gralloc never treats FB as ION) and dup()/close()
 *      data[14] directly.
 *
 *   2. gralloc_register_buffer() returns -EINVAL (-22 -> Error::BAD_BUFFER = 2) on
 *      PRIV_FLAGS_FRAMEBUFFER handles (confirmed in v4 tombstone_36:
 *      "Can't register buffer 0xaac27620 as it is a framebuffer" -> 0x1cba mvn r5, #21).
 *      Fix: intercept hw_get_module("gralloc", ...) and patch HMI->registerBuffer and
 *      HMI->unregisterBuffer in-place (HMI lives in RW .bss, 444B private_module_t preserved)
 *      to return 0 for MTK FB handles.
 */

#define MTK_PRIV_HANDLE_MAGIC     0x03141592
#define MTK_PRIV_FLAGS_FB         0x1
#define MTK_FB_NUM_FDS            1
#define MTK_FB_NUM_INTS           22
#define MTK_FB_PID_DATA_INDEX     12  /* offset 0x3c = 12 + 12 * 4 */
#define MTK_FB_FD_DATA_INDEX      14  /* offset 0x44 = 12 + 14 * 4 */

typedef native_handle_t* (*clone_fn_t)(const native_handle_t*);
typedef int (*close_fn_t)(const native_handle_t*);
typedef int (*hw_get_module_fn_t)(const char*, const struct hw_module_t**);
typedef int (*reg_buf_fn_t)(const gralloc_module_t*, buffer_handle_t);
typedef int (*unreg_buf_fn_t)(const gralloc_module_t*, buffer_handle_t);

static pthread_mutex_t g_wrap_lock = PTHREAD_MUTEX_INITIALIZER;
static reg_buf_fn_t g_orig_register_buffer = NULL;
static unreg_buf_fn_t g_orig_unregister_buffer = NULL;

static int is_mtk_fb_handle(const native_handle_t* h) {
    return h != NULL
        && h->version == (int)sizeof(native_handle_t)
        && h->numFds == MTK_FB_NUM_FDS
        && h->numInts == MTK_FB_NUM_INTS
        && h->data[0] == -1
        && h->data[1] == MTK_PRIV_HANDLE_MAGIC
        && (h->data[2] & MTK_PRIV_FLAGS_FB) != 0;
}

static void* get_libcutils_handle(void) {
    static void* lib = NULL;
    if (lib == NULL) {
        lib = dlopen("libcutils.so", RTLD_LAZY);
        if (lib == NULL) {
            ALOGE("dlopen(libcutils.so) failed: %s", dlerror());
        }
    }
    return lib;
}

static int wrapped_register_buffer(const gralloc_module_t* module, buffer_handle_t handle) {
    if (is_mtk_fb_handle(handle)) {
        return 0;
    }
    return g_orig_register_buffer ? g_orig_register_buffer(module, handle) : -1;
}

static int wrapped_unregister_buffer(const gralloc_module_t* module, buffer_handle_t handle) {
    if (is_mtk_fb_handle(handle)) {
        return 0;
    }
    return g_orig_unregister_buffer ? g_orig_unregister_buffer(module, handle) : -1;
}

int hw_get_module(const char* id, const struct hw_module_t** module) {
    static hw_get_module_fn_t real_hw_get_module = NULL;
    if (real_hw_get_module == NULL) {
        void* lib = dlopen("libhardware.so", RTLD_LAZY);
        if (lib != NULL) {
            real_hw_get_module = (hw_get_module_fn_t)dlsym(lib, "hw_get_module");
        }
        if (real_hw_get_module == NULL) {
            ALOGE("Failed to resolve real hw_get_module: %s", dlerror());
            return -1;
        }
    }

    int ret = real_hw_get_module(id, module);
    if (ret == 0 && id != NULL && strcmp(id, GRALLOC_HARDWARE_MODULE_ID) == 0 &&
        module != NULL && *module != NULL) {
        gralloc_module_t* gm = (gralloc_module_t*)(*module);
        pthread_mutex_lock(&g_wrap_lock);
        if (gm->registerBuffer != NULL && gm->registerBuffer != wrapped_register_buffer) {
            g_orig_register_buffer = gm->registerBuffer;
            gm->registerBuffer = wrapped_register_buffer;
        }
        if (gm->unregisterBuffer != NULL && gm->unregisterBuffer != wrapped_unregister_buffer) {
            g_orig_unregister_buffer = gm->unregisterBuffer;
            gm->unregisterBuffer = wrapped_unregister_buffer;
        }
        pthread_mutex_unlock(&g_wrap_lock);
        ALOGI("Wrapped gralloc module registerBuffer/unregisterBuffer for MTK FB handles");
    }
    return ret;
}

native_handle_t* native_handle_clone(const native_handle_t* handle) {
    if (is_mtk_fb_handle(handle)) {
        if (handle->data[MTK_FB_PID_DATA_INDEX] != (int)getpid()) {
            ALOGW("MTK FB handle cloned across processes! creator_pid=%d current_pid=%d fb_fd=%d",
                  handle->data[MTK_FB_PID_DATA_INDEX], (int)getpid(),
                  handle->data[MTK_FB_FD_DATA_INDEX]);
        }
        if (handle->data[MTK_FB_FD_DATA_INDEX] < 0) {
            ALOGE("MTK FB handle has invalid fb_fd=%d", handle->data[MTK_FB_FD_DATA_INDEX]);
            return NULL;
        }
        native_handle_t* clone = native_handle_create(MTK_FB_NUM_FDS, MTK_FB_NUM_INTS);
        if (clone == NULL) {
            return NULL;
        }
        int fb_fd = dup(handle->data[MTK_FB_FD_DATA_INDEX]);
        if (fb_fd < 0) {
            ALOGE("dup(fb_fd=%d) failed", handle->data[MTK_FB_FD_DATA_INDEX]);
            native_handle_delete(clone);
            return NULL;
        }
        clone->data[0] = -1;
        memcpy(&clone->data[1], &handle->data[1], sizeof(int) * MTK_FB_NUM_INTS);
        clone->data[MTK_FB_PID_DATA_INDEX] = (int)getpid();
        clone->data[MTK_FB_FD_DATA_INDEX] = fb_fd;
        return clone;
    }

    static clone_fn_t real_clone = NULL;
    if (real_clone == NULL) {
        void* lib = get_libcutils_handle();
        if (lib != NULL) {
            real_clone = (clone_fn_t)dlsym(lib, "native_handle_clone");
        }
    }
    return real_clone ? real_clone(handle) : NULL;
}

int native_handle_close(const native_handle_t* h) {
    if (is_mtk_fb_handle(h)) {
        if (h->data[MTK_FB_FD_DATA_INDEX] >= 0) {
            close(h->data[MTK_FB_FD_DATA_INDEX]);
        }
        return 0;
    }

    static close_fn_t real_close = NULL;
    if (real_close == NULL) {
        void* lib = get_libcutils_handle();
        if (lib != NULL) {
            real_close = (close_fn_t)dlsym(lib, "native_handle_close");
        }
    }
    return real_close ? real_close(h) : -1;
}
