#ifndef DSPPROC_H
#define DSPPROC_H

#include <types.h>

void DSPReleaseHalt2(u32 msg);
void DsetupTable(u32 channelCount, u32 channelBufferAddress, u32 param_2, u32 param_3, u32 param_4);
void DsetMixerLevel(f32 level);
void DsetChannelLevel(f32 level);  // HD: new
void DsetOutputLevel(f32 level);  // HD: new
// HD: four channels for the television and four for the GamePad
void DsyncFrame(u32 subFrames, s16* tv0, s16* tv1, s16* tv2, s16* tv3, s16* pad0, s16* pad1, s16* pad2, s16* pad3);
void DsyncFrame2ch(u32 param_0, u32 param_1, u32 param_2);
void DsyncFrame4ch(u32 param_0, u32 param_1, u32 param_2, u32 param_3, u32 param_4);

#endif /* DSPPROC_H */
