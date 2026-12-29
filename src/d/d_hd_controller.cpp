#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_screen.h"
#include "d/d_input_action.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_hd_controller.h"
#include "m_Do/m_Do_hd_system.h"
#include <cmath>
#include <revolution/wpad.h>

// HD: this file is new. It keeps the controllers that are in use and hands the chosen one to the named inputs.

static dHdController_c* l_instance;

namespace SRInput {

// the sum of the sticks of all controllers
static void setSum(Axis* o_axis, const Vec2& i_a, const Vec2& i_b, const Vec2& i_c) {
    f32 x = i_a.x + i_b.x + i_c.x;
    f32 y = i_a.y + i_b.y + i_c.y;
    f32 length = x * x + y * y;
    if (length > 1.0f) {
        f32 scale = 1.0f / sqrtf(length);
        x *= scale;
        y *= scale;
    }
    o_axis->set(x, y);
}

Controller_HybridALL::Controller_HybridALL() {
    mpDRC = NULL;
    mpWiiMote = NULL;
    mpPro = NULL;
}

Controller_HybridALL::~Controller_HybridALL() {}

bool Controller_HybridALL::isConnected() {
    return (mpPro != NULL && mpPro->isConnected()) || (mpDRC != NULL && mpDRC->isConnected()) ||
           (mpWiiMote != NULL && mpWiiMote->isConnected());
}

void Controller_HybridALL::apply(const VPADStatus* i_drc, const KPADStatusHD* i_wiiMote,
                                 const KPADStatusHD* i_pro, Button* i_buttons, int i_buttonNum,
                                 Axis* i_axes, int i_axisNum) {
    static const Vec2 zero = {0.0f, 0.0f};

    bool isWiiMote = false;
    const KPADStatusHD* dpd = NULL;
    const KPADStatusHD* freestyle = NULL;
    if (i_wiiMote != NULL) {
        switch (i_wiiMote->data_format) {
        case WPAD_FMT_CORE_e:
        case WPAD_FMT_CORE_ACC_e:
        case WPAD_FMT_CLASSIC_e:
        case WPAD_FMT_CLASSIC_ACC_e:
            isWiiMote = true;
            break;
        case WPAD_FMT_CORE_ACC_DPD_e:
        case WPAD_FMT_CLASSIC_ACC_DPD_e:
        case WPAD_FMT_CORE_ACC_DPD_FULL_e:
            isWiiMote = true;
            dpd = i_wiiMote;
            break;
        case WPAD_FMT_FREESTYLE_e:
        case WPAD_FMT_FREESTYLE_ACC_e:
            isWiiMote = true;
            freestyle = i_wiiMote;
            break;
        case WPAD_FMT_FREESTYLE_ACC_DPD_e:
            isWiiMote = true;
            dpd = i_wiiMote;
            freestyle = i_wiiMote;
            break;
        }
    }

    u32 holdDRC = i_drc != NULL ? i_drc->hold : 0;
    u32 holdPro = i_pro != NULL ? i_pro->ex_status.pro.hold : 0;
    u32 holdWiiMote = isWiiMote ? i_wiiMote->hold : 0;

    bool isTouch = i_drc != NULL && i_drc->tp.touch != 0 && (mIsTouch || (i_drc->tp.validity & 3) == 0);
    bool isPoint = !isTouch && dpd != NULL && dpd->dpd_valid_fg >= 2;

    for (int i = 0; i < i_buttonNum; i++) {
        Button& button = i_buttons[i];
        if (button.mID == BUTTON_POINTER_e) {
            button.update(mIsTouch ? isTouch : isPoint);
        } else {
            button.update((holdDRC & getMaskDRC(button.mID)) || (holdPro & getMaskPro(button.mID)) ||
                          (holdWiiMote & getMaskWiiMote(button.mID)));
        }
    }

    for (int i = 0; i < i_axisNum; i++) {
        Axis& axis = i_axes[i];
        switch (axis.mID) {
        case AXIS_STICK_L_e:
            setSum(&axis, i_drc != NULL ? i_drc->lstick : zero,
                   i_pro != NULL ? i_pro->ex_status.pro.lstick : zero,
                   freestyle != NULL ? freestyle->ex_status.fs.stick : zero);
            break;
        case AXIS_STICK_R_e:
            setSum(&axis, i_drc != NULL ? i_drc->rstick : zero,
                   i_pro != NULL ? i_pro->ex_status.pro.rstick : zero, zero);
            break;
        case AXIS_POINTER_e:
            if (mIsTouch) {
                if (i_drc != NULL) {
                    axis.setTouch(i_drc->tp);
                }
            } else if (isPoint) {
                axis.setPointer(dpd->pos);
            }
            break;
        default:
            axis.clear();
            break;
        }
    }

    if (isTouch) {
        mIsTouch = true;
    } else if (isPoint) {
        mIsTouch = false;
    }
}

// Each controller has its own number of samples: they are spread over the frame.
void Controller_HybridALL::read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                                int i_axisNum, f32 i_time) {
    int numDRC = mpDRC != NULL ? mpDRC->mStatusNum : -1;
    int numPro = mpPro != NULL ? mpPro->mStatusNum : -1;
    int numWiiMote = mpWiiMote != NULL ? mpWiiMote->mStatusNum : -1;

    int num = numDRC > numPro ? numDRC : numPro;
    if (numWiiMote > num) {
        num = numWiiMote;
    }
    if (num <= 0) {
        g_inputTime += i_time;
        i_map->update(i_time);
        return;
    }

    f32 step = i_time / num;
    for (int i = num - 1; i >= 0; i--) {
        g_inputTime += step;
        apply(numDRC >= 0 ? &mpDRC->mStatus[i * numDRC / num] : NULL,
              numWiiMote >= 0 ? &mpWiiMote->mStatus[i * numWiiMote / num] : NULL,
              numPro >= 0 ? &mpPro->mStatus[i * numPro / num] : NULL, i_buttons, i_buttonNum, i_axes,
              i_axisNum);
        i_map->update(step);
    }
}

void Controller_HybridALL::setDRC(Controller_CafeDRC* i_drc) {
    mpDRC = i_drc;
}

void Controller_HybridALL::setPro(Controller_CafePro* i_pro) {
    mpPro = i_pro;
}

void Controller_HybridALL::setWiiMote(Controller_WiiMote* i_wiiMote) {
    mpWiiMote = i_wiiMote;
}

void Controller_HybridALL::poll() {
    if (mpPro != NULL) {
        mpPro->pollOnce();
    }
    if (mpDRC != NULL) {
        mpDRC->pollOnce();
    }
    if (mpWiiMote != NULL) {
        mpWiiMote->pollOnce();
    }
}

int Controller_HybridALL::getKind() {
    return KIND_HYBRID_ALL_e;
}

Controller_HybridPro::Controller_HybridPro() {
    mpPro = NULL;
    mpDRC = NULL;
}

Controller_HybridPro::~Controller_HybridPro() {}

bool Controller_HybridPro::isConnected() {
    return mpPro != NULL && mpPro->isConnected();
}

// Everything comes from the Pro Controller, only the touch screen from the GamePad.
void Controller_HybridPro::apply(const KPADStatusHD* i_pro, const VPADStatus* i_drc, Button* i_buttons,
                                 int i_buttonNum, Axis* i_axes, int i_axisNum) {
    const KPADProStatus& pro = i_pro->ex_status.pro;
    for (int i = 0; i < i_buttonNum; i++) {
        Button& button = i_buttons[i];
        if (button.mID == BUTTON_POINTER_e) {
            button.update(i_drc->tp.touch != 0);
        } else {
            button.update((pro.hold & getMaskPro(button.mID)) != 0);
        }
    }

    for (int i = 0; i < i_axisNum; i++) {
        Axis& axis = i_axes[i];
        switch (axis.mID) {
        case AXIS_STICK_L_e:
            axis.set(pro.lstick.x, pro.lstick.y);
            break;
        case AXIS_STICK_R_e:
            axis.set(pro.rstick.x, pro.rstick.y);
            break;
        case AXIS_POINTER_e:
            axis.setTouch(i_drc->tp);
            break;
        default:
            axis.clear();
            break;
        }
    }
}

void Controller_HybridPro::read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                                int i_axisNum, f32 i_time) {
    int numPro = mpPro->mStatusNum;
    if (numPro < 0) {
        return;
    }
    if (mpDRC == NULL || mpDRC->mStatusNum < 0) {
        mpPro->Controller_CafePro::read(i_map, i_buttons, i_buttonNum, i_axes, i_axisNum, i_time);
        return;
    }

    int numDRC = mpDRC->mStatusNum;
    int num = numDRC > numPro ? numDRC : numPro;
    if (num == 0) {
        g_inputTime += i_time;
        i_map->update(i_time);
        return;
    }

    f32 step = i_time / num;
    for (int i = num - 1; i >= 0; i--) {
        g_inputTime += step;
        apply(&mpPro->mStatus[i * numPro / num], &mpDRC->mStatus[i * numDRC / num], i_buttons,
              i_buttonNum, i_axes, i_axisNum);
        i_map->update(step);
    }
}

void Controller_HybridPro::setDRC(Controller_CafeDRC* i_drc) {
    mpDRC = i_drc;
}

void Controller_HybridPro::setPro(Controller_CafePro* i_pro) {
    mpPro = i_pro;
    if (i_pro != NULL) {
        mFlags |= i_pro->mFlags & FLAG_MOTOR_e;
    } else {
        mFlags &= ~FLAG_MOTOR_e;
    }
}

int Controller_HybridPro::startMotor(const u16* i_pattern) {
    if (mpPro != NULL) {
        u16 pattern = *i_pattern;
        if (mpPro->startMotor(&pattern)) {
            mFlags |= FLAG_MOTOR_e;
            return TRUE;
        }
    }
    return FALSE;
}

void Controller_HybridPro::poll() {
    if (mpPro != NULL) {
        mpPro->pollOnce();
        mFlags |= mpPro->mFlags & FLAG_MOTOR_e;
    }
    if (mpDRC != NULL) {
        mpDRC->pollOnce();
    }
}

void Controller_HybridPro::stopMotor() {
    if (mpPro != NULL && (mpPro->mFlags & FLAG_MOTOR_e)) {
        mpPro->stopMotor();
    }
    mFlags &= ~FLAG_MOTOR_e;
}

int Controller_HybridPro::getKind() {
    return KIND_HYBRID_PRO_e;
}

}  // namespace SRInput

template <class T>
static void createPad(T** io_pad) {
    if (*io_pad == NULL) {
        *io_pad = new T();
    }
}

template <class T>
static void deletePad(T** io_pad) {
    delete *io_pad;
    *io_pad = NULL;
}

dHdController_c::dHdController_c() {
    l_instance = this;
    field_0x18 = 3;
    mType = NONE_e;
    mpWiiMote = NULL;
    mpPro = NULL;
    mpDRC = NULL;
    mpAll = NULL;
    mpHybridPro = NULL;
    KPADInit();
    for (int i = 0; i < 4; i++) {
        KPADSetConnectCallback(i, connectCallback);
    }
}

void dHdController_c::select(int i_type) {
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mDoExt_getGameHeap());

    // the GamePad stays usable beside the Pro Controller
    if (i_type == PRO_e) {
        i_type = HYBRID_PRO_e;
    }

    switch (i_type) {
    case NONE_e:
        deletePad(&mpHybridPro);
        deletePad(&mpAll);
        deletePad(&mpDRC);
        deletePad(&mpPro);
        deletePad(&mpWiiMote);
        g_inputMaps[0]->setController(NULL);
        g_inputMaps[0]->setLayout(0);
        break;
    case DRC_e:
        deletePad(&mpHybridPro);
        deletePad(&mpAll);
        deletePad(&mpPro);
        deletePad(&mpWiiMote);
        createPad(&mpDRC);
        g_inputMaps[0]->setController(mpDRC);
        g_inputMaps[0]->setLayout(0);
        break;
    case WIIMOTE_e:
        deletePad(&mpHybridPro);
        deletePad(&mpAll);
        deletePad(&mpDRC);
        deletePad(&mpPro);
        createPad(&mpWiiMote);
        g_inputMaps[0]->setController(mpWiiMote);
        g_inputMaps[0]->setLayout(2);
        break;
    case HYBRID_PRO_e:
        deletePad(&mpAll);
        deletePad(&mpWiiMote);
        createPad(&mpDRC);
        createPad(&mpPro);
        createPad(&mpHybridPro);
        mpHybridPro->setDRC(mpDRC);
        mpHybridPro->setPro(mpPro);
        g_inputMaps[0]->setController(mpHybridPro);
        g_inputMaps[0]->setLayout(1);
        break;
    case HYBRID_ALL_e:
        deletePad(&mpHybridPro);
        createPad(&mpDRC);
        createPad(&mpPro);
        deletePad(&mpWiiMote);
        createPad(&mpAll);
        mpAll->setDRC(mpDRC);
        mpAll->setPro(mpPro);
        mpAll->setWiiMote(mpWiiMote);
        g_inputMaps[0]->setController(mpAll);
        g_inputMaps[0]->setLayout(0);
        break;
    default:
        return;
    }

    if (mType == DRC_e && i_type != DRC_e) {
        // without the GamePad in the hands the game is on the TV
        func_02BDE9A4(false);
        mDoAud_setPadOutput(false);
    }
    mType = i_type;
    if (mpDRC != NULL) {
        mpDRC->setChannel(0);
    }
    mDoExt_setCurrentHeap(heap);
}

dHdController_c::~dHdController_c() {
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mDoExt_getGameHeap());
    select(NONE_e);
    delete mpHybridPro;
    delete mpAll;
    delete mpDRC;
    delete mpPro;
    delete mpWiiMote;
    for (int i = 0; i < 4; i++) {
        KPADSetConnectCallback(i, NULL);
    }
    KPADShutdown();
    l_instance = NULL;
    mDoExt_setCurrentHeap(heap);
}

dHdController_c* dHdController_c::getInstance() {
    return l_instance;
}

// A controller found the console, or went away.
void dHdController_c::connectCallback(s32 i_channel, s32 i_reason) {
    if (i_reason == WPAD_ERR_OK) {
        u32 type;
        WPADProbe(i_channel, &type);
        if (type == WPAD_DEV_PRO_e) {
            SRInput::Controller_CafePro* pro = l_instance->mpPro;
            if (pro != NULL && (pro->mChannel == i_channel || !pro->isConnected())) {
                pro->setChannel(i_channel);
                return;
            }
        }
        if (type <= WPAD_DEV_REMOTE_MAX_e) {
            SRInput::Controller_WiiMote* wiiMote = l_instance->mpWiiMote;
            if (wiiMote != NULL && (wiiMote->mChannel == i_channel || !wiiMote->isConnected())) {
                wiiMote->setChannel(i_channel);
                return;
            }
        }
        // nobody wants this one
        WPADDisconnect(i_channel);
    } else if (i_reason == WPAD_ERR_NO_CONTROLLER && !mDoHdThreadListener_c::sIsPause) {
        if (l_instance->mpPro != NULL && l_instance->mpPro->mChannel == i_channel) {
            l_instance->mpPro->setChannel(-1);
        } else if (l_instance->mpWiiMote != NULL && l_instance->mpWiiMote->mChannel == i_channel) {
            l_instance->mpWiiMote->setChannel(-1);
        }
    }
}

bool dHdController_c::isConnected(int i_type) {
    switch (i_type) {
    case DRC_e:
        return mpDRC != NULL && mpDRC->isConnected();
    case PRO_e:
        return mpPro != NULL && mpPro->isConnected();
    case WIIMOTE_e:
        return mpWiiMote != NULL && mpWiiMote->isConnected();
    case HYBRID_PRO_e:
        return mpHybridPro != NULL && mpHybridPro->isConnected();
    case HYBRID_ALL_e:
        return mpAll != NULL && mpAll->isConnected();
    }
    return false;
}

void dHdController_c::updateMotor() {
    if (mpDRC != NULL) {
        mpDRC->updateMotor();
    }
    if (mpPro != NULL) {
        mpPro->updateMotor();
    }
    if (mpWiiMote != NULL) {
        mpWiiMote->updateMotor();
    }
}

// Asks the controllers one by one: the first of them gives its newest state, without a new poll.
class ActionChecker : public SRInput::Controller_HybridALL {
public:
    virtual ~ActionChecker() {}
    virtual int getKind() { return dHdController_c::HYBRID_ALL_e; }
    virtual bool isConnected() { return true; }
    virtual void read(dInputMap_c* i_map, SRInput::Button* i_buttons, int i_buttonNum, SRInput::Axis* i_axes,
                      int i_axisNum, f32 i_time) {
        if (mpDRC != NULL && mpDRC->mStatusNum >= 0) {
            mpDRC->apply(mpDRC->mStatus, i_buttons, i_buttonNum, i_axes, i_axisNum);
            i_map->update(0.0f);
        } else if (mpPro != NULL && mpPro->mStatusNum >= 0) {
            mpPro->apply(mpPro->mStatus, i_buttons, i_buttonNum, i_axes, i_axisNum);
            i_map->update(0.0f);
        } else if (mpWiiMote != NULL && mpWiiMote->mStatusNum >= 0) {
            mpWiiMote->apply(mpWiiMote->mStatus, i_buttons, i_buttonNum, i_axes, i_axisNum);
            i_map->update(0.0f);
        }
    }
    virtual void poll() {}
};

// Which controller holds the button of this action? The map gets its own controller back afterwards.
int dHdController_findUser(dHdController_c* i_controller, dInputState_c* i_state) {
    dInputMap_c* map = g_inputMaps[0];
    ActionChecker checker;
    SRInput::Controller* old = map->setController(&checker);
    int user = dHdController_c::NONE_e;

    if (i_controller->mpDRC != NULL && i_controller->mpDRC->mStatusNum >= 0) {
        checker.setDRC(i_controller->mpDRC);
        map->read(0.0f);
        checker.setDRC(NULL);
        if (i_state->checkHold()) {
            user = dHdController_c::DRC_e;
            map->setController(old);
            map->read(0.0f);
            return user;
        }
    }
    if (i_controller->mpPro != NULL && i_controller->mpPro->mStatusNum >= 0) {
        checker.setPro(i_controller->mpPro);
        map->read(0.0f);
        checker.setPro(NULL);
        if (i_state->checkHold()) {
            user = dHdController_c::HYBRID_PRO_e;
            map->setController(old);
            map->read(0.0f);
            return user;
        }
    }
    if (i_controller->mpWiiMote != NULL && i_controller->mpWiiMote->mStatusNum >= 0) {
        checker.setWiiMote(i_controller->mpWiiMote);
        map->read(0.0f);
        checker.setWiiMote(NULL);
        if (i_state->checkHold()) {
            user = dHdController_c::WIIMOTE_e;
        }
    }

    map->setController(old);
    map->read(0.0f);
    return user;
}
