#ifndef JASAICTRL_H
#define JASAICTRL_H

#include <types.h>

enum JASOutputRate {
    OUTPUT_RATE_0,
    OUTPUT_RATE_1,  // HD: 48 kHz
};

enum JASMixMode {
    MIX_MODE_MONO,
    MIX_MODE_MONO_WIDE,
    MIX_MODE_EXTRA,
    MIX_MODE_INTERLEAVE,
};

// What AX hands to a final mix callback: one buffer of 32-bit samples a channel
struct AXDeviceFinalMixData {
    /* 0x0 */ s32** data;
    /* 0x4 */ u16 channels;
    /* 0x6 */ u16 samples;
    /* 0x8 */ u16 devices;
    /* 0xA */ u16 channelsOut;
};

typedef void (*AXDeviceFinalMixCallback)(AXDeviceFinalMixData*);

// HD: the buffers the mixer writes, one set for the television and one for the GamePad
class JASDspDac {
public:
    JASDspDac();
    void read(s16* buffer, u32 samples);

    /* 0x0 */ s16** mBuffer;
    /* 0x4 */ u32 mReadBuffer;
};

// HD: the buffers that go to AX, four channels in turn
class JASDmaDac {
public:
    JASDmaDac();
    void update(JASDspDac* dspDac);

    /* 0x00 */ s16* mBuffer[3];
    /* 0x0C */ s16* mCurrent;
    /* 0x10 */ u32 mIndex;
    /* 0x14 */ s32 mPosition;
};

namespace JASDriver {
    typedef s16* (*MixCallback)(s32);
    typedef void (*MixFunc)(s16*, u32, MixCallback);
    typedef void (*DSPBufCallback)(s16*, u32);

    void initAI();
    void startDMA(AXDeviceFinalMixCallback tvCallback, AXDeviceFinalMixCallback padCallback);
    void stopDMA();
    void setOutputRate(JASOutputRate);
    bool isRunning();
    void mixDac(AXDeviceFinalMixData* mix, JASDmaDac* dmaDac, JASDspDac* dspDac);
    void updateTvDac(AXDeviceFinalMixData* mix);
    void updatePadDac(AXDeviceFinalMixData* mix);
    void updateDSP();
    void finishDSPFrame();
    void registerMixCallback(MixCallback, JASMixMode);
    void registDSPBufCallback(DSPBufCallback);
    f32 getDacRate();
    u32 getSubFrames();
    u32 getDacSize();
    u32 getFrameSamples();
    void mixMonoTrack(s16*, u32, MixCallback);
    void mixMonoTrackWide(s16*, u32, MixCallback);
    void mixExtraTrack(s16*, u32, MixCallback);
    void mixInterleaveTrack(s16*, u32, MixCallback);
    u32 getSubFrameCounter();
    void subframeCallback();
    void DSPSyncCallback();

    extern const MixFunc sMixFuncs[4];
    extern JASDmaDac* sTvDmaDac;
    extern JASDmaDac* sPadDmaDac;
    extern JASDspDac* sTvDspDac;
    extern JASDspDac* sPadDspDac;
    extern bool sIsRunning;
    extern JASMixMode sMixMode;
    extern u32 sDspDacWriteBuffer;
    extern s32 sDspStatus;
    extern DSPBufCallback sDspDacCallback;
    extern void (*dacCallbackFunc)(s16*, u32);
    extern MixCallback extMixCallback;
    extern u32 sOutputRate;
    extern u32 sSubFrameCounter;
};

#endif /* JASAICTRL_H */
