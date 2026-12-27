#include "JSystem/JSystem.h" // IWYU pragma: keep

// HD: the software sound mixer, in place of the sound chip's program (the calls to it are in dspproc.cpp).
//
// A frame has several parts of 80 samples. For each part every channel is read (PCM or ADPCM) and resampled, or made
// by an oscillator, then filtered and added to the lines of JASDspBuses. The effect lines go round through a buffer
// (echo). At the end the lines are mixed down to left, right, surround left and surround right.
// Samples are s16 and are limited to its range after each step.

#include "JSystem/JAudio2/JASDspMixer.h"
#include "JSystem/JAudio2/JASDSPInterface.h"
#include "JSystem/JAudio2/JASHeapCtrl.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "JSystem/JKernel/JKRSolidHeap.h"
#include <os.h>
#include <cstring>

using JASDsp::TChannel;

enum {
    // values of TChannel::mBytesPerBlock
    WAVE_SQUARE = 0,
    WAVE_SAW = 1,
    WAVE_PULSE = 3,  // a quarter high, three quarters low
    WAVE_TRIANGLE = 4,
    WAVE_CONSTANT = 6,
    WAVE_SINE = 7,
    WAVE_ADPCM4 = 9,
    WAVE_NOISE = 11,
    WAVE_RANDOM_RAMP = 12,
    WAVE_PCM16 = 16,
};

enum {
    BLOCK_SAMPLES = 16,
    PCM16_BLOCK_BYTES = 0x20,
    ADPCM4_BLOCK_BYTES = 9,
    RESAMPLE_HISTORY = 4,
    FIR_HISTORY = 24,
    FX_HISTORY = 8,
    MIX_GROUP_CHANNELS = 16,  // channels done with each part of a frame
    WAVE_TABLE_SAMPLES = 64,
};

static inline s16 clampSample(s32 value) {
    if (value <= -0x8000) {
        return -0x8000;
    }
    if (value >= 0x7FFF) {
        return 0x7FFF;
    }
    return value;
}

static s16* sAdpcmFilter;
static JASDsp::FxBuf* sFxBuffer;
s16* JASDspTable::sPanTable;
static u16 sChannelGain;  // 0x1000 = 1.0
static u16 sMixerGain;
static s16* sNoiseTable;
static s16* sRandomRampTable;
static s16* sSineTable;
static s16* sTriangleTable;
static s16* sResampleFilter;
static int sFxPosition[JASDSP_FX_COUNT];

/* ---- the mixer ---- */

JASDspMixer::JASDspMixer() {
    mSubFrames = 0;
    mSubFramesLeft = 0;
    mPadOutput = false;
    mNextPadOutput = false;
    mChannelCount = 0;
    mChannels = NULL;
    mTvBuffer[0] = NULL;
    mTvBuffer[1] = NULL;
    mTvBuffer[2] = NULL;
    mTvBuffer[3] = NULL;
    mPadBuffer[0] = NULL;
    mPadBuffer[1] = NULL;
    mPadBuffer[2] = NULL;
    mPadBuffer[3] = NULL;
    mSourceBuffer = NULL;
    mWorkBuffer = NULL;
    mBuses = NULL;
    mDetune = NULL;
    field_0x70 = 0;
    OSInitMutex(&mMutex);
    // 1280 samples: a pitch above about 0xFC00 could write past the end
    mSourceBuffer = (s16*)JKRHeap::alloc(JASDSP_SUBFRAME_BYTES * 16, 0, JASDram);
    mWorkBuffer = (s16*)JKRHeap::alloc(FIR_HISTORY * 2 + JASDSP_SUBFRAME_BYTES, 0, JASDram);
    mBuses = new (JASDram, 0) JASDspBuses();
    mDetune = new (JASDram, 0) JASDspDetune();
}

static void startFxLines();
static void storeFxLines();
static void updateNoiseTables();
static int readWave(TChannel* channel, s16* buffer);
static void resample(TChannel* channel, s16* dst, const s16* src, int count);
static BOOL oscillate(TChannel* channel, s16* dst);
static void filterDist(TChannel* channel, s16* buffer);
static s16* filterFir(TChannel* channel, s16* buffer, int history);
static void filterIir(TChannel* channel, s16* buffer);

void JASDspMixer::beginFrame() {
    mBuses->clear();
    startFxLines();
    updateNoiseTables();
}

// a channel that pauses keeps its last sample
void JASDspMixer::holdLastSample(TChannel* channel, s16* buffer) {
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        buffer[i] = channel->field_0x066;
    }
}

// a channel that was told to stop gets half as loud with each part, until nothing is left
void JASDspMixer::fadeStopped(TChannel* channel) {
    if (channel->mAutoMixerBeenSet != 0) {
        channel->mAutoMixerVolume = channel->mAutoMixerInitVolume >> 1;
        if (channel->mAutoMixerVolume != 0) {
            return;
        }
    } else {
        int sum = 0;
        for (int i = 0; i < DSP_OUTPUT_CHANNELS; i++) {
            s16 volume = (s16)channel->mOutputChannels[i].mCurrentVolume / 2;
            channel->mOutputChannels[i].mTargetVolume = volume;
            sum += volume;
        }
        if (sum != 0) {
            return;
        }
    }
    channel->mIsFinished = 1;
}

void JASDspMixer::mixSubFrame(u32 subFrame) {
    int first = subFrame * MIX_GROUP_CHANNELS;
    for (int i = first; i < first + MIX_GROUP_CHANNELS; i++) {
        TChannel* channel = &mChannels[i];
        if (channel->mIsActive == 0 || channel->mIsFinished != 0) {
            continue;
        }
        s16* buffer = mWorkBuffer + FIR_HISTORY;
        if (channel->mPauseFlag != 0) {
            holdLastSample(channel, buffer);
        } else if (channel->mBytesPerBlock == WAVE_PCM16 || channel->mBytesPerBlock == WAVE_ADPCM4) {
            int count = readWave(channel, mSourceBuffer);
            resample(channel, buffer, mSourceBuffer, count);
        } else if (!oscillate(channel, buffer)) {
            continue;
        }
        filterDist(channel, buffer);
        buffer = filterFir(channel, buffer, FIR_HISTORY);
        filterIir(channel, buffer);
        if (channel->mForcedStop != 0) {
            fadeStopped(channel);
        }
        mBuses->mixChannel(channel, buffer);
        if (channel->mPauseFlag == 0) {
            channel->field_0x008 = 0;
        }
        DCFlushRange(channel, sizeof(TChannel));
    }
}

// the four outputs lie behind each other
void JASDspMixer::flushOutput() {
    u32 size = mSubFrames * JASDSP_SUBFRAME_SAMPLES * 4 * sizeof(s16);
    DCFlushRange(mTvBuffer[0], size);
    DCFlushRange(mPadBuffer[0], size);
}

void JASDspMixer::endFrame() {
    mDetune->process(mBuses->getBus(JASDSP_BUS_DETUNE));
    mBuses->mixDown(mPadOutput);
    s16* left = mBuses->getBus(JASDSP_BUS_LEFT);
    s16* right = mBuses->getBus(JASDSP_BUS_RIGHT);
    s16* surroundLeft = mBuses->getBus(JASDSP_BUS_SURROUND_LEFT);
    s16* surroundRight = mBuses->getBus(JASDSP_BUS_SURROUND_RIGHT);

    int offset = (mSubFrames - mSubFramesLeft) * JASDSP_SUBFRAME_SAMPLES;
    s16* tv[4];
    s16* pad[4];
    for (int i = 0; i < 4; i++) {
        tv[i] = mTvBuffer[i] + offset;
        pad[i] = mPadBuffer[i] + offset;
    }
    s16** output = mPadOutput ? pad : tv;
    s16** silent = mPadOutput ? tv : pad;
    memcpy(output[0], left, JASDSP_SUBFRAME_BYTES);
    memcpy(output[1], right, JASDSP_SUBFRAME_BYTES);
    memcpy(output[2], surroundLeft, JASDSP_SUBFRAME_BYTES);
    memcpy(output[3], surroundRight, JASDSP_SUBFRAME_BYTES);
    for (int i = 0; i < 4; i++) {
        memset(silent[i], 0, JASDSP_SUBFRAME_BYTES);
    }
    storeFxLines();

    OSLockMutex(&mMutex);
    mSubFramesLeft--;
    OSUnlockMutex(&mMutex);
    if (mSubFramesLeft == 0) {
        flushOutput();
    }
}

/* ---- the detuned line ---- */

JASDspDetune::JASDspDetune() {
    mRing = NULL;
    mRing = (s16*)JKRHeap::alloc(JASDSP_SUBFRAME_BYTES * 2, 0, JASDram);
    mWritePos = 0;
    mReadPos = 150;
    mDirection = -1;
    mUpperDistance = 48;
    mLowerDistance = 16;
    mStep = 0x7F00;
    mFraction = 0;
    mDepth = 0x100;
}

void JASDspDetune::process(s16* buffer) {
    s16* dst = mRing + mWritePos;
    mWritePos = JASDSP_SUBFRAME_SAMPLES - mWritePos;
    memcpy(dst, buffer, JASDSP_SUBFRAME_BYTES);

    // change between fast and slow before the place to read leaves the samples written last
    s16 distance = JASDSP_SUBFRAME_SAMPLES * 2 - (u16)mReadPos;
    if (distance >= JASDSP_SUBFRAME_SAMPLES) {
        distance -= JASDSP_SUBFRAME_SAMPLES;
    }
    if (mDirection >= 0) {
        if (distance <= mLowerDistance) {
            mDirection = -mDirection;
            mStep = 0x8000 - mDepth;
        }
    } else if (distance >= mUpperDistance) {
        mDirection = -mDirection;
        mStep = 0x8000 + mDepth;
    }

    u32 step = mStep << 1;
    u32 position = mFraction;
    s16 readPos = mReadPos;
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        position += step;
        buffer[i] = mRing[readPos];
        readPos += position >> 16;
        if (readPos >= JASDSP_SUBFRAME_SAMPLES * 2) {
            readPos -= JASDSP_SUBFRAME_SAMPLES * 2;
        }
        position &= 0xFFFF;
    }
    mReadPos = readPos;
    mFraction = position;
}

/* ---- reading waves ---- */

void JASDspTable::setAdpcmFilter(void* table) {
    sAdpcmFilter = (s16*)table;
}

// works out where the block with the current sample lies
static void updateWaveAddress(TChannel* channel) {
    channel->mSampleBlock = (u32)channel->mSamplePosition / BLOCK_SAMPLES;
    if (channel->field_0x074 == 0) {
        channel->mIsWaveEnd = 1;
    }
    int blockSize = channel->mBytesPerBlock == WAVE_ADPCM4 ? ADPCM4_BLOCK_BYTES : PCM16_BLOCK_BYTES;
    channel->mAramStreamPosition = channel->mWaveAramAddress + channel->mSampleBlock * blockSize;
}

static void seekWave(TChannel* channel) {
    channel->mBlockOffset = 0;
    channel->mIsWaveEnd = 0;
    channel->field_0x074 = channel->mEndSample - channel->mSamplePosition;
    updateWaveAddress(channel);
}

static void rewindWave(TChannel* channel) {
    channel->field_0x0b0[14] = 0;
    channel->field_0x0b0[15] = 0;
    channel->mSamplePosition = 0;
    seekWave(channel);
}

static int signExtendNibble(u32 nibble) {
    return (s32)(nibble << 28) >> 28;
}

// 16 samples from 9 bytes: scale and filter number, then 4 bits a sample
static void decodeAdpcm4(const u8* src, s16* dst, int last, int penult) {
    int scale = src[0] >> 4;
    int filterIndex = src[0] & 0xF;
    s16 delta[BLOCK_SAMPLES];
    for (int i = 0; i < BLOCK_SAMPLES; i += 2) {
        u8 byte = src[1 + i / 2];
        delta[i] = signExtendNibble(byte >> 4);
        delta[i + 1] = signExtendNibble(byte & 0xF);
    }
    const s16* filter = &sAdpcmFilter[filterIndex * 2];
    for (int i = 0; i < BLOCK_SAMPLES; i++) {
        s16 sample = clampSample((delta[i] << scale) + ((last * filter[0] + penult * filter[1]) >> 11));
        dst[i] = sample;
        penult = last;
        last = sample;
    }
}

static void decodeBlock(TChannel* channel, s16* dst) {
    const u8* src = (const u8*)channel->mAramStreamPosition;
    if (channel->mBytesPerBlock == WAVE_ADPCM4) {
        decodeAdpcm4(src, dst, channel->field_0x0b0[15], channel->field_0x0b0[14]);
    } else {
        memcpy(dst, src, PCM16_BLOCK_BYTES);
    }
}

// Whole blocks are decoded in place: dst needs room for up to 15 samples more than count.
static void readSamples(TChannel* channel, s16* dst, int count) {
    if (channel->field_0x008 != 0) {
        rewindWave(channel);
    }
    while (count > 0) {
        if (channel->mIsWaveEnd != 0) {
            channel->mIsWaveEnd = 0;
            if (channel->field_0x102 == 0) {
                memset(dst, 0, count * sizeof(s16));
                channel->mIsFinished = 1;
                return;
            }
            // back to the start of the loop
            channel->mSamplePosition = channel->mLoopStartSample;
            seekWave(channel);
            channel->field_0x0b0[14] = channel->mpPenult;
            channel->field_0x0b0[15] = channel->mpLast;
            if ((channel->mSamplePosition & (BLOCK_SAMPLES - 1)) != 0) {
                decodeBlock(channel, channel->field_0x0b0);
                channel->mBlockOffset = channel->mSamplePosition & (BLOCK_SAMPLES - 1);
            }
        }

        bool fromLastBlock = channel->mBlockOffset != 0;
        int num;
        if (fromLastBlock) {
            num = BLOCK_SAMPLES - channel->mBlockOffset;
            memcpy(dst, &channel->field_0x0b0[channel->mBlockOffset], num * sizeof(s16));
        } else {
            num = BLOCK_SAMPLES;
            decodeBlock(channel, dst);
        }
        if (num > count) {
            num = count;
        }
        u32 left = channel->field_0x074;
        if ((u32)num > left) {
            num = left;
        }
        channel->field_0x074 = left - num;
        count -= num;
        u32 position = channel->mSamplePosition + num;
        if (position > channel->mEndSample) {
            position = channel->mEndSample;
        }
        channel->mSamplePosition = position;
        updateWaveAddress(channel);

        if (fromLastBlock) {
            channel->mBlockOffset = (channel->mBlockOffset + num) & (BLOCK_SAMPLES - 1);
        } else if (count == 0) {
            // keep the block: the next part starts with the rest of it
            for (int i = 0; i < BLOCK_SAMPLES; i++) {
                channel->field_0x0b0[i] = dst[i];
            }
            channel->mBlockOffset = num & (BLOCK_SAMPLES - 1);
        } else {
            channel->field_0x0b0[14] = dst[14];
            channel->field_0x0b0[15] = dst[15];
        }
        dst += num;
    }
}

// Reads what the resampling needs for one part, behind the last 4 samples of the part before.
static int readWave(TChannel* channel, s16* buffer) {
    for (int i = 0; i < RESAMPLE_HISTORY; i++) {
        buffer[i] = channel->field_0x078[i];
    }
    int count = (channel->mPitch * JASDSP_SUBFRAME_SAMPLES + channel->field_0x060) / 0x1000;
    s16* samples = buffer + RESAMPLE_HISTORY;
    readSamples(channel, samples, count);
    for (int i = 0; i < RESAMPLE_HISTORY; i++) {
        channel->field_0x078[i] = samples[count - RESAMPLE_HISTORY + i];
    }
    return count + RESAMPLE_HISTORY;
}

/* ---- filters ---- */

// adds the change of the input, times the coefficient, to the input before the last one
static void applyDistFilter(TChannel* channel, s16* buffer) {
    if (channel->field_0x008 != 0) {
        channel->mDistHistory[0] = 0;
        channel->mDistHistory[1] = 0;
    }
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        s16 input = buffer[i];
        s16 last = channel->mDistHistory[1];
        int output = channel->mDistHistory[0] + (((input - last) * channel->iir_filter_params[4]) >> 7);
        channel->mDistHistory[0] = last;
        channel->mDistHistory[1] = input;
        buffer[i] = clampSample(output);
    }
}

static void filterDist(TChannel* channel, s16* buffer) {
    if (channel->iir_filter_params[4] != 0) {
        applyDistFilter(channel, buffer);
    }
}

// buffer has 80 samples and `count` more behind them
static void applyFir(s16* buffer, const s16* filter, int count) {
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        s32 sum = 0;
        for (int j = 0; j < count; j++) {
            sum += buffer[i + j] * filter[j];
        }
        buffer[i] = clampSample(sum >> 15);
    }
}

// The result starts as many samples earlier as the filter is long; `history` is the room there and is not used.
static s16* filterFir(TChannel* channel, s16* buffer, int history) {
    int count = channel->mFilterMode & 0x1F;
    if (count != 0) {
        buffer -= count;
        memcpy(buffer, channel->field_0x080, count * sizeof(s16));
        applyFir(buffer, channel->fir_filter_params, count);
        memcpy(channel->field_0x080, buffer + JASDSP_SUBFRAME_SAMPLES, count * sizeof(s16));
    }
    return buffer;
}

/* ---- effect lines ---- */

static const int sFxBus[JASDSP_FX_COUNT] = {
    JASDSP_BUS_FX0,      JASDSP_BUS_FX1,
    JASDSP_BUS_FX_LEFT,  JASDSP_BUS_FX_RIGHT,
    JASDSP_BUS_FX_SURROUND_LEFT, JASDSP_BUS_FX_SURROUND_RIGHT,
};

void JASDspTable::setFxBuffer(void* buffer) {
    sFxBuffer = (JASDsp::FxBuf*)buffer;
    for (int i = 0; i < JASDSP_FX_COUNT; i++) {
        sFxPosition[i] = 0;
    }
}

// Takes the oldest part out of each effect's buffer, filters it before (1) or after (2) it is sent on to two lines,
// and leaves it in the effect's own line: the channels are added to it and it goes back into the buffer.
static void startFxLines() {
    JASDspBuses* buses = JASDspMixer::sInstance->mBuses;
    for (int i = 0; i < JASDSP_FX_COUNT; i++) {
        JASDsp::FxBuf* fx = &sFxBuffer[i];
        if (fx->field_0x0 == 0) {
            continue;
        }
        s16* line = buses->getBus(sFxBus[i]);
        memcpy(line, line + JASDSP_SUBFRAME_SAMPLES, FX_HISTORY * sizeof(s16));
        memcpy(line + FX_HISTORY, fx->field_0x4 + sFxPosition[i] * JASDSP_SUBFRAME_SAMPLES, JASDSP_SUBFRAME_BYTES);
        if (fx->field_0x0 == 1) {
            applyFir(line, (s16*)fx->field_0x10, 8);
        }
        for (int j = 0; j < 2; j++) {
            u16 id = j == 0 ? fx->field_0x8 : fx->field_0xc;
            s16 volume = j == 0 ? fx->field_0xa : fx->field_0xe;
            if (id != 0) {
                JASDspBuses::add(buses->getBusById(id), line, JASDSP_SUBFRAME_SAMPLES, volume);
            }
        }
        if (fx->field_0x0 == 2) {
            applyFir(line, (s16*)fx->field_0x10, 8);
        }
    }
}

static void storeFxLines() {
    JASDspBuses* buses = JASDspMixer::sInstance->mBuses;
    for (int i = 0; i < JASDSP_FX_COUNT; i++) {
        JASDsp::FxBuf* fx = &sFxBuffer[i];
        if (fx->field_0x0 == 0) {
            continue;
        }
        s16* line = buses->getBus(sFxBus[i]);
        memcpy(fx->field_0x4 + sFxPosition[i] * JASDSP_SUBFRAME_SAMPLES, line, JASDSP_SUBFRAME_BYTES);
        sFxPosition[i]++;
        if (sFxPosition[i] >= fx->field_0x2) {
            sFxPosition[i] = 0;
        }
    }
}

/* ---- IIR filter ---- */

static void applyIir(TChannel* channel, s16* buffer) {
    s16 history[4];  // last input, the one before, last output, the one before
    memcpy(history, channel->field_0x0a8, sizeof(history));
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        s32 sum = channel->iir_filter_params[0] * history[0];
        sum += channel->iir_filter_params[1] * history[1];
        sum += channel->iir_filter_params[2] * history[2];
        sum += channel->iir_filter_params[3] * history[3];
        s16 output = clampSample(sum >> 15);
        history[1] = history[0];
        history[0] = buffer[i];
        history[3] = history[2];
        history[2] = output;
        buffer[i] = output;
    }
    memcpy(channel->field_0x0a8, history, sizeof(history));
}

static void filterIir(TChannel* channel, s16* buffer) {
    if ((channel->mFilterMode & 0x20) == 0) {
        return;
    }
    // these values change nothing
    if (channel->iir_filter_params[3] == 0 && channel->iir_filter_params[2] == 0 &&
        channel->iir_filter_params[1] == 0 && channel->iir_filter_params[0] == 0x7FFF) {
        return;
    }
    applyIir(channel, buffer);
}

/* ---- lines ---- */

JASDspBuses::JASDspBuses() {
    for (int i = 0; i < JASDSP_BUS_COUNT; i++) {
        if (i == JASDSP_BUS_NONE) {
            mBus[i] = NULL;
        } else {
            const u32 size = JASDSP_SUBFRAME_BYTES + 0x20;
            mBus[i] = (s16*)JKRHeap::alloc(size, 0, JASDram);
            memset(mBus[i], 0, size);
        }
    }
}

void JASDspTable::setChannelLevel(f32 level) {
    sChannelGain = (int)(level * 4096.0f);
}

void JASDspTable::setMixerLevel(f32 level) {
    sMixerGain = (int)(level * 4096.0f);
}

// all lines but those of the effects
void JASDspBuses::clear() {
    int buses[] = {
        JASDSP_BUS_LEFT,       JASDSP_BUS_RIGHT,  JASDSP_BUS_SURROUND_RIGHT, JASDSP_BUS_SURROUND_LEFT,
        JASDSP_BUS_RIGHT_ONLY, JASDSP_BUS_DETUNE, JASDSP_BUS_CENTER,
    };
    for (int i = 0; i < 7; i++) {
        memset(mBus[buses[i]], 0, JASDSP_SUBFRAME_BYTES);
    }
}

static const u32 sBusId[JASDSP_BUS_COUNT] = {
    0, 0xD00, 0xD60, 0xDC0, 0xE20, 0xE80, 0xEE0, 0xCA0, 0xF40, 0xFA0, 0xB00, 0x9A0, 0xBE0, 0xC40,
};

s16* JASDspBuses::getBusById(u32 id) {
    for (int i = 0; i < JASDSP_BUS_COUNT; i++) {
        if (sBusId[i] == id) {
            return mBus[i];
        }
    }
    return NULL;
}

// Adds src to a line. The volume goes from one value to the other in 32 steps during the first 64 samples.
void JASDspBuses::mixRamp(u32 id, const s16* src, int from, int to) {
    s16* dst = getBusById(id);
    int volume = from;
    int step = (to - from) >> 5;
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        dst[i] = clampSample(((src[i] * volume) >> 16) + dst[i]);
        if (i < 64 && (i & 1) != 0) {
            volume += step;
        }
    }
}

static inline int mulVolume(int a, int b) {
    return (a * b) >> 15;
}

// The volumes come from the place (left to right, front to back), the volume and the share of the effects.
void JASDspBuses::mixAuto(TChannel* channel, const s16* src) {
    const s16* table = JASDspTable::sPanTable;
    int pan = channel->mAutoMixerPanDolby >> 8;
    int dolby = channel->mAutoMixerPanDolby & 0xFF;
    int right = table[pan];
    int left = table[(u8)(pan ^ 0x7F)];
    int back = table[dolby];
    int front = table[(u8)(dolby ^ 0x7F)];
    int frontLeft = mulVolume(left, front);
    int frontRight = mulVolume(right, front);
    int backLeft = mulVolume(left, back);
    int backRight = mulVolume(right, back);

    int from = channel->mAutoMixerInitVolume;
    int to = channel->mAutoMixerVolume;
    mixRamp(0xD00, src, mulVolume(frontLeft, from), mulVolume(frontLeft, to));
    mixRamp(0xD60, src, mulVolume(frontRight, from), mulVolume(frontRight, to));
    mixRamp(0xF40, src, mulVolume(backLeft, from), mulVolume(backLeft, to));
    mixRamp(0xCA0, src, mulVolume(backRight, from), mulVolume(backRight, to));

    from = mulVolume(channel->mAutoMixerInitVolume, channel->mAutoMixerFxMix);
    to = mulVolume(channel->mAutoMixerVolume, channel->mAutoMixerFxMix);
    mixRamp(0xE80, src, mulVolume(frontLeft, from), mulVolume(frontLeft, to));
    mixRamp(0xEE0, src, mulVolume(frontRight, from), mulVolume(frontRight, to));
    mixRamp(0xBE0, src, mulVolume(backLeft, from), mulVolume(backLeft, to));
    mixRamp(0xC40, src, mulVolume(backRight, from), mulVolume(backRight, to));
    channel->mAutoMixerInitVolume = channel->mAutoMixerVolume;
}

void JASDspBuses::mixManual(TChannel* channel, const s16* src) {
    for (int i = 0; i < DSP_OUTPUT_CHANNELS; i++) {
        JASDsp::OutputChannelConfig* output = &channel->mOutputChannels[i];
        if (output->mBusConnect != 0) {
            mixRamp(output->mBusConnect, src, (s16)output->mCurrentVolume, (s16)output->mTargetVolume);
            output->mCurrentVolume = output->mTargetVolume;
        }
    }
}

void JASDspBuses::mixChannel(TChannel* channel, const s16* src) {
    if (channel->mAutoMixerBeenSet != 0) {
        mixAuto(channel, src);
    } else {
        mixManual(channel, src);
    }
}

void JASDspBuses::add(s16* dst, const s16* src, int count, int volume) {
    for (int i = 0; i < count; i++) {
        dst[i] = clampSample(((src[i] * volume) >> 15) + dst[i]);
    }
}

void JASDspBuses::scale(s16* buffer, int level) {
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        buffer[i] = clampSample((buffer[i] * level) >> 12);
    }
}

// Mixes the lines that both sides share into left and right, then sets the loudness of the four outputs.
void JASDspBuses::mixDown(bool padOutput) {
    const int half = 0x3FFF;
    const int center = 0x5A82;  // 1 / sqrt(2)
    const int full = 0x8000;
    int level = padOutput ? sMixerGain : sChannelGain;
    add(mBus[JASDSP_BUS_RIGHT], mBus[JASDSP_BUS_DETUNE], JASDSP_SUBFRAME_SAMPLES, half);
    add(mBus[JASDSP_BUS_LEFT], mBus[JASDSP_BUS_DETUNE], JASDSP_SUBFRAME_SAMPLES, half);
    add(mBus[JASDSP_BUS_LEFT], mBus[JASDSP_BUS_CENTER], JASDSP_SUBFRAME_SAMPLES, center);
    add(mBus[JASDSP_BUS_RIGHT], mBus[JASDSP_BUS_CENTER], JASDSP_SUBFRAME_SAMPLES, center);
    scale(mBus[JASDSP_BUS_LEFT], level);
    add(mBus[JASDSP_BUS_RIGHT], mBus[JASDSP_BUS_RIGHT_ONLY], JASDSP_SUBFRAME_SAMPLES, full);
    scale(mBus[JASDSP_BUS_RIGHT], level);
    scale(mBus[JASDSP_BUS_SURROUND_LEFT], level);
    scale(mBus[JASDSP_BUS_SURROUND_RIGHT], level);
}

s16* JASDspBuses::getBus(int bus) {
    return mBus[bus];
}

/* ---- oscillators ---- */

void JASDspTable::setNoiseTable(void* table) {
    sNoiseTable = (s16*)table;
}

void JASDspTable::setRandomRampTable(void* table) {
    sRandomRampTable = (s16*)table;
}

static s16* getNoiseTable() {
    return sNoiseTable;
}

static s16* getRandomRampTable() {
    return sRandomRampTable;
}

// each value comes from the one before (as it was) and the one before that (as it is now)
static void updateNoiseTable() {
    s16* table = sNoiseTable;
    int newBefore2 = table[WAVE_TABLE_SAMPLES - 2];
    int newBefore = table[WAVE_TABLE_SAMPLES - 1];
    int oldBefore = newBefore;
    for (int i = 0; i < WAVE_TABLE_SAMPLES; i++) {
        int old = table[i];
        int product = (newBefore2 * oldBefore) >> 16;
        s16 value = (i & 1) != 0 ? (product + old) * 2 : product - old;
        table[i] = value;
        newBefore2 = newBefore;
        newBefore = value;
        oldBefore = old;
    }
}

// a ramp that changes direction with each frame, with a slope by chance
static void updateRandomRampTable() {
    s16* table = sRandomRampTable;
    int value = table[WAVE_TABLE_SAMPLES - 1];
    int before = table[WAVE_TABLE_SAMPLES - 2];
    int slope = ((((before * value) >> 16) + before) & 0x1FF) | 0x2000;
    if (value > 0) {
        slope = -slope;
    }
    for (int i = 0; i < WAVE_TABLE_SAMPLES; i++) {
        value = (s16)(value + slope);
        table[i] = value;
    }
}

static void updateNoiseTables() {
    updateNoiseTable();
    updateRandomRampTable();
}

void JASDspTable::setSineTable(void* table) {
    sSineTable = (s16*)table;
}

void JASDspTable::setTriangleTable(void* table) {
    sTriangleTable = (s16*)table;
}

// Plays a wave of 64 samples. (Only the whole sample is kept from one part to the next, not the place behind it.)
static void playWaveTable(TChannel* channel, s16* dst, const s16* table) {
    u32 step = channel->mPitch << 5;
    u32 index = channel->field_0x060 >> 10;
    u32 fraction = (channel->field_0x060 & 0x3FF) << 6;
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        dst[i] = table[index];
        u32 next = (fraction + step) & 0x3FFFFF;
        index = (index + (next >> 16)) % WAVE_TABLE_SAMPLES;
        fraction = next & 0xFFFF;
    }
    channel->field_0x060 = index << 10;
}

static void playSquare(TChannel* channel, s16* dst) {
    s16 phase = channel->field_0x060 << 1;
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        dst[i] = (phase & 0x100) != 0 ? 0x4000 : -0x4000;
        phase += channel->mPitch;
    }
    channel->field_0x060 = phase >> 1;
}

static void playSaw(TChannel* channel, s16* dst) {
    s16 step = channel->mPitch >> 1;
    s16 value = channel->field_0x060;
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        dst[i] = value;
        value += step;
    }
    channel->field_0x060 = value;
}

static void playPulse(TChannel* channel, s16* dst) {
    s16 phase = channel->field_0x060 << 2;
    s16 step = channel->mPitch << 1;
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        dst[i] = (phase & 0x300) != 0 ? 0x4000 : -0x4000;
        phase += step;
    }
    channel->field_0x060 = phase >> 2;
}

static void playTriangle(TChannel* channel, s16* dst) {
    playWaveTable(channel, dst, sTriangleTable);
}

static void playConstant(TChannel* channel, s16* dst) {
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        dst[i] = channel->mPitch;
    }
}

static void playSine(TChannel* channel, s16* dst) {
    playWaveTable(channel, dst, sSineTable);
}

static void playNoise(TChannel* channel, s16* dst) {
    playWaveTable(channel, dst, getNoiseTable());
}

static void playRandomRamp(TChannel* channel, s16* dst) {
    playWaveTable(channel, dst, getRandomRampTable());
}

static BOOL oscillate(TChannel* channel, s16* dst) {
    switch (channel->mBytesPerBlock) {
    case WAVE_SQUARE: playSquare(channel, dst); break;
    case WAVE_SAW: playSaw(channel, dst); break;
    case WAVE_PULSE: playPulse(channel, dst); break;
    case WAVE_TRIANGLE: playTriangle(channel, dst); break;
    case WAVE_CONSTANT: playConstant(channel, dst); break;
    case WAVE_SINE: playSine(channel, dst); break;
    case WAVE_NOISE: playNoise(channel, dst); break;
    case WAVE_RANDOM_RAMP: playRandomRamp(channel, dst); break;
    default: return FALSE;
    }
    return TRUE;
}

/* ---- resampling ---- */

void JASDspTable::setResampleFilter(void* table) {
    sResampleFilter = (s16*)table;
}

// Pitch 0x1000 = one sample for each that comes out. Four samples are weighted by one of 64 filters; from 0x4000 on
// samples are only left out.
static void resample(TChannel* channel, s16* dst, const s16* src, int count) {
    u32 step = channel->mPitch;
    u32 position = channel->field_0x060;
    for (int i = 0; i < JASDSP_SUBFRAME_SAMPLES; i++) {
        const s16* in = &src[position >> 12];
        if (channel->mPitch < 0x4000) {
            const s16* filter = &sResampleFilter[((position >> 6) & 0x3F) * 4];
            s32 sum = in[0] * filter[0] + in[1] * filter[1] + in[2] * filter[2] + in[3] * filter[3];
            dst[i] = clampSample(sum >> 15);
        } else {
            dst[i] = in[0];
        }
        position += step;
    }
    channel->field_0x060 = position & 0xFFF;
    channel->field_0x066 = dst[JASDSP_SUBFRAME_SAMPLES - 1];
}
