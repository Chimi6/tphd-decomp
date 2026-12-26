#ifndef D_D_HD_MAP_H
#define D_D_HD_MAP_H

#include "SSystem/SComponent/c_xyz.h"
#include "d/d_cursor_mng.h"
#include "d/d_menu_map_common.h"
#include "d/d_msg_flow.h"
#include "m_Do/m_Do_graphic.h"

class CPaneMgr;
struct CSTControl;
class J2DOrthoGraph;
class J2DPicture;
class J2DTextBox;
class JKRArchive;
class JKRExpHeap;
class STControl;
class dMap_c;
struct dMenu_DmapMapCtrl_c;
class dMenu_ItemExplain_c;
class dMsgString_c;
class mDoDvdThd_mountArchive_c;

// HD: the maps on the GamePad while the game is played. The class names are the original's, the members ours.

// the picture of the map of a dungeon
class dGamepad_DmapBg_c : public dMenuMapCommon_c {
public:
    dGamepad_DmapBg_c(JKRExpHeap* i_heap, STControl* i_stick, dCsr_mng_c::csr_c* i_csr);
    virtual ~dGamepad_DmapBg_c();

    void deleteExplain();
    void draw();
    void update();
    bool dpdMove(s8 i_floorAll, s8 i_bottomFloor, s8 i_playerFloor, const u8* i_items, u8 i_state);
    void baseScreenInit();
    void mapScreenInit();
    void setFloorMessage();
    void createExplain();
    void mapIconScaleSet(u8 i_isZoom);
    void iconScaleAnmInit(f32 i_start, f32 i_end, u8 i_frame);
    bool iconScaleAnm();

    void setAllTrans(f32 i_x, f32 i_y) {
        mTransX = i_x;
        mTransY = i_y;
    }

    /* 0xCB0 */ JKRExpHeap* mpHeap;
    /* 0xCB4 */ JKRExpHeap* mpTalkHeap;
    /* 0xCB8 */ STControl* mpStick;
    /* 0xCBC */ J2DScreen* mpBaseScreen;
    /* 0xCC0 */ J2DScreen* mpMapScreen;
    /* 0xCC4 */ int field_0xcc4;
    /* 0xCC8 */ J2DScreen* mpFloorScreen;
    /* 0xCCC */ J2DPicture* mpMapPane;
    /* 0xCD0 */ J2DPicture* mpMapPicture;
    /* 0xCD4 */ dMsgString_c* mpString;
    /* 0xCD8 */ CPaneMgr* mpMapSpace;
    /* 0xCDC */ dMenu_ItemExplain_c* mpItemExplain;
    /* 0xCE0 */ mDoDvdThd_mountArchive_c* mpArchiveMount;
    /* 0xCE4 */ JKRArchive* mpArchive;
    /* 0xCE8 */ J2DPicture* mpBackPicture;
    /* 0xCEC */ dCsr_mng_c::csr_c* mpCsr;
    /* 0xCF0 */ dMsgFlow_c mMsgFlow;
    // "spec/spec.dat" of the dungeon
    struct spec_c {
        /* 0x00 */ f32 mPosX;
        /* 0x04 */ f32 mPosZ;
        /* 0x08 */ f32 mScale;
        /* 0x0C */ u8 mAlpha;
        /* 0x0D */ u8 mWhite[3];
        /* 0x10 */ u8 field_0x10;
        /* 0x11 */ u8 mBlack[3];
    };
    /* 0xD3C */ spec_c mSpec;
    /* 0xD50 */ f32 mTransX;
    /* 0xD54 */ f32 mTransY;
    /* 0xD58 */ f32 mMapWidth;
    /* 0xD5C */ f32 mMapHeight;
    /* 0xD60 */ f32 mIconScale;
    /* 0xD64 */ f32 mScaleAnmStart;
    /* 0xD68 */ f32 mScaleAnmEnd;
    /* 0xD6C */ f32 mTouchX;  // from the middle of the map
    /* 0xD70 */ f32 mTouchY;
    /* 0xD74 */ f32 mBackAlpha;
    /* 0xD78 */ f32 mIconPosX;
    /* 0xD7C */ f32 mIconPosY;
    /* 0xD80 */ u8 mIsExplain;
    /* 0xD81 */ u8 mScaleAnmFrame;
    /* 0xD82 */ u8 mScaleAnmTimer;
    /* 0xD83 */ bool mIsTouchLock;  // until the finger is taken away
    /* 0xD84 */ u8 mTouchMap;       // 1: the finger is on the map
    /* 0xD85 */ s8 mTouchFloor;
    /* 0xD86 */ u8 mTouchItem;
    /* 0xD87 */ u8 mTouchZoom;  // 1: larger, 0: smaller
    /* 0xD88 */ s8 mPlayerFloor;
    /* 0xD89 */ u8 field_0xd89;
};

// the map of a dungeon
class dGamepad_Dmap_c {
public:
    dGamepad_Dmap_c(dCsr_mng_c::csr_c* i_csr);
    virtual ~dGamepad_Dmap_c();

    void close();
    void open();
    void move(bool i_isShown);
    void draw();
    dCsr_mng_c::obj_c* getFloorObj();
    dCsr_mng_c::obj_c* getMapObj();
    bool isOpen() const { return mpMapCtrl != NULL; }

    s8 getFloorAll() { return mFloorAll - mBottomFloor + 1; }
    s8 getFloorPos(s8 i_floorNo) { return i_floorNo - mBottomFloor; }
    s8 getCurFloorPos();
    void drawFloorScreenBack(J2DScreen* i_screen, f32 i_transX, f32 i_transY, J2DOrthoGraph* i_graf);
    void drawFloorScreenTop(J2DScreen* i_screen, f32 i_transX, f32 i_transY, J2DOrthoGraph* i_graf);
    void setMapTexture();
    void create();
    void screenInit();
    void iconMoveCalc();
    void getPlayerIconPos(s8 i_floorNo, f32 i_scale);
    void getIconPos(s8 i_floorNo, f32 i_scale);
    void moveItems();
    void mapControl();
    void changeFloor(bool i_isZoomOut);
    void keepCenter();

    void process0_init();
    void process0_move();
    void process1_init();
    void process1_move();
    void process2_init();
    void process2_move();
    void process3_init();
    void process3_move();
    void process4_init();
    void process4_move();
    void process5_init();
    void process5_move();

    static dGamepad_Dmap_c* myclass;

    /* 0x000 */ dMenu_DmapMapCtrl_c* mpMapCtrl;
    /* 0x004 */ dGamepad_DmapBg_c* mpDrawBg;
    /* 0x008 */ int field_0x8;
    /* 0x00C */ CPaneMgr* mpFloorSelect;
    /* 0x010 */ CPaneMgr* mpSelFloor[8];
    /* 0x030 */ CPaneMgr* mpIconLinkPos[8];
    /* 0x050 */ CPaneMgr* mpIconBossPos[8];
    /* 0x070 */ CPaneMgr* mpStayIcon[2];
    /* 0x078 */ CPaneMgr* mpItemPane[3];
    /* 0x084 */ CPaneMgr* mpItemIcon[3];
    /* 0x090 */ mDoDvdThd_mountArchive_c* mpResArchiveMount;
    /* 0x094 */ JKRArchive* mpResArchive;
    /* 0x098 */ JKRExpHeap* mpHeap;
    /* 0x09C */ JKRExpHeap* mpMapHeap;
    /* 0x0A0 */ STControl* mpSelStick;
    /* 0x0A4 */ STControl* mpStick;
    /* 0x0A8 */ CSTControl* mpScrollStick;
    /* 0x0AC */ dCsr_mng_c::csr_c* mpCsr;
    /* 0x0B0 */ void* mpBinData;
    /* 0x0B4 */ f32 mTransX;
    /* 0x0B8 */ f32 mTransY;
    /* 0x0BC */ f32 mFloorTimer[8];
    /* 0x0DC */ f32 mCenterX;
    /* 0x0E0 */ f32 mCenterZ;
    /* 0x0E4 */ f32 mSizeX;
    /* 0x0E8 */ f32 mSizeZ;
    /* 0x0EC */ f32 mDragX;
    /* 0x0F0 */ f32 mDragY;
    /* 0x0F4 */ cXyz mCenter;     // the point the finger moved the map to
    /* 0x100 */ f32 mCenterRate;  // 0: the player is in the middle, 1: mCenter is
    /* 0x104 */ bool mIsCenterMoved;
    /* 0x108 */ cXyz mPlayerPos;  // where the player was when the map was moved
    /* 0x114 */ Vec mStayIconPos[2];
    /* 0x12C */ s8 mCurFloor;
    /* 0x12D */ s8 mPrevFloor;
    /* 0x12E */ s8 mFloorAll;
    /* 0x12F */ s8 mBottomFloor;
    /* 0x130 */ s8 mPlayerFloor;
    /* 0x131 */ s8 mBossFloor;
    /* 0x132 */ u8 mItem[3];
    /* 0x135 */ u8 mItemNo;  // the item that is explained
    /* 0x136 */ u8 mFloorAnmFrame;
    /* 0x137 */ u8 mProcess;
    /* 0x138 */ u8 mExplainStatus;
    /* 0x139 */ u8 mKeyNum;
    /* 0x13A */ u8 mPoeFound;
    /* 0x13B */ u8 mPoeAll;
    /* 0x13C */ u8 mIsZoom;
    /* 0x13D */ u8 field_0x13d;
    /* 0x13E */ u8 mDragState;  // 2: the finger moves the map
    /* 0x13F */ u8 mIsFirstZoom;
    /* 0x140 */ u8 mIsMapTouch;
    /* 0x141 */ u8 mIsZoomMove;
    /* 0x142 */ u8 mIsZoomOut;  // after the floor has changed
};

// the map of the field
class dGamepad_Fmap_c {
public:
    enum {
        LEVEL_MAX = 10,
        SPOT_MAX = 37,
    };

    struct spot_c {
        /* 0x0 */ char mStageName[8];
        /* 0x8 */ u8 mRoomNo;  // 0xFF: every room of the stage
        /* 0x9 */ u8 field_0x9;
        /* 0xA */ u16 mNameNo;
    };

    dGamepad_Fmap_c(dCsr_mng_c::csr_c* i_csr);
    virtual ~dGamepad_Fmap_c();

    void close();
    void open();
    void move(bool i_isShown);
    void draw(bool i_isFrame);
    bool isOpen() const { return mpMap != NULL; }

    void readFieldData();
    void create();
    void moveText();
    int getSpotNo(const char* i_stage, int i_roomNo);

    /* 0x000 */ JKRExpHeap* mpHeap;
    /* 0x004 */ dMsgString_c* mpString;
    /* 0x008 */ dMap_c* mpMap;
    /* 0x00C */ J2DScreen* mpBaseScreen;
    /* 0x010 */ J2DScreen* mpMapScreen;
    /* 0x014 */ J2DPane* mpMapPane;
    /* 0x018 */ J2DPicture* mpMapPicture;
    /* 0x01C */ J2DTextBox* mpLevelText;
    /* 0x020 */ J2DTextBox* mpSpotText;
    /* 0x024 */ mDoGph_gInf_c::csr_c* mpAnmCsr;
    /* 0x028 */ dCsr_mng_c::csr_c* mpCsr;
    /* 0x02C */ dCsr_mng_c::bloObj_c* mpTouchObj;
    // what the texts show now
    /* 0x030 */ u8 mLevel;
    /* 0x031 */ char mStageName[8];
    /* 0x039 */ u8 mRoomNo;
    /* 0x03A */ u8 mPoeFound;
    /* 0x03B */ u8 mPoeAll;
    // moving the map with the finger
    /* 0x03C */ bool mIsDrag;
    /* 0x040 */ f32 mDragX;
    /* 0x044 */ f32 mDragY;
    /* 0x048 */ bool mIsCenterMoved;
    /* 0x04C */ cXyz mPlayerPos;  // where the player was when the map was moved
    /* 0x058 */ cXyz mCenter;
    /* 0x064 */ f32 mCenterRate;  // 0: the player is in the middle, 1: mCenter is
    /* 0x068 */ u16 mWorldNameNo;
    /* 0x06A */ u16 mLevelNameNo[LEVEL_MAX];
    /* 0x07E */ spot_c mSpot[SPOT_MAX];
};

#endif /* D_D_HD_MAP_H */
