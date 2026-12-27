#ifndef JASDSPMIXER_H
#define JASDSPMIXER_H

#include <types.h>
#include <os.h>

class JASDspFxLines;
class JASDspCompressor;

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

    static JASDspMixer* sInstance;
    static f32 sChannelLevel;
    static f32 sMixerLevel;
    static f32 sFade;
    static f32 sOutputLevel;

    /* 0x00 */ OSMutex mMutex;
    /* 0x2C */ u32 mSubFramesLeft;
    /* 0x30 */ u32 mSubFrames;
    /* 0x34 */ bool mPadOutput;
    /* 0x35 */ bool mNextPadOutput;  // taken over when the sound has faded out
    /* 0x38 */ u32 mChannelCount;
    /* 0x3C */ void* mChannels;
    /* 0x40 */ s16* mTvBuffer[4];
    /* 0x50 */ s16* mPadBuffer[4];
    /* 0x60 */ void* field_0x60;
    /* 0x64 */ void* field_0x64;
    /* 0x68 */ JASDspFxLines* mFxLines;
    /* 0x6C */ JASDspCompressor* mCompressor;
    /* 0x70 */ u32 field_0x70;
};

// The tables that the parts of the mixer read. The names are guesses, except for what goes in.
namespace JASDspTable {
    void setAdpcmFilter(void* table);
    void setFxBuffer(void* buffer);
    void setResampleFilter(void* table);
    void setTable200(void* table);
    void setTable280(void* table);
    void setTable300(void* table);
    void setTable380(void* table);
    void setChannelLevel(f32 level);
    void setMixerLevel(f32 level);

    extern void* sTable400;
};

#endif /* JASDSPMIXER_H */
