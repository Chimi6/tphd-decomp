#ifndef D_METER_D_METER2_DRAW_H
#define D_METER_D_METER2_DRAW_H

#include "d/d_drawlist.h"

class CPaneMgr;
class CPaneMgrAlpha;
class J2DAnmColorKey;
class J2DAnmTransformKey;
class JKRExpHeap;
class JKRHeap;

class dKantera_icon_c;

class dMeter2Draw_c : public dDlst_base_c {
public:
    enum {
        // HD: four item buttons
        SELECT_X_e,
        SELECT_R_e,
        SELECT_Y_e,
        SELECT_B_e,
        SELECT_MAX_e,
    };

    // HD: one end of the way of an item picture
    struct item_move {
        /* 0x00 */ f32 pos_x;
        /* 0x04 */ f32 pos_y;
        /* 0x08 */ f32 width;
        /* 0x0C */ f32 height;
        /* 0x10 */ f32 rotation;
    };

    struct item_params {
        /* 0x00 */ f32 pos_x;
        /* 0x04 */ f32 pos_y;
        /* 0x08 */ f32 scale;
        /* 0x0C */ f32 rotation;
        /* 0x10 */ f32 num_pos_x;
        /* 0x14 */ f32 num_pos_y;
        /* 0x18 */ f32 num_scale;
    };

    dMeter2Draw_c(JKRExpHeap*);
    void init();
    void exec(u32);
    void draw();
    void initLife();
    void initMagic();
    void initLightDrop();
    void initRupeeKey();
    void initButton();
    void initButtonCross();
    void playPikariBckAnimation(f32);
    void setPikariBpkAnimation(J2DAnmColor*);
    void playPikariBpkAnimation(f32);
    void playOxygenBpkAnimation(J2DAnmColor*);
    void drawPikari(f32, f32, f32*, f32, JUtility::TColor, JUtility::TColor,
                                   JUtility::TColor, JUtility::TColor, f32, u8, bool i_playSound = true);
    void drawPikari(CPaneMgr*, f32*, f32, JUtility::TColor, JUtility::TColor,
                                   JUtility::TColor, JUtility::TColor, f32, u8);
    void drawPikariHakusha(f32, f32, f32, f32, JUtility::TColor, JUtility::TColor,
                                          JUtility::TColor, JUtility::TColor);
    void changeTextureLife(int, bool, u8);
    void drawLife(s16, s16, f32, f32);
    void setAlphaLifeChange(bool);
    void setAlphaLifeAnimeMin();
    void setAlphaLifeAnimeMax();
    void drawKanteraScreen(u8);
    void drawMagic(s16, s16, f32, f32);
    void setAlphaMagicChange(bool);
    void drawKantera(s32, s32, f32, f32);
    void setAlphaKanteraChange(bool);
    void setAlphaKanteraAnimeMin();
    void setAlphaKanteraAnimeMax();
    void drawOxygen(s32, s32, f32, f32);
    void setAlphaOxygenChange(bool);
    void setAlphaOxygenAnimeMin();
    void setAlphaOxygenAnimeMax();
    void drawLightDrop(u8, u8, f32, f32, f32, f32, u8);
    void setAlphaLightDropChange(bool);
    f32 getNowLightDropRateCalc();
    void setAlphaLightDropAnimeMin();
    void setAlphaLightDropAnimeMax();
    void drawRupee(s16);
    void setAlphaRupeeChange(bool);
    void setAlphaRupeeAnimeMin();
    void setAlphaRupeeAnimeMax();
    void drawKey(s16);
    void setAlphaKeyChange(bool);
    void setAlphaKeyAnimeMin();
    void setAlphaKeyAnimeMax();
    void drawButtonA(u8, f32, f32, f32, f32, f32, bool, bool);
    void drawButtonB(u8, bool, f32, f32, f32, f32, f32, bool);
    void drawButtonR(u8, u8, bool, bool);
    void drawButtonZ(u8);
    void drawButton3D(u8);
    void drawButtonC(u8, bool);
    void drawButtonS(u8);
    void drawButtonBin(u8);
    void drawButtonXY(int, u8, u8, bool, bool);
    f32 getButtonCrossParentInitTransY();
    void drawButtonCross(f32, f32);
    void setAlphaButtonCrossAnimeMin();
    void setAlphaButtonCrossAnimeMax();
    void setAlphaButtonCrossItemAnimeMin();
    void setAlphaButtonCrossItemAnimeMax();
    void setAlphaButtonCrossMapAnimeMin();
    void setAlphaMapAnimeMax();
    void setAlphaMapAnimeMin();
    void setAlphaTextCAnimeMax();
    void setAlphaTextCAnimeMin();
    void setAlphaButtonCrossMapAnimeMax();
    void setAlphaButtonChange(bool);
    void setAlphaButtonAnimeMin();
    void setAlphaButtonAnimeMax();
    void setAlphaButtonAAnimeMin();
    void setAlphaButtonAAnimeMax();
    void setAlphaButtonBAnimeMin();
    void setAlphaButtonBAnimeMax();
    void setButtonIconAAlpha(u8, u32, bool);
    void setButtonIconBAlpha(u8, u32, bool);
    void setButtonIconMidonaAlpha(u32);
    void setButtonIconAlpha(int, u8, u32, bool);
    ResTIMG* getNumberTexture(int);
    char* getActionString(u8, u8, u8*);
    void changeTextureItemB(u8);
    void changeTextureItemXY(int, u8);
    void setAlphaAnimeMin(CPaneMgrAlpha*, s16);
    void setAlphaAnimeHalf(CPaneMgrAlpha*, s16);  // HD: new
    void setAlphaButtonAnimeHalf();  // HD: new
    void setAlphaAnimeMax(CPaneMgrAlpha*, s16);
    void setItemNum(u8, u8, u8);
    void drawItemNum(u8, f32);
    void drawKanteraMeter(u8, f32);
    u8 isButtonVisible();
    void setItemParam(int, u8);
    void setItemParamX(u8);
    void setItemParamR(u8);
    void setItemParamY(u8);
    void setItemParamB(u8);
    bool getFishingType();
    u8 getCanoeFishing();
    bool getCameraSubject();
    bool getItemSubject();
    bool getPlayerSubject();
    bool isBButtonShow(bool);
    s16 getButtonTimer();
    void initWolfButton();
    void moveItemInit();  // HD: new
    void drawItemBMove();
    void initTouchButton();

    virtual ~dMeter2Draw_c();

    u8 getInsideObjCheck() { return mTouchStatus; }  // 1: a finger is on one of the GamePad's buttons
    J2DScreen* getMainScreenPtr() { return mpScreen; }
    bool isEmphasisA() { return mEmphasisA == 7 ? true : false; }
    bool isEmphasisB() { return mEmphasisB == 7 ? true : false; }
    bool isEmphasisNun() { return mEmphasisNun == 7 ? true : false; }
    bool isEmphasisRemo() { return mEmphasisRemo == 7 ? true : false; }
    bool isEmphasisNunZ() { return mEmphasisNunZ == 7 ? true : false; }
    bool isEmphasisNunC() { return mEmphasisNunC == 7 ? true : false; }
    bool isEmphasisBin() { return mEmphasisBin == 7 ? true : false; }
    bool isEmphasisZ() { return mEmphasisZ == 7 ? true : false; }
    bool isEmphasisHd() { return mEmphasisHd == 7 ? true : false; }
    bool isEmphasis3D() { return mEmphasis3D == 7 ? true : false; }
    bool isEmphasisC() { return mEmphasisC == 7 ? true : false; }
    bool isEmphasisS() { return mEmphasisS == 7 ? true : false; }
    bool isEmphasisX() { return mEmphasisXY[0] == 7 ? true : false; }
    bool isEmphasisR() { return mEmphasisXY[1] == 7 ? true : false; }
    bool isEmphasisY() { return mEmphasisXY[2] == 7 ? true : false; }
    f32 getMeterGaugeAlphaRate(u8 i_no) { return mMeterAlphaRate[i_no]; }
    void setEmphasisA(u8 param_0) { mEmphasisA = param_0; }
    void setEmphasisB(u8 param_0) { mEmphasisB = param_0; }
    void setEmphasisXY(int i_no, u8 param_1) { mEmphasisXY[i_no] = param_1; }
    u8 getTouchStatus() { return mTouchStatus; }
    void setAStatusForce(u8 i_status) { mAStatusForce = i_status; }
    void moveItemB();
    void showItemButtons();
    void hideItemButtons();
    void setButtonIconHdAlpha(u32, u32);
    void drawButtonTouch(u8, f32, f32, f32);
    void drawButtonNun(u8);
    void drawButtonRemo(u8);
    void drawButtonNunZ(u8);
    void drawButtonNunC(u8);
    void drawButtonHd(u8);
    void drawTouchButton(int, u16, f32, f32);
    void setTouchButtonAlpha(int, f32);
    void setTouchButtonSelect(bool);
    void setAlphaTouchButtonMin(int);
    void setAlphaTouchButtonMax(int);

private:
    /* 0x004 */ item_params mItemParams[4];
    /* 0x074 */ JKRExpHeap* heap;
    /* 0x078 */ J2DScreen* mpScreen;
    /* 0x07C */ J2DScreen* mpTextScreen;  // HD: the texts are a screen of their own
    /* 0x080 */ J2DScreen* mpKanteraScreen;
    /* 0x084 */ J2DScreen* mpPikariScreen;
    /* 0x088 */ J2DPicture* mpItemNumTex[4][3];
    /* 0x0B8 */ J2DPicture* field_0xb8[2];
    /* 0x0C0 */ J2DPicture* field_0xc0;
    /* 0x0C4 */ int field_0xc4;
    /* 0x0C8 */ dKantera_icon_c* mpKanteraMeter[4];
    /* 0x0D8 */ CPaneMgr* mpParent;
    /* 0x0DC */ CPaneMgr* mpAText[9];
    /* 0x100 */ int mATextNum;  // HD: how many of them are used
    /* 0x104 */ CPaneMgr* mpBText[5];
    /* 0x118 */ int mBTextNum;
    /* 0x11C */ J2DScreen* mpPointingScreen;  // HD: zelda_pointing_message.blo
    /* 0x120 */ CPaneMgr* mpPointingText;
    /* 0x124 */ CPaneMgr* mpA2Text[5];
    /* 0x138 */ int mA2TextNum;
    /* 0x13C */ CPaneMgr* mpZText[5];
    /* 0x150 */ int mZTextNum;
    /* 0x154 */ CPaneMgr* mpTouchArrow[4];
    /* 0x164 */ CPaneMgr* mpXYText[5][3];
    /* 0x1A0 */ int mXYTextNum[3];
    /* 0x1AC */ CPaneMgr* mpLifeParent;
    /* 0x1B0 */ CPaneMgr* mpLifeParts[20];
    /* 0x200 */ CPaneMgr* mpHeartMark[20];
    /* 0x250 */ CPaneMgr* mpBigHeart;
    /* 0x254 */ CPaneMgr* mpMagicParent;
    /* 0x258 */ CPaneMgr* mpMagicBase;
    /* 0x25C */ CPaneMgr* mpMagicFrameL;
    /* 0x260 */ CPaneMgr* mpMagicMeter;
    /* 0x264 */ CPaneMgr* mpMagicFrameR;
    /* 0x268 */ CPaneMgr* mpLightDropParent;
    /* 0x26C */ int field_0x26c;
    /* 0x270 */ CPaneMgr* mpSIParent[2];
    /* 0x278 */ CPaneMgr* mpSIParts[12][3];
    /* 0x308 */ CPaneMgr* mpRupeeKeyParent;
    /* 0x30C */ CPaneMgr* mpRupeeParent[3];
    /* 0x318 */ CPaneMgr* mpRupeeIcon[2];  // HD: new
    /* 0x320 */ CPaneMgr* mpRupeeTexture[4][2];
    /* 0x340 */ CPaneMgr* mpKeyParent;
    /* 0x344 */ CPaneMgr* mpKeyTexture[5];
    /* 0x358 */ CPaneMgr* mpButtonParent;
    /* 0x35C */ int field_0x35c;
    /* 0x360 */ CPaneMgr* mpButtonA;
    /* 0x364 */ CPaneMgr* mpButtonB;
    /* 0x368 */ CPaneMgr* mpItemButtons;  // HD: all item buttons
    /* 0x36C */ CPaneMgr* mpItemBoxes;
    /* 0x370 */ CPaneMgr* mpButtonParent2;
    /* 0x374 */ CPaneMgr* mpButtonMidona;
    /* 0x378 */ CPaneMgr* mpMidona;
    /* 0x37C */ CPaneMgr* mpButtonXY[3];
    /* 0x388 */ CPaneMgr* mpLightB;
    /* 0x38C */ CPaneMgr* mpLightXY[4];
    /* 0x39C */ CPaneMgr* mpItemB;
    /* 0x3A0 */ CPaneMgr* mpItemXY[3];
    /* 0x3AC */ CPaneMgr* mpItemR;
    /* 0x3B0 */ CPaneMgr* mpWolfButton[4];  // HD: smell, dig, attack of the wolf
    /* 0x3C0 */ CPaneMgr* mpBTextA;
    /* 0x3C4 */ CPaneMgr* mpBTextB;
    /* 0x3C8 */ CPaneMgr* mpBTextXY[3];
    /* 0x3D4 */ CPaneMgr* mpTextA;
    /* 0x3D8 */ CPaneMgr* mpTextB;
    /* 0x3DC */ CPaneMgr* mpTextA2;  // HD: new
    /* 0x3E0 */ CPaneMgr* mpTextItem;
    /* 0x3E4 */ CPaneMgr* mpTextL;
    /* 0x3E8 */ CPaneMgr* mpButtonL;
    /* 0x3EC */ CPaneMgr* mpItemButton[4];
    /* 0x3FC */ CPaneMgr* mpTextXY[3];
    /* 0x408 */ CPaneMgr* mpTextI;
    /* 0x40C */ CPaneMgr* mpTextM;
    /* 0x410 */ CPaneMgr* mpTextC;
    /* 0x414 */ CPaneMgr* mpMap;
    /* 0x418 */ CPaneMgr* mpCrossButton;
    /* 0x41C */ CPaneMgr* mpCrossButton1;
    /* 0x420 */ CPaneMgr* mpButtonCrossParent;
    /* 0x424 */ int field_0x424;
    /* 0x428 */ CPaneMgr* mpTouchArea[5];  // HD: map, Midna, items; the others stay empty
    /* 0x43C */ CPaneMgr* mpTouchItemText;
    /* 0x440 */ CPaneMgr* mpTouchText[5];
    /* 0x454 */ CPaneMgr* mpPikariParent;
    /* 0x458 */ CPaneMgr* field_0x458;
    /* 0x45C */ CPaneMgr* mpButtonAPane;
    /* 0x460 */ CPaneMgr* mpButtonBPane;
    /* 0x464 */ CPaneMgrAlpha* mpLifeTexture[20][2];
    /* 0x504 */ CPaneMgrAlpha* mpHeartBase[20];
    /* 0x554 */ CPaneMgr* mpJujiI[3];
    /* 0x560 */ CPaneMgr* mpJujiM[3];
    /* 0x56C */ CPaneMgrAlpha* mpUzu;
    /* 0x570 */ CPaneMgrAlpha* mpTouchButton[5];
    /* 0x584 */ CPaneMgrAlpha* mpTouchButtonLight[5];
    /* 0x598 */ ResTIMG* mpItemBTex[2][2];
    /* 0x5A8 */ ResTIMG* mpItemXYTex[4][2][3];
    /* 0x608 */ J2DPicture* mpItemBPane;
    /* 0x60C */ J2DPicture* mpItemXYPane[3][2];
    /* 0x624 */ CPaneMgr* mpSmellPane;
    /* 0x628 */ CPaneMgr* mpWolfDigPane[2];
    /* 0x630 */ CPaneMgr* mpWolfAttackPane[2];
    /* 0x638 */ J2DPane* field_0x638;
    /* 0x63C */ J2DPicture* mpItemBMovePane[2][2];  // HD: the item that flies to the B button
    /* 0x64C */ CPaneMgr* mpGanonHeart;
    /* 0x650 */ J2DAnmTransformKey* mPikariBck;
    /* 0x654 */ J2DAnmColor* mPikariBpk;
    /* 0x658 */ J2DAnmColor* mpOxygenBpk[3];
    /* 0x664 */ JUtility::TColor mPikariBlack;
    /* 0x668 */ JUtility::TColor mPikariWhite;
    /* 0x66C */ f32 field_0x66c;
    /* 0x670 */ f32 field_0x670;
    /* 0x674 */ f32 field_0x674;
    /* 0x678 */ item_move mItemBMoveFrom;
    /* 0x68C */ item_move mItemBMoveTo;
    /* 0x6A0 */ f32 mMeterSizeX[3];
    /* 0x6AC */ f32 mMeterSizeY[3];
    /* 0x6B8 */ f32 mMeterFramePosX[3];
    /* 0x6C4 */ f32 mMeterFramePosY[3];
    /* 0x6D0 */ f32 mMeterBaseSizeX[3];
    /* 0x6DC */ f32 mMeterBaseSizeY[3];
    /* 0x6E8 */ f32 mMeterScaleX[3];
    /* 0x6F4 */ f32 mMeterScaleY[3];
    /* 0x700 */ f32 mMeterPosX[3];
    /* 0x70C */ f32 mMeterPosY[3];
    /* 0x718 */ f32 mMeterAlphaRate[3];
    /* 0x724 */ f32 mButtonAPikari;
    /* 0x728 */ f32 mButtonBPikari;
    /* 0x72C */ f32 field_0x72c;
    /* 0x730 */ f32 mPointingTextTimer;
    /* 0x734 */ f32 mItemPikari[4];
    /* 0x744 */ f32 mButtonXYPikari[3];
    /* 0x750 */ f32 mLightDropPikari[12];
    /* 0x780 */ f32 mLightDropPikariLoop[12];
    /* 0x7B0 */ f32 field_0x7b0[3];
    /* 0x7BC */ f32 field_0x7bc[3];
    /* 0x7C8 */ f32 field_0x7c8[3];
    /* 0x7D4 */ f32 field_0x7d4[3];
    /* 0x7E0 */ f32 field_0x7e0;
    /* 0x7E4 */ f32 field_0x7e4;
    /* 0x7E8 */ f32 field_0x7e8;
    /* 0x7EC */ f32 field_0x7ec;
    /* 0x7F0 */ f32 field_0x7f0;
    /* 0x7F4 */ f32 field_0x7f4;
    /* 0x7F8 */ f32 field_0x7f8[2];
    /* 0x800 */ f32 mTouchArrowAlpha[4];
    /* 0x810 */ f32 mLightDropVesselScale;
    /* 0x814 */ f32 field_0x814;
    /* 0x818 */ f32 field_0x818;
    /* 0x81C */ f32 field_0x81c;
    /* 0x820 */ f32 mTouchButtonScale[5];
    /* 0x834 */ f32 field_0x834;
    /* 0x838 */ f32 field_0x838;
    /* 0x83C */ f32 mButtonZAlpha;
    /* 0x840 */ f32 field_0x840;
    /* 0x844 */ f32 field_0x844;
    /* 0x848 */ f32 field_0x848;
    /* 0x84C */ f32 field_0x84c;
    /* 0x850 */ f32 field_0x850;
    /* 0x854 */ f32 field_0x854;
    /* 0x858 */ f32 field_0x858;
    /* 0x85C */ u16 field_0x85c;
    /* 0x85E */ s16 field_0x85e[4];
    /* 0x866 */ s16 mTouchBlinkTimer[5];
    /* 0x870 */ s16 field_0x870;
    /* 0x872 */ s16 mItemBMoveTimer;
    /* 0x874 */ s16 mLightDropPikariTimer;
    /* 0x876 */ u8 field_0x876;
    /* 0x877 */ u8 field_0x877;
    /* 0x878 */ u8 field_0x878;
    /* 0x879 */ u8 field_0x879;
    /* 0x87A */ u8 field_0x87a[3];
    /* 0x87D */ u8 field_0x87d;
    /* 0x87E */ u8 field_0x87e;
    /* 0x87F */ u8 mEmphasisA;
    /* 0x880 */ u8 mEmphasisB;
    /* 0x881 */ u8 mEmphasisNun;
    /* 0x882 */ u8 mEmphasisRemo;
    /* 0x883 */ u8 mEmphasisNunZ;
    /* 0x884 */ u8 mEmphasisNunC;
    /* 0x885 */ u8 mEmphasisBin;
    /* 0x886 */ u8 mEmphasisZ;
    /* 0x887 */ u8 mEmphasisHd;
    /* 0x888 */ u8 mEmphasis3D;
    /* 0x889 */ u8 field_0x889;
    /* 0x88A */ u8 mEmphasisC;
    /* 0x88B */ u8 mEmphasisS;
    /* 0x88C */ u8 mEmphasisXY[3];  // X, R, Y
    /* 0x88F */ u8 field_0x88f;
    /* 0x890 */ u8 field_0x890[3];
    /* 0x893 */ u8 mButtonBItem;
    /* 0x894 */ u8 mSelectItemB;
    /* 0x895 */ u8 field_0x895;
    /* 0x896 */ u8 mTouchStatus;
    /* 0x897 */ u8 mDirectUseItem[4];
    /* 0x89B */ u8 mAStatusForce;
    /* 0x89C */ f32 mParentScale;
    /* 0x8A0 */ f32 mParentAlpha;
    /* 0x8A4 */ f32 mButtonsPosX;
    /* 0x8A8 */ f32 mButtonsPosY;
    /* 0x8AC */ f32 mButtonsScale;
    /* 0x8B0 */ f32 field_0x8b0;
    /* 0x8B4 */ f32 mLifeParentAlpha;
    /* 0x8B8 */ f32 mLifeParentHeartAlpha;
    /* 0x8BC */ f32 mHeartBaseAlpha;
    /* 0x8C0 */ f32 mHeartAlpha;
    /* 0x8C4 */ f32 mBigHeartAlpha;
    /* 0x8C8 */ f32 field_0x8c8;
    /* 0x8CC */ f32 mMagicMeterAlpha;
    /* 0x8D0 */ f32 mMagicMeterFrameAlpha;
    /* 0x8D4 */ f32 field_0x8d4;
    /* 0x8D8 */ f32 mLanternMeterAlpha;
    /* 0x8DC */ f32 mLanternMeterFrameAlpha;
    /* 0x8E0 */ f32 field_0x8e0;
    /* 0x8E4 */ f32 mOxygenMeterAlpha;
    /* 0x8E8 */ f32 mOxygenMeterFrameAlpha;
    /* 0x8EC */ f32 field_0x8ec;
    /* 0x8F0 */ f32 field_0x8f0;
    /* 0x8F4 */ f32 field_0x8f4;
    /* 0x8F8 */ f32 mRupeeAlpha;
    /* 0x8FC */ f32 mRupeeFrameAlpha;
    /* 0x900 */ f32 mRupeeCountAlpha;
    /* 0x904 */ f32 field_0x904;
    /* 0x908 */ f32 field_0x908;
    /* 0x90C */ f32 mKeyAlpha;
    /* 0x910 */ f32 mKeyNumAlpha;
    /* 0x914 */ f32 field_0x914;
    /* 0x918 */ f32 mMainHUDButtonsAlpha;
    /* 0x91C */ f32 mButtonDisplayBackAlpha;
    /* 0x920 */ f32 mButtonAAlpha;
    /* 0x924 */ f32 mButtonBAlpha;
    /* 0x928 */ f32 mButtonXAlpha;
    /* 0x92C */ f32 mButtonYAlpha;
    /* 0x930 */ f32 field_0x930;
    /* 0x934 */ f32 field_0x934;
    /* 0x938 */ f32 mItemBBaseAlpha[2];
    /* 0x940 */ f32 mButtonXItemBaseAlpha[2];
    /* 0x948 */ f32 mButtonYItemBaseAlpha[2];
    /* 0x950 */ f32 field_0x950[2];
    /* 0x958 */ f32 mButtonZItemBaseAlpha;
    /* 0x95C */ f32 mButtonBaseAlpha;
    /* 0x960 */ f32 mButtonATextSpacing;
    /* 0x964 */ f32 mButtonCrossAlpha;
    /* 0x968 */ f32 mButtonCrossITEMAlpha;
    /* 0x96C */ f32 mButtonCrossMAPAlpha;
    /* 0x970 */ GXColor mButtonATextColor;
    /* 0x974 */ GXColor mButtonBTextColor;
    /* 0x978 */ GXColor field_0x978;
    /* 0x97C */ GXColor mButtonZTextColor;
    /* 0x980 */ GXColor mButtonXYTextColor;
    /* 0x984 */ u8 field_0x984[2];
};

#endif /* D_METER_D_METER2_DRAW_H */
