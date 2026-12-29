/* HD: there are no controllers of the GameCube any more */
#include <revolution/pad.h>

extern "C" {
int PADReset(u32 i_mask) {
    return 0;
}

void PADControlMotor(s32 i_chan, u32 i_command) {}

BOOL PADRecalibrate(u32 i_mask) {
    return FALSE;
}

void PADSetAnalogMode(u32 i_mode) {}

void PADSetSpec(u32 i_spec) {}
}
