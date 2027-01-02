#define LOG_TAG "libshim_hwc"

// Legacy Lollipop StopWatch ctor shim for hwcomposer.mt8127.so.
// Fire OS 5.1.1 hwcomposer.mt8127.so calls:
//   android::StopWatch::StopWatch(const char* name, int clock, unsigned int flags)
// Android 9 (Pie) libutils.so removed the trailing `uint32_t flags` parameter and only exports:
//   android::StopWatch::StopWatch(const char* name, int clock)
extern "C" void _ZN7android9StopWatchC1EPKci(void* self, const char* name, int clock);

extern "C" void _ZN7android9StopWatchC1EPKcij(
    void* self, const char* name, int clock, unsigned int /*flags*/) {
    _ZN7android9StopWatchC1EPKci(self, name, clock);
}
