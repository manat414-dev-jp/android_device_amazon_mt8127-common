LOCAL_PATH := $(call my-dir)

# Open-source ABI shims for Fire OS 55.6.5.9 (Android 5.1.1 / API 22) MTK & Amazon blobs.
# Loaded via TARGET_LD_SHIM_LIBS in BoardConfigCommon.mk (LOS 16.0).
#
# NOTE: bionic/linker/linker.cpp:parse_LD_SHIM_LIBS() splits on " :"!
# Never join multiple shims for one library with ':'; use separate space-separated
# <target>|<shim> entries in TARGET_LD_SHIM_LIBS.
#
# NOTE: libMtkOmxAIVPlayer.so (legacy Amazon Instant Video / AwesomePlayer OMX blob)
# has 41 removed Android 5.1 Stagefright/AwesomePlayer/TimedTextDriver/WVMExtractor/
# AACEncoder symbols that are intentionally NOT faked here. Disable/omit it from
# mtk_omx_core.cfg unless AIV OMX playback is specifically required.

# 7 android_atomic_* symbols removed from Oreo libcutils.so (needed by 17 proprietary ELFs
# incl. libMali.so, hwcomposer.mt8127.so, audio.primary.mt8127.so, libgralloc_extra.so,
# libvcodecdrv.so, libMtkOmxVenc.so, libgui_ext.so, libshowlogo.so, and camera stack).
include $(CLEAR_VARS)
LOCAL_SRC_FILES := shim_cutils.c
LOCAL_MODULE := libshim_cutils
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

# Parcel string16 & ParcelFileDescriptor shims (no longer overrides IInterface::asBinder!).
include $(CLEAR_VARS)
LOCAL_SRC_FILES := shim_binder.cpp
LOCAL_SHARED_LIBRARIES := libbinder
LOCAL_MODULE := libshim_libbinder
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

# GraphicBuffer & GraphicBufferMapper shims for camera / OMX blobs.
include $(CLEAR_VARS)
LOCAL_SRC_FILES := shim_camera.cpp
LOCAL_SHARED_LIBRARIES := libui liblog libcutils libgui libbinder libutils
LOCAL_MODULE := libshim_libcamera
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

# SensorManager & libsensor.so bridge for libcam.utils.sensorlistener.so.
include $(CLEAR_VARS)
LOCAL_SRC_FILES := shim_sensor.cpp
LOCAL_SHARED_LIBRARIES := libsensor libutils liblog libdl
LOCAL_MODULE := libshim_sensor
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

# SurfaceComposerClient, BufferQueue, Fence, and GraphicBuffer(ANativeWindowBuffer*, bool)
# shims for libshowlogo.so, libaal.so, and libgui_ext.so.
include $(CLEAR_VARS)
LOCAL_SRC_FILES := shim_gui.cpp
LOCAL_SHARED_LIBRARIES := libgui libui libutils liblog
LOCAL_MODULE := libshim_gui
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

# Skia compatibility shims for libaal.so (split from libshim_gui to avoid pulling
# libhwui.so/Skia into kpoc_charger / media.omx). In Android 9 (Pie), libskia is a
# cc_library_static linked whole into shared libhwui.so (SK_API symbols exported).
include $(CLEAR_VARS)
LOCAL_SRC_FILES := shim_skia.cpp
LOCAL_SHARED_LIBRARIES := libhwui liblog
LOCAL_MODULE := libshim_skia
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

# OpenSSL -> BoringSSL compatibility shims for libwvdrmengine.so, amzn_dha_tool, amzn_dha_hmac.
include $(CLEAR_VARS)
LOCAL_SRC_FILES := shim_crypto.c
LOCAL_SHARED_LIBRARIES := libcrypto
LOCAL_MODULE := libshim_crypto
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

# Amazon Lab126 / vitals logging shim (used by 61+ proprietary ELFs).
include $(CLEAR_VARS)
LOCAL_SRC_FILES := shim_liblog.c
LOCAL_SHARED_LIBRARIES := liblog
LOCAL_MODULE := libshim_liblog
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

# Legacy Widevine L3 (libwvm.so) MediaBufferGroup / ReadOptions shims.
# In Android 9 (Pie), MediaBufferGroup & MediaTrack::ReadOptions moved to libmediaextractor.
include $(CLEAR_VARS)
LOCAL_C_INCLUDES += frameworks/av
LOCAL_SRC_FILES := shim_libwvm.cpp
LOCAL_SHARED_LIBRARIES := libmediaextractor libstagefright_foundation liblog libmedia
LOCAL_MODULE := libshim_libwvm
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

# MTK private_handle_t FB native_handle_clone/close + hw_get_module(gralloc) shim
# for android.hardware.graphics.mapper@2.0-impl.so.
include $(CLEAR_VARS)
LOCAL_SRC_FILES := shim_mapper.c
LOCAL_SHARED_LIBRARIES := libcutils libhardware liblog libdl
LOCAL_MODULE := libshim_mapper
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

# PlayReady Oem_CritSec_* shim (avoids Bionic sem_open() -> NULL SIGSEGV in drmserver).
include $(CLEAR_VARS)
LOCAL_SRC_FILES := shim_playready.c
LOCAL_MODULE := libshim_playready
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

# StopWatch(const char*, int, uint32_t) shim for hwcomposer.mt8127.so.
include $(CLEAR_VARS)
LOCAL_SRC_FILES := shim_hwc.cpp
LOCAL_SHARED_LIBRARIES := libutils
LOCAL_MODULE := libshim_hwc
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)
