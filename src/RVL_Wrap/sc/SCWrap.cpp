/* HD: the settings of the Wii are not read, only those of the sound */
#include <revolution/sc.h>
#include "m_Do/m_Do_hd_system.h"

enum { SOUND_DEVICE_TV = 0, SOUND_DEVICE_PAD = 1 };
enum { SOUND_MODE_SURROUND = 1, SOUND_MODE_SURROUND_2 = 3, SOUND_MODE_MONO = 5 };

extern "C" {
s32 AXGetDeviceMode(s32 device, s32* o_mode);

void SCInit() {}

u32 SCCheckStatus() {
    return 0;
}
}

static inline u32 getOutputMode(s32 i_device) {
    s32 mode = 0;
    AXGetDeviceMode(i_device, &mode);
    switch (mode) {
    case SOUND_MODE_MONO:
        return 0;
    case SOUND_MODE_SURROUND:
    case SOUND_MODE_SURROUND_2:
        return 2;
    default:
        return 1;
    }
}

u32 mDoAud_getTvOutputMode() {
    return getOutputMode(SOUND_DEVICE_TV);
}

u32 mDoAud_getPadOutputMode() {
    return getOutputMode(SOUND_DEVICE_PAD);
}

extern "C" {
/* always 16:9 */
u8 SCGetAspectRatio() {
    return 1;
}

u8 SCGetProgressiveMode() {
    return 1;
}

void SCSetProgressiveMode(u8 i_mode) {}
}
