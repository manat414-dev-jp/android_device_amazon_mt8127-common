#include <pthread.h>

/*
 * Compatibility shim for /system/lib/libplayready.so.
 *
 * Fire OS 55.6.5.9's libplayready.so implements Oem_CritSec_{Initialize,Delete,Enter,Leave}
 * (0xaf0a0..0xaf15c) using a single global named semaphore opened via sem_open().
 * Oreo Bionic stubs sem_open() to always return SEM_FAILED (NULL, ENOSYS), causing
 * libplayready.so to immediately call sem_getvalue(NULL, ...) and SIGSEGV in drmserver.
 *
 * Verified via disassembly that all 4 functions ignore their pointer parameter and operate
 * on a single global lock. Replace them with a static recursive pthread_mutex_t.
 */

static pthread_mutex_t g_playready_mutex = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;

int Oem_CritSec_Initialize(void* critsec) {
    (void)critsec;
    return 0;
}

int Oem_CritSec_Delete(void* critsec) {
    (void)critsec;
    return 0;
}

int Oem_CritSec_Enter(void* critsec) {
    (void)critsec;
    pthread_mutex_lock(&g_playready_mutex);
    return 0;
}

int Oem_CritSec_Leave(void* critsec) {
    (void)critsec;
    pthread_mutex_unlock(&g_playready_mutex);
    return 0;
}
