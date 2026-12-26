#ifndef D_METER_D_METER2_H
#define D_METER_D_METER2_H

#include "d/d_drawlist.h"
#include "f_op/f_op_msg.h"

class CPaneMgr;
class J2DAnmColor;
class J2DAnmTextureSRTKey;
class J2DAnmTransformKey;
class JKRExpHeap;
class JKRHeap;

class dMeter2Draw_c;
class dMeterMap_c;
class dMeterString_c;
class dMeterButton_c;
class dMeterHaihai_c;

class dMeterSub_c : public dDlst_base_c {
public:
    virtual void draw() {}
    virtual ~dMeterSub_c() {}
    virtual int _create() { return 0; }
    virtual int _execute(u32) { return 0; }
    virtual int _delete() { return 0; }
    virtual bool isDead() { return false; }
};

class dMeter2_c : public msg_class {
public:
    u8 isEmpButtonShown() { return field_0x201; }

    enum {
        /* 0x0 */ X_ITEM,
        /* 0x1 */ X_STATUS,
        /* 0x2 */ R_ITEM,  // HD: new
        /* 0x3 */ R_STATUS,
        /* 0x4 */ Y_ITEM,
        /* 0x5 */ Y_STATUS,
    };

    int _create();
    int _execute();
    int _draw();
    int _delete();
    int emphasisButtonDelete();
    void changeItemButtons();  // HD: new
    void setEmphasisButton(int, u8, u8, bool);  // HD: new
    void setLifeZero();
    void checkStatus();
    void moveLife();
    void moveKantera();
    void moveOxygen();
    void moveLightDrop();
    void moveRupee();
    void moveKey();
    void moveButtonA();
    void moveButtonB();
    void moveButtonTouch();  // HD: new
    void moveButtonR();
    void moveButtonZ();
    void moveButton3D();
    void moveButtonC();
    void moveButtonS();
    void moveButtonXY();
    void moveButtonCross();
    void moveTouchSubMenu();
    void alphaAnimeTouchSubMenu();  // HD: new
    void moveSubContents();
    void move2DContents();
    void checkSubContents();
    void check2DContents();
    void moveBombNum();
    void moveBottleNum();
    void moveArrowNum();
    void movePachinkoNum();
    void alphaAnimeLife();
    void alphaAnimeKantera();
    void alphaAnimeOxygen();
    void alphaAnimeLightDrop();
    void alphaAnimeRupee();
    void alphaAnimeKey();
    void alphaAnimeButton();
    void alphaAnimeButtonCross();
    bool isShowLightDrop();
    void killSubContents(u8);
    u8 isKeyVisible();
    int isArrowEquip();
    int isPachinkoEquip();

    void setNowLifeGauge(s16 life) { mNowLifeGauge = life; }
    void onArrowSoundBit(int bit) { mArrowSound |= (1 << bit); }
    void offArrowSoundBit(int bit) { mArrowSound &= ~(1 << bit); }
    bool isArrowSoundBit(int bit) { return mArrowSound & (1 << bit) ? true : false; }
    void onRupeeSoundBit(int bit) { mRupeeSound |= (1 << bit); }
    void offRupeeSoundBit(int bit) { mRupeeSound &= ~(1 << bit); }
    bool isRupeeSoundBit(int bit) { return mRupeeSound & (1 << bit); }
    dMeter2Draw_c* getMeterDrawPtr() { return mpMeterDraw; }
    bool isTouchAreaReady(int i_area) { return field_0x174[i_area] == 0.0f; }
    s16 getNowLifeGauge() { return mNowLifeGauge; }
    u8 getSubContents() { return mSubContentType; }
    u16 getSubContentsStringType() { return mSubContentsStringType; }
    bool isShowFlag(int i_no) { return field_0x1e6 & (1 << i_no); }
    void onShowFlag(int i_no) { field_0x1e6 |= (1 << i_no); }

    // HD: the item of a slot; the one on B is kept apart
    u8 getSlotItem(int i_slot) {
        return i_slot == SELECT_ITEM_B ? mEquipSword : mItemStatus[i_slot * 2];
    }

private:
    // HD: the offsets are the HD ones; field_0xNN keeps the name (GameCube offset) of the reference
    /* 0x0FC */ JKRExpHeap* mpHeap;
    /* 0x100 */ JKRExpHeap* mpSubHeap;
    /* 0x104 */ JKRHeap* field_0x108;
    /* 0x108 */ dMeter2Draw_c* mpMeterDraw;
    /* 0x10C */ dMeterSub_c* mpSubContents;
    /* 0x110 */ dMeterString_c* mpSubSubContents;
    /* 0x114 */ dMeterButton_c* mpEmpButton;
    /* 0x118 */ dMeterHaihai_c* field_0x11c;  // type is a guess for now
    /* 0x11C */ dMeterMap_c* mpMap;
    /* 0x120 */ u32 mStatus;
    /* 0x124 */ u32 field_0x128;
    /* 0x128 */ int field_0x12c;
    /* 0x12C */ f32 field_0x130;
    /* 0x130 */ f32 mButtonATalkPosX[2];
    /* 0x138 */ f32 mButtonATalkPosY[2];
    /* 0x140 */ f32 field_0x144;
    /* 0x144 */ f32 field_0x148[2];
    /* 0x14C */ f32 field_0x150[2];
    /* 0x154 */ f32 field_0x158;
    /* 0x158 */ f32 field_hd_0x158[2];  // HD: new
    /* 0x160 */ f32 field_hd_0x160;     // HD: new
    /* 0x164 */ f32 field_0x15c;
    /* 0x168 */ f32 field_0x160[5];
    /* 0x17C */ f32 field_0x174[5];
    /* 0x190 */ f32 field_0x188;
    /* 0x194 */ f32 field_0x18c;
    /* 0x198 */ s16 field_0x190;
    /* 0x19A */ s16 mNowLifeGauge;
    /* 0x19C */ s16 mMaxLife;
    /* 0x19E */ s16 mNowMagic;
    /* 0x1A0 */ s16 mMaxMagic;
    /* 0x1A2 */ s16 field_0x19a;
    /* 0x1A4 */ int mNowOil;
    /* 0x1A8 */ int mMaxOil;
    /* 0x1AC */ int mNowOxygen;
    /* 0x1B0 */ int mMaxOxygen;
    /* 0x1B4 */ int field_0x1ac;
    /* 0x1B8 */ s16 mRupeeNum;
    /* 0x1BA */ s16 mKeyNum;
    /* 0x1BC */ s16 field_0x1b4;
    /* 0x1BE */ u16 mSubContentsStringType;
    /* 0x1C0 */ u16 mTouchString[5];
    /* 0x1CA */ u8 mLightDropNum;
    /* 0x1CB */ u8 mNeedLightDropNum;
    /* 0x1CC */ u8 mDoStatus;
    /* 0x1CD */ u8 mAStatus;
    /* 0x1CE */ u8 field_0x1c6;
    /* 0x1CF */ u8 field_hd_0x1cf;  // HD: new
    /* 0x1D0 */ u8 mCollectSmell;
    /* 0x1D1 */ u8 mRStatus;
    /* 0x1D2 */ u8 mHdStatus;  // HD: new
    /* 0x1D3 */ u8 mZStatus;
    /* 0x1D4 */ u8 m3DStatus;
    /* 0x1D5 */ u8 mCStickStatus;
    /* 0x1D6 */ u8 mSButtonStatus;
    /* 0x1D7 */ u8 mNunStatus;
    /* 0x1D8 */ u8 mRemoConStatus;
    /* 0x1D9 */ u8 mNunZStatus;
    /* 0x1DA */ u8 mNunCStatus;
    /* 0x1DB */ u8 mBottleStatus;
    /* 0x1DC */ u8 mItemStatus[8];  // HD: (item, status) for each of the 4 item slots
    /* 0x1E4 */ u8 field_0x1d6[4];
    /* 0x1E8 */ u8 field_0x1d8[4];
    /* 0x1EC */ u8 mArrowNum;
    /* 0x1ED */ u8 mPachinkoNum;
    /* 0x1EE */ u8 mDoSetFlag;
    /* 0x1EF */ u8 mASetFlag;
    /* 0x1F0 */ u8 mRSetFlag;
    /* 0x1F1 */ u8 mItemSetFlag[4];  // HD: one for each item slot (X, R, Y, B)
    /* 0x1F5 */ u8 field_0x1e1;
    /* 0x1F6 */ u8 mEquipSword;  // HD: the item on B
    /* 0x1F7 */ u8 field_0x1e3;
    /* 0x1F8 */ u8 field_0x1e4;
    /* 0x1F9 */ u8 mSubContentType;
    /* 0x1FA */ u8 field_0x1e6;
    /* 0x1FB */ u8 field_0x1e7;
    /* 0x1FC */ u8 field_0x1e8;
    /* 0x1FD */ u8 field_0x1e9;
    /* 0x1FE */ u8 mRupeeSound;
    /* 0x1FF */ u8 mArrowSound;
    /* 0x200 */ u8 field_0x1ec;
    /* 0x201 */ u8 field_0x1ed;
    /* 0x202 */ u8 mLifeCountType;
    /* 0x203 */ u8 mBottleNum[4];
    /* 0x207 */ u8 mBombNum[3];
    /* 0x20A */ u8 mBombMax[3];
    /* 0x20D */ u8 mSelectItemIndex[4];
    /* 0x211 */ u8 mArrowMax;
    /* 0x212 */ u8 mPachinkoMax;
    /* 0x213 */ u8 field_0x1fd;
    /* 0x214 */ u8 field_0x1fe;
    /* 0x215 */ u8 field_0x1ff;
    /* 0x216 */ u8 field_0x200;
    /* 0x217 */ u8 field_0x201;
    /* 0x218 */ u8 field_hd_0x218;  // HD: new
    /* 0x21C */ f32 mLifeGaugePosX;
    /* 0x220 */ f32 mLifeGaugePosY;
    /* 0x224 */ f32 mLifeGaugeScale;
    /* 0x228 */ f32 mHeartScale;
    /* 0x22C */ f32 mLargeHeartScale;
    /* 0x230 */ u8 field_0x218[0x14];
    /* 0x244 */ f32 mLanternMeterScale;
    /* 0x248 */ f32 mLanternMeterPosX;
    /* 0x24C */ f32 mLanternMeterPosY;
    /* 0x250 */ f32 mOxygenMeterScale;
    /* 0x254 */ f32 mOxygenMeterPosX;
    /* 0x258 */ f32 mOxygenMeterPosY;
    /* 0x25C */ u8 field_0x244[0x2];
    /* 0x25E */ s16 field_0x246;
    /* 0x260 */ s16 field_0x248;
    /* 0x262 */ u8 field_0x24a[0x1E];
    /* 0x280 */ f32 mRupeeKeyScale;
    /* 0x284 */ f32 mRupeeKeyPosX;
    /* 0x288 */ f32 mRupeeKeyPosY;
    /* 0x28C */ f32 mRupeeScale;
    /* 0x290 */ f32 mRupeePosX;
    /* 0x294 */ f32 mRupeePosY;
    /* 0x298 */ f32 mRupeeFramePosY;
    /* 0x29C */ f32 mRupeeFrameScale;
    /* 0x2A0 */ f32 mRupeeFramePosX;
    /* 0x2A4 */ f32 mRupeeCountScale;
    /* 0x2A8 */ f32 mRupeeCountPosX;
    /* 0x2AC */ f32 mRupeeCountPosY;
    /* 0x2B0 */ u8 mWalletSize;
    /* 0x2B4 */ f32 mKeyScale;
    /* 0x2B8 */ f32 mKeyPosX;
    /* 0x2BC */ f32 mKeyPosY;
    /* 0x2C0 */ f32 mKeyNumScale;
    /* 0x2C4 */ f32 mKeyNumPosX;
    /* 0x2C8 */ f32 mKeyNumPosY;
    /* 0x2CC */ f32 mButtonAScale;
    /* 0x2D0 */ f32 mButtonAPosX;
    /* 0x2D4 */ f32 mButtonAPosY;
    /* 0x2D8 */ f32 mButtonATextScale;
    /* 0x2DC */ f32 mButtonATextPosX;
    /* 0x2E0 */ f32 mButtonATextPosY;
    /* 0x2E4 */ f32 field_0x2cc;
    /* 0x2E8 */ f32 mButtonBPosX;
    /* 0x2EC */ f32 mButtonBPosY;
    /* 0x2F0 */ f32 field_0x2d8;
    /* 0x2F4 */ f32 field_0x2dc;
    /* 0x2F8 */ f32 field_0x2e0;
    /* 0x2FC */ f32 mButtonATalkScale[2];
    /* 0x304 */ f32 field_0x2ec[2];
    /* 0x30C */ f32 mItemBBaseScale[2];
    /* 0x314 */ f32 mItemBBasePosX[2];
    /* 0x31C */ f32 mItemBBasePosY[2];
    /* 0x324 */ f32 mButtonBFontScale;
    /* 0x328 */ f32 mButtonBFontPosX;
    /* 0x32C */ f32 mButtonBFontPosY;
    /* 0x330 */ f32 field_0x318;
    /* 0x334 */ f32 field_0x31c;
    /* 0x338 */ f32 field_0x320;
    /* 0x33C */ f32 field_0x324;
    /* 0x340 */ f32 field_0x328;
    /* 0x344 */ f32 field_0x32c;
    /* 0x348 */ f32 field_0x330;
    /* 0x34C */ f32 field_0x334;
    /* 0x350 */ f32 field_0x338;
    /* 0x354 */ f32 field_0x33c;
    /* 0x358 */ f32 field_0x340;
    /* 0x35C */ f32 field_0x344;
    /* 0x360 */ f32 field_0x348;
    /* 0x364 */ f32 field_0x34c;
    /* 0x368 */ f32 field_0x350;
    /* 0x36C */ f32 field_0x354;
    /* 0x370 */ f32 field_0x358;
    /* 0x374 */ f32 field_0x35c;
    /* 0x378 */ f32 field_0x360;
    /* 0x37C */ f32 field_0x364;
    /* 0x380 */ f32 field_0x368;
    /* 0x384 */ f32 field_0x36c;
    /* 0x388 */ f32 field_0x370;
    /* 0x38C */ f32 field_0x374;
    /* 0x390 */ f32 field_0x378;
    /* 0x394 */ f32 field_0x37c;
    /* 0x398 */ f32 field_0x380;
    /* 0x39C */ f32 field_0x384;
    /* 0x3A0 */ f32 field_0x388;
    /* 0x3A4 */ f32 field_0x38c;
    /* 0x3A8 */ f32 field_0x390[3];
    /* 0x3B4 */ f32 field_0x39c[2];
    /* 0x3BC */ f32 field_0x3a4[2];
    /* 0x3C4 */ f32 field_0x3ac[2];
    /* 0x3CC */ f32 field_0x3b4[2];
    /* 0x3D4 */ f32 field_0x3bc[2];
    /* 0x3DC */ f32 field_0x3c4[2];
    /* 0x3E4 */ f32 field_0x3cc[2];
    /* 0x3EC */ f32 field_0x3d4[2];
    /* 0x3F4 */ f32 field_0x3dc[2];
    /* 0x3FC */ f32 field_0x3e4;
    /* 0x400 */ f32 field_0x3e8;
    /* 0x404 */ f32 field_0x3ec;
    /* 0x408 */ f32 field_0x3f0;
    /* 0x40C */ f32 field_0x3f4;
    /* 0x410 */ f32 field_0x3f8;
    /* 0x414 */ f32 field_0x3fc;
    /* 0x418 */ f32 field_0x400;
    /* 0x41C */ f32 field_0x404;
    /* 0x420 */ f32 field_0x408;
    /* 0x424 */ f32 field_0x40c;
    /* 0x428 */ f32 field_0x410;
    /* 0x42C */ f32 field_0x414;
    /* 0x430 */ f32 field_0x418;
    /* 0x434 */ f32 field_0x41c;
    /* 0x438 */ f32 mVesselPosX;
    /* 0x43C */ f32 mVesselPosY;
    /* 0x440 */ f32 mVesselScale;
    /* 0x444 */ f32 mVesselAlpha;
    /* 0x448 */ f32 field_0x430;
    /* 0x44C */ u8 field_0x434[0x14];
    /* 0x460 */ f32 mButtonCrossOFFPosX;
    /* 0x464 */ f32 mButtonCrossOFFPosY;
    /* 0x468 */ f32 mButtonCrossScale;
    /* 0x46C */ f32 mButtonCrossONPosX;
    /* 0x470 */ f32 mButtonCrossONPosY;
    /* 0x474 */ f32 mButtonCrossTextScale;
    /* 0x478 */ u8 field_0x460[0x14];
    /* 0x48C */ f32 mTouchAreaAlpha[5];
    /* 0x4A0 */ f32 mTouchAreaPosX[5];
    /* 0x4B4 */ f32 mTouchAreaPosY[5];
    /* 0x4C8 */ u8 field_0x4b0[0xC];
    /* 0x4D4 */ u8 field_0x4bc;
    /* 0x4D5 */ u8 field_0x4bd;
};

#endif /* D_METER_D_METER2_H */
