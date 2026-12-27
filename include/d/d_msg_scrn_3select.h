#ifndef MSG_SCRN_D_MSG_SCRN_3SELECT_H
#define MSG_SCRN_D_MSG_SCRN_3SELECT_H

#include "d/d_drawlist.h"

class J2DScreen;
class J2DAnmTransform;
class J2DAnmColorKey;
class J2DAnmTextureSRTKey;
class dSelect_cursor_c;
class CPaneMgr;
class J2DTextBox;

class dMsgScrn3Select_c {
public:
    enum Process_e {
        PROC_OPEN1_e,
        PROC_OPEN2_e,
        PROC_WAIT_e,
        PROC_SELECT_e,
        PROC_CHANGE_e,
        PROC_CLOSE_e,
        PROC_MAX_e,
    };

    dMsgScrn3Select_c();
    virtual ~dMsgScrn3Select_c();
    bool isSelect();
    bool isTouchOn();
    void updatePoint();
    bool isTouchSelect(int);
    bool isPointSelect() { return mDPDPoint < mSelNum; }
    void setString(char*, char*, char*);
    void setRubyString(char*, char*, char*);
    void translate(f32, f32);
    void draw(f32, f32);
    void selAnimeInit(u8, u8, u8, f32, u8);
    bool selAnimeMove(u8, u8, bool);
    bool selAnimeEnd();
    f32 getTextBoxWidth();
    f32 getFontSize();
    f32 getRubyFontSize();
    f32 getCharSpace();
    f32 getRubyCharSpace();
    f32 getTextBoxGlobalPosX(int);
    f32 getTextBoxGlobalPosY(int);
    void open1Proc();
    void open2Proc();
    void waitProc();
    void selectProc();
    void changeProc();
    void closeProc();
    void selectScale();
    void selectTrans();
    void selectAnimeTransform(int);

    void setOffsetX(f32 i_offsetX) { mOffsetX = i_offsetX; }
    bool isAnimeUpdate(int param_0) { return (field_0x128 & (u8)(1 << param_0)) ? TRUE : FALSE; }
    void onAnimeUpdate(int param_0) { field_0x128 |= (u8)(1 << param_0); }
    void offAnimeUpdate(int param_0) { field_0x128 &= ~(u8)(1 << param_0); }
    u8 getDPDPoint() { return mDPDPoint; }
    u8 getSelNum() { return mSelNum; }
    void setTouchAlways(bool i_always) { mTouchAlways = i_always; }

private:
    /* 0x000 */ J2DScreen* mpScreen;
    /* 0x004 */ J2DAnmTransform* mpAnmBck;
    /* 0x008 */ J2DAnmColorKey* mpAnmBpk;
    /* 0x00C */ J2DAnmTextureSRTKey* mpAnmBtk;
    /* 0x010 */ dSelect_cursor_c* mpSelectCursor;
    /* 0x014 */ CPaneMgr* mpParent;
    /* 0x018 */ CPaneMgr* mpTmSel_c[3];
    /* 0x024 */ CPaneMgr* mpTmrSel_c[3];
    /* 0x030 */ CPaneMgr* mpSel_c[3];
    /* 0x03C */ CPaneMgr* mpSelCld_c[3];
    /* 0x048 */ CPaneMgr* mpSelCldr_c[3];
    /* 0x054 */ CPaneMgr* mpSelCldm_c[3];
    /* 0x060 */ CPaneMgr* mpSelCldw_c[5][3];
    /* 0x09C */ CPaneMgr* mpSelPo_c[3];
    /* 0x0A8 */ CPaneMgr* mpBtnOn_c[3];
    /* 0x0B4 */ CPaneMgr* mpKahen_c[3];
    /* 0x0C0 */ CPaneMgr* mpCursor_c[3];
    /* 0x0CC */ CPaneMgr* mpTouchArea[3];
    /* 0x0D8 */ JUtility::TColor mSelMsgCol;
    /* 0x0DC */ JUtility::TColor mSelMsgInactiveCol;
    /* 0x0E0 */ Vec mCursorPos[3];
    /* 0x104 */ f32 mBckFrame;
    /* 0x108 */ f32 mBpkFrame;
    /* 0x10C */ f32 mBtkFrame;
    /* 0x110 */ f32 mOffsetX;
    /* 0x114 */ f32 mBaseWidth;
    /* 0x118 */ f32 mWidth;
    /* 0x11C */ u8 field_0x11c;
    /* 0x11E */ s16 mSelWaitTimer;
    /* 0x120 */ s16 field_0x120;
    /* 0x122 */ u8 mSelNo;
    /* 0x123 */ u8 mLastSelNo;
    /* 0x124 */ u8 field_0x124;
    /* 0x125 */ u8 mSelNum;
    /* 0x126 */ u8 field_0x126;
    /* 0x127 */ u8 mProcess;
    /* 0x128 */ u8 field_0x128;
    /* 0x129 */ u8 mDPDPoint;
    /* 0x12A */ u8 field_0x12a;
    /* 0x12B */ u8 field_0x12b;
    /* 0x12C */ bool mTouchAlways;  // HD: new, the choice can be touched on any screen
};  // Size: 0x134

#endif /* MSG_SCRN_D_MSG_SCRN_3SELECT_H */
