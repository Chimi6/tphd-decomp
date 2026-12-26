#ifndef D_MENU_D_MENU_STAMP_H
#define D_MENU_D_MENU_STAMP_H

#include "d/d_drawlist.h"

// HD: the stamp book. The names are ours.
class dMenu_Stamp_c : public dDlst_base_c {
public:
    enum {
        STATUS_OPEN_e,
        STATUS_MOVE_e,
        STATUS_CLOSE_e,
    };

    // i_mode: 0 from the pause menu, 2 after a new stamp, 3 after the last one
    dMenu_Stamp_c(int i_mode, int);
    virtual void draw();
    virtual ~dMenu_Stamp_c();

    void _open();
    void _close();
    void _move();
    bool isSync();
    u32 getStatus() { return mStatus; }

    /* 0x004 */ u8 field_0x4[0x3dc];
    /* 0x3E0 */ u32 mFlagsHigh;  // the file's dSv_stamp_c
    /* 0x3E4 */ u32 mFlagsLow;
    /* 0x3E8 */ u8 field_0x3e8[0x5c];
    /* 0x444 */ u32 mStatus;
    /* 0x448 */ u8 field_0x448[8];
};

#endif /* D_MENU_D_MENU_STAMP_H */
