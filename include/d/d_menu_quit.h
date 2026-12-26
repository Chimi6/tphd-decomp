#ifndef D_MENU_QUIT_H
#define D_MENU_QUIT_H

#include "d/d_msg_scrn_explain.h"

// HD: has no debug menu
class dMq_HIO_c {
public:
    dMq_HIO_c();
    virtual ~dMq_HIO_c();

    /* 0x00 */ s8 id;
};

class dDlst_MenuQuitExplain_c : public dDlst_base_c {
public:
    virtual void draw();
    virtual ~dDlst_MenuQuitExplain_c() {}

    /* 0x4 */ dMsgScrnExplain_c* mpExplain;
};

class dMenu_Quit_c {
public:
    dMenu_Quit_c();
    virtual ~dMenu_Quit_c();

    // HD: only the destructor is left in the game, nothing calls the others
    void select1_init();
    void select1_proc();
    void select2_init();
    void select2_proc();
    void messageChange();
    bool YesNoSelect();
    void msgTxtSet(u16, bool);

    /* 0x00 */ STControl* mStick;
    /* 0x04 */ dDlst_MenuQuitExplain_c mMenuQuitExplain;
    /* 0x0C */ u8 field_0xc;
    /* 0x0D */ u8 field_0xd;
    /* 0x0E */ u8 field_0xe;
    /* 0x0F */ u8 field_0xf;
    /* 0x10 */ u8 field_0x10;
    /* 0x14 */ dMsgScrnExplain_c* mpScrnExplain;
    /* 0x18 */ u8 field_0x18;
    /* 0x1A */ u16 mMsgId;
    /* 0x1C */ bool field_0x1c;
    /* 0x1D */ u8 field_0x1d;
    /* 0x1E */ u8 field_0x1e;
};

#endif /* D_MENU_QUIT_H */
