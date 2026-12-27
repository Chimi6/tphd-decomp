#ifndef M_DO_M_DO_HD_VPAD_H
#define M_DO_M_DO_HD_VPAD_H

#include <types.h>
#include <revolution/mtx.h>
#include <revolution/kpad.h>

// HD: what the console's own calls for the GamePad (VPAD) and for the wireless controllers (KPAD, WPAD) fill in.
// Only m_Do_hd_input.cpp and m_Re_controller_pad.cpp make these calls.

struct VPADTouchData {
    /* 0x0 */ u16 x, y;
    /* 0x4 */ u16 touch;
    /* 0x6 */ u16 validity;  // bit 0: x is not valid, bit 1: y is not valid
};

struct VPADStatus {
    /* 0x00 */ u32 hold;
    /* 0x04 */ u32 trig;
    /* 0x08 */ u32 release;
    /* 0x0C */ Vec2 lstick;
    /* 0x14 */ Vec2 rstick;
    /* 0x1C */ Vec acc;
    /* 0x28 */ f32 acc_value;
    /* 0x2C */ f32 acc_speed;
    /* 0x30 */ Vec2 acc_vertical;
    /* 0x38 */ Vec gyro;
    /* 0x44 */ Vec angle;
    /* 0x50 */ s8 error;
    /* 0x52 */ VPADTouchData tp;
    /* 0x5A */ VPADTouchData tp_filter1;
    /* 0x62 */ VPADTouchData tp_filter2;
    /* 0x6C */ Vec dir[3];
    /* 0x90 */ BOOL headphone;
    /* 0x94 */ Vec mag;
    /* 0xA0 */ u8 volume;
    /* 0xA1 */ u8 battery;
    /* 0xA2 */ u8 field_0xa2[0xac - 0xa2];
};  // Size: 0xAC

struct KPADProStatus {
    /* 0x00 */ u32 hold;
    /* 0x04 */ u32 trig;
    /* 0x08 */ u32 release;
    /* 0x0C */ Vec2 lstick;
    /* 0x14 */ Vec2 rstick;
};

struct KPADFreestyleStatus {
    /* 0x00 */ Vec2 stick;
    /* 0x08 */ Vec acc;
    /* 0x14 */ f32 acc_value;
    /* 0x18 */ f32 acc_speed;
};

// KPADStatus as it is on the Wii U
struct KPADStatusHD {
    /* 0x00 */ u32 hold;
    /* 0x04 */ u32 trig;
    /* 0x08 */ u32 release;
    /* 0x0C */ Vec acc;
    /* 0x18 */ f32 acc_value;
    /* 0x1C */ f32 acc_speed;
    /* 0x20 */ Vec2 pos;
    /* 0x28 */ Vec2 vec;
    /* 0x30 */ f32 speed;
    /* 0x34 */ Vec2 horizon;
    /* 0x3C */ Vec2 hori_vec;
    /* 0x44 */ f32 hori_speed;
    /* 0x48 */ f32 dist;
    /* 0x4C */ f32 dist_vec;
    /* 0x50 */ f32 dist_speed;
    /* 0x54 */ Vec2 acc_vertical;
    /* 0x5C */ u8 dev_type;
    /* 0x5D */ s8 wpad_err;
    /* 0x5E */ s8 dpd_valid_fg;
    /* 0x5F */ u8 data_format;
    /* 0x60 */ union {
        KPADProStatus pro;
        KPADFreestyleStatus fs;
        u8 raw[0x90];
    } ex_status;
};  // Size: 0xF0

// The same for the pointer controls taken over from the Wii version (mReCPd), which reads through mDoHdKpad_read().
struct KPADStatusWii {
    /* 0x00 */ u32 hold;
    /* 0x04 */ u32 trig;
    /* 0x08 */ u32 release;
    /* 0x0C */ Vec acc;
    /* 0x18 */ f32 acc_value;
    /* 0x1C */ f32 acc_speed;
    /* 0x20 */ Vec2 pos;
    /* 0x28 */ Vec2 vec;
    /* 0x30 */ f32 speed;
    /* 0x34 */ Vec2 horizon;
    /* 0x3C */ Vec2 hori_vec;
    /* 0x44 */ f32 hori_speed;
    /* 0x48 */ f32 dist;
    /* 0x4C */ f32 dist_vec;
    /* 0x50 */ f32 dist_speed;
    /* 0x54 */ Vec2 acc_vertical;
    /* 0x5C */ u8 dev_type;
    /* 0x5D */ s8 wpad_err;
    /* 0x5E */ s8 dpd_valid_fg;
    /* 0x5F */ u8 data_format;
    /* 0x60 */ KPADEXStatus ex_status;
    // of the MotionPlus
    /* 0x84 */ Vec gyro;
    /* 0x90 */ Vec angle;
    /* 0x9C */ Vec dir[3];
    /* 0xC0 */ u8 field_0xc0[4];
};  // Size: 0xC4

// data_format
enum {
    WPAD_FMT_CORE_e,
    WPAD_FMT_CORE_ACC_e,
    WPAD_FMT_CORE_ACC_DPD_e,
    WPAD_FMT_FREESTYLE_e,
    WPAD_FMT_FREESTYLE_ACC_e,
    WPAD_FMT_FREESTYLE_ACC_DPD_e,
    WPAD_FMT_CLASSIC_e,
    WPAD_FMT_CLASSIC_ACC_e,
    WPAD_FMT_CLASSIC_ACC_DPD_e,
    WPAD_FMT_CORE_ACC_DPD_FULL_e,
    WPAD_FMT_PRO_e = 0x16,
};

// what WPADProbe() says is connected
enum {
    WPAD_DEV_REMOTE_MAX_e = 7,  // the Wii Remote with any extension
    WPAD_DEV_PRO_e = 0x1f,
};

extern "C" {
void VPADGetTPCalibratedPoint(s32 i_channel, VPADTouchData* o_point, const VPADTouchData* i_raw);
s32 VPADRead(s32 i_channel, VPADStatus* o_status, u32 i_num, s32* o_error);
int VPADControlMotor(s32 i_channel, const u8* i_pattern, u8 i_bits);
void VPADStopMotor(s32 i_channel);
void VPADEnableGyroZeroPlay(s32 i_channel);
void VPADSetGyroZeroPlayParam(s32 i_channel, f32 i_radius);
void VPADSetButtonProcMode(s32 i_channel, u8 i_mode);

void KPADInit();
void KPADShutdown();
void* KPADSetConnectCallback(s32 i_channel, void (*i_callback)(s32, s32));
s32 KPADReadEx(s32 i_channel, KPADStatusHD* o_status, u32 i_num, s32* o_error);
u32 KPADGetMplsWorkSize();
void KPADSetMplsWorkarea(void* i_work);
void KPADEnableMpls(s32 i_channel, u8 i_mode);
void KPADDisableMpls(s32 i_channel);
void WPADEnableURCC(BOOL i_enable);
}

#endif /* M_DO_M_DO_HD_VPAD_H */
