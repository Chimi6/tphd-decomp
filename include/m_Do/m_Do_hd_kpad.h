#ifndef M_DO_M_DO_HD_KPAD_H
#define M_DO_M_DO_HD_KPAD_H

#include "m_Do/m_Do_hd_vpad.h"
#include <revolution/wpad.h>

// HD: the calls the Wii version made to its remote library, answered from the named inputs ("KPAD_BUTTON_A").
// mReCPd reads its pads through them. There is one remote, on channel 0, and it always has a Nunchuk.
void mDoHdKpad_init();
s32 mDoHdKpad_probe(s32 i_channel, u32* o_type);
s32 mDoHdKpad_getInfoAsync(s32 i_channel, WPADInfo* o_info, void (*i_callback)(s32, s32));
void (*mDoHdKpad_setExtensionCallback(s32 i_channel, void (*i_callback)(s32, s32)))(s32, s32);
bool mDoHdKpad_getAcceptConnection();
bool mDoHdKpad_setAcceptConnection(bool i_accept);
s32 mDoHdKpad_read(s32 i_channel, KPADStatusWii* o_status, u32 i_num);

#endif /* M_DO_M_DO_HD_KPAD_H */
