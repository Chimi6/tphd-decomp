#ifndef Z2AUDIOCS_SPKSPEAKERCTRL_H
#define Z2AUDIOCS_SPKSPEAKERCTRL_H

#include "Z2AudioCS/SpkMixingBuffer.h"
#include <revolution/os.h>
#include <revolution/types.h>

// HD: there are no Wii Remotes to send the sound to: nothing is encoded, only the states are left
struct SpeakerInfo {
    /* 0x00 */ bool mIsConnected;
    /* 0x01 */ bool mIsPlaying;
    /* 0x02 */ bool field_0x22;
    /* 0x03 */ bool mIsMuted;
    /* 0x04 */ s32 mState;
    /* 0x08 */ s32 mRadioSensitivityTimer;
    /* 0x0C */ s32 mExtensionTimer;
    /* 0x10 */ u8 mVolume;
};  // Size: 0x14

class SpkSpeakerCtrl {
public:
    static void setMixingBuffer(SpkMixingBuffer*);
    static void setup(void);
    static void connect(s32 chan);
    static void disconnect(s32 chan);
    static void setSpeakerOn(s32 chan);
    static void setSpeakerPlay(s32 chan);
    static void setSpeakerOff(s32 chan);
    static void retryConnection(s32 chan);
    static void framework(void);
    static void updateSpeaker(OSAlarm* alarm, OSContext* ctx);
    static bool isEnable(s32 chan);
    static void extensionProcess(s32 chan, s32 param_1);
    static bool updateExtensionProcess(s32 chan);
    static bool checkRadioSensitivity(s32 chan);

private:
};

#endif /* Z2AUDIOCS_SPKSPEAKERCTRL_H */
