#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/JAudio2/JASAiCtrl.h"
#include "JSystem/JAudio2/JASAudioThread.h"
#include "JSystem/JAudio2/JASCalc.h"
#include "JSystem/JAudio2/JASChannel.h"
#include "JSystem/JAudio2/JASCmdStack.h"
#include "JSystem/JAudio2/JASCriticalSection.h"
#include "JSystem/JAudio2/JASDSPChannel.h"
#include "JSystem/JAudio2/JASDSPInterface.h"
#include "JSystem/JAudio2/JASHeapCtrl.h"
#include "JSystem/JAudio2/JASProbe.h"
#include "JSystem/JAudio2/JASReport.h"
#include "JSystem/JAudio2/JASLfo.h"
#include "JSystem/JKernel/JKRSolidHeap.h"
#include "JSystem/JUtility/JUTAssert.h"
#include <os.h>
#include <stdint.h>

extern "C" {
struct AXInitParams {
    /* 0x0 */ u32 renderer;
    /* 0x4 */ u32 unk;
    /* 0x8 */ u32 pipeline;
};

void AXInitWithParams(AXInitParams* params);
void AXQuit();
void AXSetDRCVSMode(int mode);
void AXRegisterDeviceFinalMixCallback(int device, AXDeviceFinalMixCallback callback);
}

// HD: the game no longer feeds the sound chip. AX asks for samples in two callbacks (television and GamePad), each of
// which takes them from its own JASDmaDac, and that is refilled from the buffers of the mixer.

struct JASOutputRateInfo {
    f32 mDacRate;
    u32 mSubFrames;
};

static const JASOutputRateInfo sOutputRates[] = {
    {32028.5f, 7},
    {48042.703125f, 10},
};

JASDmaDac* JASDriver::sTvDmaDac;

JASDmaDac* JASDriver::sPadDmaDac;

JASDspDac* JASDriver::sTvDspDac;

JASDspDac* JASDriver::sPadDspDac;

bool JASDriver::sIsRunning;

static u8 data_804507A8 = 3;

u32 JASDriver::sDspDacWriteBuffer;

s32 JASDriver::sDspStatus;

JASDriver::DSPBufCallback JASDriver::sDspDacCallback;

void (*JASDriver::dacCallbackFunc)(s16*, u32);

JASDriver::MixCallback JASDriver::extMixCallback;

u32 JASDriver::sOutputRate;

JASMixMode JASDriver::sMixMode = MIX_MODE_EXTRA;

JASDspDac::JASDspDac() {
    mBuffer = NULL;
    mReadBuffer = 0;
    const u32 size = JASDriver::getDacSize() * 2;
    mBuffer = new (JASDram, 0) s16*[data_804507A8];
    for (int i = 0; i < data_804507A8; i++) {
        mBuffer[i] = new (JASDram, 0x20) s16[size / 2];
        JASCalc::bzero(mBuffer[i], size);
        DCStoreRange(mBuffer[i], size);
    }
}

void JASDspDac::read(s16* buffer, u32 samples) {
    u32 frameSamples = JASDriver::getFrameSamples();
    u32 nbuf = mReadBuffer + 1;
    if (nbuf == data_804507A8) {
        nbuf = 0;
    }
    if (nbuf == JASDriver::sDspDacWriteBuffer && data_804507A8 >= 3) {
        // the mixer is late: hold the last sample of every channel
        s16* dacBuffer = mBuffer[mReadBuffer];
        for (u32 channel = 0; channel < 4; channel++) {
            s16 last = dacBuffer[(channel + 1) * frameSamples - 1];
            for (u32 i = 0; i < frameSamples; i++) {
                dacBuffer[channel * frameSamples + i] = last;
            }
        }
        JASReport("ReadDspBuffer nbuf:%d sWBuf:%d BCount:%d stat:%d", nbuf,
                  JASDriver::sDspDacWriteBuffer, data_804507A8, JASDriver::sDspStatus);
    } else {
        mReadBuffer = nbuf;
        DCInvalidateRange(mBuffer[nbuf], frameSamples * 8);
    }
    s16* dacBuffer = mBuffer[mReadBuffer];
    JASCalc::imixcopy(dacBuffer, dacBuffer + frameSamples, dacBuffer + frameSamples * 2,
                      dacBuffer + frameSamples * 3, buffer, samples);
}

JASDmaDac::JASDmaDac() {
    mCurrent = NULL;
    mPosition = -1;
    mIndex = 0;
    const u32 size = JASDriver::getDacSize() * 2;
    for (int i = 0; i < 3; i++) {
        mBuffer[i] = new (JASDram, 0x20) s16[size / 2];
        JASCalc::bzero(mBuffer[i], size);
        DCStoreRange(mBuffer[i], size);
    }
}

void JASDmaDac::update(JASDspDac* dspDac) {
    u32 frameSamples = JASDriver::getFrameSamples();
    dspDac->read(mBuffer[mIndex], frameSamples);
    if (JASDriver::extMixCallback) {
        JASDriver::sMixFuncs[JASDriver::sMixMode](mBuffer[mIndex], frameSamples, JASDriver::extMixCallback);
    }
    {
        JASCriticalSection cs;
        DCStoreRange(mBuffer[mIndex], JASDriver::getDacSize() * 2);
    }
    mCurrent = mBuffer[mIndex];
    mPosition = 0;
    mIndex++;
    if (mIndex >= 3) {
        mIndex = 0;
    }
    if (JASDriver::dacCallbackFunc) {
        JASDriver::dacCallbackFunc(mCurrent, frameSamples);
    }
}

void JASDriver::setOutputRate(JASOutputRate param_0) {
    sOutputRate = param_0;
}

void JASDriver::initAI() {
    setOutputRate(OUTPUT_RATE_1);
    sTvDmaDac = new JASDmaDac();
    sPadDmaDac = new JASDmaDac();
    sTvDspDac = new JASDspDac();
    sPadDspDac = new JASDspDac();
    sDspDacWriteBuffer = data_804507A8 - 1;
    sDspStatus = 0;
    JASChannel::initBankDisposeMsgQueue();
}

void JASDriver::startDMA(AXDeviceFinalMixCallback tvCallback, AXDeviceFinalMixCallback padCallback) {
    AXInitParams params = {1, 0, 0};
    AXInitWithParams(&params);
    AXSetDRCVSMode(0);
    AXRegisterDeviceFinalMixCallback(0, tvCallback);
    AXRegisterDeviceFinalMixCallback(1, padCallback);
    sIsRunning = true;
}

void JASDriver::stopDMA() {
    sIsRunning = false;
    AXRegisterDeviceFinalMixCallback(0, NULL);
    AXRegisterDeviceFinalMixCallback(1, NULL);
    AXQuit();
}

bool JASDriver::isRunning() {
    return sIsRunning;
}

const JASDriver::MixFunc JASDriver::sMixFuncs[4] = {
    mixMonoTrack,
    mixMonoTrackWide,
    mixExtraTrack,
    mixInterleaveTrack,
};

u32 JASDriver::sSubFrameCounter;

void JASDriver::mixDac(AXDeviceFinalMixData* mix, JASDmaDac* dmaDac, JASDspDac* dspDac) {
    int rest = mix->samples;
    while (rest > 0) {
        s16* buffer = dmaDac->mCurrent;
        if (buffer == NULL) {
            rest = 0;
        } else {
            int count = rest;
            int left = getFrameSamples() - dmaDac->mPosition;
            if (count > left) {
                count = left;
            }
            for (int channel = 0; channel < 4; channel++) {
                s16* src = buffer + dmaDac->mPosition * 4 + channel;
                s32* dst = mix->data[channel] + mix->samples - rest;
                for (int i = 0; i < count; i++) {
                    *dst += *src;
                    dst++;
                    src += 4;
                }
            }
            dmaDac->mPosition += count;
            rest -= count;
            if ((u32)dmaDac->mPosition >= getFrameSamples()) {
                dmaDac->mPosition = -1;
            }
        }
        if (dmaDac->mPosition < 0) {
            dmaDac->update(dspDac);
        }
    }
}

void JASDriver::updateTvDac(AXDeviceFinalMixData* mix) {
    mixDac(mix, sTvDmaDac, sTvDspDac);
}

void JASDriver::updatePadDac(AXDeviceFinalMixData* mix) {
    mixDac(mix, sPadDmaDac, sPadDspDac);
}

void JASDriver::updateDSP() {
    JASProbe::start(3, "SFR-UPDATE");
    JASDsp::invalChannelAll();

    #if DEBUG
    JASDsp::dspMutex = 1;
    #endif

    JASPortCmd::execAllCommand();
    DSPSyncCallback();
    static u32 old_time = 0;
    static u32 history[10] = {0x000F4240};
    u32 r28 = OSGetTick();
    u32 r27 = r28 - old_time;
    old_time = r28;
    u32 subFrame = getSubFrames();
    int r26 = JASAudioThread::getDSPSyncCount();
    JUT_ASSERT(254, subFrame <= 10);
    history[subFrame - r26] = r27;
    if (subFrame != r26 && f32(history[0]) / r27 < 1.1f) {
        static int killCounter;
        JASReport("kill DSP channel:%d", killCounter);
        JASDSPChannel::killActiveChannel();
        killCounter++;
    }
    JASChannel::receiveBankDisposeMsg();
    JASDSPChannel::updateAll();

    #if DEBUG
    JASDsp::dspMutex = 0;
    #endif

    subframeCallback();
    f32 freeRun = 32028.5f / getDacRate();
    JASLfo::updateFreeRun(freeRun);
    JASProbe::stop(3);
    sSubFrameCounter++;
}

void JASDriver::finishDSPFrame() {
    u32 nbuf = sDspDacWriteBuffer + 1;
    if (nbuf == data_804507A8) {
        nbuf = 0;
    }
    if (nbuf == sTvDspDac->mReadBuffer || nbuf == sPadDspDac->mReadBuffer) {
        sDspStatus = 0;
        return;
    }

    sDspDacWriteBuffer = nbuf;
    JASAudioThread::setDSPSyncCount(getSubFrames());
    JASProbe::start(7, "DSP-MAIN");
    u32 frameSamples = getFrameSamples();
    s16* tv = sTvDspDac->mBuffer[sDspDacWriteBuffer];
    s16* pad = sPadDspDac->mBuffer[sDspDacWriteBuffer];
    JASDsp::syncFrame(getSubFrames(), tv, tv + frameSamples, tv + frameSamples * 2, tv + frameSamples * 3,
                      pad, pad + frameSamples, pad + frameSamples * 2, pad + frameSamples * 3);
    sDspStatus = 1;
    updateDSP();
    if (sDspDacCallback) {
        sDspDacCallback(sTvDspDac->mBuffer[sDspDacWriteBuffer], frameSamples);
    }
}

void JASDriver::registerMixCallback(MixCallback param_0, JASMixMode param_1) {
    extMixCallback = param_0;
    sMixMode = param_1;
}

void JASDriver::registDSPBufCallback(DSPBufCallback cb) {
    sDspDacCallback = cb;
}

f32 JASDriver::getDacRate() {
    return sOutputRates[sOutputRate].mDacRate;
}

u32 JASDriver::getSubFrames() {
    return sOutputRates[sOutputRate].mSubFrames;
}

u32 JASDriver::getDacSize() {
    return getFrameSamples() * 4;
}

u32 JASDriver::getFrameSamples() {
    return getSubFrames() * 0x50;
}

void JASDriver::mixMonoTrack(s16* buffer, u32 param_1, MixCallback param_2) {
    JASProbe::start(5, "MONO-MIX");
    s16* r26 = param_2(param_1);
    if (r26 == NULL) {
        return;
    }
    JASProbe::stop(5);
    s16* pTrack = buffer;
    s16* r28 = r26;
    for (u32 i = param_1; i != 0; i--) {
        s32 src = pTrack[0];
        src += r28[0];
        pTrack[0] = JASCalc::clamp<s16, s32>(src);
        pTrack++;
        src = pTrack[0];
        src += r28[0];
        pTrack[0] = JASCalc::clamp<s16, s32>(src);
        pTrack += 3;  // HD: the other two channels stay as they are
        r28++;
    }
}

void JASDriver::mixMonoTrackWide(s16* buffer, u32 param_1, MixCallback param_2) {
    JASProbe::start(5, "MONO(W)-MIX");
    s16* r26 = param_2(param_1);
    if (!r26) {
        return;
    }
    JASProbe::stop(5);
    s16* pTrack = buffer;
    s16* r28 = r26;
    for (u32 i = param_1; i != 0; i--) {
        s32 src = pTrack[0];
        src += r28[0];
        pTrack[0] = JASCalc::clamp<s16, s32>(src);
        pTrack++;
        src = pTrack[0];
        src -= r28[0];
        pTrack[0] = JASCalc::clamp<s16, s32>(src);
        pTrack += 3;  // HD: the other two channels stay as they are
        r28++;
    }
}

void JASDriver::mixExtraTrack(s16* buffer, u32 param_1, MixCallback param_2) {
    JASProbe::start(5, "DSPMIX");
    s16* r27 = param_2(param_1);
    if (!r27) {
        return;
    }
    JASProbe::stop(5);
    JASProbe::start(6, "MIXING");
    s16* pTrack = buffer;
    s16* r29 = r27;
    s16* r28 = r27 + getFrameSamples();
    for (u32 i = param_1; i != 0; i--) {
        s32 r25 = pTrack[0] + r28[0];
        pTrack[0] = JASCalc::clamp<s16, s32>(r25);
        pTrack++;
        r25 = pTrack[0] + r29[0];
        pTrack[0] = JASCalc::clamp<s16, s32>(r25);
        pTrack += 3;
        r28++;
        r29++;
    }
    JASProbe::stop(6);
}

void JASDriver::mixInterleaveTrack(s16* buffer, u32 param_1, MixCallback param_2) {
    s16* r31 = param_2(param_1);
    if (!r31) {
        return;
    }
    s16* pTrack = buffer;
    s16* r30 = r31;
    for (u32 i = param_1 * 2; i != 0; i--) {
        s32 r26 = pTrack[0] + r30[0];
        pTrack[0] = JASCalc::clamp<s16, s32>(r26);
        pTrack++;
        if (i & 1) {
            pTrack += 2;
        }
        r30++;
    }
}

u32 JASDriver::getSubFrameCounter() {
    return sSubFrameCounter;
}
