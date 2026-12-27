#ifndef JASDSPMIXER_H
#define JASDSPMIXER_H

#include <types.h>
#include <os.h>

namespace JASDsp {
    struct TChannel;
}

enum {
    JASDSP_SUBFRAME_SAMPLES = 80,
    JASDSP_SUBFRAME_BYTES = JASDSP_SUBFRAME_SAMPLES * 2,
    JASDSP_FX_COUNT = 6,
};

// The lines that the channels are mixed into. The number is the place in JASDspBuses; the games' data name them by
// their address in the memory of the old sound chip (JASDsp::SEND_TABLE).
enum JASDspBus {
    JASDSP_BUS_NONE,
    JASDSP_BUS_LEFT,             // 0xD00
    JASDSP_BUS_RIGHT,            // 0xD60
    JASDSP_BUS_FX0,              // 0xDC0
    JASDSP_BUS_FX1,              // 0xE20
    JASDSP_BUS_FX_LEFT,          // 0xE80
    JASDSP_BUS_FX_RIGHT,         // 0xEE0
    JASDSP_BUS_SURROUND_RIGHT,   // 0xCA0
    JASDSP_BUS_SURROUND_LEFT,    // 0xF40
    JASDSP_BUS_RIGHT_ONLY,       // 0xFA0
    JASDSP_BUS_DETUNE,           // 0xB00
    JASDSP_BUS_CENTER,           // 0x9A0
    JASDSP_BUS_FX_SURROUND_LEFT,   // 0xBE0
    JASDSP_BUS_FX_SURROUND_RIGHT,  // 0xC40
    JASDSP_BUS_COUNT,
};

// The lines and how a channel is spread over them.
class JASDspBuses {
public:
    JASDspBuses();
    void clear();
    s16* getBusById(u32 id);
    s16* getBus(int bus);
    void mixRamp(u32 id, const s16* src, int from, int to);
    void mixAuto(JASDsp::TChannel* channel, const s16* src);
    void mixManual(JASDsp::TChannel* channel, const s16* src);
    void mixChannel(JASDsp::TChannel* channel, const s16* src);
    void scale(s16* buffer, int level);
    void mixDown(bool padOutput);

    static void add(s16* dst, const s16* src, int count, int volume);

    /* 0x00 */ s16* mBus[JASDSP_BUS_COUNT];  // 80 samples and room for the 8 before them (effects)
};

// Plays a line a little too slowly and a little too fast in turn, so that it stands apart from the others.
class JASDspDetune {
public:
    JASDspDetune();
    void process(s16* buffer);

    /* 0x00 */ s16* mRing;  // 160 samples
    /* 0x04 */ u16 mWritePos;
    /* 0x06 */ s16 mReadPos;
    /* 0x08 */ s16 mDirection;
    /* 0x0A */ u16 mUpperDistance;
    /* 0x0C */ u16 mLowerDistance;
    /* 0x0E */ u16 mStep;  // 0x8000 = one sample
    /* 0x10 */ u16 mFraction;
    /* 0x12 */ u16 mDepth;
};

// HD: does in software what the program of the sound chip did. It runs in a thread of its own ("Dsp Thread") and
// mixes the channels for the television and for the GamePad. (The names of these classes are not known.)
class JASDspMixer {
public:
    JASDspMixer();
    static void create();

    static void updateChannelLevel();
    static void setChannelLevel(f32 level);
    static void updateMixerLevel();
    static void setMixerLevel(f32 level);

    void setPadOutput(bool i_on);
    void setup(u32 channelCount, void* channels, u8* tables, void* adpcmFilter, void* fxBuffer);
    void syncFrame(u32 subFrames, s16* tv0, s16* tv1, s16* tv2, s16* tv3, s16* pad0, s16* pad1, s16* pad2, s16* pad3);

    void beginFrame();
    void mixSubFrame(u32 subFrame);
    void endFrame();

    void holdLastSample(JASDsp::TChannel* channel, s16* buffer);
    void fadeStopped(JASDsp::TChannel* channel);
    void flushOutput();

    static JASDspMixer* sInstance;
    static f32 sChannelLevel;
    static f32 sMixerLevel;
    static f32 sFade;
    static f32 sOutputLevel;

    /* 0x00 */ OSMutex mMutex;
    /* 0x2C */ u32 mSubFrames;
    /* 0x30 */ u32 mSubFramesLeft;
    /* 0x34 */ bool mPadOutput;
    /* 0x35 */ bool mNextPadOutput;  // taken over when the sound has faded out
    /* 0x38 */ u32 mChannelCount;
    /* 0x3C */ JASDsp::TChannel* mChannels;
    /* 0x40 */ s16* mTvBuffer[4];
    /* 0x50 */ s16* mPadBuffer[4];
    /* 0x60 */ s16* mSourceBuffer;  // samples of one channel before the resampling
    /* 0x64 */ s16* mWorkBuffer;    // samples of one channel after it, behind room for the FIR filter's history
    /* 0x68 */ JASDspBuses* mBuses;
    /* 0x6C */ JASDspDetune* mDetune;
    /* 0x70 */ u32 field_0x70;
};

// The tables that the parts of the mixer read. The names are guesses.
namespace JASDspTable {
    void setAdpcmFilter(void* table);
    void setFxBuffer(void* buffer);
    void setResampleFilter(void* table);
    void setSineTable(void* table);
    void setTriangleTable(void* table);
    void setNoiseTable(void* table);
    void setRandomRampTable(void* table);
    void setChannelLevel(f32 level);
    void setMixerLevel(f32 level);

    extern s16* sPanTable;  // the first quarter of a sine in 128 steps
};

#endif /* JASDSPMIXER_H */
