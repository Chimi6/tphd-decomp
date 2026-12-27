#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_input_action.h"
#include "d/d_msg_scrn_base.h"
#include "m_Do/m_Do_hd_kpad.h"
#include <cmath>

// HD: this file is new.

static bool l_isAccept;
static void (*l_extensionCallback[WPAD_MAX_CONTROLLERS])(s32, s32);
static f32 l_oldAccValue;
static f32 l_oldFSAccValue;

// The actions of the sensors have three values.
static const Vec& getVec(dInputState_c* i_state) {
    return reinterpret_cast<const Vec&>(i_state->getStick());
}

static inline void addButton(KPADStatusWii* o_status, dInputAction_c* i_action, u32 i_mask) {
    o_status->hold |= (i_action->get()->mButton & 1) ? i_mask : 0;
    o_status->trig |= (i_action->get()->mButton & 2) ? i_mask : 0;
    o_status->release |= (i_action->get()->mButton & 4) ? i_mask : 0;
}

void mDoHdKpad_init() {
    dHdUiHandle_c handle("KPAD");
    g_dHdUiMgr->regist(&handle);
}

s32 mDoHdKpad_probe(s32 i_channel, u32* o_type) {
    if (i_channel == 0) {
        *o_type = WPAD_DEV_MPLS_PT_FS;
        return WPAD_ERR_OK;
    }
    *o_type = WPAD_DEV_NONE;
    return WPAD_ERR_NO_CONTROLLER;
}

s32 mDoHdKpad_getInfoAsync(s32 i_channel, WPADInfo* o_info, void (*i_callback)(s32, s32)) {
    if (i_channel == 0) {
        o_info->dpd = TRUE;
        o_info->speaker = TRUE;
        o_info->attach = TRUE;
        o_info->lowBat = FALSE;
        o_info->nearempty = FALSE;
        o_info->battery = 4;
        o_info->led = 1;
        if (i_callback != NULL) {
            i_callback(0, WPAD_ERR_OK);
        }
        return WPAD_ERR_OK;
    }
    return WPAD_ERR_NO_CONTROLLER;
}

void (*mDoHdKpad_setExtensionCallback(s32 i_channel, void (*i_callback)(s32, s32)))(s32, s32) {
    void (*old)(s32, s32) = l_extensionCallback[i_channel];
    l_extensionCallback[i_channel] = i_callback;
    return old;
}

bool mDoHdKpad_getAcceptConnection() {
    return l_isAccept;
}

// true if it was the other way before
bool mDoHdKpad_setAcceptConnection(bool i_accept) {
    bool isChange = i_accept != l_isAccept;
    l_isAccept = i_accept;
    if (l_extensionCallback[0] != NULL) {
        l_extensionCallback[0](0, WPAD_DEV_INITIALIZING);
        l_extensionCallback[0](0, WPAD_DEV_MPLS_PT_FS);
    }
    return isChange;
}

s32 mDoHdKpad_read(s32 i_channel, KPADStatusWii* o_status, u32 i_num) {
    if (i_num == 0 || i_channel != 0) {
        return 0;
    }

    o_status->release = 0;
    o_status->hold = 0;
    o_status->trig = 0;
    static dInputAction_c left("KPAD_BUTTON_LEFT");
    addButton(o_status, &left, WPAD_BUTTON_LEFT);
    static dInputAction_c right("KPAD_BUTTON_RIGHT");
    addButton(o_status, &right, WPAD_BUTTON_RIGHT);
    static dInputAction_c down("KPAD_BUTTON_DOWN");
    addButton(o_status, &down, WPAD_BUTTON_DOWN);
    static dInputAction_c up("KPAD_BUTTON_UP");
    addButton(o_status, &up, WPAD_BUTTON_UP);
    static dInputAction_c a("KPAD_BUTTON_A");
    addButton(o_status, &a, WPAD_BUTTON_A);
    static dInputAction_c b("KPAD_BUTTON_B");
    addButton(o_status, &b, WPAD_BUTTON_B);
    static dInputAction_c home("KPAD_BUTTON_HOME");
    addButton(o_status, &home, WPAD_BUTTON_HOME);
    static dInputAction_c plus("KPAD_BUTTON_PLUS");
    addButton(o_status, &plus, WPAD_BUTTON_PLUS);
    static dInputAction_c minus("KPAD_BUTTON_MINUS");
    addButton(o_status, &minus, WPAD_BUTTON_MINUS);
    static dInputAction_c one("KPAD_BUTTON_1");
    addButton(o_status, &one, WPAD_BUTTON_1);
    static dInputAction_c two("KPAD_BUTTON_2");
    addButton(o_status, &two, WPAD_BUTTON_2);
    static dInputAction_c z("KPAD_BUTTON_Z");
    addButton(o_status, &z, WPAD_BUTTON_Z);
    static dInputAction_c c("KPAD_BUTTON_C");
    addButton(o_status, &c, WPAD_BUTTON_C);

    static dInputAction_c accel("KPADAccel");
    const Vec& acc = getVec(accel.get());
    o_status->acc.x = acc.x;
    o_status->acc.y = acc.y;
    o_status->acc.z = acc.z;
    f32 value = sqrtf(acc.x * acc.x + acc.y * acc.y + acc.z * acc.z);
    o_status->acc_value = value;
    o_status->acc_speed = fabsf(value - l_oldAccValue);
    l_oldAccValue = value;

    static dInputAction_c pointer("KPADPointer");
    const Vec& pos = getVec(pointer.get());
    o_status->pos.x = pos.x;
    o_status->pos.y = pos.y;

    static dInputAction_c pointerDiff("KPADPointerDiff");
    const Vec& diff = getVec(pointerDiff.get());
    o_status->vec.x = diff.x;
    o_status->vec.y = diff.y;
    o_status->speed = sqrtf(diff.x * diff.x + diff.y * diff.y);

    // held level, one metre away
    o_status->wpad_err = WPAD_ERR_OK;
    o_status->dev_type = WPAD_DEV_MPLS_PT_FS;
    o_status->horizon.x = 1.0f;
    o_status->horizon.y = 0.0f;
    o_status->hori_vec.x = 0.0f;
    o_status->hori_vec.y = 0.0f;
    o_status->hori_speed = 0.0f;
    o_status->dist = 1.0f;
    o_status->dist_vec = 0.0f;
    o_status->dist_speed = 0.0f;
    o_status->acc_vertical.x = 1.0f;
    o_status->acc_vertical.y = 0.0f;
    o_status->dpd_valid_fg = pointer.get()->checkHold() ? 2 : 0;
    o_status->data_format = 0x10;

    static dInputAction_c fsStick("fsStick");
    const Vec& stick = getVec(fsStick.get());
    o_status->ex_status.fs.stick.x = stick.x;
    o_status->ex_status.fs.stick.y = stick.y;

    static dInputAction_c fsAccel("FS Accel");
    const Vec& fsAcc = getVec(fsAccel.get());
    o_status->ex_status.fs.acc.x = fsAcc.x;
    o_status->ex_status.fs.acc.y = fsAcc.y;
    o_status->ex_status.fs.acc.z = fsAcc.z;
    f32 fsValue = sqrtf(fsAcc.x * fsAcc.x + fsAcc.y * fsAcc.y + fsAcc.z * fsAcc.z);
    o_status->ex_status.fs.acc_value = fsValue;
    o_status->ex_status.fs.acc_speed = fabsf(fsValue - l_oldFSAccValue);
    l_oldFSAccValue = fsValue;

    static dInputAction_c gyro("KPADGyro");
    const Vec& gyroVec = getVec(gyro.get());
    o_status->gyro.x = gyroVec.x;
    o_status->gyro.y = gyroVec.y;
    o_status->gyro.z = gyroVec.z;

    static dInputAction_c angle("KPADAngle");
    const Vec& angleVec = getVec(angle.get());
    o_status->angle.x = angleVec.x;
    o_status->angle.y = angleVec.y;
    o_status->angle.z = angleVec.z;

    static dInputAction_c mplsX("MPLS x");
    static dInputAction_c mplsY("MPLS y");
    static dInputAction_c mplsZ("MPLS z");
    const Vec& dirX = getVec(mplsX.get());
    o_status->dir[0].x = dirX.x;
    o_status->dir[0].y = dirX.y;
    o_status->dir[0].z = dirX.z;
    const Vec& dirY = getVec(mplsY.get());
    o_status->dir[1].x = dirY.x;
    o_status->dir[1].y = dirY.y;
    o_status->dir[1].z = dirY.z;
    const Vec& dirZ = getVec(mplsZ.get());
    o_status->dir[2].x = dirZ.x;
    o_status->dir[2].y = dirZ.y;
    o_status->dir[2].z = dirZ.z;
    return 1;
}
