/*
 * HD: the picture's clock of the Wii. An alarm that comes 59.94 times a second counts the pictures and calls the two
 * functions that the game wants to be called before and after a picture; showing one is the graphics layer's work.
 */
#include <revolution/os.h>
#include <revolution/vi.h>

static const f32 RETRACE_RATE = 59.94f;

extern "C" {
void OSCreateAlarmEx(OSAlarm* alarm, const char* name);

/* the console's alarm is larger than the Wii's: it is only used through its address */
extern OSAlarm VI_alarm;
extern volatile u32 VI_retraceCount;
extern VIRetraceCallback VI_preRetraceCallback;
extern VIRetraceCallback VI_postRetraceCallback;
extern bool VI_isRunning;

void VISetGamma(VIGamma i_gamma) {}

void VISetTrapFilter(u8 i_isOn) {}

static void retraceHandler(OSAlarm* i_alarm, OSContext* i_context) {
    if (VI_preRetraceCallback != NULL) {
        VI_preRetraceCallback(VI_retraceCount);
    }
    __atomic_fetch_add(&VI_retraceCount, 1, __ATOMIC_RELAXED);
    if (VI_postRetraceCallback != NULL) {
        VI_postRetraceCallback(VI_retraceCount);
    }
}

void VIFlush() {}

void VIWaitForRetrace() {
    u32 count = VI_retraceCount;
    do {
        OSYieldThread();
    } while (count == VI_retraceCount);
}

void VIConfigure(const GXRenderModeObj* i_mode) {
    if (!VI_isRunning) {
        VI_isRunning = true;
        OSCreateAlarmEx(&VI_alarm, "VBI");
        OSSetPeriodicAlarm(&VI_alarm, 0, (s64)((f32)OS_TIMER_CLOCK / RETRACE_RATE), retraceHandler);
    }
}

void VISetNextFrameBuffer(void* i_buffer) {}

void* VIGetNextFrameBuffer() {
    return NULL;
}

VIRetraceCallback VISetPreRetraceCallback(VIRetraceCallback i_callback) {
    VIRetraceCallback old = VI_preRetraceCallback;
    VI_preRetraceCallback = i_callback;
    return old;
}

VIRetraceCallback VISetPostRetraceCallback(VIRetraceCallback i_callback) {
    VIRetraceCallback old = VI_postRetraceCallback;
    VI_postRetraceCallback = i_callback;
    return old;
}

void VISetBlack(BOOL i_isBlack) {}

u32 VIGetRetraceCount() {
    return VI_retraceCount;
}

u32 VIGetDTVStatus() {
    return 1;
}

BOOL VIEnableDimming(BOOL i_isOn) {
    return FALSE;
}
}
