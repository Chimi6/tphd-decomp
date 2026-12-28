#ifndef D_MENU_D_MENU_COLLECT_H
#define D_MENU_D_MENU_COLLECT_H

#include "d/d_drawlist.h"
#include "d/d_kankyo.h"

class CPaneMgr;
struct CSTControl;
class STControl;
class dMsgString_c;
class dMenu_save_c;
class dMenu_Option_c;
class dMenu_Letter_c;
class dMenu_Fishing_c;
class dMenu_Skill_c;
class dMenu_Insect_c;
class dMenu_Stamp_c;
class J2DPicture;
class dSelect_cursor_c;

class dMenu_Collect2D_c;

// HD: a menu shows a model, the painter leaves the effect and depth buffers out
extern bool g_menu3DModel;

// HD: look of an equipment frame, taken from one pane and given to others
class dMenu_CollectFrame_c {
public:
    dMenu_CollectFrame_c() {}
    dMenu_CollectFrame_c(J2DPicture* i_picture);
    void apply(J2DPicture* i_picture);

    ResTIMG* mpTimg;
    JUtility::TColor mWhite;
    f32 mWidth;
    f32 mHeight;
};

class dMenu_Collect2DTop_c : public dDlst_base_c {
public:
    dMenu_Collect2DTop_c(dMenu_Collect2D_c* param_0) { mpCollect2D = param_0; }
    virtual void draw();
    virtual ~dMenu_Collect2DTop_c() {}

    dMenu_Collect2D_c* mpCollect2D;
};

class dMenu_Collect2D_c : public dDlst_base_c {
public:
    dSelect_cursor_c* getDrawCursor() { return mpDrawCursor; }
    dMenu_Collect2D_c(JKRExpHeap*, STControl*, CSTControl*);
    void _create();
    void _delete();
    void initialize();
    bool isFishIconVisible();
    bool isSkillIconVisible();
    bool isInsectIconVisible();
    u8 isStampIconVisible();
    void screenSet();
    void animationSet();
    void btkAnimeLoop0(J2DAnmTextureSRTKey*);
    void btkAnimeLoop1(J2DAnmColor*);
    void btkAnimeLoop2(J2DAnmTextureSRTKey*);
    bool touchMove();
    void setStampNum(u8);
    void setBackAlpha();
    void cursorMove();
    void cursorPosSet();
    void changeSword();
    void changeShield();
    void changeClothe();
    void setArrowMaxNum(u8);
    void setWalletMaxNum(u16);
    void setSmellType();
    void setHeartPiece();
    void setPohMaxNum(u8);
    void setEquipItemFrameColorSword(int);
    void setEquipItemFrameColorShield(int);
    void setEquipItemFrameColorClothes(int);
    void setHIO(bool);
    u64 getItemTag(int, int, bool);
    void wait_init();
    void wait_proc();
    void save_open_init();
    void save_open_proc();
    void save_move_init();
    void save_move_proc();
    void save_close_init();
    void save_close_proc();
    void option_open_init();
    void option_open_proc();
    void option_move_init();
    void option_move_proc();
    void option_close_init();
    void option_close_proc();
    void letter_open_init();
    void letter_open_proc();
    void letter_move_init();
    void letter_move_proc();
    void letter_close_init();
    void letter_close_proc();
    void fishing_open_init();
    void fishing_open_proc();
    void fishing_move_init();
    void fishing_move_proc();
    void fishing_close_init();
    void fishing_close_proc();
    void stamp_open_init();
    void stamp_open_proc();
    void stamp_move_init();
    void stamp_move_proc();
    void stamp_close_init();
    void stamp_close_proc();
    void skill_open_init();
    void skill_open_proc();
    void skill_move_init();
    void skill_move_proc();
    void skill_close_init();
    void skill_close_proc();
    void insect_open_init();
    void insect_open_proc();
    void insect_move_init();
    void insect_move_proc();
    void insect_close_init();
    void insect_close_proc();
    void _move();
    void _draw();
    void drawTop();
    bool isKeyCheck();
    bool isOutCheck();
    void setAButtonString(u16);
    void setBButtonString(u16);
    void setItemNameString(u8, u8);
    void setItemNameStringNull();

    virtual void draw() { _draw(); }
    virtual ~dMenu_Collect2D_c();

    u8 getCursorX() { return mCursorX; }
    u8 getCursorY() { return mCursorY; }
    CPaneMgr* getpMask() { return mpMaskPm; }
    CPaneMgr* getpLink() { return mpLinkPm; }
    J2DScreen* getIconScreen() { return mpScreenIcon; }
    dMenu_Insect_c* getInsectScreen() { return mpInsectScrn; }
    dMenu_Skill_c* getSkillScreen() { return mpSkillScrn; }
    dMenu_Fishing_c* getFishingScreen() { return mpFishingScrn; }
    dMenu_Letter_c* getLetterScreen() { return mpLetterScrn; }
    dMenu_Option_c* getOptionScreen() { return mpOptionScrn; }
    dMenu_save_c* getSaveScreen() { return mpSaveScrn; }
    J2DPicture* getBlackTex() { return mpBlackTex; }
    u8 getSubWindowOpenCheck() { return mSubWindowOpenCheck; }
    void setSubWindowOpenCheck(u8 i_check) { mSubWindowOpenCheck = i_check; }  // HD: new

private:
    JKRExpHeap* mpHeap;
    JKRExpHeap* mpSubHeap;
    void* field_0xc;
    STControl* mpStick;
    CSTControl* mpCStick;
    J2DScreen* mpScreen;
    J2DScreen* mpScreenIcon;
    dSelect_cursor_c* mpDrawCursor;
    dMsgString_c* mpString;
    u8 field_0x28[4];
    J2DAnmTextureSRTKey* mpAnmKey;
    u8 field_0x30[4];
    f32 field_0x34;
    f32 mFrame;
    f32 field_0x3c;
    u32 mIsWolf;
    f32 field_0x44[2];
    f32 field_0x4c[2];
    f32 mBlueSmokePosX;
    f32 mBlueSmokePosY;
    f32 mBlueSmokeScale;
    f32 mBlueSmokeAlpha;
    f32 mHeartVesselPosX;
    f32 mHeartVesselPosY;
    f32 mHeartVesselScale;
    f32 mHeartPiecePosX;
    f32 mHeartPiecePosY;
    f32 mHeartPieceScale;
    cXyz mLinkGlobalCenterPos;
    dMenu_Collect2DTop_c* mpDraw2DTop;
    J2DPicture* mpBlackTex;
    dMenu_save_c* mpSaveScrn;
    dMenu_Option_c* mpOptionScrn;
    dMenu_Letter_c* mpLetterScrn;
    dMenu_Stamp_c* mpStampScrn;  // HD: new
    dMenu_Fishing_c* mpFishingScrn;
    dMenu_Skill_c* mpSkillScrn;
    dMenu_Insect_c* mpInsectScrn;
    CPaneMgr* mpLinkPm;
    CPaneMgr* mpMaskPm;
    CPaneMgr* mpSelPm[9][5];
    u8 field_0x168[0x8];
    CPaneMgr* mpModelBg;
    CPaneMgr* mpHeartParent;
    CPaneMgr* mpHeartPiece;
    CPaneMgr* mpButtonAB[2];
    CPaneMgr* mpButtonText[2];
    CPaneMgr* mpSaveLight;
    CPaneMgr* mpOptionLight;
    J2DPicture* mpClothesFrame[3];
    J2DPicture* mpShieldFrame[2];
    J2DPicture* mpSwordFrame[2];
    dMenu_CollectFrame_c mFrameOn;
    dMenu_CollectFrame_c mFrameOff;
    u16 mCurrentAString;
    u16 mCurrentBString;
    u16 field_0x180;
    u16 mItemNameString;
    u16 field_0x184[9][6];
    u16 field_0x1d8[9][6];
    u8 mProcess;
    u8 field_0x22d[9][6];
    u8 mCursorX;
    u8 mCursorY;
    u8 field_0x259;
    u8 field_0x25a;
    u8 mSwordCursorX;
    u8 mShieldCursorX;
    u8 mClothesCursorX;
    u8 mEquippedSword;
    u8 mEquippedShield;
    u8 mEquippedClothes;
    u8 mSubWindowOpenCheck;
    u8 mKeyWait;
    u8 mTouchX;
    u8 mTouchY;
};

// HD: how a figure is placed on the screen
struct dMenu_CollectPose_c {
    s16 mAngle;
    f32 mPosZ;
    f32 mOffsetX;
    f32 mOffsetY;
};

class dMenu_Collect3D_c {
public:
    dMenu_Collect3D_c(JKRExpHeap*, dMenu_Collect2D_c*, CSTControl*);
    void _create();
    void _delete();
    void _move(u8, u8);
    void draw();
    void setJ3D(const char*, const char*, const char*);
    void set_mtx();
    void animePlay();
    void animeEntry();
    void createMaskModel();
    void createMirrorModel();
    static u8 getCrystalNum();
    static u8 getMirrorNum();
    static u8 getMaskMdlVisible();
    static void setupItem3D(Mtx);
    static void toItem3Dpos(const dMenu_CollectPose_c*, f32, f32, f32, cXyz*);
    static void calcViewMtx(Mtx);

    virtual ~dMenu_Collect3D_c();

    static void setViewPortOffsetY(f32 i_offset) {
        mViewOffsetY = i_offset;
    }

    static f32 mViewOffsetY;

    static void flipCullMode(J3DModel*);

private:
    JKRExpHeap* mpHeap;
    JKRSolidHeap* mpSolidHeap;
    dMenu_Collect2D_c* mpCollect2D;
    void* field_0xc;
    CSTControl* mpCStick;
    J3DModel* mpModel;
    mDoExt_bckAnm* mpBckAnm;
    mDoExt_brkAnm* mpBrkAnm;
    u32 mIsWolf;
    dKy_tevstr_c mTevStr;
    cXyz mMaskMirrorPos;
    csXyz mMaskMirrorAngle;
    f32 mMaskMirrorOffsetX;
    f32 mMaskMirrorOffsetY;
    f32 mMaskMirrorScale;
    f32 mMaskMirrorAnmFrameBrk;
    f32 mMaskMirrorAnmFrameBck;
    s16 mLinkAngle;
};

class dHdDialog_c;

class dMenu_Collect_c {
public:
    dMenu_Collect_c(JKRExpHeap*, STControl*, CSTControl*);
    void _create();
    void _delete();
    void _move();
    void draw();

    virtual ~dMenu_Collect_c();

    u8 getSubWindowOpenCheck() { return mpCollect2D->getSubWindowOpenCheck(); }
    bool isKeyCheck();
    bool isOutCheck();
    void moveReader(bool i_canOpen);  // HD: new

    // HD: the sounds while hearts or arrows are filled up, one for each heart and for two arrows; the names are ours
    void setHeartSe(int i_life) {
        mArrowSe = 0;
        mHeartSe = (i_life + 3) / 4;
    }
    void setArrowSe(int i_num) {
        mHeartSe = 0;
        mArrowSe = (i_num + 1) / 2;
    }
    dMenu_Collect2D_c* getCollect2D() { return mpCollect2D; }

private:
    dMenu_Collect2D_c* mpCollect2D;
    dMenu_Collect3D_c* mpCollect3D;
    dHdDialog_c* mpDialog;  // HD: the reader of the figures (amiibo)
    bool mDialogCheck;
    int mWait;     // HD: until the next sound
    int mHeartSe;  // HD: sounds still to come
    int mArrowSe;
};

bool dMenu_Collect_isNoFigure();   // HD: a figure cannot be read where the player is
int dMenu_Collect_getLosFloor();  // HD: of the Cave of Shadows

#endif /* D_MENU_D_MENU_COLLECT_H */
