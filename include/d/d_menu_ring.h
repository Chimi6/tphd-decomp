#ifndef D_MENU_D_MENU_RING_H
#define D_MENU_D_MENU_RING_H

#include "d/d_com_inf_game.h"
#include "d/d_hd_screen.h"

class CPaneMgr;
class CPaneMgrAlpha;
struct CSTControl;
class J2DTextBox;
class STControl;
class dKantera_icon_c;
class dMsgString_c;
class dMenu_ItemExplain_c;
class dSelect_cursor_c;

// HD: new, the item ring on the GamePad: what dHdPadScreen_c::mpItems points to while the ring is open
class dHdPadRingBase_c {
public:
    virtual void _dummy();
    virtual void selectSlot(int i_slot);
};

class dHdPadRing_c : public dHdPadRingBase_c {
public:
    enum {
        ITEM_PANE_e = 0x15,  // first of the panes with the items of the buttons
    };

    void setItem(int i_pane, u8 i_item);
    void updateNumbers();

    u8 getPointedSlot() { return mPointedSlot; }
    bool isTouched() { return mTouchState >= 2; }

    /* 0x004 */ u8 field_0x4[0x398 - 0x4];
    /* 0x398 */ u8 mPointedSlot;
    /* 0x399 */ u8 field_0x399[4];
    /* 0x39D */ u8 mTouchState;
};

class dMenu_Ring_c : public dDlst_base_c {
public:
    enum dMenu_Ring_Status {
        /* 0 */ STATUS_WAIT,
        /* 1 */ STATUS_MOVE,
        /* 2 */ STATUS_EXPLAIN,
        /* 3 */ STATUS_EXPLAIN_FORCE,
    };

    enum {
        BUTTON_NONE = -1,
        BUTTON_B = 3,
    };

    dMenu_Ring_c(JKRExpHeap*, STControl*, CSTControl*, u8);
    void _create();
    void _delete();
    void _move();
    void _draw();
    void setKanteraPos(f32, f32);
    bool isOpen();
    bool isMoveEnd();
    bool isClose();
    u8 getStickInfo(STControl*);
    s16 calcStickAngle(STControl*, u8);
    void setRotate();
    void setItemScale(int, f32);
    void setButtonScale(int, f32);
    void setItem();
    void setJumpItem(bool);
    void setScale();
    void setNameString(u32);
    void setActiveCursor(int i_button);
    bool checkUseItem();
    bool setUseItem();
    void setUseMessage();
    bool isUseItem();
    void useItem();
    void setItemToButton(int i_button);
    void setCursorToSlot();
    void setMixItem();
    void drawItem();
    void drawItem2();
    void stick_wait_init();
    void stick_wait_proc();
    void stick_move_init();
    void stick_move_proc();
    void stick_explain_init();
    void stick_explain_force_init();
    void stick_explain_proc();
    void stick_explain_force_proc();
    void setSelectItem(int, u8);
    void drawSelectItem();
    void setSelectItemForce(int);
    u8 getCursorPos(u8);
    static u8 getItemNum(u8 i_slotNo, u8 i_mixSlotNo);
    static u8 getItemMaxNum(u8 i_slotNo, u8 i_mixSlotNo);
    bool checkExplainForce();
    bool checkCombineBomb(int);
    void setCombineBomb(int);
    void drawNumber(int, int, f32, f32);
    void setDoStatus(u8);
    bool isMixItemOn();
    bool isMixItemOff();
    void setMixMessage();
    void textScaleHIO();
    void textCentering();
    f32 clacEllipseFunction(f32, f32, f32);
    f32 calcDistance(f32, f32, f32, f32);
    void clacEllipsePlotAverage(int, f32, f32);
    bool dpdMove();
    u8 openExplain(u8);

    virtual void draw() { _draw(); }
    virtual ~dMenu_Ring_c();

    void drawFlag0() { mDrawFlag = 0; }
    void setStatus(u8 i_status) { mStatus = i_status; }

private:
    /* 0x004 */ s32 mUseItem;  // HD: new, the item to use when the ring is closed
    /* 0x008 */ JKRExpHeap* mpHeap;
    /* 0x00C */ STControl* mpStick;
    /* 0x010 */ CSTControl* mpCStick;
    /* 0x014 */ dSelect_cursor_c* mpDrawCursor;
    /* 0x018 */ dMsgString_c* mpString;
    /* 0x01C */ CPaneMgrAlpha* mpMessageParent;
    /* 0x020 */ CPaneMgrAlpha* mpCenterParent;
    /* 0x024 */ CPaneMgrAlpha* mpSpotParent;
    /* 0x028 */ CPaneMgr* mpTextParent[10];
    /* 0x050 */ CPaneMgr* mpNameParent;
    /* 0x054 */ CPaneMgr* mpCircle;
    /* 0x058 */ CPaneMgr* mpUseParent;
    /* 0x05C */ dKantera_icon_c* mpKanteraMeter;
    /* 0x060 */ J2DScreen* mpScreen;
    /* 0x064 */ J2DScreen* mpSpotScreen;
    /* 0x068 */ u8 field_0x068[4];
    /* 0x06C */ J2DScreen* mpCenterScreen;
    /* 0x070 */ J2DPicture* mpSelectItemTex[4][3];
    /* 0x0A0 */ J2DPicture* mpItemTex[MAX_ITEM_SLOTS][3];
    /* 0x1C0 */ J2DPicture* mpBlackTex;
    /* 0x1C4 */ J2DPicture* mpItemNumTex[3];      // Displays digits on ammo-based items. Each index
                                                  // represents one drawn digit
    /* 0x1D0 */ J2DTextBox* mpComboOffString[5];  // Displays "Combo Off" combined bow is equipped
                                                  // and cursor is on combinable item
    /* 0x1E4 */ J2DTextBox* mpBowArrowComboString[5];  // Displays "Bow & Arrow Combo" if bow is
                                                       // equipped and cursor is on combinable item
    /* 0x1F8 */ ResTIMG* mpSelectItemTexBuf[4][3][3];
    /* 0x288 */ ResTIMG* mpItemBuf[MAX_ITEM_SLOTS][3];
    /* 0x3A8 */ dMenu_ItemExplain_c* mpItemExplain;
    /* 0x3AC */ void*
        mpResData[3];  // Contains screen data from .blo files which control e.g. the
                       // appearance of specific sprites and where they are on the screen
    /* 0x3B8 */ cXyz mDirectSelectCursorPos;  // Positions the cursor with it's X and Z coordinates
                                              // when Direct Select is active
    /* 0x3C4 */ f32 mItemSlotPosX[MAX_ITEM_SLOTS];
    /* 0x424 */ f32 mItemSlotPosY[MAX_ITEM_SLOTS];
    /* 0x484 */ f32 mItemSlotParam1[MAX_ITEM_SLOTS];
    /* 0x4E4 */ f32 mItemSlotParam2[MAX_ITEM_SLOTS];
    /* 0x544 */ f32 mRingRadiusH;
    /* 0x548 */ f32 mRingRadiusV;
    /* 0x54C */ f32 mAlphaRate;  // Responsible for multiple things but especially for the
                                 // background becoming darker in a specific velocity when opening
    /* 0x550 */ f32 field_0x550[4];
    /* 0x560 */ f32 field_0x560[4];
    /* 0x570 */ f32 field_0x570[4];
    /* 0x580 */ f32 field_0x580[4];
    /* 0x590 */ f32 field_0x590[4];
    /* 0x5A0 */ f32 mCenterPosX;  // Controls the position in the x-axis of the whole item wheel
                                  // and moves it when opening or closing.
    /* 0x5A4 */ f32 mCenterPosY;  // Controls the position in the y-axis of the whole item wheel
                                  // and moves it when opening or closing.
    /* 0x5A8 */ f32 mPikariFlashingSpeed;  // Controls the flashing speed of the combine icon (Bow &
                                           // Arrow Combo)
    /* 0x5AC */ f32 field_0x5ac[2];
    /* 0x5B4 */ f32 field_0x5b4[2];
    /* 0x5BC */ f32 mRingItemNamePosX;
    /* 0x5C0 */ f32 mRingItemNamePosY;
    /* 0x5C4 */ f32 mRingItemNameScale;
    /* 0x5C8 */ f32 mRingGuidePosX[10];
    /* 0x5F0 */ f32 mRingGuidePosY[10];
    /* 0x618 */ f32 mRingGuideScale[10];
    /* 0x640 */ f32 mRingCursorScale;
    /* 0x644 */ f32 mRingPosX;
    /* 0x648 */ f32 mRingPosY;
    /* 0x64C */ f32 mRingScaleH;
    /* 0x650 */ f32 mRingScaleV;
    /* 0x654 */ f32 mRingAlpha;   // the alpha depends on if the player is a wolf or a human
    /* 0x658 */ u32 field_0x658;  // unused, not even initialized
    /* 0x65C */ u32 mPlayerIsWolf;
    /* 0x660 */ u32 mNameStringID;
    /* 0x664 */ s32 field_0x664;
    /* 0x668 */ s16 mOpenCloseFrames;
    /* 0x66A */ s16 field_0x66a;  // just gets set to zero in some functions. Unused
    /* 0x66C */ s16 field_0x66c;  // unused
    /* 0x66E */ s16 field_0x66e[MAX_ITEM_SLOTS];
    /* 0x69E */ s16 field_0x69e;
    /* 0x6A0 */ s16 field_0x6a0;
    /* 0x6A2 */ s16 mWaitFrames;
    /* 0x6A4 */ s16 field_0x6a4[4];
    /* 0x6AC */ u16 field_0x6ac;
    /* 0x6AE */ s16 field_0x6ae;
    /* 0x6B0 */ s16 mCursorSpeed;
    /* 0x6B2 */ s16 field_0x6b2;
    /* 0x6B4 */ s16 field_0x6b4;
    /* 0x6B6 */ s16 field_0x6b6[4];
    /* 0x6BE */ s16 field_0x6be;
    /* 0x6C0 */ u8 mItemSlots[MAX_ITEM_SLOTS];
    /* 0x6D8 */ u8 mCurrentSlot;
    /* 0x6D9 */ u8 field_0x6d9;  // unused
    /* 0x6DA */ u8 mButtonSlot[4];
    /* 0x6DE */ u8 mItemsTotal;  // Contains the amount of items which are actually obtained and in
                                 // the item wheel
    /* 0x6DF */ u8 mTotalItemTexToAlloc;  // Similiar to mItemsTotal but used to allocate and setup
                                          // the item textures based on obtained items
    /* 0x6E0 */ u8 mStatus;
    /* 0x6E1 */ u8 mOldStatus;
    /* 0x6E2 */ u8 field_0x6e2;  // used to set status but always zero
    /* 0x6E3 */ u8 field_0x6e3;  // ends up being useless since checkCombineComb and setCombineBomb
                                 // are empty functions at least in GCN
    /* 0x6E4 */ u8 field_0x6e4[4];
    /* 0x6E8 */ u8 field_0x6e8[4];
    /* 0x6EC */ u8 mRingOrigin;  // The value decides the origin the item wheel comes from before
                                 // it's in the center of the screen
    /* 0x6ED */ u8 mDrawFlag;
    /* 0x6EE */ u8 field_0x6ee[4];
    /* 0x6F2 */ u8 field_0x6f2;
    /* 0x6F3 */ u8 field_0x6f3;  // unused
    /* 0x6F4 */ u8 field_0x6f4;  // only gets set to current slot when item explain gets opened
    /* 0x6F5 */ u8 field_0x6f5;  // unused
    /* 0x6F6 */ u8 field_0x6f6;  // unused
    /* 0x6F7 */ u8 field_0x6f7[4];
    /* 0x6FB */ u8 field_0x6fb;
    /* 0x6FC */ u8 mDoStatus;
    /* 0x6FD */ u8 field_0x6fd;
    /* 0x6FE */ bool mDirectSelectActive;
    /* 0x6FF */ u8 field_0x6ff;
    /* 0x700 */ u8 field_0x700;
    /* 0x701 */ u8 field_0x701;
    /* 0x702 */ u8 field_0x702;
    /* 0x703 */ u8 field_0x703;
    /* 0x704 */ dHdPadRing_c* mpPadItems;
};

#endif /* D_MENU_D_MENU_RING_H */
