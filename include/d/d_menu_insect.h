#ifndef D_MENU_D_MENU_INSECT_H
#define D_MENU_D_MENU_INSECT_H

#include "d/d_drawlist.h"
#include "d/d_save.h"

class CPaneMgr;
struct CSTControl;
class J2DTextBox;
class STControl;
class dMsgScrn3Select_c;
class dMsgString_c;
class dSelect_cursor_c;
class mDoDvdThd_mountArchive_c;
class JKRArchive;

class dMenu_Insect_c : public dDlst_base_c {
public:
    // HD: the text about an insect is always shown and changes with the cursor
    enum ExplainStatus {
        EXPLAIN_CLOSED,
        EXPLAIN_OPENING,
        EXPLAIN_OPEN,
        EXPLAIN_CLOSING,
    };

    dMenu_Insect_c(JKRExpHeap*, STControl*, CSTControl*, u8);
    void _create();
    void _move();
    void _draw();
    bool isSync();
    void init();
    int _open();
    int _close();
    void wait_init();
    void wait_move();
    void select_open_init();
    void select_open_move();
    void select_move_init();
    void select_move_move();
    void select_close_init();
    void select_close_move();
    void explain_open_init();
    void explain_open_move();
    void explain_move_init();
    void explain_close_init();
    void explain_close_move();
    void screenSetBase();
    void screenSetExplain();
    void screenSetDoIcon();
    static u8 getGetInsectNum();
    u8 getInsectItemID(int, int);
    bool isGetInsect(int, int);
    bool isGiveInsect(int, int);
    static bool isGiveInsect(u8);
    static bool isCatchInsect(u8);
    static bool isCatchNotGiveInsect(u8);
    bool cursorMove();
    void setCursorPos();
    bool dpdMove();
    void setAButtonString(u16);
    void setBButtonString(u16);
    void setHIO(bool);

    virtual void draw() { _draw(); }
    virtual ~dMenu_Insect_c();

    u8 getStatus() { return mStatus; }

private:
    /* 0x04 */ JKRExpHeap* mpHeap;
    /* 0x08 */ JKRArchive* mpArchive;
    /* 0x0C */ STControl* mpStick;
    /* 0x10 */ CSTControl* mpCStick;
    /* 0x14 */ mDoDvdThd_mountArchive_c* mpMount;
    /* 0x18 */ dSelect_cursor_c* mpDrawCursor;
    /* 0x1C */ dMsgScrn3Select_c* mpSelect_c;
    /* 0x20 */ J2DScreen* mpScreen;
    /* 0x24 */ J2DScreen* mpExpScreen;
    /* 0x28 */ J2DScreen* mpIconScreen;
    // HD: the layout from here on
    /* 0x2C */ J2DTextBox* mpAButtonString[5];
    /* 0x40 */ J2DTextBox* mpBButtonString[5];
    /* 0x54 */ J2DPicture* mpAButtonPicture;
    /* 0x58 */ J2DPicture* mpBButtonPicture;
    /* 0x5C */ J2DPicture* mpInsectPicture[2];
    /* 0x64 */ J2DTextBox* mpGiveText;
    /* 0x68 */ J2DPicture* mpBlackTex;
    /* 0x6C */ CPaneMgr* mpParent;
    /* 0x70 */ CPaneMgr* mpExpParent;
    /* 0x74 */ CPaneMgr* mpFrameParent[MAX_INSECT_NUM][2];
    /* 0x134 */ CPaneMgr* mpINSParent[MAX_INSECT_NUM][2];
    /* 0x1F4 */ CPaneMgr* mpInfoText[2];
    /* 0x1FC */ CPaneMgr* mpExpSubWin;
    /* 0x200 */ CPaneMgr* mpGiveWin;
    /* 0x204 */ CPaneMgr* mpButtonAB[2];
    /* 0x20C */ CPaneMgr* mpButtonText[2];
    /* 0x214 */ dMsgString_c* mpString;
    /* 0x218 */ int field_0x218;
    /* 0x21C */ ResTIMG* mpExpItemTex;
    /* 0x220 */ s16 mFrame;
    /* 0x222 */ u8 mStatus;
    /* 0x223 */ u8 mProcess;
    /* 0x224 */ u8 mCursorX;
    /* 0x225 */ u8 mCursorY;
    /* 0x226 */ u8 mSelectType;
    /* 0x227 */ u8 mSelectNo;
    /* 0x228 */ u8 mSelectItem;
    /* 0x229 */ u8 mExplainItem;
    /* 0x22A */ u8 mCursorItem;
    /* 0x22B */ u8 mExplainStatus;
    /* 0x22C */ u8 mTouchX;
    /* 0x22D */ u8 mTouchY;
    /* 0x22E */ u8 field_0x22e[2];
    /* 0x230 */ u8 mBlackAlpha;
};

#endif /* D_MENU_D_MENU_INSECT_H */
