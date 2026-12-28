#include "Z2AudioCS/SpkSpeakerCtrl.h"

#include "Z2AudioCS/SpkMixingBuffer.h"
#include "Z2AudioCS/SpkSound.h"
#include "JSystem/JAudio2/JASCriticalSection.h"
#include <revolution/os.h>
#include <revolution/wpad.h>

OSAlarm sSpeakerAlarm;
SpeakerInfo sSpeakerInfo[WPAD_MAX_CONTROLLERS];
SpkSoundHandle sAdjustSoundHandle[WPAD_MAX_CONTROLLERS];
SpkMixingBuffer* sMixingBuffer;

void SpkSpeakerCtrl::setMixingBuffer(SpkMixingBuffer* pMixingBuffer) {
    JASCriticalSection cs;

    sMixingBuffer = pMixingBuffer;
}

void SpkSpeakerCtrl::setup(void) {
    for (s32 i = 0; i < WPAD_MAX_CONTROLLERS; i++) {
        sSpeakerInfo[i].mIsConnected = false;
        sSpeakerInfo[i].mIsPlaying = false;
        sSpeakerInfo[i].field_0x22 = true;
        sSpeakerInfo[i].mIsMuted = false;
        sSpeakerInfo[i].mState = 0;
        sSpeakerInfo[i].mVolume = 64;
        sSpeakerInfo[i].mRadioSensitivityTimer = 0;
        sSpeakerInfo[i].mExtensionTimer = 0;
    }

    OSCreateAlarm(&sSpeakerAlarm);
    OSSetPeriodicAlarm(&sSpeakerAlarm, OSGetTime(), OSNanosecondsToTicks(6666667), updateSpeaker);
}

void SpkSpeakerCtrl::connect(s32 chan) {
    JASCriticalSection cs;

    sSpeakerInfo[chan].mIsConnected = true;
    sSpeakerInfo[chan].mIsPlaying = false;
    sSpeakerInfo[chan].mState = 0;
    setSpeakerOn(chan);
}

void SpkSpeakerCtrl::disconnect(s32 chan) {
    JASCriticalSection cs;

    sSpeakerInfo[chan].mIsConnected = false;
    sSpeakerInfo[chan].mIsPlaying = false;
    sSpeakerInfo[chan].mState = 0;
    setSpeakerOff(chan);
}

void SpkSpeakerCtrl::setSpeakerOn(s32 chan) {
    JASCriticalSection cs;

    sSpeakerInfo[chan].mState = 0;
}

void SpkSpeakerCtrl::setSpeakerPlay(s32 chan) {
    JASCriticalSection cs;

    sSpeakerInfo[chan].mState = 0;
}

void SpkSpeakerCtrl::setSpeakerOff(s32 chan) {
    sSpeakerInfo[chan].mIsPlaying = false;
    sSpeakerInfo[chan].mState = 0;
}

void SpkSpeakerCtrl::retryConnection(s32 chan) {
    switch (sSpeakerInfo[chan].mState) {
    case 0:
    case 3:
        break;
    case 1:
        setSpeakerOn(chan);
        break;
    case 2:
        setSpeakerPlay(chan);
        break;
    }
}

void SpkSpeakerCtrl::framework() {
    for (s32 i = 0; i < WPAD_MAX_CONTROLLERS; i++) {
        retryConnection(i);
    }
}

void SpkSpeakerCtrl::updateSpeaker(OSAlarm*, OSContext*) {
    for (s32 i = 0; i < WPAD_MAX_CONTROLLERS; i++) {
        if (sMixingBuffer != NULL) {
            BOOL isBusy = FALSE;

            if (!checkRadioSensitivity(i)) {
                isBusy = TRUE;
            }

            if (!updateExtensionProcess(i)) {
                isBusy = TRUE;
            }

            if (sSpeakerInfo[i].mIsMuted) {
                continue;
            }

            bool updateResult = sMixingBuffer->update(i);
            if (isBusy) {
                continue;
            }

            if (!sSpeakerInfo[i].mIsPlaying) {
                continue;
            }

            if (!updateResult) {
                sSpeakerInfo[i].field_0x22 = true;
            }
        }
    }
}

// HD: nothing is ever played there
bool SpkSpeakerCtrl::isEnable(s32 chan) {
    return false;
}

void SpkSpeakerCtrl::extensionProcess(s32 chan, s32 param_1) {
    if (!sSpeakerInfo[chan].mIsConnected) {
        return;
    }

    sSpeakerInfo[chan].mExtensionTimer = 49;
    sSpeakerInfo[chan].field_0x22 = true;
    if (param_1 == 0xFF) {
        sSpeakerInfo[chan].mExtensionTimer = 50;
    }

    if (sSpeakerInfo[chan].mIsPlaying == 0) {
        return;
    }

    setSpeakerOff(chan);
}

bool SpkSpeakerCtrl::updateExtensionProcess(s32 chan) {
    if (sSpeakerInfo[chan].mIsConnected == 0) {
        return false;
    }

    if (sSpeakerInfo[chan].mExtensionTimer < 50) {
        if (sSpeakerInfo[chan].mExtensionTimer > 0) {
            if (sSpeakerInfo[chan].mExtensionTimer == 1 && !sSpeakerInfo[chan].mIsPlaying) {
                setSpeakerOn(chan);
            }

            sSpeakerInfo[chan].mExtensionTimer--;
        } else {
            sSpeakerInfo[chan].mExtensionTimer = 0;
        }
    }

    return sSpeakerInfo[chan].mExtensionTimer == 0;
}

// HD: the strength of the radio signal is not asked any more
bool SpkSpeakerCtrl::checkRadioSensitivity(s32 chan) {
    if (sSpeakerInfo[chan].mIsConnected == 0) {
        return false;
    }

    if (sSpeakerInfo[chan].mRadioSensitivityTimer > 0) {
        if (sSpeakerInfo[chan].mRadioSensitivityTimer == 1) {
            if (!sSpeakerInfo[chan].mIsPlaying) {
                setSpeakerOn(chan);
            }
        }

        sSpeakerInfo[chan].mRadioSensitivityTimer--;
    } else {
        sSpeakerInfo[chan].mRadioSensitivityTimer = 0;
    }

    return sSpeakerInfo[chan].mRadioSensitivityTimer == 0;
}
