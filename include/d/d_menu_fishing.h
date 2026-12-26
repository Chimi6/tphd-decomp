#ifndef D_MENU_D_MENU_FISHING_H
#define D_MENU_D_MENU_FISHING_H

#include "d/d_cursor_mng.h"
#include "d/d_com_inf_game.h"

class CPaneMgr;
struct CSTControl;
class J2DTextBox;
class STControl;
class dMsgString_c;
class mDoDvdThd_mountArchive_c;

class dSelect_cursor_c;

class dMenu_Fishing_c : public dDlst_base_c {
public:
    
    enum dMenu_Fishing_Status {
        CLOSED = 0,
        READY_OPEN = 1,
        READY_MOVE = 2,
        READY_CLOSE = 3,
    };

    dMenu_Fishing_c(JKRExpHeap*, STControl*, CSTControl*);
    void _create();
    void _move();
    void _draw();
    bool isSync();
    void init();
    int _open();
    int _close();
    void wait_init();
    void wait_move();
    void screenSetBase();
    void screenSetDoIcon();
    void setAButtonString(u16);
    void setBButtonString(u16);
    void setCursorPos(u32 i_index);
    void select(u32 i_index);
    bool checkTouch();
    u32 getLeftIndex();
    u32 getRightIndex();
    u32 getUpIndex();
    u32 getDownIndex();

    virtual void draw() { _draw(); }
    virtual ~dMenu_Fishing_c();

    u8 getStatus() { return mStatus; }

private:
    /* 0x04 */ JKRExpHeap* mpHeap;
    /* 0x08 */ JKRArchive* mpArchive;
    /* 0x0C */ mDoDvdThd_mountArchive_c* mpMount;
    /* 0x10 */ J2DScreen* mpScreen;
    /* 0x14 */ CPaneMgr* mpParent;
    /* 0x18 */ J2DPicture* mpBlackTex;
    /* 0x1C */ dMsgString_c* mpString;
    /* 0x20 */ CPaneMgr* mpFishParent[MAX_FINDABLE_FISHES];  // hidden until the fish is caught
    /* 0x38 */ CPaneMgr* mpFishFrame[MAX_FINDABLE_FISHES];  // marks the selected fish
    /* 0x50 */ u32 mIndex;
    /* 0x54 */ J2DTextBox* mpNameString;  // name of the selected fish
    /* 0x58 */ CPaneMgr* mpFishPicture[MAX_FINDABLE_FISHES];  // large picture of the selected fish
    /* 0x70 */ J2DTextBox* mpInfoTitleString;
    /* 0x74 */ J2DTextBox* mpInfoString;
    /* 0x78 */ J2DTextBox* mpRecordTitleString;
    /* 0x7C */ J2DTextBox* mpSizeTitleString;
    /* 0x80 */ J2DTextBox* mpSizeString;
    /* 0x84 */ J2DTextBox* mpSizeUnitString;
    /* 0x88 */ J2DTextBox* mpNumTitleString;
    /* 0x8C */ J2DTextBox* mpNumString;
    /* 0x90 */ J2DTextBox* mpNumUnitString;
    /* 0x94 */ J2DScreen* mpIconScreen;
    /* 0x98 */ CPaneMgr* mpButtonAB[2];
    /* 0xA0 */ CPaneMgr* mpButtonText[2];
    /* 0xA8 */ u8 field_0xa8[4];
    /* 0xAC */ J2DTextBox* mpAButtonString[5];  // only 2 are used
    /* 0xC0 */ J2DTextBox* mpBButtonString[5];
    /* 0xD4 */ J2DPicture* mpAButtonPicture;
    /* 0xD8 */ J2DPicture* mpBButtonPicture;
    /* 0xDC */ u8 mStatus;
    /* 0xDD */ u8 mProcess;
    /* 0xE0 */ dSelect_cursor_c* mpDrawCursor;
    /* 0xE4 */ dCsr_mng_c::bloObj_c* mpBloObj;
    /* 0xE8 */ dCsr_mng_c::csr_c* mpCsr;
    /* 0xEC */ mDoGph_gInf_c::csr_c* mpAnmCsr;
};  // Size: 0xF0

#endif /* D_MENU_D_MENU_FISHING_H */
