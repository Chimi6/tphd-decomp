#ifndef MSG_SCRN_D_MSG_SCRN_STAFF_H
#define MSG_SCRN_D_MSG_SCRN_STAFF_H

#include "d/d_msg_scrn_base.h"

class dMsgString_c;

class dMsgScrnStaff_c : public dMsgScrnBase_c {
public:
    dMsgScrnStaff_c(u8);

    virtual ~dMsgScrnStaff_c();
    virtual void exec();
    virtual void drawSelf();
    virtual void fukiAlpha(f32);
    virtual void fukiScale(f32);
    virtual void fukiTrans(f32, f32);
    virtual void fontAlpha(f32);

    /* 0XC4 */ u8 field_0xc4[0xD0 - 0xC8];
    /* 0xCC */ f32 field_0xcc;
    /* 0xD0 */ f32 field_0xd0;
};

// HD: the staff roll at the end of the game
class dMsgScrnStaffWiiu_c : public dMsgScrnBase_c {
public:
    enum { TEXT_NUM = 27 };

    dMsgScrnStaffWiiu_c();
    virtual ~dMsgScrnStaffWiiu_c();
    virtual void exec();
    virtual void fukiScale(f32);
    virtual void fukiTrans(f32, f32);
    virtual void fontAlpha(f32);

    /* 0x0D0 */ dMsgString_c* mpString;
    /* 0x0D4 */ J2DTextBox* mpText[TEXT_NUM];
    /* 0x140 */ int mTimer;
    /* 0x144 */ u8 field_0x144[4];
};  // Size: 0x148

#endif /* MSG_SCRN_D_MSG_SCRN_STAFF_H */
