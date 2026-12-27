/*
 * HD: how long a frame takes and how many draws it needs. Nothing shows them in the game that was sold.
 */
#include <RVL_Wrap/GXHDSystem.h>
#include <revolution/os.h>

extern "C" {

extern u32 GXHD_drawCounts[2];
extern u32 GXHD_drawCount;
extern u32 GXHD_frameStart;
extern f32 GXHD_frameTime;

void GXHD_initTimer() {}

void GXHD_beginTimer() {
    GXHD_frameStart = OSGetTick();
    GXHD_drawCounts[0] = GXHD_drawCount;
    GXHD_drawCount = 0;
}

/* in milliseconds */
void GXHD_endTimer() {
    f32 ticks = (f32)(u32)(OSGetTick() - GXHD_frameStart) * 1000.0f;
    GXHD_frameTime = ticks / (f32)OS_TIMER_CLOCK;
}

/* only what the layer draws itself (8) is counted */
void GXHD_countDraw(int i_kind) {
    if (i_kind == 8) {
        GXHD_drawCount++;
    }
}

int GXHD_getDrawCount() {}

}
