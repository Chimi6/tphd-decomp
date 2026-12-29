#ifndef D_D_HD_PAD_H
#define D_D_HD_PAD_H

#include <revolution/kpad.h>
#include "m_Re/m_Re_controller_pad.h"
#include "d/d_menu_window.h"  // dMw_A_TRIGGER, dMw_B_TRIGGER
#include "SSystem/SComponent/c_API_controller_pad.h"

// HD: the menus ask for actions of the GamePad's layout by name instead of for buttons

bool dHdPad_isMenuUp();
bool dHdPad_isMenuDown();
bool dHdPad_isMenuLeft();
bool dHdPad_isMenuRight();
bool dHdPad_isMenuPageLeft();
bool dHdPad_isMenuPageRight();
bool dHdPad_isExitMenu();

inline u32 dHdPad_getHoldX(int i_pad) { return cAPICPad_X_BUTTON(i_pad); }
inline u32 dHdPad_getHoldY(int i_pad) { return cAPICPad_Y_BUTTON(i_pad); }
inline u32 dHdPad_getHoldZ(int i_pad) { return cAPICPad_Z_BUTTON(i_pad); }

// the parts of the GameCube pad the GamePad has not, always 0
inline f32 dHdPad_getSubStickX(int i_pad) { return cAPICPad_X_SUBSTICK(i_pad); }
inline f32 dHdPad_getSubStickY(int i_pad) { return cAPICPad_Y_SUBSTICK(i_pad); }
inline f32 dHdPad_getSubStickValue(int i_pad) { return cAPICPad_VALUE_SUBSTICK(i_pad); }
inline s16 dHdPad_getSubStickAngle(int i_pad) { return cAPICPad_ANGLE_SUBSTICK(i_pad); }
inline f32 dHdPad_getAnalogL(int i_pad) { return cAPICPad_L_ANALOG(i_pad); }
inline f32 dHdPad_getAnalogR(int i_pad) { return cAPICPad_R_ANALOG(i_pad); }

inline BOOL dHdPad_isMotionEnable(int i_pad) { return mReCPd::chkDpdOk(i_pad); }
inline const Vec2& dHdPad_getMotion(int i_pad) { return mReCPd::getDpdPlayBoxPos(i_pad); }

void dHdPad_startRumble(const u16* i_wave, int i_isLoop);
void dHdPad_stopRumble();
void dHdPad_updateRumble();
void dHdPad_stopMotor();

void dHdPad_upPointerSetting();
void dHdPad_downPointerSetting();

extern u32 g_pointerSetting;  // set by the calibration menu, read by the pointer

#endif /* D_D_HD_PAD_H */
