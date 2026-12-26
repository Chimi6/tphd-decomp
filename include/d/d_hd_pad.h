#ifndef D_D_HD_PAD_H
#define D_D_HD_PAD_H

#include "d/d_menu_window.h"  // dMw_A_TRIGGER, dMw_B_TRIGGER

// HD: the menus ask for actions of the GamePad's layout by name instead of for buttons

bool dHdPad_isMenuUp();
bool dHdPad_isMenuDown();
bool dHdPad_isMenuLeft();
bool dHdPad_isMenuRight();
bool dHdPad_isMenuPageLeft();
bool dHdPad_isMenuPageRight();

u32 dHdPad_getHoldX(int i_pad);

extern u32 g_pointerSetting;  // set by the calibration menu, read by the pointer

#endif /* D_D_HD_PAD_H */
