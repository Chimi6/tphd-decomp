#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_com_inf_game.h"
#include "d/d_hd_pad.h"
#include "d/d_hd_screen.h"
#include "d/d_input_action.h"
#include "m_Do/m_Do_hd_controller.h"

// HD: this file is new. The rumble patterns of the game, handed to the controller in use piece by piece.

SRInput::Controller* dInputMap_getPad(dInputMap_c* i_map);

struct dHdRumble_c {
    /* 0x0 */ SRInput::Controller* mpPad;
    /* 0x4 */ const u8* mpPattern;  // one bit a frame, STOP_e: stop the motor
    /* 0x8 */ u16 mLength;          // in bits
    /* 0xA */ u16 mPos;
    /* 0xC */ u8 mIsLoop;
};

static dHdRumble_c l_rumble;

static const u8* const STOP_e = (const u8*)-1;

// i_wave: the number of bits, then the bits
void dHdPad_startRumble(const u16* i_wave, int i_isLoop) {
    SRInput::Controller* pad = dInputMap_getPad(g_inputMaps[0]);
    if (pad != NULL && dComIfGs_getOptVibration()) {
        l_rumble.mpPad = pad;
        l_rumble.mpPattern = (const u8*)(i_wave + 1);
        l_rumble.mLength = i_wave[0];
        l_rumble.mPos = 0;
        l_rumble.mIsLoop = i_isLoop;
    }
}

void dHdPad_stopRumble() {
    if (l_rumble.mpPattern != NULL) {
        l_rumble.mIsLoop = false;
        l_rumble.mPos = l_rumble.mLength;
        l_rumble.mpPattern = STOP_e;
    }
}

// Once a frame: every 16 frames the next 16 bits go to the controller.
void dHdPad_updateRumble() {
    if (l_rumble.mpPattern != NULL) {
        SRInput::Controller* pad = dInputMap_getPad(g_inputMaps[0]);
        if (pad != NULL && pad == l_rumble.mpPad) {
            if (l_rumble.mpPattern == STOP_e) {
                if (pad->mFlags & SRInput::Controller::FLAG_MOTOR_e) {
                    pad->stopMotor();
                }
                l_rumble.mpPattern = NULL;
            }

            if (l_rumble.mPos >= l_rumble.mLength) {
                if (!l_rumble.mIsLoop) {
                    l_rumble.mpPattern = NULL;
                }
                l_rumble.mPos = 0;
            } else {
                if ((l_rumble.mPos & 0xf) == 0) {
                    int rest = l_rumble.mLength - l_rumble.mPos;
                    const u8* pattern = l_rumble.mpPattern + (l_rumble.mPos >> 3);
                    u8 high = rest > 0 ? pattern[0] : 0;
                    u8 low = rest > 8 ? pattern[1] : 0;
                    u16 bits = (high << 8) | low;
                    pad->startMotor(&bits);
                }
                l_rumble.mPos++;
            }
        } else {
            l_rumble.mpPattern = NULL;
            l_rumble.mPos = l_rumble.mLength;
            l_rumble.mpPad = NULL;
            l_rumble.mIsLoop = false;
        }
    }
    dHdController_c::getInstance()->updateMotor();
}

void dHdPad_stopMotor() {
    SRInput::Controller* pad = dInputMap_getPad(g_inputMaps[0]);
    if (pad != NULL && (pad->mFlags & SRInput::Controller::FLAG_MOTOR_e)) {
        pad->stopMotor();
    }
}

/* one step up or down in the calibration menu */
void dHdPad_upPointerSetting() {
    int setting = (int)g_pointerSetting + 1;
    if (setting >= 2) {
        setting = 2;
    }
    g_pointerSetting = setting;
}

void dHdPad_downPointerSetting() {
    int setting = (int)g_pointerSetting - 1;
    if (setting <= -2) {
        setting = -2;
    }
    g_pointerSetting = setting;
}
