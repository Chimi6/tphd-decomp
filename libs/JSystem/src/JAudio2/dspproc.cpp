#include "JSystem/JSystem.h" // IWYU pragma: keep

// HD: the sound chip is gone. The calls that used to go to its program go to a mixer in software.

#include "JSystem/JAudio2/dspproc.h"
#include "JSystem/JAudio2/JASAudioThread.h"
#include "JSystem/JAudio2/JASDspMixer.h"
#include "JSystem/JAudio2/JASHeapCtrl.h"
#include "JSystem/JAudio2/dsptask.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "JSystem/JKernel/JKRSolidHeap.h"
#include "m_Do/m_Do_hd_system.h"
#include <os.h>

extern "C" void* (*MEMAllocFromDefaultHeap)(u32 size);

#undef OSSendMessage
#undef OSReceiveMessage
extern "C" int OSSendMessage(OSMessageQueue* mq, void* msg, s32 flags);
extern "C" int OSReceiveMessage(OSMessageQueue* mq, void* msg, s32 flags);

enum {
    DSPMSG_MIX = 1,
    DSPMSG_WAKE = 2,
};

void (*sDspCallback)(void*);
OSMessageQueue sDspQueue;
OSMessageSlot sDspMessages[16];
OSThread sDspThread;
void* sDspStack;

static void dspWakeCallback(void*) {
    OSMessageSlot slot;
    slot.message = (void*)DSPMSG_WAKE;
    OSSendMessage(&sDspQueue, &slot, 3);
}

static void* dspThreadMain(void*) {
    mDoHdThreadListener_c listener(dspWakeCallback, NULL);
    while (!mDoHdThreadListener_c::sIsExit) {
        OSMessageSlot slot;
        OSReceiveMessage(&sDspQueue, &slot, OS_MESSAGE_BLOCK);
        if (mDoHdThreadListener_c::sIsPause) {
            listener.wait();
        }
        if (slot.message == (void*)DSPMSG_WAKE) {
            continue;
        }
        if (slot.message == (void*)DSPMSG_MIX) {
            u32 subFrame = slot.args[0];
            if (subFrame == 0) {
                JASDspMixer::sInstance->beginFrame();
            }
            JASDspMixer::sInstance->mixSubFrame(subFrame);
            if (subFrame == 3) {
                JASDspMixer::sInstance->endFrame();
            }
            sDspCallback(NULL);
        }
    }
    OSDetachThread(&sDspThread);
    return NULL;
}

void DspBoot(void (*callback)(void*)) {
    const u32 stackSize = 0x20000;
    sDspCallback = callback;
    JASDspMixer::create();
    OSInitMessageQueue(&sDspQueue, sDspMessages, 16);
    sDspStack = MEMAllocFromDefaultHeap(stackSize);
    OSCreateThread(&sDspThread, dspThreadMain, NULL, (u8*)sDspStack + stackSize, stackSize, 16, 4);
    OSSetThreadName(&sDspThread, "Dsp Thread");
    OSResumeThread(&sDspThread);
}

void DSPReleaseHalt2(u32 subFrame) {
    OSMessageSlot slot;
    slot.message = (void*)DSPMSG_MIX;
    slot.args[0] = subFrame;
    slot.args[1] = 0;
    slot.args[2] = 0;
    OSSendMessage(&sDspQueue, &slot, OS_MESSAGE_NOBLOCK);
}

void DsyncFrame(u32 subFrames, s16* tv0, s16* tv1, s16* tv2, s16* tv3, s16* pad0, s16* pad1, s16* pad2, s16* pad3) {
    JASDspMixer::sInstance->syncFrame(subFrames, tv0, tv1, tv2, tv3, pad0, pad1, pad2, pad3);
}

void DsetChannelLevel(f32 level) {
    JASDspMixer::setChannelLevel(level);
}

void DsetMixerLevel(f32 level) {
    JASDspMixer::setMixerLevel(level);
}

void DsetOutputLevel(f32 level) {
    JASDspMixer::sOutputLevel = level;
}

void DsetupTable(u32 channelCount, u32 channels, u32 tables, u32 adpcmFilter, u32 fxBuffer) {
    JASDspMixer::sInstance->setup(channelCount, (void*)channels, (u8*)tables, (void*)adpcmFilter, (void*)fxBuffer);
}

void mDoAud_setPadOutput(bool i_on) {
    JASDspMixer::sInstance->setPadOutput(i_on);
}

bool mDoAud_isPadOutput() {
    return JASDspMixer::sInstance->mPadOutput;
}

JASDspMixer* JASDspMixer::sInstance;
f32 JASDspMixer::sChannelLevel;
f32 JASDspMixer::sMixerLevel;
f32 JASDspMixer::sFade = 1.0f;
f32 JASDspMixer::sOutputLevel = 1.0f;

void JASDspMixer::create() {
    sInstance = new (JASDram, 0) JASDspMixer();
}

void JASDspMixer::updateChannelLevel() {
    JASDspTable::setChannelLevel(sChannelLevel * sFade * sOutputLevel);
}

void JASDspMixer::setChannelLevel(f32 level) {
    sChannelLevel = level;
    updateChannelLevel();
}

void JASDspMixer::updateMixerLevel() {
    JASDspTable::setMixerLevel(sMixerLevel * sFade * sOutputLevel);
}

void JASDspMixer::setMixerLevel(f32 level) {
    sMixerLevel = level;
    updateMixerLevel();
}

void JASDspMixer::setPadOutput(bool i_on) {
    OSLockMutex(&mMutex);
    mNextPadOutput = i_on;
    OSUnlockMutex(&mMutex);
}

void JASDspMixer::setup(u32 channelCount, void* channels, u8* tables, void* adpcmFilter, void* fxBuffer) {
    mChannelCount = channelCount;
    mChannels = (JASDsp::TChannel*)channels;
    JASDspTable::setAdpcmFilter(adpcmFilter);
    JASDspTable::setFxBuffer(fxBuffer);
    JASDspTable::setResampleFilter(tables);
    JASDspTable::setSineTable(tables + 0x200);
    JASDspTable::setTriangleTable(tables + 0x280);
    JASDspTable::setNoiseTable(tables + 0x300);
    JASDspTable::setRandomRampTable(tables + 0x380);
    JASDspTable::sPanTable = (s16*)(tables + 0x400);
}

void JASDspMixer::syncFrame(u32 subFrames, s16* tv0, s16* tv1, s16* tv2, s16* tv3, s16* pad0, s16* pad1, s16* pad2,
                            s16* pad3) {
    OSLockMutex(&mMutex);
    mSubFrames = subFrames;
    mSubFramesLeft = subFrames;
    // between the television and the GamePad: fade out, change, fade in
    if (mPadOutput != mNextPadOutput) {
        f32 fade = sFade - 1.0f / 15.0f;
        if (fade > 0.001f) {
            sFade = fade;
        } else {
            mPadOutput = mNextPadOutput;
            sFade = 0.0f;
        }
    } else {
        f32 fade = sFade + 1.0f / 15.0f;
        if (fade > 1.0f) {
            fade = 1.0f;
        }
        sFade = fade;
    }
    updateChannelLevel();
    updateMixerLevel();
    OSUnlockMutex(&mMutex);

    mTvBuffer[0] = tv0;
    mTvBuffer[1] = tv1;
    mTvBuffer[2] = tv2;
    mTvBuffer[3] = tv3;
    mPadBuffer[0] = pad0;
    mPadBuffer[1] = pad1;
    mPadBuffer[2] = pad2;
    mPadBuffer[3] = pad3;
}
