#ifndef M_DO_M_DO_HD_CONTROLLER_H
#define M_DO_M_DO_HD_CONTROLLER_H

#include "m_Do/m_Do_hd_vpad.h"
#include <revolution/wpad.h>

class dInputMap_c;
extern f32 g_inputTime;

// HD: the controllers of the Wii U. The class names are the original's, the members ours.
namespace SRInput {

// the same for every controller, whatever is printed on it
enum ButtonID {
    BUTTON_A_e,
    BUTTON_B_e,
    BUTTON_X_e,
    BUTTON_Y_e,
    BUTTON_PLUS_e,
    BUTTON_MINUS_e,
    BUTTON_L_e,
    BUTTON_ZL_e,
    BUTTON_R_e,
    BUTTON_ZR_e,
    BUTTON_STICK_L_e,
    BUTTON_STICK_R_e,
    BUTTON_UP_e,
    BUTTON_DOWN_e,
    BUTTON_LEFT_e,
    BUTTON_RIGHT_e,
    BUTTON_POINTER_e,  // the touch screen is touched, or the remote points at the screen
    BUTTON_HOME_e,
};

enum AxisID {
    AXIS_STICK_L_e,
    AXIS_STICK_R_e,
    AXIS_ACC_e,
    AXIS_ACC_SUB_e,  // of the Nunchuk
    AXIS_GYRO_e,
    AXIS_ANGLE_e,
    AXIS_POINTER_e,
    AXIS_DIR_X_e,
    AXIS_DIR_Y_e,
    AXIS_DIR_Z_e,
};

struct Button {
    enum {
        HOLD_e = 0x1,
        TRIG_e = 0x2,
        RELEASE_e = 0x4,
    };

    // true if it was pressed or let go
    bool set(bool i_on) {
        if (i_on) {
            if (!(mFlags & HOLD_e)) {
                mPressTime = g_inputTime;
                mFlags = (mFlags | (HOLD_e | TRIG_e)) & ~RELEASE_e;
                return true;
            }
        } else if (mFlags & HOLD_e) {
            mReleaseTime = g_inputTime;
            mFlags = (mFlags | RELEASE_e) & ~(HOLD_e | TRIG_e);
            return true;
        }
        return false;
    }

    void update(bool i_on) {
        if (!set(i_on)) {
            mFlags &= ~(TRIG_e | RELEASE_e);
        }
    }

    /* 0x0 */ f32 mReleaseTime;
    /* 0x4 */ f32 mPressTime;
    /* 0x8 */ u8 mFlags;
    /* 0x9 */ u8 mID;
};  // Size: 0xC

struct Axis {
    void clear();

    void set(f32 i_x, f32 i_y) {
        mValue[0] = i_x;
        mValue[1] = i_y;
    }
    void set(f32 i_x, f32 i_y, f32 i_z) {
        mValue[0] = i_x;
        mValue[1] = i_y;
        mValue[2] = i_z;
    }

    // from the touch screen, -1 to 1
    void setTouch(const VPADTouchData& i_touch) {
        if (i_touch.touch != 0) {
            if (!(i_touch.validity & 1)) {
                mValue[0] = i_touch.x / 2000.0f - 1.0f;
            }
            if (!(i_touch.validity & 2)) {
                mValue[1] = i_touch.y / 2000.0f - 1.0f;
            }
        }
    }

    // from the remote, -1 to 1
    void setPointer(const Vec2& i_pos) {
        f32 x = i_pos.x;
        f32 y = i_pos.y;
        if (x < -1.0f) {
            x = -1.0f;
        } else if (x > 1.0f) {
            x = 1.0f;
        }
        if (y < -1.0f) {
            y = -1.0f;
        } else if (y > 1.0f) {
            y = 1.0f;
        }
        set(x, -y);
    }

    /* 0x0 */ f32* mValue;
    /* 0x4 */ u8 mID;
};  // Size: 0x8

// where the console puts the buttons
inline u32 getMaskDRC(u8 i_id) {
    switch (i_id) {
    case BUTTON_A_e: return 0x8000;
    case BUTTON_B_e: return 0x4000;
    case BUTTON_X_e: return 0x2000;
    case BUTTON_Y_e: return 0x1000;
    case BUTTON_PLUS_e: return 0x8;
    case BUTTON_MINUS_e: return 0x4;
    case BUTTON_L_e: return 0x20;
    case BUTTON_ZL_e: return 0x80;
    case BUTTON_R_e: return 0x10;
    case BUTTON_ZR_e: return 0x40;
    case BUTTON_STICK_L_e: return 0x40000;
    case BUTTON_STICK_R_e: return 0x20000;
    case BUTTON_UP_e: return 0x200;
    case BUTTON_DOWN_e: return 0x100;
    case BUTTON_LEFT_e: return 0x800;
    case BUTTON_RIGHT_e: return 0x400;
    case BUTTON_HOME_e: return 0x2;
    }
    return 0;
}

inline u32 getMaskPro(u8 i_id) {
    switch (i_id) {
    case BUTTON_A_e: return 0x10;
    case BUTTON_B_e: return 0x40;
    case BUTTON_X_e: return 0x8;
    case BUTTON_Y_e: return 0x20;
    case BUTTON_PLUS_e: return 0x400;
    case BUTTON_MINUS_e: return 0x1000;
    case BUTTON_L_e: return 0x2000;
    case BUTTON_ZL_e: return 0x80;
    case BUTTON_R_e: return 0x200;
    case BUTTON_ZR_e: return 0x4;
    case BUTTON_STICK_L_e: return 0x20000;
    case BUTTON_STICK_R_e: return 0x10000;
    case BUTTON_UP_e: return 0x1;
    case BUTTON_DOWN_e: return 0x4000;
    case BUTTON_LEFT_e: return 0x2;
    case BUTTON_RIGHT_e: return 0x8000;
    case BUTTON_HOME_e: return 0x800;
    }
    return 0;
}

inline u32 getMaskWiiMote(u8 i_id) {
    switch (i_id) {
    case BUTTON_A_e: return WPAD_BUTTON_A;
    case BUTTON_B_e: return WPAD_BUTTON_B;
    case BUTTON_X_e: return WPAD_BUTTON_1;
    case BUTTON_Y_e: return WPAD_BUTTON_2;
    case BUTTON_PLUS_e: return WPAD_BUTTON_PLUS;
    case BUTTON_MINUS_e: return WPAD_BUTTON_MINUS;
    case BUTTON_L_e: return WPAD_BUTTON_C;
    case BUTTON_ZL_e: return WPAD_BUTTON_Z;
    case BUTTON_UP_e: return WPAD_BUTTON_UP;
    case BUTTON_DOWN_e: return WPAD_BUTTON_DOWN;
    case BUTTON_LEFT_e: return WPAD_BUTTON_LEFT;
    case BUTTON_RIGHT_e: return WPAD_BUTTON_RIGHT;
    case BUTTON_HOME_e: return WPAD_BUTTON_HOME;
    }
    return 0;
}

extern u32 g_frame;  // counts the frames, a controller is asked once in each

class Controller {
public:
    enum {
        FLAG_MOTOR_e = 0x1,
    };

    enum {
        KIND_NONE_e,
        KIND_WIIMOTE_e,
        KIND_DRC_e = 3,
        KIND_PRO_e,
        KIND_HYBRID_ALL_e,
        KIND_HYBRID_PRO_e,
    };

    Controller() : mPolledFrame(0), mFlags(0) {}

    virtual ~Controller() {}
    virtual int getKind() = 0;
    virtual bool isConnected() = 0;
    virtual int startMotor(const u16* i_pattern, int i_length);
    // brings the buttons and sticks of the map up to date, one step for each sample
    virtual void read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                      int i_axisNum, f32 i_time) = 0;
    virtual void stopMotor();
    // gets the samples from the console
    virtual void poll() = 0;

    void pollOnce() {
        if (mPolledFrame != g_frame) {
            poll();
            mPolledFrame = g_frame;
        }
    }

    /* 0x0 */ u32 mPolledFrame;
    /* 0x4 */ u32 mFlags;
};

// the GamePad
class Controller_CafeDRC : public Controller {
public:
    Controller_CafeDRC();
    virtual ~Controller_CafeDRC();
    virtual int getKind();
    virtual bool isConnected();
    virtual int startMotor(const u16* i_pattern, int i_length);
    virtual void read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                      int i_axisNum, f32 i_time);
    virtual void stopMotor();
    virtual void poll();
    void apply(const VPADStatus* i_status, Button* i_buttons, int i_buttonNum, Axis* i_axes,
               int i_axisNum);
    void setChannel(int i_channel);
    void updateMotor();

    /* 0x00C */ VPADStatus mStatus[8];  // the newest first
    /* 0x56C */ u8 mMotorPattern[8];
    /* 0x574 */ int mStatusNum;  // -1: no contact
    /* 0x578 */ int mChannel;
    /* 0x57C */ u8 mMotorLength;
};  // Size: 0x580

// the Wii U Pro Controller
class Controller_CafePro : public Controller {
public:
    Controller_CafePro();
    virtual ~Controller_CafePro();
    virtual int getKind();
    virtual bool isConnected();
    virtual int startMotor(const u16* i_pattern, int i_length);
    virtual void read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                      int i_axisNum, f32 i_time);
    virtual void stopMotor();
    virtual void poll();
    void apply(const KPADStatusHD* i_status, Button* i_buttons, int i_buttonNum, Axis* i_axes,
               int i_axisNum);
    void setChannel(int i_channel);
    void updateMotor();

    /* 0x00C */ u8 field_0xc[4];
    /* 0x010 */ KPADStatusHD mStatus[4];
    /* 0x3D0 */ int mStatusNum;
    /* 0x3D4 */ int mChannel;
    /* 0x3D8 */ u16 mMotorPattern;
    /* 0x3DA */ u8 field_0x3da[6];
};  // Size: 0x3E0

// the Wii Remote with its extensions
class Controller_WiiMote : public Controller {
public:
    Controller_WiiMote();
    virtual ~Controller_WiiMote();
    virtual int getKind();
    virtual bool isConnected();
    virtual int startMotor(const u16* i_pattern, int i_length);
    virtual void read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                      int i_axisNum, f32 i_time);
    virtual void stopMotor();
    virtual void poll();
    void apply(const KPADStatusHD* i_status, Button* i_buttons, int i_buttonNum, Axis* i_axes,
               int i_axisNum);
    void setChannel(int i_channel);
    void updateMotor();
    void enableDpd();
    void disableDpd();
    void enableMpls();
    void disableMpls();

    /* 0x00C */ u8 field_0xc[4];
    /* 0x010 */ KPADStatusHD mStatus[4];
    /* 0x3D0 */ int mStatusNum;
    /* 0x3D4 */ int mChannel;
    /* 0x3D8 */ bool mIsDpd;
    /* 0x3D9 */ bool mIsMpls;
    /* 0x3DA */ u16 mMotorPattern;
    /* 0x3DC */ u8 field_0x3dc[4];
};  // Size: 0x3E0

// the GamePad and the Pro Controller at once
class Controller_HybridPro : public Controller {
public:
    Controller_HybridPro();
    virtual ~Controller_HybridPro();
    virtual int getKind();
    virtual bool isConnected();
    virtual int startMotor(const u16* i_pattern, int i_length);
    virtual void read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                      int i_axisNum, f32 i_time);
    virtual void stopMotor();
    virtual void poll();
    void apply(const KPADStatusHD* i_pro, const VPADStatus* i_drc, Button* i_buttons,
               int i_buttonNum, Axis* i_axes, int i_axisNum);
    void setDRC(Controller_CafeDRC* i_drc);
    void setPro(Controller_CafePro* i_pro);

    /* 0x0C */ Controller_CafeDRC* mpDRC;
    /* 0x10 */ Controller_CafePro* mpPro;
};

// every controller at once
class Controller_HybridALL : public Controller {
public:
    Controller_HybridALL();
    virtual ~Controller_HybridALL();
    virtual int getKind();
    virtual bool isConnected();
    virtual void read(dInputMap_c* i_map, Button* i_buttons, int i_buttonNum, Axis* i_axes,
                      int i_axisNum, f32 i_time);
    virtual void poll();
    void apply(const VPADStatus* i_drc, const KPADStatusHD* i_wiiMote, const KPADStatusHD* i_pro,
               Button* i_buttons, int i_buttonNum, Axis* i_axes, int i_axisNum);
    void setDRC(Controller_CafeDRC* i_drc);
    void setPro(Controller_CafePro* i_pro);
    void setWiiMote(Controller_WiiMote* i_wiiMote);

    /* 0x0C */ Controller_CafeDRC* mpDRC;
    /* 0x10 */ Controller_CafePro* mpPro;
    /* 0x14 */ Controller_WiiMote* mpWiiMote;
    /* 0x18 */ bool mIsTouch;  // the pointer comes from the touch screen, not from the remote
};

}  // namespace SRInput

#endif /* M_DO_M_DO_HD_CONTROLLER_H */
