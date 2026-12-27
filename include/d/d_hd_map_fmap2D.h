#ifndef D_D_HD_MAP_FMAP2D_H
#define D_D_HD_MAP_FMAP2D_H

#include "JSystem/JUtility/TColor.h"
#include "d/d_map_path_fmap.h"
#include "d/d_menu_fmap_map.h"
#include "d/d_menu_map_common.h"
#include "d/d_meter_haihai.h"
#include "d/d_pane_class.h"

class STControl;

// HD: the field map on the GamePad. The members have the names of dMenu_Fmap2DBack_c.
class dGamepad_Fmap2DBack_c : public dMenuMapCommon_c {
public:
    dGamepad_Fmap2DBack_c();

    void calcAllMapPos();
    f32 calcAllMapScaleRate();
    void calcAllMapPos2DFirst(f32, f32, f32*, f32*);
    void calcAllMapPos2D(f32, f32, f32*, f32*, f32, f32, f32);
    void calcAllMapPos2D(f32, f32, f32*, f32*);
    void calcAllMapPosWorld(f32, f32, f32*, f32*);
    void deleteSpotPane();
    void allmap_move2(STControl*);
    int isShowRegion(int);
    f32 getMapAreaGlobalPosX();
    f32 getMapAreaGlobalPosY();
    f32 getMapAreaGlobalCenterPosX();
    f32 getMapAreaGlobalCenterPosY();
    f32 getMapAreaSizeX();
    f32 getMapAreaSizeY();
    f32 getMapScissorAreaLX();
    f32 getMapScissorAreaLY();
    f32 getMapScissorAreaSizeX();
    f32 getMapScissorAreaSizeRealX();
    f32 getMapScissorAreaCenterPosX();
    f32 getMapScissorAreaCenterPosY();
    f32 getMapScissorAreaSizeY();
    f32 getMapScissorAreaSizeRealY();
    void calcRenderingPos();
    void calcRenderingScale();
    f32 getPathScale(f32);
    f32 getAllMapZoomRate();
    void regionTextureDraw();
    void stageTextureDraw();
    void worldGridDraw();
    void regionGridDraw();
    void worldOriginDraw();
    void scrollAreaDraw();
    void regionOriginDraw();
    void stageOriginDraw();
    void calcBlink();
    void btkAnimeLoop(f32);
    void setBaseBackAlpha(u8);
    void regionMapMove(STControl*);
    void stageMapMove(STControl*, u8, bool);
    void drawDebugStageArea();
    void drawDebugRegionArea();

    virtual void draw();
    virtual ~dGamepad_Fmap2DBack_c();

    void setDebugData(dMenu_FmapMap_c* fmap_map, dMenu_Fmap_region_data_c* region_data,
                      int param_2) {
        mpFmapMap = fmap_map;
        mpRegionData = region_data;
        field_0x1244 = param_2;
    }

    void setAllTrans(f32 i_transX, f32 i_transZ) {
        mTransX = i_transX;
        mTransZ = i_transZ;
    }

    void setStageTransForceXZ(f32 param_0, f32 param_1) {
        mStageTransX = param_0;
        mStageTransZ = param_1;
    }

    void setStageInfo(u8 i_spotNum, dMenu_FmapMap_c* i_fmapMap) {
        mSpotNum = i_spotNum;
        mpMenuFmapMap = i_fmapMap;
    }

    void setWorldPosMinMax(f32 i_minX, f32 i_minZ, f32 i_maxX, f32 i_maxZ) {
        mWorldMinX = i_minX;
        mWorldMinZ = i_minZ;
        mWorldMaxX = i_maxX;
        mWorldMaxZ = i_maxZ;
    }

    void setStageOriginXZ(int i_stageNo, f32 i_originX, f32 i_originZ) {
        mStageOriginX[i_stageNo] = i_originX;
        mStageOriginZ[i_stageNo] = i_originZ;
    }

    void setStageOriginPathXZ(int i_stageNo, f32 i_originX, f32 i_originZ) {
        mStageOriginPathX[i_stageNo] = i_originX;
        mStageOriginPathZ[i_stageNo] = i_originZ;
    }

    void setStageData(Stage_c* i_stageData, u8 i_dataNum) {
        mpStages = i_stageData;
        mStageDataNum = i_dataNum;
    }

    void setRegionTextureReadNum(int i_region, u8 i_num) {
        mRegionTextureReadNum[i_region] = i_num;
    }

    f32 getArrowPos2DX() { return mArrowPos2DX; }
    f32 getArrowPos2DY() { return mArrowPos2DY; }
    f32 getRenderingPosX() { return mRenderingPosX; }
    f32 getRenderingPosZ() { return mRenderingPosZ; }
    f32 getStageTransX() { return mStageTransX; }
    f32 getStageTransZ() { return mStageTransZ; }
    f32 getRenderingScale() { return mRenderingScale; }
    f32 getMapZoomRate() { return mMapZoomRate; }
    u8 getRegionCursor() { return mRegionCursor; }
    u8 getSpotCursor() { return mSpotCursor; }
    u8 getSelectRegion() { return mSelectRegion; }
    bool getAllPathShowFlag() { return mAllPathShowFlag; }
    f32 getRegionOriginX(int i_region) { return mRegionOriginX[i_region]; }
    f32 getRegionOriginZ(int i_region) { return mRegionOriginZ[i_region]; }

    void setArrowAlpha(f32 i_alpha) { mArrowAlpha = i_alpha; }
    void setSpotTextureFadeAlpha(f32 i_alpha) { mSpotTextureFadeAlpha = i_alpha; }
    void setRegionCursor(u8 i_value) { mRegionCursor = i_value; }
    void setMapDrawFlag(bool i_flag) { mMapDrawFlag = i_flag; }
    void resetDrug() { field_0x1238 = 0; }

    void offArrowDrawFlag() { mArrowDrawFlag = false; }
    void onArrowDrawFlag() { mArrowDrawFlag = true; }
    bool isArrowDrawFlag() { return mArrowDrawFlag; }
    
    void onShowRegionFlag(int region_bit) { mRegionFlag |= (u8)(1 << region_bit); }
    BOOL isShowRegionFlag(int region_bit) { return mRegionFlag & (u8)(1 << region_bit) ? TRUE : FALSE; }

    void mapBlink() {}

    f32 getMirrorPosX(f32 param_0, f32 param_1);

    // Unknown name
    struct RegionTexData {
        /* 0x00 */ float mMinX;
        /* 0x04 */ float mMinZ;
        /* 0x08 */ float mMaxX;
        /* 0x0C */ float mMaxZ;
        /* 0x10 */ float mScale;
    };

    J2DScreen* mpBackScreen;
    J2DScreen* mpBaseScreen;
    CPaneMgrAlphaMorf* mpBaseRoot;
    CPaneMgr* mpMapArea;
    CPaneMgr* mpMapBlack;
    J2DPicture* mpBackTex;
    J2DPicture* mpAreaTex[8];
    J2DPicture* mpSpotTexture;
    dMenu_FmapMap_c* mpMenuFmapMap;
    dMeterHaihai_c* mpMeterHaihai;
    J2DAnmTextureSRTKey* mpBaseAnm;
    RegionTexData mRegionTexData[8];
    Stage_c* mpStages;
    float mRegionScrollMinX[8];
    float mRegionScrollMinZ[8];
    float mRegionScrollMaxX[8];
    float mRegionScrollMaxZ[8];
    float mRegionScrollMapMinX[8];
    float mRegionScrollMapMinY[8];
    float mRegionScrollMapMaxX[8];
    float mRegionScrollMapMaxY[8];
    float mRegionMinMapX[8];
    float mRegionMinMapY[8];
    float mRegionMapSizeX[8];
    float mRegionMapSizeY[8];
    float field_0xf0c[8];
    float field_0xf2c[8];
    float field_0xf4c[8];
    float field_0xf6c[8];
    float mRenderingPosX;
    float mRenderingPosZ;
    float mRenderingScale;
    float field_0xf98;
    float mZoom;
    float mMapZoomRate;
    float field_0xfa4;
    float field_0xfa8;
    float mAnmFrame;
    float field_0xfb0;
    float field_0xfb4;
    float field_0xfb8;
    float mTransX;
    float mTransZ;
    float mAlphaRate;
    float mStageTransX;
    float mStageTransZ;
    float field_0xfd0;
    float field_0xfd4;
    float field_0xfd8;
    float field_0xfdc;
    float mTexMinX;
    float mTexMinZ;
    float mTexMaxX;
    float mTexMaxZ;
    float mAllMapScaleRate;
    float mWorldMinX;
    float mWorldMinZ;
    float mWorldMaxX;
    float mWorldMaxZ;
    float mRegionOriginX[8];
    float mRegionOriginZ[8];
    float mStageOriginX[20];
    float mStageOriginZ[20];
    float mStageOriginPathX[20];
    float mStageOriginPathZ[20];
    float field_0x1184;
    float field_0x1188;
    float mArrowPos3DX;
    float mArrowPos3DZ;
    float mArrowPos2DX;
    float mArrowPos2DY;
    float control_xpos;
    float control_ypos;
    float field_0x11a4;
    float field_0x11a8;
    float field_0x11ac;
    float field_0x11b0;
    float field_0x11b4;
    float field_0x11b8;
    float field_0x11bc;
    float field_0x11c0;
    float field_0x11c4;
    float field_0x11c8;
    float field_0x11cc;
    float field_0x11d0;
    float mArrowAlpha;
    float mSpotTextureFadeAlpha;
    float field_0x11dc;
    float mBackAlpha;
    float field_0x11e8;
    float field_0x11ec;
    JUtility::TColor mSelectedRegionBlack;
    JUtility::TColor mSelectedRegionWhite;
    JUtility::TColor mUnselectedRegionBlack;
    JUtility::TColor mUnselectedRegionWhite;
    JUtility::TColor mUnreachedRegionBlack;
    JUtility::TColor mUnreachedRegionWhite;
    JUtility::TColor field_0x1208;
    JUtility::TColor field_0x120c;
    float field_0x1210;
    float field_0x1214;
    s16 field_0x1218;
    s16 field_0x121a;
    u8 mRegionTextureReadNum[8];
    u8 mSpotNum;
    u8 mStageDataNum;
    u8 mSelectRegion;
    u8 mRegionCursor;
    u8 field_0x1228;
    u8 mSpotCursor;
    u8 field_0x122a;
    u8 field_0x122b;
    u8 mRegionFlag;
    u8 field_0x122d;
    bool field_0x122e;
    bool mAllPathShowFlag;
    u8 field_0x1230[8];
    u8 field_0x1238;
    bool mMapDrawFlag;
    bool mArrowDrawFlag;
    u8 field_0x123b;
    dMenu_FmapMap_c* mpFmapMap;
    dMenu_Fmap_region_data_c* mpRegionData;
    s32 field_0x1244;
};  // Size: 0x1254

class CPaneMgrAlpha;
class J2DAnmTextureSRTKey;
class JKRExpHeap;
class dMsgScrnExplain_c;

// HD: the title and the name of the place over the field map of the GamePad. The members have the
// names of dMenu_Fmap2DTop_c, but it is no entry of a draw list.
class dGamepad_Fmap2DTop_c {
public:
    dGamepad_Fmap2DTop_c(JKRExpHeap*);
    void _execute();
    void setTitleNameString(u32);
    void setAreaNameString(u32);
    void setPoeCountString(int);
    void deleteExplain();
    void spotAnimeLoop(J2DAnmTextureSRTKey*, f32);
    void setSpotAlpha(u8);
    bool checkPlayerWarpAccept();
    bool checkWarpAcceptRegion(int);
    bool checkWarpAcceptRegion4();
    bool checkWarpAcceptCannon();
    void setHIO(bool);

    virtual ~dGamepad_Fmap2DTop_c();
    virtual void draw();

private:
    /* 0x00 */ JKRExpHeap* mpHeap;
    /* 0x04 */ J2DScreen* mpTitleScreen;
    /* 0x08 */ CPaneMgrAlphaMorf* mpTitleRoot;
    /* 0x0C */ J2DAnmTextureSRTKey* mpTitleAnm;
    /* 0x10 */ u8 field_0x10[4];
    /* 0x14 */ CPaneMgrAlpha* mpArrowLAlpha[2];
    /* 0x1C */ CPaneMgrAlpha* mpArrowRAlpha[2];
    /* 0x24 */ u8 field_0x24[8];
    /* 0x2C */ CPaneMgr* mpNamePane;
    /* 0x30 */ CPaneMgr* mpSubPane;
    /* 0x34 */ CPaneMgr* mpAnalogStick;
    /* 0x38 */ CPaneMgr* mpDpad;
    /* 0x3C */ u8 field_0x3c[8];
    /* 0x44 */ dMsgScrnExplain_c* mpScrnExplain;
    /* 0x48 */ void* mpPortalBin;
    /* 0x4C */ f32 mAnmFrame;
    /* 0x50 */ f32 mTransX;
    /* 0x54 */ f32 mTransY;
    /* 0x58 */ f32 mAlphaRate;
    /* 0x5C */ f32 mTitlePosX;
    /* 0x60 */ f32 mTitlePosY;
    /* 0x64 */ f32 mTitleScale;
    /* 0x68 */ f32 mSubTitlePosX;
    /* 0x6C */ f32 mSubTitlePosY;
    /* 0x70 */ f32 mSubTitleScale;
    /* 0x74 */ f32 mAreaMovementPosX;
    /* 0x78 */ f32 mAreaMovementPosY;
    /* 0x7C */ f32 mAreaMovementScale;
    /* 0x80 */ f32 mClosingPosX;
    /* 0x84 */ f32 mClosingPosY;
    /* 0x88 */ f32 mClosingScale;
};  // Size: 0x90

#endif /* D_D_HD_MAP_FMAP2D_H */
