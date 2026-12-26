#ifndef D_METER_D_METER_BUTTON_H
#define D_METER_D_METER_BUTTON_H

#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "d/d_drawlist.h"

class CPaneMgr;
class dMsgString_c;
class COutFont_c;

class dMeterButton_c : public dDlst_base_c {
public:
    enum {
        BUTTON_A_e,
        BUTTON_B_e,
        BUTTON_R_e,
        BUTTON_Z_e,
        BUTTON_3D_e,
        BUTTON_C_e,
        BUTTON_S_e,
        BUTTON_X_e,
        BUTTON_Y_e,
        BUTTON_NUN_e,
        BUTTON_REMO_e,
        BUTTON_REMO2_e,
        BUTTON_AR_e,
        BUTTON_3DB_e,
        BUTTON_NURE_e,
        BUTTON_REEL_e,
        BUTTON_REEL2_e,
        BUTTON_AB_e,
        BUTTON_TATE_e,
        BUTTON_NUNZ_e,
        BUTTON_NUNC_e,
        BUTTON_HD_e,  // HD: new, the touch button that calls Midna
        BUTTON_BIN_e,
        BUTTON_NONE_e,
    };

    enum {
        DIR_LEFT_e = (1 << 0),
        DIR_DOWN_e = (1 << 1),
        DIR_RIGHT_e = (1 << 2),
        DIR_UP_e = (1 << 3),
    };

    dMeterButton_c();
    int _create();
    int _execute(u32, bool, bool, bool, bool, bool, bool, bool, bool, bool, bool,
                                 bool, bool, bool, bool, bool, bool, bool, bool, bool, bool, bool,
                                 bool, bool);
    int _delete();
    bool alphaAnimeButtonA(u32, bool);
    bool alphaAnimeButtonB(u32, bool);
    bool alphaAnimeButtonR(u32, bool);
    bool alphaAnimeButtonZ(u32, bool);
    bool alphaAnimeButton3D(u32, bool);
    bool alphaAnimeButtonC(u32, bool);
    bool alphaAnimeButtonS(u32, bool);
    bool alphaAnimeButtonX(u32, bool);
    bool alphaAnimeButtonY(u32, bool);
    bool alphaAnimeButtonNun(u32, bool);
    bool alphaAnimeButtonRemo(u32, bool);
    bool alphaAnimeButtonRemo2(u32, bool);
    bool alphaAnimeButtonAR(u32, bool);
    bool alphaAnimeButton3DB(u32, bool);
    bool alphaAnimeButtonNURE(u32, bool);
    bool alphaAnimeButtonReel(u32, bool);
    bool alphaAnimeButtonReel2(u32, bool);
    bool alphaAnimeButtonAB(u32, bool);
    bool alphaAnimeButtonTate(u32, bool);
    bool alphaAnimeButtonNunZ(u32, bool);
    bool alphaAnimeButtonNunC(u32, bool);
    bool alphaAnimeButtonHd(u32, bool);
    bool alphaAnimeButtonBin(u32, bool);
    void screenInitButton();
    void screenInitText();
    void updateButton();
    void updateText(u32);
    void setAlphaButtonAAnimeMin();
    bool isFastSet(int);
    void setAlphaButtonAAnimeMax();
    void setAlphaButtonBAnimeMin();
    void setAlphaButtonBAnimeMax();
    void setAlphaButtonRAnimeMin();
    void setAlphaButtonRAnimeMax();
    void setAlphaButtonZAnimeMin();
    void setAlphaButtonZAnimeMax();
    void setAlphaButton3DAnimeMin();
    void setAlphaButton3DAnimeMax();
    void setAlphaButton3DVAnimeMin();
    void setAlphaButton3DVAnimeMax();
    void setAlphaButtonCAnimeMin();
    void setAlphaButtonCAnimeMax();
    void setAlphaButtonSAnimeMin();
    void setAlphaButtonSAnimeMax();
    void setAlphaButtonXAnimeMin();
    void setAlphaButtonXAnimeMax();
    void setAlphaButtonYAnimeMin();
    void setAlphaButtonYAnimeMax();
    void setAlphaButtonNunAnimeMin();
    void setAlphaButtonNunAnimeMax();
    void setAlphaButtonRemoAnimeMin();
    void setAlphaButtonRemoAnimeMax();
    void setAlphaButtonRemo2AnimeMin();
    void setAlphaButtonRemo2AnimeMax();
    void setAlphaButtonARAnimeMin();
    void setAlphaButtonARAnimeMax();
    void setAlphaButton3DBAnimeMin();
    void setAlphaButton3DBAnimeMax();
    void setAlphaButtonNUREAnimeMin();
    void setAlphaButtonNUREAnimeMax();
    void setAlphaButtonReelAnimeMin();
    void setAlphaButtonReelAnimeMax();
    void setAlphaButtonReel2AnimeMin();
    void setAlphaButtonReel2AnimeMax();
    void setAlphaButtonABAnimeMin();
    void setAlphaButtonABAnimeMax();
    void setAlphaButtonTateAnimeMin();
    void setAlphaButtonTateAnimeMax();
    void setAlphaButtonNunZAnimeMin();
    void setAlphaButtonNunZAnimeMax();
    void setAlphaButtonNunCAnimeMin();
    void setAlphaButtonNunCAnimeMax();
    void setAlphaButtonHdAnimeMin();
    void setAlphaButtonHdAnimeMax();
    void setAlphaButtonBinAnimeMin();
    void setAlphaButtonBinAnimeMax();
    void setAlphaButtonOAnimeMin(int);
    void setAlphaButtonOAnimeMax(int);
    void setAlphaIconAnimeMin();
    void setAlphaIconAnimeMax();
    bool isClose();
    void setString(char*, u8, u8, u8);
    void hideAll();
    f32 getCenterPosCalc(u8, char*, int);
    void trans_button(int, f32);
    void hide_button(u8);
    void pikariCheck();
    void paneTrans(CPaneMgr*, f32, f32, u8);

    virtual void draw();
    virtual ~dMeterButton_c();

    bool isSetButton(u8 i_no) { return mButtonTimers[i_no] <= 0; }
    void onButtonShowBit(int i_bit) { mButtonShowBit |= (u16)(1 << i_bit); }
    #if DEBUG
    void offButtonShowBit(int i_bit) { mButtonShowBit &= (u16)~(u16)(1 << i_bit); }
    #else
    void offButtonShowBit(int i_bit) { mButtonShowBit &= ~(u16)(1 << i_bit); }
    #endif
    bool isButtonShowBit(int i_bit) { return mButtonShowBit & (u16)(1 << i_bit) ? true : false; }

    static const int BUTTON_NUM = 23;

    /* 0x004 */ dMsgString_c* mpString_c;
    /* 0x008 */ J2DScreen* mpButtonScreen;
    /* 0x00C */ J2DScreen* mpViewChangeScreen;  // HD: how the view changes, zelda_view_change_guide.blo
    /* 0x010 */ J2DScreen* mpScreen;
    /* 0x014 */ J2DScreen* mpTextScreen;
    /* 0x018 */ CPaneMgr* mpParent;
    /* 0x01C */ CPaneMgr* mpButtonA;
    /* 0x020 */ CPaneMgr* mpButtonR;
    /* 0x024 */ CPaneMgr* mpButtonB;
    /* 0x028 */ CPaneMgr* mpButton3D;
    /* 0x02C */ CPaneMgr* mpButtonC;
    /* 0x030 */ CPaneMgr* mpButtonS;
    /* 0x034 */ CPaneMgr* mpButtonX;
    /* 0x038 */ CPaneMgr* mpButtonY;
    /* 0x03C */ CPaneMgr* mpButtonNun;
    /* 0x040 */ CPaneMgr* mpButtonRemo;
    /* 0x044 */ CPaneMgr* mpButtonRemo2;
    /* 0x048 */ CPaneMgr* mpButtonAR;
    /* 0x04C */ CPaneMgr* mpButton3DB;
    /* 0x050 */ CPaneMgr* mpButtonNURE;
    /* 0x054 */ CPaneMgr* mpButtonReel;
    /* 0x058 */ CPaneMgr* mpButtonReel2;
    /* 0x05C */ CPaneMgr* mpButtonAB;
    /* 0x060 */ CPaneMgr* mpButtonTate;
    /* 0x064 */ CPaneMgr* mpButtonNunZ;
    /* 0x068 */ CPaneMgr* mpButtonNunC;
    /* 0x06C */ CPaneMgr* mpButtonZL;
    /* 0x070 */ CPaneMgr* mpButtonHd;
    /* 0x074 */ CPaneMgr* mpStickL;
    /* 0x078 */ CPaneMgr* mpStickR;
    /* 0x07C */ CPaneMgr* mpButtonZ;
    /* 0x080 */ CPaneMgr* mpMidnaAll;
    /* 0x084 */ CPaneMgr* mpButtonBin;
    /* 0x088 */ u8 field_0x088[4];
    /* 0x08C */ CPaneMgr* mpText[2];
    /* 0x094 */ CPaneMgr* mpViewChange;
    /* 0x098 */ J2DTextBox* mpTextBox[10];
    /* 0x0C0 */ J2DTextBox* mpViewChangeTextBox[10];
    /* 0x0E8 */ COutFont_c* mpOutFont;
    /* 0x0EC */ CPaneMgr* mpFkAll_c;
    /* 0x0F0 */ CPaneMgr* mpFkRoot_c;
    /* 0x0F4 */ CPaneMgr* mpTmRoot_c;
    /* 0x0F8 */ CPaneMgr* mpTm_c[2];
    /* 0x100 */ CPaneMgr* mpTmRuby_c[2];
    /* 0x108 */ CPaneMgr* mpItem_c;
    /* 0x10C */ CPaneMgr* mpMidona;
    /* 0x110 */ CPaneMgr* mpRed_c[4];
    /* 0x120 */ J2DPane* mpCrossPane;
    /* 0x124 */ J2DPane* mpCrossPane2;
    /* 0x128 */ JKRHeap* mpHeap;
    /* 0x12C */ void* mpFishingTex;
    /* 0x130 */ char mButtonText[2][15];
    /* 0x14E */ u8 field_0x14e[2];
    /* 0x150 */ f32 field_0x150[BUTTON_NUM];
    /* 0x1AC */ f32 mButtonTransX[BUTTON_NUM];
    /* 0x208 */ f32 field_0x208[2];
    /* 0x210 */ f32 mButtonWidth[BUTTON_NUM];
    /* 0x26C */ f32 mButtonCenterX[BUTTON_NUM];
    /* 0x2C8 */ f32 field_0x2c8[2];
    /* 0x2D0 */ f32 field_0x2d0;
    /* 0x2D4 */ f32 field_0x2d4;
    /* 0x2D8 */ u8 field_0x2d8[0x30C - 0x2D8];
    /* 0x30C */ f32 mTextCenterX[2];
    /* 0x314 */ f32 field_0x314[2];
    /* 0x31C */ f32 mParentCenterX;
    /* 0x320 */ f32 field_0x320[2];
    /* 0x328 */ f32 field_0x328[2];
    /* 0x330 */ f32 field_0x330[BUTTON_NUM];
    /* 0x38C */ f32 field_0x38c;
    /* 0x390 */ f32 field_0x390;
    /* 0x394 */ Vec mVtxCenterA;
    /* 0x3A0 */ Vec mVtxCenterB;
    /* 0x3AC */ Vec mVtxCenterR;
    /* 0x3B8 */ Vec mVtxCenterZ;
    /* 0x3C4 */ Vec mVtxCenter3D;
    /* 0x3D0 */ Vec mVtxCenterC;
    /* 0x3DC */ Vec mVtxCenterS;
    /* 0x3E8 */ Vec mVtxCenterX;
    /* 0x3F4 */ Vec mVtxCenterY;
    /* 0x400 */ Vec mVtxCenterNun;
    /* 0x40C */ Vec mVtxCenterRemo;
    /* 0x418 */ Vec mVtxCenterRemo2;
    /* 0x424 */ Vec mVtxCenterAR;
    /* 0x430 */ Vec mVtxCenter3DB;
    /* 0x43C */ Vec mVtxCenterNURE;
    /* 0x448 */ Vec mVtxCenterReel;
    /* 0x454 */ Vec mVtxCenterReel2;
    /* 0x460 */ Vec mVtxCenterAB;
    /* 0x46C */ Vec mVtxCenterTate;
    /* 0x478 */ Vec mVtxCenterNunZ;
    /* 0x484 */ Vec mVtxCenterNunC;
    /* 0x490 */ Vec mVtxCenterHd;
    /* 0x49C */ Vec mVtxCenterBin;
    /* 0x4A8 */ Vec mVtxCenterText0;
    /* 0x4B4 */ Vec mVtxCenterText1;
    /* 0x4C0 */ s16 mButtonTimers[BUTTON_NUM];
    /* 0x4EE */ u16 mButtonShowBit;
    /* 0x4F0 */ u16 mMsgID;
    /* 0x4F2 */ s16 field_0x4f2;
    /* 0x4F4 */ s16 field_0x4f4;
    /* 0x4F6 */ s16 field_0x4f6[2];
    /* 0x4FA */ u8 field_0x4fa[2];
    /* 0x4FC */ u8 mShowButton[2];  // the button of each of the two texts
    /* 0x4FE */ bool mPlayedButtonSound[BUTTON_NUM];
    /* 0x515 */ u8 mMeterSubContent;
    /* 0x516 */ u8 field_0x516[2];
    /* 0x518 */ u8 field_0x518;
    /* 0x519 */ u8 field_0x519[4];
    /* 0x520 */ f32 mParentPosX;
    /* 0x524 */ f32 mParentPosY;
    /* 0x528 */ f32 mParentScale;
    /* 0x52C */ f32 mButtonAPosX;
    /* 0x530 */ f32 mButtonAPosY;
    /* 0x534 */ f32 mButtonAScale;
    /* 0x538 */ f32 mButtonBPosX;
    /* 0x53C */ f32 mButtonBPosY;
    /* 0x540 */ f32 mButtonBScale;
    /* 0x544 */ f32 mButtonRPosX;
    /* 0x548 */ f32 mButtonRPosY;
    /* 0x54C */ f32 mButtonRScale;
    /* 0x550 */ f32 mButtonZPosX;
    /* 0x554 */ f32 mButtonZPosY;
    /* 0x558 */ f32 mButtonZScale;
    /* 0x55C */ f32 mButton3DPosX;
    /* 0x560 */ f32 mButton3DPosY;
    /* 0x564 */ f32 mButton3DScale;
    /* 0x568 */ f32 mButtonCPosX;
    /* 0x56C */ f32 mButtonCPosY;
    /* 0x570 */ f32 mButtonCScale;
    /* 0x574 */ f32 mButtonSPosX;
    /* 0x578 */ f32 mButtonSPosY;
    /* 0x57C */ f32 mButtonSScale;
    /* 0x580 */ f32 mButtonXPosX;
    /* 0x584 */ f32 mButtonXPosY;
    /* 0x588 */ f32 mButtonXScale;
    /* 0x58C */ f32 mButtonYPosX;
    /* 0x590 */ f32 mButtonYPosY;
    /* 0x594 */ f32 mButtonYScale;
    /* 0x598 */ f32 mButtonNunPosX;
    /* 0x59C */ f32 mButtonNunPosY;
    /* 0x5A0 */ f32 mButtonNunScale;
    /* 0x5A4 */ f32 mButtonRemoPosX;
    /* 0x5A8 */ f32 mButtonRemoPosY;
    /* 0x5AC */ f32 mButtonRemoScale;
    /* 0x5B0 */ f32 mButtonRemo2PosX;
    /* 0x5B4 */ f32 mButtonRemo2PosY;
    /* 0x5B8 */ f32 mButtonRemo2Scale;
    /* 0x5BC */ f32 mButtonARPosX;
    /* 0x5C0 */ f32 mButtonARPosY;
    /* 0x5C4 */ f32 mButtonARScale;
    /* 0x5C8 */ f32 mButton3DBPosX;
    /* 0x5CC */ f32 mButton3DBPosY;
    /* 0x5D0 */ f32 mButton3DBScale;
    /* 0x5D4 */ f32 mButtonNUREPosX;
    /* 0x5D8 */ f32 mButtonNUREPosY;
    /* 0x5DC */ f32 mButtonNUREScale;
    /* 0x5E0 */ f32 mButtonReelPosX;
    /* 0x5E4 */ f32 mButtonReelPosY;
    /* 0x5E8 */ f32 mButtonReelScale;
    /* 0x5EC */ f32 mButtonReel2PosX;
    /* 0x5F0 */ f32 mButtonReel2PosY;
    /* 0x5F4 */ f32 mButtonReel2Scale;
    /* 0x5F8 */ f32 mButtonABPosX;
    /* 0x5FC */ f32 mButtonABPosY;
    /* 0x600 */ f32 mButtonABScale;
    /* 0x604 */ f32 mButtonTatePosX;
    /* 0x608 */ f32 mButtonTatePosY;
    /* 0x60C */ f32 mButtonTateScale;
    /* 0x610 */ f32 mButtonNunZPosX;
    /* 0x614 */ f32 mButtonNunZPosY;
    /* 0x618 */ f32 mButtonNunZScale;
    /* 0x61C */ f32 mButtonNunCPosX;
    /* 0x620 */ f32 mButtonNunCPosY;
    /* 0x624 */ f32 mButtonNunCScale;
    /* 0x628 */ f32 mButtonBinPosX;
    /* 0x62C */ f32 mButtonBinPosY;
    /* 0x630 */ f32 mButtonBinScale;
    /* 0x634 */ f32 mViewChangePosX;
    /* 0x638 */ f32 mViewChangePosY;
    /* 0x63C */ f32 mViewChangeScale;
    /* 0x640 */ f32 mTextPosX[2];
    /* 0x648 */ f32 mTextPosY[2];
    /* 0x650 */ f32 mTextScale[2];
    /* 0x658 */ f32 mItemPosX;
    /* 0x65C */ f32 mItemPosY;
    /* 0x660 */ f32 mItemScale;
    /* 0x664 */ f32 mMidonaPosX;
    /* 0x668 */ f32 mMidonaPosY;
    /* 0x66C */ f32 mMidonaScale;
};

#endif /* D_METER_D_METER_BUTTON_H */
