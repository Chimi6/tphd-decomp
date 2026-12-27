#ifndef JASARAMSTREAM_H
#define JASARAMSTREAM_H

#include "JSystem/JAudio2/JASTaskThread.h"
#include "JSystem/JUtility/JUTAssert.h"
#include <dvd.h>

class JASChannel;

namespace JASDsp {
    struct TChannel;
}

/**
 * @ingroup jsystem-jaudio
 * 
 */
class JASAramStream {
public:
    static const int CHANNEL_MAX = 6;

    typedef void (*StreamCallback)(u32, JASAramStream*, void*);

    enum CallbackType {
        /* 0 */ CB_START,
        /* 1 */ CB_STOP,
    };

    // HD: the file is opened and closed on the loading thread
    enum FileState {
        /* 0 */ FILE_NONE,
        /* 1 */ FILE_BUSY,
        /* 2 */ FILE_DONE,
        /* 3 */ FILE_FAILED,
    };

    // Used internally for passing data to task functions
    struct TaskData {
        /* 0x0 */ JASAramStream* stream;
        /* 0x4 */ u32 field_0x4;
        /* 0x8 */ int field_0x8;
    };

    struct Header {
        /* 0x00 */ u32 tag; // 'STRM'
        /* 0x04 */ u32 soundBlockSize;
        /* 0x08 */ u8 field_0x08;
        /* 0x09 */ u8 format;
        /* 0x0A */ u16 bits;
        /* 0x0C */ u16 channels;
        /* 0x0E */ u16 loop;
        /* 0x10 */ int mSampleRate;
        /* 0x14 */ u32 mSampleCount; // unused
        /* 0x18 */ int loop_start;
        /* 0x1C */ int loop_end;
        /* 0x20 */ u32 block_size;
        /* 0x24 */ u8 _unused2[4];
        /* 0x28 */ u8 mVolume;
        /* 0x29 */ u8 _unused3[0x17];
    };  // Size: 0x40

    struct BlockHeader {
        /* 0x00 */ u32 tag; // 'BLCK'
        /* 0x04 */ u32 mSize;
        /* 0x08 */ struct {
            s16 mpLast;
            s16 mpPenult;
        } mAdpcmContinuationData[CHANNEL_MAX];
    };  // Size: 0x20

    static void initSystem(u32, u32);
    JASAramStream();
    void init(u32, u32, StreamCallback, void*);
    bool prepare(s32, int);
    bool start();
    bool stop(u16);
    bool pause(bool);
    bool cancel();
    bool closeFile();
    static void openTask(void*);
    static void closeTask(void*);
    u32 getBlockSamples() const;
    static void headerLoadTask(void*);
    static void firstLoadTask(void*);
    static void loadToAramTask(void*);
    static void finishTask(void*);
    static void prepareFinishTask(void*);
    bool headerLoad(u32, int);
    bool load();
    static s32 channelProcCallback(void*);
    static s32 dvdErrorCheck(void*);
    static void channelCallback(u32, JASChannel*, JASDsp::TChannel*, void*);
    void updateChannel(u32, JASChannel*, JASDsp::TChannel*);
    s32 channelProc();
    void channelStart();
    void channelStop(u16);

    void setPitch(f32 pitch) { mPitch = pitch; }
    void setVolume(f32 volume) { 
        for (int i = 0; i < 6; i++) {
            mChannelVolume[i] = volume; 
        }
    }

    void setPan(f32 pan) { 
        for (int i = 0; i < 6; i++) {
            mChannelPan[i] = pan; 
        }
    }

    void setFxmix(f32 fxMix) { 
        for (int i = 0; i < 6; i++) {
            mChannelFxMix[i] = fxMix; 
        }
    }

    void setDolby(f32 dolby) { 
        for (int i = 0; i < 6; i++) {
            mChannelDolby[i] = dolby; 
        }
    }

    void setChannelVolume(int channel, f32 volume) {
        JUT_ASSERT(290, channel < CHANNEL_MAX);
        mChannelVolume[channel] = volume;
    }

    void setChannelPan(int channel, f32 pan) {
        JUT_ASSERT(296, channel < CHANNEL_MAX);
        mChannelPan[channel] = pan;
    }

    void setChannelFxmix(int channel, f32 fxMix) {
        JUT_ASSERT(302, channel < CHANNEL_MAX);
        mChannelFxMix[channel] = fxMix;
    }

    void setChannelDolby(int channel, f32 dolby) {
        JUT_ASSERT(308, channel < CHANNEL_MAX);
        mChannelDolby[channel] = dolby;
    }

    static u32 getBlockSize() { return sBlockSize; }

    /* 0x000 */ OSMessageQueue field_0x000;
    /* 0x03C */ OSMessageQueue field_0x020;
    /* 0x078 */ OSMessageSlot field_0x040[16];
    /* 0x178 */ OSMessageSlot field_0x080[4];
    /* 0x1B8 */ JASChannel* mChannels[CHANNEL_MAX];
    /* 0x1D0 */ JASChannel* mInitialChannel;
    /* 0x1D4 */ bool field_0x0ac;
    /* 0x1D5 */ bool field_0x0ad;
    /* 0x1D6 */ u8 field_0x0ae;
    /* 0x1D8 */ int field_0x0b0;
    /* 0x1DC */ int field_0x0b4;
    /* 0x1E0 */ u32 field_0x0b8;
    /* 0x1E4 */ int field_0x0bc;
    /* 0x1E8 */ bool field_0x0c0;
    /* 0x1EC */ volatile u32 field_0x0c4;
    /* 0x1F0 */ volatile f32 field_0x0c8;
    /* 0x1F4 */ DVDFileInfo mDvdFileInfo;
    /* 0x21C */ u32 field_0x108;
    /* 0x220 */ int field_0x10c;
    /* 0x224 */ u32 mBlock;
    /* 0x228 */ u8 field_0x114;
    /* 0x22C */ u32 field_0x118;
    /* 0x230 */ int field_0x11c;
    /* 0x234 */ int field_0x120;
    /* 0x238 */ int field_0x124;
    /* 0x23C */ u16 field_0x128;
    /* 0x240 */ int field_0x12c;
    /* 0x244 */ s16 mpLasts[CHANNEL_MAX];
    /* 0x250 */ s16 mpPenults[CHANNEL_MAX];
    /* 0x25C */ int mAramAddress;
    /* 0x260 */ u32 mAramSize;
    /* 0x264 */ StreamCallback mCallback;
    /* 0x268 */ void* mCallbackData;
    /* 0x26C */ u16 mFormat;
    /* 0x26E */ u16 mChannelNum;
    /* 0x270 */ u32 mBufCount;
    /* 0x274 */ u32 mAramBlocksPerChannel;
    /* 0x278 */ u32 mSampleRate;
    /* 0x27C */ bool mLoop;
    /* 0x280 */ u32 mLoopStart;
    /* 0x284 */ u32 mLoopEnd;
    /* 0x288 */ f32 mVolume;
    /* 0x28C */ f32 mPitch;
    /* 0x290 */ f32 mChannelVolume[CHANNEL_MAX];
    /* 0x2A8 */ f32 mChannelPan[CHANNEL_MAX];
    /* 0x2C0 */ f32 mChannelFxMix[CHANNEL_MAX];
    /* 0x2D8 */ f32 mChannelDolby[CHANNEL_MAX];
    /* 0x2F0 */ u16 mMixConfig[CHANNEL_MAX];
    /* 0x2FC */ s32 mEntryNum;
    /* 0x300 */ u8 mOpenState;
    /* 0x301 */ u8 mCloseState;

    static JASTaskThread* sLoadThread;
    static u8* sReadBuffer;
    static u32 sBlockSize;
    static u32 sChannelMax;
};

#endif /* JASARAMSTREAM_H */
