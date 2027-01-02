#include <stddef.h>
#include <stdint.h>

// Legacy Lollipop Widevine (libwvm.so) ABI shims forwarded to real LOS 16.0 (Pie)
// libmediaextractor.so symbols (ARMv7 AAPCS). In Pie, MediaBufferGroup moved to
// libmediaextractor and takes MediaBufferBase**, and MediaSource::ReadOptions is a
// typedef of MediaTrack::ReadOptions.
extern "C" void* _ZN7android16MediaBufferGroupC1Ej(void* self, size_t growthLimit);
extern "C" bool _ZNK7android10MediaTrack11ReadOptions14getNonBlockingEv(const void* self);
extern "C" bool _ZNK7android10MediaTrack11ReadOptions9getSeekToEPxPNS1_8SeekModeE(
    const void* self, int64_t* time_us, int32_t* mode);
extern "C" int32_t _ZN7android16MediaBufferGroup14acquire_bufferEPPNS_15MediaBufferBaseEbj(
    void* self, void** out, bool nonBlocking, size_t requestedSize);

extern "C" void* _ZN7android16MediaBufferGroupC1Ev(void* self) {
    return _ZN7android16MediaBufferGroupC1Ej(self, 0);
}

extern "C" bool _ZNK7android11MediaSource11ReadOptions14getNonBlockingEv(const void* self) {
    return _ZNK7android10MediaTrack11ReadOptions14getNonBlockingEv(self);
}

extern "C" bool _ZNK7android11MediaSource11ReadOptions9getSeekToEPxPNS1_8SeekModeE(
    const void* self, int64_t* time_us, int32_t* mode) {
    return _ZNK7android10MediaTrack11ReadOptions9getSeekToEPxPNS1_8SeekModeE(self, time_us, mode);
}

extern "C" int32_t _ZN7android16MediaBufferGroup14acquire_bufferEPPNS_11MediaBufferEb(
    void* self, void** out, bool nonBlocking) {
    return _ZN7android16MediaBufferGroup14acquire_bufferEPPNS_15MediaBufferBaseEbj(
        self, out, nonBlocking, 0);
}
