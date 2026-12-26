#ifndef D_D_HD_SCREEN_H
#define D_D_HD_SCREEN_H

#include "SSystem/SComponent/c_xyz.h"

// HD: the GamePad's screen, the controllers and the system messages. All names here are ours.

class J2DPicture;

// the item page of the GamePad ("zelda_items_procon.blo" while the item ring is open on the TV)
class dHdPadItems_c {
public:
    virtual void _dummy();
    void update();
    void show(int i_type, dHdPadItems_c* i_other);
    void select(int i_slot);

    /* 0x004 */ u8 field_0x4[0x39c - 4];
    /* 0x39C */ u8 field_0x39c;  // the page is hidden
    /* 0x39D */ u8 field_0x39d[3];
};

class dHdPadRingItems_c : public dHdPadItems_c {
public:
    dHdPadRingItems_c();
    ~dHdPadRingItems_c();
    void move();

    /* 0x3A0 */ u8 field_0x3a0[0x3b4 - 0x3a0];
};

class dHdPadScreen_c {
public:
    enum {
        MAP_NONE_e,
        MAP_DUNGEON_e,
        MAP_FIELD_e,
    };

    void setMapType(int i_type);
    void setMirror();
    void openRing();
    void closeRing();
    void updateItems();
    bool checkMetamorphoseTouch();

    /* 0x00 */ int mMode;
    /* 0x04 */ dHdPadItems_c* mpItems;
    /* 0x08 */ u8 field_0x8[9];
    /* 0x11 */ u8 field_0x11;
    /* 0x12 */ u8 field_0x12[0x5b - 0x12];
    /* 0x5B */ s8 mItemsLock;
};

extern dHdPadScreen_c* g_padScreen;

// which controller plays
class dHdController_c {
public:
    enum {
        PRO_e = 3,
        TYPE4_e = 4,
        TYPE5_e = 5,
        TYPE6_e = 6,
    };

    static dHdController_c* getInstance();
    bool isConnected(int i_type);
    void select(int i_type);
    int getType() { return mType; }

    static int getRequest();
    static void setRequest(int i_type);

    // one of the two controllers of type 3 and 5, and it answers
    bool isProActive() { return (mType == PRO_e || mType == TYPE5_e) && mpPad != NULL && mpPad->field_0x9c != 0; }

    struct pad_c {
        /* 0x00 */ u8 field_0x0[0x9C];
        /* 0x9C */ int field_0x9c;
    };

    /* 0x00 */ u8 field_0x0[8];
    /* 0x08 */ pad_c* mpPad;
    /* 0x0C */ u8 field_0xc[8];
    /* 0x14 */ int mType;
};

// a message box of the system
class dHdDialog_c {
public:
    typedef void (*callback)(void*);

    dHdDialog_c(int, int, f32, f32);
    ~dHdDialog_c();
    void setCallback(callback i_func, void* i_arg);
    void setMessage(int i_button, int i_title, int i_text0, int i_text1);
    bool isOpen();
    bool isActive();
    void open(int);
    void setType(int i_type);
    static void startSe(int i_no);  // not again before it is over
    static BOOL isSeWait();
    void move(bool);

    /* 0x000 */ u8 field_0x00[0x1ec];
};

// what the two screens (index: TV, GamePad) show under the menus
void dHdScreen_setMenuOnly(int);
void dHdScreen_setMapOnly(int);
int func_02BDE9B0();

#endif /* D_D_HD_SCREEN_H */
