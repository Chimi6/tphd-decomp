#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_input_action.h"
#include "m_Do/m_Do_hd_controller.h"
#include <revolution/wpad.h>

// HD: this file is new. The GamePad, the Pro Controller and the Wii Remote, all read into the same buttons and
// sticks. The console is asked in poll(), setChannel(), the constructors and the motor functions, nowhere else.

namespace SRInput {

// how strong the GamePad shakes for two bits of a pattern
static const u8 l_motorPattern[4] = {0x00, 0x27, 0xe4, 0xff};

static int l_proNum;     // Pro Controllers there are
static int l_mplsNum;    // Wii Remotes that use the MotionPlus
static u8* l_mplsWork;

void nextFrame() {
    g_frame = (g_frame + 1) & 0xfff;
}

int Controller::startMotor(const u16* i_pattern, int i_length) {
    return FALSE;
}

void Controller::stopMotor() {}

void Axis::clear() {
    switch (mID) {
    case AXIS_STICK_L_e:
    case AXIS_STICK_R_e:
    case AXIS_POINTER_e:
        set(0.0f, 0.0f);
        break;
    case AXIS_ACC_e:
    case AXIS_ACC_SUB_e:
    case AXIS_GYRO_e:
    case AXIS_ANGLE_e:
        set(0.0f, 0.0f, 0.0f);
        break;
    case AXIS_DIR_X_e:
        set(1.0f, 0.0f, 0.0f);
        break;
    case AXIS_DIR_Y_e:
        set(0.0f, 1.0f, 0.0f);
        break;
    case AXIS_DIR_Z_e:
        set(0.0f, 0.0f, 1.0f);
        break;
    }
}

Controller_CafeDRC::Controller_CafeDRC() {
    mStatusNum = 0;
    mChannel = -1;
}

void Controller_CafeDRC::setChannel(int i_channel) {
    if (mChannel != i_channel) {
        if (mChannel >= 0 && (mFlags & FLAG_MOTOR_e)) {
            stopMotor();
        }
        mChannel = i_channel;
        if (i_channel >= 0) {
            VPADEnableGyroZeroPlay(i_channel);
            VPADSetGyroZeroPlayParam(i_channel, 1.0f / 5760.0f);
            VPADSetButtonProcMode(i_channel, 1);
        }
        mMotorLength = 0;
        mStatusNum = -1;
        mPolledFrame = 0;
    }
}

Controller_CafeDRC::~Controller_CafeDRC() {
    setChannel(-1);
}

bool Controller_CafeDRC::isConnected() {
    pollOnce();
    return mStatusNum > 0;
}

void Controller_CafeDRC::apply(const VPADStatus* i_status, Button* i_buttons, int i_buttonNum,
                               Axis* i_axes, int i_axisNum) {
    for (int i = 0; i < i_buttonNum; i++) {
        Button& button = i_buttons[i];
        if (button.mID == BUTTON_POINTER_e) {
            button.update(i_status->tp.touch != 0);
        } else {
            button.update((i_status->hold & getMaskDRC(button.mID)) != 0);
        }
    }

    for (int i = 0; i < i_axisNum; i++) {
        Axis& axis = i_axes[i];
        switch (axis.mID) {
        case AXIS_STICK_L_e:
            axis.set(i_status->lstick.x, i_status->lstick.y);
            break;
        case AXIS_STICK_R_e:
            axis.set(i_status->rstick.x, i_status->rstick.y);
            break;
        case AXIS_ACC_e:
            axis.set(i_status->acc.x * i_status->acc_value, i_status->acc.y * i_status->acc_value,
                     i_status->acc.z * i_status->acc_value);
            break;
        case AXIS_GYRO_e:
            axis.set(i_status->gyro.x, i_status->gyro.y, i_status->gyro.z);
            break;
        case AXIS_ANGLE_e:
            axis.set(i_status->angle.x, i_status->angle.y, i_status->angle.z);
            break;
        case AXIS_POINTER_e:
            axis.setTouch(i_status->tp);
            break;
        case AXIS_DIR_X_e:
        case AXIS_DIR_Y_e:
        case AXIS_DIR_Z_e: {
            const Vec& dir = i_status->dir[axis.mID - AXIS_DIR_X_e];
            axis.set(dir.x, dir.y, dir.z);
            break;
        }
        default:
            axis.clear();
            break;
        }
    }
}

void Controller_CafeDRC::read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                              int i_axisNum, f32 i_time) {
    if (mStatusNum == 0) {
        g_inputTime += i_time;
        i_map->update(i_time);
        return;
    }

    f32 step = i_time / mStatusNum;
    for (int i = mStatusNum - 1; i >= 0; i--) {
        g_inputTime += step;
        apply(&mStatus[i], i_buttons, i_buttonNum, i_axes, i_axisNum);
        i_map->update(step);
    }
}

// Each two bits of the pattern are eight steps of the motor.
int Controller_CafeDRC::startMotor(const u16* i_pattern, int i_length) {
    u16 pattern = *i_pattern;
    if (pattern == 0 || mChannel < 0) {
        return FALSE;
    }

    mFlags |= FLAG_MOTOR_e;
    int length = 0;
    for (int i = 0; i < 8; i++) {
        int power = (pattern >> (14 - i * 2)) & 3;
        mMotorPattern[i] = l_motorPattern[power];
        if (power != 0) {
            length = (i + 1) * 8;
        }
    }
    mMotorLength += length;
    VPADControlMotor(mChannel, mMotorPattern, mMotorLength);
    return TRUE;
}

void Controller_CafeDRC::updateMotor() {
    if (mFlags & FLAG_MOTOR_e) {
        if (mMotorLength > 4) {
            mMotorLength -= 4;
        } else {
            mMotorLength = 0;
            mFlags &= ~FLAG_MOTOR_e;
        }
    }
}

void Controller_CafeDRC::poll() {
    s32 error = 0;
    s32 num = 0;
    if (mChannel >= 0) {
        num = VPADRead(mChannel, mStatus, ARRAY_SIZE(mStatus), &error);
    } else {
        error = -2;
    }

    if (error == 0) {
        mStatusNum = num;
    } else if (error != -1) {
        mStatusNum = -1;
    } else if (mStatusNum > 0) {
        // nothing new
        mStatusNum = 0;
    }
}

void Controller_CafeDRC::stopMotor() {
    VPADStopMotor(mChannel);
    mMotorLength = 0;
    mFlags &= ~FLAG_MOTOR_e;
}

int Controller_CafeDRC::getKind() {
    return KIND_DRC_e;
}

Controller_CafePro::Controller_CafePro() {
    mChannel = -1;
    if (l_proNum++ == 0) {
        KPADInit();
        WPADEnableURCC(TRUE);
    }
    mStatus[0].wpad_err = WPAD_ERR_OK;
    mStatus[0].dev_type = 0xfd;
}

void Controller_CafePro::setChannel(int i_channel) {
    if (mChannel != i_channel) {
        if (mChannel >= 0) {
            if (mFlags & FLAG_MOTOR_e) {
                stopMotor();
            }
            WPADDisconnect(mChannel);
        }
        mChannel = i_channel;
        mPolledFrame = 0;
        mStatusNum = -1;
    }
}

Controller_CafePro::~Controller_CafePro() {
    setChannel(-1);
    if (--l_proNum == 0) {
        WPADEnableURCC(FALSE);
    }
}

bool Controller_CafePro::isConnected() {
    pollOnce();
    return mStatusNum >= 0;
}

void Controller_CafePro::apply(const KPADStatusHD* i_status, Button* i_buttons, int i_buttonNum,
                               Axis* i_axes, int i_axisNum) {
    const KPADProStatus& pro = i_status->ex_status.pro;
    for (int i = 0; i < i_buttonNum; i++) {
        i_buttons[i].update((pro.hold & getMaskPro(i_buttons[i].mID)) != 0);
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
        default:
            axis.clear();
            break;
        }
    }
}

void Controller_CafePro::read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                              int i_axisNum, f32 i_time) {
    if (mStatusNum == 0) {
        g_inputTime += i_time;
        i_map->update(i_time);
        return;
    }

    f32 step = i_time / mStatusNum;
    for (int i = mStatusNum - 1; i >= 0; i--) {
        g_inputTime += step;
        apply(&mStatus[i], i_buttons, i_buttonNum, i_axes, i_axisNum);
        i_map->update(step);
    }
}

int Controller_CafePro::startMotor(const u16* i_pattern, int i_length) {
    if (*i_pattern == 0 || mChannel < 0) {
        return FALSE;
    }
    mMotorPattern = *i_pattern;
    mFlags |= FLAG_MOTOR_e;
    return TRUE;
}

// One bit of the pattern a frame, the highest first.
void Controller_CafePro::updateMotor() {
    if (mFlags & FLAG_MOTOR_e) {
        if (mMotorPattern != 0) {
            WPADControlMotor(mChannel, mMotorPattern >> 15);
            mMotorPattern <<= 1;
        } else {
            stopMotor();
        }
    }
}

void Controller_CafePro::poll() {
    s32 error;
    s32 num = 0;
    if (mChannel >= 0) {
        num = KPADReadEx(mChannel, mStatus, ARRAY_SIZE(mStatus), &error);
    } else {
        error = -2;
    }

    if (error == 0) {
        u8 type = mStatus[0].dev_type;
        if ((type == WPAD_DEV_PRO_e || type == 0xff) && mStatus[0].data_format == WPAD_FMT_PRO_e) {
            mStatusNum = num;
        } else {
            mStatusNum = -1;
        }
    } else if (error != -1) {
        mStatusNum = -1;
    } else if (mStatusNum > 0) {
        mStatusNum = 0;
    }
}

void Controller_CafePro::stopMotor() {
    WPADControlMotor(mChannel, WPAD_MOTOR_STOP);
    mMotorPattern = 0;
    mFlags &= ~FLAG_MOTOR_e;
}

int Controller_CafePro::getKind() {
    return KIND_PRO_e;
}

Controller_WiiMote::Controller_WiiMote() {
    mIsDpd = false;
    mIsMpls = false;
    mChannel = -1;
    KPADInit();
    mStatus[0].wpad_err = WPAD_ERR_OK;
    mStatus[0].dev_type = 0xfd;
}

void Controller_WiiMote::disableDpd() {
    if (mIsDpd) {
        if (mChannel >= 0) {
            KPADDisableDPD(mChannel);
        }
        mIsDpd = false;
    }
}

void Controller_WiiMote::disableMpls() {
    if (mIsMpls) {
        if (mChannel >= 0) {
            KPADDisableMpls(mChannel);
        }
        if (--l_mplsNum == 0) {
            delete[] l_mplsWork;
            KPADSetMplsWorkarea(NULL);
            l_mplsWork = NULL;
        }
        mIsMpls = false;
    }
}

void Controller_WiiMote::enableDpd() {
    if (!mIsDpd) {
        if (mChannel >= 0) {
            KPADEnableDPD(mChannel);
        }
        mIsDpd = true;
    }
}

void Controller_WiiMote::enableMpls() {
    if (!mIsMpls) {
        if (l_mplsNum == 0) {
            l_mplsWork = new u8[KPADGetMplsWorkSize()];
            KPADSetMplsWorkarea(l_mplsWork);
        }
        l_mplsNum++;
        if (mChannel >= 0) {
            KPADEnableMpls(mChannel, 5);
        }
        mIsMpls = true;
    }
}

void Controller_WiiMote::setChannel(int i_channel) {
    if (mChannel != i_channel) {
        bool isDpd = mIsDpd;
        bool isMpls = mIsMpls;
        if (mChannel >= 0) {
            disableDpd();
            disableMpls();
            if (mFlags & FLAG_MOTOR_e) {
                stopMotor();
            }
            WPADDisconnect(mChannel);
        }
        mChannel = i_channel;
        if (isDpd) {
            enableDpd();
        }
        if (isMpls) {
            enableMpls();
        }
        mPolledFrame = 0;
        mStatusNum = -1;
    }
}

Controller_WiiMote::~Controller_WiiMote() {
    setChannel(-1);
}

bool Controller_WiiMote::isConnected() {
    pollOnce();
    return mStatusNum >= 0;
}

void Controller_WiiMote::apply(const KPADStatusHD* i_status, Button* i_buttons, int i_buttonNum,
                               Axis* i_axes, int i_axisNum) {
    bool isCore = false;
    bool isAcc = false;
    bool isDpd = false;
    bool isFreestyle = false;
    switch (i_status->data_format) {
    case WPAD_FMT_CORE_e:
    case WPAD_FMT_CLASSIC_e:
        isCore = true;
        break;
    case WPAD_FMT_CORE_ACC_e:
    case WPAD_FMT_CLASSIC_ACC_e:
        isCore = true;
        isAcc = true;
        break;
    case WPAD_FMT_CORE_ACC_DPD_e:
    case WPAD_FMT_CLASSIC_ACC_DPD_e:
    case WPAD_FMT_CORE_ACC_DPD_FULL_e:
        isCore = true;
        isAcc = true;
        isDpd = true;
        break;
    case WPAD_FMT_FREESTYLE_e:
        isCore = true;
        isFreestyle = true;
        break;
    case WPAD_FMT_FREESTYLE_ACC_e:
        isCore = true;
        isAcc = true;
        isFreestyle = true;
        break;
    case WPAD_FMT_FREESTYLE_ACC_DPD_e:
        isCore = true;
        isAcc = true;
        isDpd = true;
        isFreestyle = true;
        break;
    }
    isDpd = isDpd && i_status->dpd_valid_fg > 0;
    u32 hold = isCore ? i_status->hold : 0;

    for (int i = 0; i < i_buttonNum; i++) {
        Button& button = i_buttons[i];
        if (button.mID == BUTTON_POINTER_e) {
            button.update(isDpd && i_status->dpd_valid_fg >= 2);
        } else {
            button.update((hold & getMaskWiiMote(button.mID)) != 0);
        }
    }

    const KPADFreestyleStatus& fs = i_status->ex_status.fs;
    for (int i = 0; i < i_axisNum; i++) {
        Axis& axis = i_axes[i];
        switch (axis.mID) {
        case AXIS_STICK_L_e:
            if (isFreestyle) {
                axis.set(fs.stick.x, fs.stick.y);
            } else {
                axis.set(0.0f, 0.0f);
            }
            break;
        case AXIS_ACC_e:
            if (isAcc) {
                axis.set(i_status->acc.x * i_status->acc_value, i_status->acc.y * i_status->acc_value,
                         i_status->acc.z * i_status->acc_value);
            } else {
                axis.set(0.0f, 0.0f, 0.0f);
            }
            break;
        case AXIS_ACC_SUB_e:
            if (isAcc && isFreestyle) {
                axis.set(fs.acc.x * fs.acc_value, fs.acc.y * fs.acc_value, fs.acc.z * fs.acc_value);
            } else {
                axis.set(0.0f, 0.0f, 0.0f);
            }
            break;
        case AXIS_POINTER_e:
            if (isDpd) {
                axis.setPointer(i_status->pos);
            }
            break;
        // the remote has none of these
        case AXIS_STICK_R_e:
            axis.set(0.0f, 0.0f);
            break;
        case AXIS_GYRO_e:
        case AXIS_ANGLE_e:
            axis.set(0.0f, 0.0f, 0.0f);
            break;
        case AXIS_DIR_X_e:
            axis.set(1.0f, 0.0f, 0.0f);
            break;
        case AXIS_DIR_Y_e:
            axis.set(0.0f, 1.0f, 0.0f);
            break;
        case AXIS_DIR_Z_e:
            axis.set(0.0f, 0.0f, 1.0f);
            break;
        default:
            axis.clear();
            break;
        }
    }
}

void Controller_WiiMote::read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                              int i_axisNum, f32 i_time) {
    if (mStatusNum == 0) {
        g_inputTime += i_time;
        i_map->update(i_time);
        return;
    }

    f32 step = i_time / mStatusNum;
    for (int i = mStatusNum - 1; i >= 0; i--) {
        g_inputTime += step;
        apply(&mStatus[i], i_buttons, i_buttonNum, i_axes, i_axisNum);
        i_map->update(step);
    }
}

int Controller_WiiMote::startMotor(const u16* i_pattern, int i_length) {
    if (*i_pattern == 0 || mChannel < 0) {
        return FALSE;
    }
    mMotorPattern = *i_pattern;
    mFlags |= FLAG_MOTOR_e;
    return TRUE;
}

void Controller_WiiMote::updateMotor() {
    if (mFlags & FLAG_MOTOR_e) {
        if (mMotorPattern != 0) {
            WPADControlMotor(mChannel, mMotorPattern >> 15);
            mMotorPattern <<= 1;
        } else {
            stopMotor();
        }
    }
}

void Controller_WiiMote::poll() {
    s32 error;
    s32 num = 0;
    if (mChannel >= 0) {
        num = KPADReadEx(mChannel, mStatus, ARRAY_SIZE(mStatus), &error);
    } else {
        error = -2;
    }

    if (error == 0) {
        if (mStatus[0].dev_type <= WPAD_DEV_REMOTE_MAX_e) {
            mStatusNum = num;
        } else {
            mStatusNum = -1;
        }
    } else if (error != -1) {
        mStatusNum = -1;
    } else if (mStatusNum > 0) {
        mStatusNum = 0;
    }
}

void Controller_WiiMote::stopMotor() {
    WPADControlMotor(mChannel, WPAD_MOTOR_STOP);
    mMotorPattern = 0;
    mFlags &= ~FLAG_MOTOR_e;
}

int Controller_WiiMote::getKind() {
    return KIND_WIIMOTE_e;
}

}  // namespace SRInput
