/**
 * d_hd_map_fmap2D.cpp
 * HD: the map screen of the field on the GamePad: like the one of the TV, without a stick
 */

#include "d/d_input_action.h"
#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_map_fmap2D.h"
#include "JSystem/J2DGraph/J2DAnmLoader.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/JUtility/JUTTexture.h"
#include "d/actor/d_a_npc.h"
#include "d/actor/d_a_player.h"
#include "d/d_com_inf_game.h"
#include "d/d_cursor_mng.h"
#include "d/d_hd_screen.h"
#include "d/d_menu_fmap.h"
#include "d/d_meter2_info.h"
#include "d/d_meter_HIO.h"
#include "d/d_msg_scrn_explain.h"
#include "m_Do/m_Do_graphic.h"
#include <cmath>
#include <cstdio>
#include <cstring>

// HD: the interface entry whose textures follow the touch cursor of the maps
static dInputAction_c l_mapCursor;

// HD: what the handle leads to: the state of the touch cursor and its place on the screen
struct dHdUiEntry_c {
    enum {
        FLAG_ACTIVE = 1,
        FLAG_SINGLE = 2,
        FLAG_ARRAY = 4,
    };

    /* 0x00 */ u8 field_0x00[0x8];
    /* 0x08 */ u8 mFlags;
    /* 0x09 */ u8 mIndex;
    /* 0x0A */ u8 mHasValue;
    /* 0x0B */ u8 field_0x0b[0xD];
    /* 0x18 */ f32* mpValue;

    const f32* getValue() const;
};

// HD: the value that entries without one of their own give
const f32* dHd_getNullValue();
extern const f32 dHd_zeroValue[];

// HD: souls of a region that are found, and all of them
void dHd_getPoeCount(int i_region, int* o_found, int* o_all);

const f32* dHdUiEntry_c::getValue() const {
    if (mHasValue & 1) {
        if (mpValue != NULL) {
            if (mFlags & FLAG_SINGLE) {
                return mpValue;
            }
            if (mFlags & FLAG_ARRAY) {
                return mpValue + mIndex;
            }
        }
        return dHd_getNullValue();
    }
    return dHd_zeroValue;
}

static dHdUiEntry_c* getMapCursor() {
    return reinterpret_cast<dHdUiEntry_c*>(l_mapCursor.get());
}

static bool isMapCursorActive() {
    return (getMapCursor()->mFlags & dHdUiEntry_c::FLAG_ACTIVE) != 0;
}

f32 dGamepad_Fmap2DBack_c::getAllMapZoomRate() {
    return 1.0f;
}

f32 dGamepad_Fmap2DBack_c::getMapScissorAreaSizeX() {
    f32 scale = mpMapArea->getScaleX();
    J2DPane* pane;
    for (pane = mpMapArea->getPanePtr()->getParentPane(); pane != NULL;
         pane = pane->getParentPane())
    {
        scale *= pane->getScaleX();
    }

    return scale * mpMapArea->getSizeX();
}

f32 dGamepad_Fmap2DBack_c::getMapScissorAreaSizeRealX() {
    return getMapScissorAreaSizeX() * mDoGph_gInf_c::getScale();
}

f32 dGamepad_Fmap2DBack_c::getMapScissorAreaSizeY() {
    f32 scale = mpMapArea->getScaleY();
    J2DPane* pane;
    for (pane = mpMapArea->getPanePtr()->getParentPane(); pane != NULL;
         pane = pane->getParentPane())
    {
        scale *= pane->getScaleY();
    }

    return scale * mpMapArea->getSizeY();
}

f32 dGamepad_Fmap2DBack_c::getMapScissorAreaSizeRealY() {
    return getMapScissorAreaSizeY();
}

f32 dGamepad_Fmap2DBack_c::getMapScissorAreaLX() {
    Mtx mtx;
    Vec vec = mpMapArea->getGlobalVtx(mpMapArea->getPanePtr(), &mtx, 0, true, 0);
    return vec.x;
}

f32 dGamepad_Fmap2DBack_c::getMapScissorAreaLY() {
    Mtx mtx;
    Vec vec = mpMapArea->getGlobalVtx(mpMapArea->getPanePtr(), &mtx, 0, true, 0);
    return vec.y;
}

dGamepad_Fmap2DBack_c::dGamepad_Fmap2DBack_c() {
    if (l_mapCursor.mState == NULL) {
        l_mapCursor = dInputAction_c("LEGACY_cursor");
    }

    dMeter2Info_setMapDrugFlag(0);

    for (int i = 0; i < 8; i++) {
        mpAreaTex[i] = NULL;
        mRegionMinMapX[i] = 0.0;
        mRegionMinMapY[i] = 0.0;
        mRegionMapSizeX[i] = 0.0;
        mRegionMapSizeY[i] = 0.0;
        field_0xf0c[i] = 0.0;
        field_0xf2c[i] = 0.0;
        field_0xf4c[i] = 0.0;
        field_0xf6c[i] = 0.0;
        mRegionOriginX[i] = 0.0;
        mRegionOriginZ[i] = 0.0;
        mRegionTexData[i].mMinX = 0.0;
        mRegionTexData[i].mMinZ = 0.0;
        mRegionTexData[i].mMaxX = 0.0;
        mRegionTexData[i].mMaxZ = 0.0;
        mRegionTexData[i].mScale = 0.0;
        mRegionTextureReadNum[i] = 0xff;
        field_0x1230[i] = 0xff;
        mRegionScrollMinX[i] = 0.0;
        mRegionScrollMinZ[i] = 0.0;
        mRegionScrollMaxX[i] = 0.0;
        mRegionScrollMaxZ[i] = 0.0;
        mRegionScrollMapMinX[i] = 0.0;
        mRegionScrollMapMinY[i] = 0.0;
        mRegionScrollMapMaxX[i] = 0.0;
        mRegionScrollMapMaxY[i] = 0.0;
    }

    for (int i = 0; i < 20; i++) {
        mStageOriginX[i] = 0.0;
        mStageOriginZ[i] = 0.0;
        mStageOriginPathX[i] = 0.0;
        mStageOriginPathZ[i] = 0.0;
    }

    mpStages = NULL;
    mTexMinX = 0.0;
    mTexMinZ = 0.0;
    mTexMaxX = 0.0;
    mTexMaxZ = 0.0;
    mAllMapScaleRate = 0.0;
    mWorldMinX = 0.0;
    mWorldMinZ = 0.0;
    mWorldMaxX = 0.0;
    mWorldMaxZ = 0.0;
    field_0x1184 = 0.0;
    field_0x1188 = 0.0;
    mRenderingPosX = 0.0;
    mRenderingPosZ = 0.0;
    mRenderingScale = 1.0;
    field_0xf98 = 1.0;
    mMapZoomRate = 0.0;
    mZoom = getAllMapZoomRate();
    field_0xfa4 = 1.0;
    field_0xfa8 = 0.0;
    mpBackTex = NULL;
    mpSpotTexture = NULL;
    mTransX = 0.0;
    mTransZ = 0.0;
    mAlphaRate = 0.0;
    mpMenuFmapMap = NULL;
    mpMeterHaihai = NULL;
    field_0x122d = 0;
    field_0x122e = false;
    mSpotNum = 0;
    mStageDataNum = 0;
    mStageTransX = 0.0;
    mStageTransZ = 0.0;
    field_0xfd0 = 0.0;
    field_0xfd4 = 0.0;
    field_0xfd8 = 0.0;
    field_0xfdc = 0.0;
    control_xpos = 0.0;
    control_ypos = 0.0;
    field_0x11b4 = 0.0;
    field_0x11b8 = 0.0;
    field_0x11bc = 0.0;
    field_0x11c0 = 0.0;
    field_0x11c4 = 0.0;
    field_0x11c8 = 0.0;
    field_0x11cc = 0.0;
    field_0x11d0 = 0.0;
    mRegionFlag = 0;
    mMapDrawFlag = false;
    field_0x1238 = 0;
    field_0x1218 = 0;
    field_0x121a = 0;
    mSelectRegion = 0xff;
    mRegionCursor = 0;
    field_0x1228 = 0;
    mSpotCursor = 0;
    field_0x122a = 0;
    field_0x122b = 1;
    field_0xfb0 = 0.0;
    field_0xfb4 = 0.0;
    field_0xfb8 = 1.0;
    mArrowPos3DX = mArrowPos3DZ = mArrowAlpha = 0.0;
    field_0x11a4 = field_0x11a8 = 0.0;
    field_0x11ac = field_0x11b0 = 0.0;
    mArrowPos2DX = mArrowPos2DY = 0.0;
    mSpotTextureFadeAlpha = 0.0;
    field_0x11dc = 0.0;
    mBackAlpha = 0.0;
    field_0x11e8 = 0.0;
    field_0x11ec = 0.0;

    mSelectedRegionBlack.set(0, 0, 0, 0);
    mSelectedRegionWhite.set(255, 255, 255, 255);
    mUnselectedRegionBlack.set(0, 0, 0, 0);
    mUnselectedRegionWhite.set(255, 255, 255, 255);
    mUnreachedRegionBlack.set(0, 0, 0, 0);
    mUnreachedRegionWhite.set(0, 0, 0, 255);
    field_0x1208.set(0, 0, 0, 0);
    field_0x120c.set(0, 0, 0, 255);

    field_0x1210 = 1.0;
    field_0x1214 = 1.0;
    mArrowDrawFlag = true;
    
    mAllPathShowFlag = false;

    initiate(dComIfGp_getPadFmapResArchive());

    mpBackScreen = new J2DScreen();
    mpBackScreen->setPriority("zelda_map_screen_stone_base.blo", 0x20000,
                                        dComIfGp_getPadFmapResArchive());
    dPaneClass_showNullPane(mpBackScreen);

    mpBaseScreen = new J2DScreen();
    mpBaseScreen->setPriority("zelda_map_screen_base.blo", 0x20000,
                                   dComIfGp_getPadFmapResArchive());
    dPaneClass_showNullPane(mpBaseScreen);

    void* r = JKRGetNameResource("zelda_map_screen_base.btk", dComIfGp_getPadFmapResArchive());
    mpBaseAnm = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(r);
    mpBaseAnm->searchUpdateMaterialID(mpBaseScreen);

    mAnmFrame = 0.0;

    mpBaseRoot = new CPaneMgrAlphaMorf(mpBaseScreen, 'ROOT', 2, NULL);
    mpMapArea = new CPaneMgr(mpBaseScreen, MULTI_CHAR('center_n'), 0, NULL);
    mpMapBlack = new CPaneMgr(mpBaseScreen, MULTI_CHAR('map_blak'), 0, NULL);
    mpMeterHaihai = new dMeterHaihai_c(1);
    ResTIMG* backTexResource =
        (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti");
    mpBackTex = new J2DPicture(backTexResource);
    mpBackTex->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0, 0, 0, 255));
    mpBackTex->setAlpha(0);

    dMeter2Info_set2DWidth(getMapScissorAreaSizeX());
    dMeter2Info_set2DHeight(getMapScissorAreaSizeY());
    dMeter2Info_set2DPosH(getMapScissorAreaLX());
    dMeter2Info_set2DPosV(getMapScissorAreaLY());
    setDebugData(NULL, NULL, 0);
}

void dGamepad_Fmap2DBack_c::deleteSpotPane() {
    if (mpSpotTexture != NULL) {
        delete mpSpotTexture;
        mpSpotTexture = NULL;
    }
}

dGamepad_Fmap2DBack_c::~dGamepad_Fmap2DBack_c() {
    delete mpBackScreen;
    mpBackScreen = NULL;

    delete mpBaseScreen;
    mpBaseScreen = NULL;

    delete mpBaseAnm;
    mpBaseAnm = NULL;

    delete mpBaseRoot;
    mpBaseRoot = NULL;

    delete mpMapArea;
    mpMapArea = NULL;

    delete mpMapBlack;
    mpMapBlack = NULL;

    delete mpMeterHaihai;
    mpMeterHaihai = NULL;

    delete mpBackTex;
    mpBackTex = NULL;

    for (int i = 0; i < 8; i++) {
        if (mpAreaTex[i] != NULL) {
            delete mpAreaTex[i];
            mpAreaTex[i] = NULL;
        }
    }

    deleteSpotPane();
    dMeter2Info_setMapDrugFlag(0);
}

void dGamepad_Fmap2DBack_c::calcBlink() {
    f32 t;
    int i;
    if (mMapZoomRate <= 1.0f) {
        t = mMapZoomRate;
        i = 0;
    } else {
        t = mMapZoomRate - 1.0f;
        i = 1;
    }

    mSelectedRegionBlack.r = g_fmapHIO.mMapBlink[i].mSelectedRegion.mBlack.r
                        + t * (g_fmapHIO.mMapBlink[i + 1].mSelectedRegion.mBlack.r
                                - g_fmapHIO.mMapBlink[i].mSelectedRegion.mBlack.r);
    mSelectedRegionBlack.g = g_fmapHIO.mMapBlink[i].mSelectedRegion.mBlack.g
                        + t * (g_fmapHIO.mMapBlink[i + 1].mSelectedRegion.mBlack.g
                                - g_fmapHIO.mMapBlink[i].mSelectedRegion.mBlack.g);
    mSelectedRegionBlack.b = g_fmapHIO.mMapBlink[i].mSelectedRegion.mBlack.b
                        + t * (g_fmapHIO.mMapBlink[i + 1].mSelectedRegion.mBlack.b
                                - g_fmapHIO.mMapBlink[i].mSelectedRegion.mBlack.b);
    mSelectedRegionBlack.a = g_fmapHIO.mMapBlink[i].mSelectedRegion.mBlack.a
                        + t * (g_fmapHIO.mMapBlink[i + 1].mSelectedRegion.mBlack.a
                                - g_fmapHIO.mMapBlink[i].mSelectedRegion.mBlack.a);
    mSelectedRegionWhite.r = g_fmapHIO.mMapBlink[i].mSelectedRegion.mWhite.r
                        + t * (g_fmapHIO.mMapBlink[i + 1].mSelectedRegion.mWhite.r
                                - g_fmapHIO.mMapBlink[i].mSelectedRegion.mWhite.r);
    mSelectedRegionWhite.g = g_fmapHIO.mMapBlink[i].mSelectedRegion.mWhite.g
                        + t * (g_fmapHIO.mMapBlink[i + 1].mSelectedRegion.mWhite.g
                                - g_fmapHIO.mMapBlink[i].mSelectedRegion.mWhite.g);
    mSelectedRegionWhite.b = g_fmapHIO.mMapBlink[i].mSelectedRegion.mWhite.b
                        + t * (g_fmapHIO.mMapBlink[i + 1].mSelectedRegion.mWhite.b
                                - g_fmapHIO.mMapBlink[i].mSelectedRegion.mWhite.b);
    mSelectedRegionWhite.a = g_fmapHIO.mMapBlink[i].mSelectedRegion.mWhite.a
                        + t * (g_fmapHIO.mMapBlink[i + 1].mSelectedRegion.mWhite.a
                                - g_fmapHIO.mMapBlink[i].mSelectedRegion.mWhite.a);
    mUnselectedRegionBlack.r = g_fmapHIO.mMapBlink[i].mUnselectedRegion.mBlack.r
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnselectedRegion.mBlack.r
                                - g_fmapHIO.mMapBlink[i].mUnselectedRegion.mBlack.r);
    mUnselectedRegionBlack.g = g_fmapHIO.mMapBlink[i].mUnselectedRegion.mBlack.g
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnselectedRegion.mBlack.g
                                - g_fmapHIO.mMapBlink[i].mUnselectedRegion.mBlack.g);
    mUnselectedRegionBlack.b = g_fmapHIO.mMapBlink[i].mUnselectedRegion.mBlack.b
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnselectedRegion.mBlack.b
                                - g_fmapHIO.mMapBlink[i].mUnselectedRegion.mBlack.b);
    mUnselectedRegionBlack.a = g_fmapHIO.mMapBlink[i].mUnselectedRegion.mBlack.a
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnselectedRegion.mBlack.a
                                - g_fmapHIO.mMapBlink[i].mUnselectedRegion.mBlack.a);
    mUnselectedRegionWhite.r = g_fmapHIO.mMapBlink[i].mUnselectedRegion.mWhite.r
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnselectedRegion.mWhite.r
                                - g_fmapHIO.mMapBlink[i].mUnselectedRegion.mWhite.r);
    mUnselectedRegionWhite.g = g_fmapHIO.mMapBlink[i].mUnselectedRegion.mWhite.g
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnselectedRegion.mWhite.g
                                - g_fmapHIO.mMapBlink[i].mUnselectedRegion.mWhite.g);
    mUnselectedRegionWhite.b = g_fmapHIO.mMapBlink[i].mUnselectedRegion.mWhite.b
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnselectedRegion.mWhite.b
                                - g_fmapHIO.mMapBlink[i].mUnselectedRegion.mWhite.b);
    mUnselectedRegionWhite.a = g_fmapHIO.mMapBlink[i].mUnselectedRegion.mWhite.a
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnselectedRegion.mWhite.a
                                - g_fmapHIO.mMapBlink[i].mUnselectedRegion.mWhite.a);
    mUnreachedRegionBlack.r = g_fmapHIO.mMapBlink[i].mUnreachedRegionBlack.r
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnreachedRegionBlack.r
                                - g_fmapHIO.mMapBlink[i].mUnreachedRegionBlack.r);
    mUnreachedRegionBlack.g = g_fmapHIO.mMapBlink[i].mUnreachedRegionBlack.g
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnreachedRegionBlack.g
                                - g_fmapHIO.mMapBlink[i].mUnreachedRegionBlack.g);
    mUnreachedRegionBlack.b = g_fmapHIO.mMapBlink[i].mUnreachedRegionBlack.b
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnreachedRegionBlack.b
                                - g_fmapHIO.mMapBlink[i].mUnreachedRegionBlack.b);
    mUnreachedRegionBlack.a = g_fmapHIO.mMapBlink[i].mUnreachedRegionBlack.a
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnreachedRegionBlack.a
                                - g_fmapHIO.mMapBlink[i].mUnreachedRegionBlack.a);
    mUnreachedRegionWhite.r = g_fmapHIO.mMapBlink[i].mUnreachedRegionWhite.r
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnreachedRegionWhite.r
                                - g_fmapHIO.mMapBlink[i].mUnreachedRegionWhite.r);
    mUnreachedRegionWhite.g = g_fmapHIO.mMapBlink[i].mUnreachedRegionWhite.g
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnreachedRegionWhite.g
                                - g_fmapHIO.mMapBlink[i].mUnreachedRegionWhite.g);
    mUnreachedRegionWhite.b = g_fmapHIO.mMapBlink[i].mUnreachedRegionWhite.b
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnreachedRegionWhite.b
                                - g_fmapHIO.mMapBlink[i].mUnreachedRegionWhite.b);
    mUnreachedRegionWhite.a = g_fmapHIO.mMapBlink[i].mUnreachedRegionWhite.a
                        + t * (g_fmapHIO.mMapBlink[i + 1].mUnreachedRegionWhite.a
                                - g_fmapHIO.mMapBlink[i].mUnreachedRegionWhite.a);
    field_0x1208.r = g_fmapHIO.mMapBlink[i].field_0x20.r
                        + t * (g_fmapHIO.mMapBlink[i + 1].field_0x20.r
                                - g_fmapHIO.mMapBlink[i].field_0x20.r);
    field_0x1208.g = g_fmapHIO.mMapBlink[i].field_0x20.g
                        + t * (g_fmapHIO.mMapBlink[i + 1].field_0x20.g
                                - g_fmapHIO.mMapBlink[i].field_0x20.g);
    field_0x1208.b = g_fmapHIO.mMapBlink[i].field_0x20.b
                        + t * (g_fmapHIO.mMapBlink[i + 1].field_0x20.b
                                - g_fmapHIO.mMapBlink[i].field_0x20.b);
    field_0x1208.a = g_fmapHIO.mMapBlink[i].field_0x20.a
                        + t * (g_fmapHIO.mMapBlink[i + 1].field_0x20.a
                                - g_fmapHIO.mMapBlink[i].field_0x20.a);
    field_0x120c.r = g_fmapHIO.mMapBlink[i].field_0x24.r
                        + t * (g_fmapHIO.mMapBlink[i + 1].field_0x24.r
                                - g_fmapHIO.mMapBlink[i].field_0x24.r);
    field_0x120c.g = g_fmapHIO.mMapBlink[i].field_0x24.g
                        + t * (g_fmapHIO.mMapBlink[i + 1].field_0x24.g
                                - g_fmapHIO.mMapBlink[i].field_0x24.g);
    field_0x120c.b = g_fmapHIO.mMapBlink[i].field_0x24.b
                        + t * (g_fmapHIO.mMapBlink[i + 1].field_0x24.b
                                - g_fmapHIO.mMapBlink[i].field_0x24.b);
    field_0x120c.a = g_fmapHIO.mMapBlink[i].field_0x24.a
                        + t * (g_fmapHIO.mMapBlink[i + 1].field_0x24.a
                                - g_fmapHIO.mMapBlink[i].field_0x24.a);

    f32 selected_max, selected_min, unselected_max, unselected_min;
    f32 tmp_selected_min = g_fmapHIO.mMapBlink[i].mSelectedRegion.mMin / 255.0f;
    f32 tmp_selected_max = g_fmapHIO.mMapBlink[i].mSelectedRegion.mMax / 255.0f;
    f32 tmp_unselected_min = g_fmapHIO.mMapBlink[i].mUnselectedRegion.mMin / 255.0f;
    f32 tmp_unselected_max = g_fmapHIO.mMapBlink[i].mUnselectedRegion.mMax / 255.0f;
                            
    f32 sp20 = g_fmapHIO.mMapBlink[i + 1].mSelectedRegion.mMin / 255.0f;
    f32 sp1C = g_fmapHIO.mMapBlink[i + 1].mSelectedRegion.mMax / 255.0f;
    f32 sp18 = g_fmapHIO.mMapBlink[i + 1].mUnselectedRegion.mMin / 255.0f;
    f32 sp14 = g_fmapHIO.mMapBlink[i + 1].mUnselectedRegion.mMax / 255.0f;

    selected_max = tmp_selected_max + t * (sp1C - tmp_selected_max);
    selected_min = tmp_selected_min + t * (sp20 - tmp_selected_min);

    s16 selected_blink_speed = g_fmapHIO.mMapBlink[i].mSelectedRegion.mBlinkSpeed +
                               t * (g_fmapHIO.mMapBlink[i + 1].mSelectedRegion.mBlinkSpeed -
                                    g_fmapHIO.mMapBlink[i].mSelectedRegion.mBlinkSpeed);

    unselected_max = tmp_unselected_max + t * (sp14 - tmp_unselected_max);
    unselected_min = tmp_unselected_min + t * (sp18 - tmp_unselected_min);

    s16 unselected_blink_speed = g_fmapHIO.mMapBlink[i].mUnselectedRegion.mBlinkSpeed +
                                 t * (g_fmapHIO.mMapBlink[i + 1].mUnselectedRegion.mBlinkSpeed -
                                      g_fmapHIO.mMapBlink[i].mUnselectedRegion.mBlinkSpeed);

    field_0x1218++;
    if (field_0x1218 >= selected_blink_speed) {
        field_0x1218 = 0;
    }

    field_0x121a++;
    if (field_0x121a >= unselected_blink_speed) {
        field_0x121a = 0;
    }

    f32 t_selected = 0.0f;
    f32 t_unselected = 0.0f;

    if (selected_blink_speed > 0.0f) {
        if (field_0x1218 < selected_blink_speed * 0.5f) {
            t_selected = field_0x1218 / (selected_blink_speed * 0.5f);
        } else {
            t_selected = (selected_blink_speed - field_0x1218) / (selected_blink_speed * 0.5f);
        }
    }

    if (unselected_blink_speed > 0.0f) {
        if (field_0x121a < unselected_blink_speed * 0.5f) {
            t_unselected = field_0x121a / (unselected_blink_speed * 0.5f);
        } else {
            t_unselected = (unselected_blink_speed - field_0x121a) / (unselected_blink_speed * 0.5f);
        }
    }

    field_0x1210 = selected_min + t_selected * (selected_max - selected_min);
    field_0x1214 = unselected_min + t_unselected * (unselected_max - unselected_min);
}

f32 dGamepad_Fmap2DBack_c::getMirrorPosX(f32 param_0, f32 param_1) {
    return field_0x11dc * 2.0f - (param_0 + param_1) - param_1;
}

void dGamepad_Fmap2DBack_c::drawDebugRegionArea() {
    if (mZoom != getAllMapZoomRate()) {
    }

    JUtility::TColor colors[7] = {
        JUtility::TColor(255, 255, 0, 50),
        JUtility::TColor(255, 0, 255, 50),
        JUtility::TColor(0, 255, 255, 50),
        JUtility::TColor(255, 0, 0, 50),
        JUtility::TColor(0, 255, 0, 50),
        JUtility::TColor(0, 0, 255, 50),
        JUtility::TColor(255, 255, 255, 50),
    };

    for (int i = 0; i < getMapScissorAreaSizeRealX(); i += g_fmapHIO.mRangeCheckInterval + 1) {
        for (int j = 0; j < getMapScissorAreaSizeRealY(); j += g_fmapHIO.mRangeCheckInterval + 1) {
            u8 u = 0;
            for (int k = 7; k >= 0; k--) {
                int region = field_0x1230[k];
                if (region == 0xff || region == 7) continue;
                f32 pos_x = i + getMapScissorAreaLX();
                f32 pos_y = j + getMapScissorAreaLY();
                u = dMeter2Info_getPixel(
                    pos_x, pos_y, mRegionMinMapX[region] + field_0xf0c[region] + mTransX,
                    mRegionMinMapY[region] + field_0xf2c[region] + mTransZ,
                    mRegionMapSizeX[region] * mZoom, mRegionMapSizeY[region] * mZoom,
                    mpAreaTex[region]->getTexture(0)->getTexInfo());
                if (u) {
                    if (!g_mapNotMirrored) {
                        pos_x = getMirrorPosX(pos_x - 3.0f, 3.0f);
                    }
                    J2DFillBox(pos_x - 3.0f, pos_y - 3.0f, 6.0f, 6.0f, colors[region]);
                    break;
                }
            }
        }
    }
}

void dGamepad_Fmap2DBack_c::calcAllMapPosWorld(f32 param_0, f32 param_1, f32* outX, f32* outZ) {
    f32 sumX = mRegionTexData[mRegionCursor].mMinX + mRegionTexData[mRegionCursor].mMaxX;
    f32 sumY = mRegionTexData[mRegionCursor].mMinZ + mRegionTexData[mRegionCursor].mMaxZ;
    f32 tmp3 = (mRegionMinMapX[mRegionCursor] + field_0xf0c[mRegionCursor]) +
               mRegionMapSizeX[mRegionCursor] * mZoom * 0.5f;
    f32 tmp4 = (mRegionMinMapY[mRegionCursor] + field_0xf2c[mRegionCursor]) +
               mRegionMapSizeY[mRegionCursor] * mZoom * 0.5f;
    f32 tmp3_ = param_0 - tmp3;
    f32 tmp4_ = param_1 - tmp4;
    f32 tmp5 = field_0xf98 / getMapScissorAreaSizeRealY();
    f32 offsX = tmp3_ * tmp5;
    f32 offsY = tmp4_ * tmp5;

    *outX = sumX * 0.5f + offsX;
    *outZ = sumY * 0.5f + offsY;
}

f32 dGamepad_Fmap2DBack_c::getMapScissorAreaCenterPosX() {
    return getMapScissorAreaLX() + (getMapScissorAreaSizeRealX() / 2.0f);
}

f32 dGamepad_Fmap2DBack_c::getMapScissorAreaCenterPosY() {
    return getMapScissorAreaLY() + (getMapScissorAreaSizeRealY() / 2.0f);
}

f32 dGamepad_Fmap2DBack_c::getMapAreaSizeX() {
    return g_fmapHIO.mMapScale;
}

f32 dGamepad_Fmap2DBack_c::getMapAreaSizeY() {
    return g_fmapHIO.mMapScale;
}

f32 dGamepad_Fmap2DBack_c::getPathScale(f32 i_zoom) {
    JUT_ASSERT(2204, i_zoom != 0.0f);

    f32 xScale = (mTexMaxX - mTexMinX) / getMapAreaSizeX();
    f32 yScale = (mTexMaxZ - mTexMinZ) / getMapAreaSizeY();

    f32 scale = xScale;
    if (xScale < yScale) {
        scale = yScale;
    }

    return (scale * getMapScissorAreaSizeRealY()) / i_zoom;
}

void dGamepad_Fmap2DBack_c::calcAllMapPos2D(f32 param_0, f32 param_1, f32* outX, f32* outZ,
                                         f32 param_4, f32 param_5, f32 i_zoom) {
    f32 unusedX = (mTexMaxX - mTexMinX) / getMapAreaSizeX();
    f32 unusedY = (mTexMaxZ - mTexMinZ) / getMapAreaSizeY();
    f32 unusedMax = unusedX;
    if (unusedX < unusedY) {
        unusedMax = unusedY;
    }
    f32 regionMidX = (mRegionTexData[mRegionCursor].mMinX + mRegionTexData[mRegionCursor].mMaxX) * 0.5f;
    f32 regionMidY = (mRegionTexData[mRegionCursor].mMinZ + mRegionTexData[mRegionCursor].mMaxZ) * 0.5f;
    f32 f25 = mRegionMinMapX[mRegionCursor] + param_4 + (mRegionMapSizeX[mRegionCursor] * i_zoom) * 0.5f;
    f32 f24 = mRegionMinMapY[mRegionCursor] + param_5 + (mRegionMapSizeY[mRegionCursor] * i_zoom) * 0.5f;

    f32 scale = getPathScale(i_zoom) / getMapScissorAreaSizeRealY();
    f32 offsX = (param_0 - regionMidX) / scale;
    f32 offsY = (param_1 - regionMidY) / scale;
    *outX = offsX + f25;
    *outZ = offsY + f24;
}

void dGamepad_Fmap2DBack_c::calcAllMapPos2D(f32 param_0, f32 param_1, f32* o_posX, f32* o_posY) {
    calcAllMapPos2D(param_0, param_1, o_posX, o_posY, field_0xf0c[mRegionCursor],
                    field_0xf2c[mRegionCursor], mZoom);
}

int dGamepad_Fmap2DBack_c::isShowRegion(int param_0) {
    if (param_0 == 7) {
        return 1;
    }

    if (g_fmapHIO.mAllRegionsUnlocked) {
        if (isShowRegionFlag(param_0)) {
            return 1;
        }
    } else {
        if (g_fmapHIO.mDebugRegionBits[param_0] && isShowRegionFlag(param_0)) {
            return 1;
        }
        if (param_0 == 6) {
            if (isShowRegionFlag(3) && dComIfGs_isRegionBit(4)) {
                return 1;
            }
            if (dComIfGp_getNowLevel() == 4) {
                return 1;
            }
            return 0;
        }
        if (isShowRegionFlag(param_0) && dComIfGs_isRegionBit(param_0 + 1)) {
            return 1;
        }
        if (param_0 + 1 == dComIfGp_getNowLevel()) {
            return 1;
        }
    }

    return 0;
}

void dGamepad_Fmap2DBack_c::regionTextureDraw() {
    f32 local_84, local_88;
    f32 dVar14 = 0.0f;
    f32 dVar13 = 0.0f;
    calcAllMapPosWorld(getMapScissorAreaCenterPosX(), getMapScissorAreaCenterPosY(), &local_84,
                       &local_88);

    f32 local_8c, local_90;
    calcAllMapPos2D(local_84 + mStageTransX, local_88 + mStageTransZ, &local_8c, &local_90);

    dVar14 = getMapScissorAreaCenterPosX() - local_8c;
    dVar13 = getMapScissorAreaCenterPosY() - local_90;

    s32 uVar9 = mRegionCursor;

    s32 local_94;
    if (mMapZoomRate == 0.0f) {
        local_94 = mSelectRegion;
    } else {
        local_94 = mRegionCursor;
    }

    if (g_fmapHIO.mDrawBackground == false) {
        return;
    }

    for (int iVar8 = 0; iVar8 < 8; iVar8++) {
        s32 uVar10 = field_0x1230[iVar8];
        if (uVar10 != 0xff && mpAreaTex[uVar10] != NULL) {
            f32 fVar3;
            if (isShowRegion(uVar10)) {
                if (uVar10 != local_94) {
                    mpAreaTex[uVar10]->setBlackWhite(mUnselectedRegionBlack, mUnselectedRegionWhite);
                    fVar3 = field_0x1214;

                } else {
                    mpAreaTex[uVar10]->setBlackWhite(mSelectedRegionBlack, mSelectedRegionWhite);
                    fVar3 = field_0x1210;
                }
            } else {
                mpAreaTex[uVar10]->setBlackWhite(mUnreachedRegionBlack, mUnreachedRegionWhite);
                fVar3 = 0.5f;
            }

            mpAreaTex[uVar10]->setAlpha(mAlphaRate * 255.0f * fVar3 * field_0xfa4);

            if (uVar10 != uVar9) {
                bool b = false;
                f32 v = mTransX + (dVar14 + (mRegionMinMapX[uVar10] + field_0xf0c[uVar10]));
                if (!g_mapNotMirrored) {
                    v = getMirrorPosX(v, (mZoom * mRegionMapSizeX[uVar10]) * 0.5f);
                    b = true;
                }
                mpAreaTex[uVar10]->draw(
                    v, mTransZ + (dVar13 + (mRegionMinMapY[uVar10] + field_0xf2c[uVar10])),
                    mRegionMapSizeX[uVar10] * mZoom, mRegionMapSizeY[uVar10] * mZoom, b, false,
                    false);
            } else {
                bool b = false;
                f32 v = mTransX + (dVar14 + (mRegionMinMapX[uVar9] + field_0xf0c[uVar9]));
                if (!g_mapNotMirrored) {
                    v = getMirrorPosX(v, (mZoom * mRegionMapSizeX[uVar10]) * 0.5f);
                    b = true;
                }
                mpAreaTex[uVar9]->draw(
                    v, mTransZ + (dVar13 + (mRegionMinMapY[uVar9] + field_0xf2c[uVar9])),
                    mRegionMapSizeX[uVar9] * mZoom, mRegionMapSizeY[uVar9] * mZoom, b, false,
                    false);
            }
        }
    }
}

void dGamepad_Fmap2DBack_c::drawDebugStageArea() {
    JUtility::TColor colors[6] = {
        JUtility::TColor(255, 255, 0, 50),
        JUtility::TColor(255, 0, 255, 50),
        JUtility::TColor(0, 255, 255, 50),
        JUtility::TColor(255, 0, 0, 50),
        JUtility::TColor(0, 255, 0, 50),
        JUtility::TColor(0, 0, 255, 50),
    };

    if (mpFmapMap && mpRegionData) {
        for (int i = 0; i < mDoGph_gInf_c::getWidthF(); i += g_fmapHIO.mRangeCheckInterval + 1) {
            for (int j = 0; j < mDoGph_gInf_c::getHeightF(); j += g_fmapHIO.mRangeCheckInterval + 1)
            {
                int stage_no;
                mpFmapMap->getPointStagePathInnerNo(mpRegionData,
                                                    i - mDoGph_gInf_c::getWidthF() / 2.0f,
                                                    j - mDoGph_gInf_c::getHeightF() / 2.0f,
                                                    field_0x1244, &stage_no, NULL);
                if (stage_no >= 0) {
                    f32 v = i + mDoGph_gInf_c::getMinXF();
                    f32 v2 = j;
                    if (!g_mapNotMirrored) {
                        v = getMirrorPosX(v - 3.0f, 3.0f);
                    }
                    J2DFillBox(v - 3.0f, v2 - 3.0f, 6.0f, 6.0f, colors[stage_no % 6]);
                }
            }
        }
    }
}

void dGamepad_Fmap2DBack_c::regionGridDraw() {
    f32 local_74, local_78;

    f32 xPos, yPos;
    f32 dVar9 = mRegionOriginX[mRegionCursor] - mStageTransX;
    f32 dVar8 = mRegionOriginZ[mRegionCursor] - mStageTransZ;
    calcAllMapPos2D(dVar9, dVar8, &local_74, &local_78);
    if (!g_mapNotMirrored) {
        local_74 = getMirrorPosX(local_74, 0.0f);
    }

    J2DDrawLine(local_74, mDoGph_gInf_c::getMinYF(), local_74,
                mDoGph_gInf_c::getMinYF() + mDoGph_gInf_c::getHeightF(),
                JUtility::TColor(180, 0, 0, 255), 6);

    xPos = dVar9 - g_fmapHIO.mRegionGridWidth;
    while (true) {
        calcAllMapPos2D(xPos, dVar8, &local_74, &local_78);
        if (local_74 >= getMapScissorAreaLX()) {
            if (!g_mapNotMirrored) {
                local_74 = getMirrorPosX(local_74, 0.0f);
            }
            J2DDrawLine(local_74, mDoGph_gInf_c::getMinYF(), local_74,
                        mDoGph_gInf_c::getMinYF() + mDoGph_gInf_c::getHeightF(),
                        JUtility::TColor(180, 0, 0, 255), 6);
            xPos -= g_fmapHIO.mRegionGridWidth;
        } else {
            break;
        }
    }

    xPos = dVar9 + g_fmapHIO.mRegionGridWidth;
    while (true) {
        calcAllMapPos2D(xPos, dVar8, &local_74, &local_78);
        if (local_74 <= getMapScissorAreaLX() + getMapScissorAreaSizeRealX()) {
            if (!g_mapNotMirrored) {
                local_74 = getMirrorPosX(local_74, 0.0f);
            }
            J2DDrawLine(local_74, mDoGph_gInf_c::getMinYF(), local_74,
                        mDoGph_gInf_c::getMinYF() + mDoGph_gInf_c::getHeightF(),
                        JUtility::TColor(180, 0, 0, 255), 6);
            xPos += g_fmapHIO.mRegionGridWidth;
        } else {
            break;
        }
    }

    J2DDrawLine(mDoGph_gInf_c::getMinXF(), local_78,
                mDoGph_gInf_c::getMinXF() + mDoGph_gInf_c::getWidthF(), local_78,
                JUtility::TColor(180, 0, 0, 255), 6);

    yPos = dVar8 - g_fmapHIO.mRegionGridWidth;
    while (true) {
        calcAllMapPos2D(dVar9, yPos, &local_74, &local_78);
        if (local_78 >= getMapScissorAreaLY()) {
            J2DDrawLine(mDoGph_gInf_c::getMinXF(), local_78,
                        mDoGph_gInf_c::getMinXF() + mDoGph_gInf_c::getWidthF(), local_78,
                        JUtility::TColor(180, 0, 0, 255), 6);
            yPos -= g_fmapHIO.mRegionGridWidth;
        } else {
            break;
        }
    }

    yPos = dVar8 + g_fmapHIO.mRegionGridWidth;
    while (true) {
        calcAllMapPos2D(dVar9, yPos, &local_74, &local_78);
        if (local_78 <= getMapScissorAreaLY() + getMapScissorAreaSizeRealY()) {
            J2DDrawLine(mDoGph_gInf_c::getMinXF(), local_78,
                        mDoGph_gInf_c::getMinXF() + mDoGph_gInf_c::getWidthF(), local_78,
                        JUtility::TColor(180, 0, 0, 255), 6);
            yPos += g_fmapHIO.mRegionGridWidth;
        } else {
            break;
        }
    }
}

void dGamepad_Fmap2DBack_c::stageTextureDraw() {
    if (mAllPathShowFlag) {
        mpSpotTexture->setAlpha(mAlphaRate * 255.0f * mSpotTextureFadeAlpha);
    } else {
        mpSpotTexture->setAlpha(mAlphaRate * 255.0f * field_0xfa8 * mSpotTextureFadeAlpha);
    }

    JUTTexture* texture = mpSpotTexture->getTexture(0);
    f32 pos_x = (f32)floor((getMapScissorAreaLX() + 100.0f) * (854.0f / 808.0f)) *
                    (808.0f / 854.0f) - 100.0f;
    f32 pos_y = (f32)floor(getMapScissorAreaLY() * (480.0f / 448.0f)) *
                (448.0f / 480.0f);
    mpSpotTexture->draw(pos_x, pos_y, texture->getWidth() * (808.0f / 854.0f),
                        texture->getHeight() * (448.0f / 480.0f), false, false, false);
}

void dGamepad_Fmap2DBack_c::stageOriginDraw() {
    if (!mpStages) {
        return;
    }

    dMenuMapCommon_c::Stage_c::data* stage_data = mpStages->mData;

    for (int i = 0; i < mStageDataNum; i++) {
        if (mRegionCursor + 1 == stage_data[i].mRegionNo) {
            f32 center_x, center_y;
            f32 v1 = mRegionOriginX[mRegionCursor] + stage_data[i].mOffsetX - mStageTransX;
            f32 v2 = mRegionOriginZ[mRegionCursor] + stage_data[i].mOffsetZ - mStageTransZ;
            calcAllMapPos2D(v1, v2, &center_x, &center_y);
            if (!g_mapNotMirrored) {
                center_x = getMirrorPosX(center_x - 3.0f, 3.0f);
            }
            J2DFillBox(center_x - 3.0f, center_y - 3.0f, 6.0f, 6.0f,
                       JUtility::TColor(0, 0, 255, 255));
        }
    }
}

void dGamepad_Fmap2DBack_c::regionOriginDraw() {
    for (int i = 0; i < 8; i++) {
        if (!mpAreaTex[i]) {
            continue;
        }

        f32 center_x, center_y;
        calcAllMapPos2D(mRegionOriginX[i] - mStageTransX, mRegionOriginZ[i] - mStageTransZ,
                        &center_x, &center_y);
        if (!g_mapNotMirrored) {
            center_x = getMirrorPosX(center_x - 3.0f, 3.0f);
        }
        J2DFillBox(center_x - 3.0f, center_y - 3.0f, 6.0f, 6.0f, JUtility::TColor(255, 0, 0, 255));
    }
}

void dGamepad_Fmap2DBack_c::worldGridDraw() {
    f32 local_74, local_78;

    f32 xPos, yPos;
    f32 dVar9 = -mStageTransX;
    f32 dVar8 = -mStageTransZ;
    calcAllMapPos2D(dVar9, dVar8, &local_74, &local_78);
    if (!g_mapNotMirrored) {
        local_74 = getMirrorPosX(local_74, 0.0f);
    }

    J2DDrawLine(local_74, mDoGph_gInf_c::getMinYF(), local_74,
                mDoGph_gInf_c::getMinYF() + mDoGph_gInf_c::getHeightF(),
                JUtility::TColor(255, 255, 255, 255), 6);

    xPos = dVar9 - g_fmapHIO.mWorldGridWidth;
    while (true) {
        calcAllMapPos2D(xPos, dVar8, &local_74, &local_78);
        if (local_74 >= getMapScissorAreaLX()) {
            if (!g_mapNotMirrored) {
                local_74 = getMirrorPosX(local_74, 0.0f);
            }
            J2DDrawLine(local_74, mDoGph_gInf_c::getMinYF(), local_74,
                        mDoGph_gInf_c::getMinYF() + mDoGph_gInf_c::getHeightF(),
                        JUtility::TColor(255, 255, 255, 255), 6);
            xPos -= g_fmapHIO.mWorldGridWidth;
        } else {
            break;
        }
    }

    xPos = dVar9 + g_fmapHIO.mWorldGridWidth;
    while (true) {
        calcAllMapPos2D(xPos, dVar8, &local_74, &local_78);
        if (local_74 <= getMapScissorAreaLX() + getMapScissorAreaSizeRealX()) {
            if (!g_mapNotMirrored) {
                local_74 = getMirrorPosX(local_74, 0.0f);
            }
            J2DDrawLine(local_74, mDoGph_gInf_c::getMinYF(), local_74,
                        mDoGph_gInf_c::getMinYF() + mDoGph_gInf_c::getHeightF(),
                        JUtility::TColor(255, 255, 255, 255), 6);
            xPos += g_fmapHIO.mWorldGridWidth;
        } else {
            break;
        }
    }

    J2DDrawLine(mDoGph_gInf_c::getMinXF(), local_78,
                mDoGph_gInf_c::getMinXF() + mDoGph_gInf_c::getWidthF(), local_78,
                JUtility::TColor(255, 255, 255, 255), 6);

    yPos = dVar8 - g_fmapHIO.mWorldGridWidth;
    while (true) {
        calcAllMapPos2D(dVar9, yPos, &local_74, &local_78);
        if (local_78 >= getMapScissorAreaLY()) {
            J2DDrawLine(mDoGph_gInf_c::getMinXF(), local_78,
                        mDoGph_gInf_c::getMinXF() + mDoGph_gInf_c::getWidthF(), local_78,
                        JUtility::TColor(255, 255, 255, 255), 6);
            yPos -= g_fmapHIO.mWorldGridWidth;
        } else {
            break;
        }
    }

    yPos = dVar8 + g_fmapHIO.mWorldGridWidth;
    while (true) {
        calcAllMapPos2D(dVar9, yPos, &local_74, &local_78);
        if (local_78 <= getMapScissorAreaLY() + getMapScissorAreaSizeRealY()) {
            J2DDrawLine(mDoGph_gInf_c::getMinXF(), local_78,
                        mDoGph_gInf_c::getMinXF() + mDoGph_gInf_c::getWidthF(), local_78,
                        JUtility::TColor(255, 255, 255, 255), 6);
            yPos += g_fmapHIO.mWorldGridWidth;
        } else {
            break;
        }
    }
}

void dGamepad_Fmap2DBack_c::worldOriginDraw() {
    f32 local_44, local_48;
    calcAllMapPos2D(-mStageTransX, -mStageTransZ, &local_44, &local_48);
    if (!g_mapNotMirrored) {
        local_44 = getMirrorPosX(local_44, 0.0f);
    }

    J2DDrawLine(mDoGph_gInf_c::getMinXF(), local_48 - local_44 + mDoGph_gInf_c::getMinXF(),
                mDoGph_gInf_c::getMinXF() + mDoGph_gInf_c::getWidthF(),
                local_48 - local_44 + (mDoGph_gInf_c::getMinXF() + mDoGph_gInf_c::getWidthF()),
                JUtility::TColor(0, 255, 0, 255), 6);
    
    J2DDrawLine(mDoGph_gInf_c::getMinXF(), local_48 + local_44 + -mDoGph_gInf_c::getMinXF(),
                mDoGph_gInf_c::getMinXF() + mDoGph_gInf_c::getWidthF(),
                local_48 + local_44 + -(mDoGph_gInf_c::getMinXF() + mDoGph_gInf_c::getWidthF()),
                JUtility::TColor(0, 255, 0, 255), 6);
}

void dGamepad_Fmap2DBack_c::scrollAreaDraw() {
    for (int i = 0; i < 8; i++) {
        if (mMapZoomRate != 0.0f && i != mRegionCursor) {
            continue;
        }

        f32 x_min, z_min, x_max, z_max;
        if (g_fmapHIO.mScrollRangeDebugON) {
            x_min = g_fmapHIO.mRegionScrollRangeMinX[i];
            z_min = g_fmapHIO.mRegionScrollRangeMinZ[i];
            x_max = g_fmapHIO.mRegionScrollRangeMaxX[i];
            z_max = g_fmapHIO.mRegionScrollRangeMaxZ[i];
        } else {
            x_min = mRegionScrollMinX[i];
            z_min = mRegionScrollMinZ[i];
            x_max = mRegionScrollMaxX[i];
            z_max = mRegionScrollMaxZ[i];
        }

        f32 local_4c, local_50, local_54, local_58;
        calcAllMapPos2D(x_min - mStageTransX, z_min - mStageTransZ, &local_4c, &local_50);
        calcAllMapPos2D(x_max - mStageTransX, z_max - mStageTransZ, &local_54, &local_58);

        if (!g_mapNotMirrored) {
            local_4c = getMirrorPosX(local_4c, 0.0f);
            local_54 = getMirrorPosX(local_54, 0.0f);
        }

        J2DDrawLine(local_4c, local_50, local_4c, local_58,
                    JUtility::TColor(255, 255, 255, 255), 6);
        J2DDrawLine(local_54, local_50, local_54, local_58,
                    JUtility::TColor(255, 255, 255, 255), 6);
        J2DDrawLine(local_4c, local_50, local_54, local_50,
                    JUtility::TColor(255, 255, 255, 255), 6);
        J2DDrawLine(local_4c, local_58, local_54, local_58,
                    JUtility::TColor(255, 255, 255, 255), 6);
    }
}

f32 dGamepad_Fmap2DBack_c::getMapAreaGlobalPosX() {
    return g_fmapHIO.mMapTopLeftPosX;
}

f32 dGamepad_Fmap2DBack_c::getMapAreaGlobalPosY() {
    return g_fmapHIO.mMapTopLeftPosY;
}

f32 dGamepad_Fmap2DBack_c::getMapAreaGlobalCenterPosX() {
    return getMapAreaGlobalPosX() + (getMapAreaSizeX() / 2.0f);
}

f32 dGamepad_Fmap2DBack_c::getMapAreaGlobalCenterPosY() {
    return getMapAreaGlobalPosY() + (getMapAreaSizeY() / 2.0f);
}

void dGamepad_Fmap2DBack_c::draw() {
    calcBlink();

    J2DGrafContext* grafPort = dComIfGp_getCurrentGrafPort();

    grafPort->setup2D();

    u32 scissorLeft, scissorTop, scissorWidth, scissorHeight;
    GXGetScissor(&scissorLeft, &scissorTop, &scissorWidth, &scissorHeight);

    grafPort->scissor(mTransX, 0.0f, FB_WIDTH, FB_HEIGHT);
    grafPort->setScissor();

    mpBackTex->setBlackWhite(field_0x1208, field_0x120c);
    mpBackTex->setAlpha(mAlphaRate * 255.0f * g_fmapHIO.mBackgroundAlpha);
    mpBackTex->draw(mTransX + mDoGph_gInf_c::getMinXF(),
                    mTransZ + mDoGph_gInf_c::getMinYF(), mDoGph_gInf_c::getWidthF(),
                    mDoGph_gInf_c::getHeightF(), false, false, false);

    mpBackScreen->draw(mTransX, mTransZ, grafPort);
    mpBaseScreen->draw(mTransX, mTransZ, grafPort);

    Mtx mtx;
    Vec vec1 = mpMapArea->getGlobalVtx(&mtx, 0, true, 0);

    Vec vec2 = mpMapArea->getGlobalVtx(&mtx, 3, true, 0);

    f32 width = mDoGph_gInf_c::getWidthF() / FB_WIDTH;
    f32 height = mDoGph_gInf_c::getHeightF() / FB_HEIGHT;

    grafPort->scissor(mTransX + ((vec1.x - mDoGph_gInf_c::getMinXF()) / width),
                      mTransZ + (vec1.y / height), (vec2.x - vec1.x) / width,
                      (vec2.y - vec1.y) / height);

    grafPort->setScissor();

    field_0x11dc = (mTransX + getMapScissorAreaLX()) + (getMapScissorAreaSizeRealX() * 0.5f);

    if (g_fmapHIO.mRangeCheck && g_fmapHIO.mRangeCheckDrawPriority) {
        drawDebugRegionArea();
    }

    regionTextureDraw();

    if (g_fmapHIO.mRangeCheck && g_fmapHIO.mRangeCheckDrawPriority) {
        drawDebugStageArea();
    }

    if (mMapDrawFlag && mpSpotTexture != NULL) {
        if (g_fmapHIO.mDisplayRegionGrid && g_fmapHIO.mRegionGridWidth > 0.0f) {
            regionGridDraw();
        }

        stageTextureDraw();

        if (g_fmapHIO.mDisplayStageOrigin) {
            stageOriginDraw();
        }
    }

    if (g_fmapHIO.mDisplayRegionOrigin) {
        regionOriginDraw();
    }

    if (g_fmapHIO.mDisplayWorldGrid && g_fmapHIO.mWorldGridWidth > 0.0f) {
        worldGridDraw();
    }

    if (g_fmapHIO.mDisplayWorldOrigin) {
        worldOriginDraw();
    }

    if (g_fmapHIO.mScrollRangeDisplay) {
        scrollAreaDraw();
    }

    blinkMove(30);
    moveLightDropAnime();
    setCenterPosX(field_0x11dc, 1);
    drawIcon(mTransX, mTransZ, mAlphaRate, field_0xfa8 * mSpotTextureFadeAlpha);

    if (g_fmapHIO.mRangeCheck && !g_fmapHIO.mRangeCheckDrawPriority) {
        drawDebugRegionArea();
    }

    grafPort->scissor(scissorLeft, scissorTop, scissorWidth, scissorHeight);
    grafPort->setScissor();

    if (isArrowDrawFlag()) {
        f32 offset_x = 0.0f;
        f32 offset_z = 0.0f;
        f32 trans_x, trans_z;

        if (mMapZoomRate > 1.0f && mMapZoomRate < 2.0f) {
            f32 rate = 2.0f - mMapZoomRate;
            if (field_0x11a4 != 0.0f) {
                offset_x = field_0x11a4 * rate;
            }
            if (field_0x11a8 != 0.0f) {
                offset_z = field_0x11a8 * rate;
            }
            trans_x = field_0x11ac;
            trans_z = field_0x11b0;
        } else {
            trans_x = mStageTransX;
            trans_z = mStageTransZ;
        }

        calcAllMapPos2D((mArrowPos3DX + control_xpos + offset_x) - trans_x,
                        (mArrowPos3DZ + control_ypos + offset_z) - trans_z, &mArrowPos2DX,
                        &mArrowPos2DY);

        f32 arrowPosX = mArrowPos2DX;
        f32 mirrorPosX = getMirrorPosX(arrowPosX, 0.0f);
        if (!g_mapNotMirrored) {
            arrowPosX = mirrorPosX;
        } else {
            mArrowPos2DX = mirrorPosX;
        }
    }

    if (g_fmapHIO.mDisplayReferenceArea) {
        f32 pos_y = mTransZ + getMapAreaGlobalPosY();
        f32 size_x = getMapAreaSizeX();
        f32 size_y = getMapAreaSizeY();
        J2DDrawFrame(mTransX + getMapAreaGlobalPosX(), pos_y, size_x, size_y,
                     JUtility::TColor(255, 255, 255, 255), 6);
        pos_y = getMapAreaGlobalCenterPosY() - 3.0f;
        J2DFillBox(getMapAreaGlobalCenterPosX() - 3.0f, pos_y, 6.0f, 6.0f,
                   JUtility::TColor(255, 255, 255, 255));
    }

    if (field_0x122d) {
        mpMeterHaihai->drawHaihai(field_0x122d);
        field_0x122d = 0;
    }

    if (g_fmapHIO.mRangeCheck && !g_fmapHIO.mRangeCheckDrawPriority) {
        drawDebugStageArea();
    }

    mpBackTex->setBlackWhite(field_0x1208, field_0x120c);
    mpBackTex->setAlpha((mAlphaRate * 255.0f) * g_fmapHIO.mBackgroundFrontAlpha * mBackAlpha);
    mpBackTex->draw(mTransX + mDoGph_gInf_c::getMinXF(),
                    mTransZ + mDoGph_gInf_c::getMinYF(), mDoGph_gInf_c::getWidthF(),
                    mDoGph_gInf_c::getHeightF(), false, false, false);
}

f32 dGamepad_Fmap2DBack_c::calcAllMapScaleRate() {
    f32 width = mTexMaxX - mTexMinX;
    f32 height = mTexMaxZ - mTexMinZ;
    f32 size = width;
    if (size < height) {
        size = height;
    }
    f32 v = getMapAreaSizeX();
    mAllMapScaleRate = v / size;

    return mAllMapScaleRate;
}

void dGamepad_Fmap2DBack_c::calcAllMapPos2DFirst(f32 i_texPosX, f32 i_texPosZ, f32* o_posX,
                                              f32* o_posY) {
    f32 midTexX = (mTexMaxX + mTexMinX) * 0.5f;
    f32 midTexZ = (mTexMaxZ + mTexMinZ) * 0.5f;
    f32 relativePosX = i_texPosX - midTexX;
    f32 relativePosZ = i_texPosZ - midTexZ;
    f32 pos_x = (mAllMapScaleRate * relativePosX);
    f32 pos_y = (mAllMapScaleRate * relativePosZ);

    *o_posX = pos_x + getMapAreaGlobalCenterPosX();
    *o_posY = pos_y + getMapAreaGlobalCenterPosY();
}

void dGamepad_Fmap2DBack_c::calcRenderingScale() {
    f32 xScale = (mTexMaxX - mTexMinX) / getMapAreaSizeX();
    f32 yScale = (mTexMaxZ - mTexMinZ) / getMapAreaSizeY();

    f32 scale = xScale;
    if (xScale < yScale) {
        scale = yScale;
    }

    mRenderingScale = scale / mZoom;
    field_0xf98 = mRenderingScale * getMapScissorAreaSizeRealY();
}

void dGamepad_Fmap2DBack_c::calcRenderingPos() {
    calcAllMapPosWorld(getMapScissorAreaCenterPosX(), getMapScissorAreaCenterPosY(), &mRenderingPosX,
                       &mRenderingPosZ);

    mRenderingPosX += mStageTransX;
    mRenderingPosZ += mStageTransZ;
}

void dGamepad_Fmap2DBack_c::calcAllMapPos() {
    bool set = false;
    calcAllMapScaleRate();
    for (int i = 0; i < 8; i++) {
        if (mpAreaTex[i] != NULL) {
            f32 min_x, min_y, max_x, max_y;

            calcAllMapPos2DFirst(mRegionTexData[i].mMinX, mRegionTexData[i].mMinZ, &min_x, &min_y);
            calcAllMapPos2DFirst(mRegionTexData[i].mMaxX, mRegionTexData[i].mMaxZ, &max_x, &max_y);
            mRegionMinMapX[i] = min_x;
            mRegionMinMapY[i] = min_y;
            mRegionMapSizeX[i] = max_x - min_x;
            mRegionMapSizeY[i] = max_y - min_y;

            calcAllMapPos2DFirst(mRegionScrollMinX[i], mRegionScrollMinZ[i],
                                 &mRegionScrollMapMinX[i], &mRegionScrollMapMinY[i]);
            calcAllMapPos2DFirst(mRegionScrollMaxX[i], mRegionScrollMaxZ[i],
                                 &mRegionScrollMapMaxX[i], &mRegionScrollMapMaxY[i]);

            onShowRegionFlag(i);

            if (!set) {
                set = true;
                calcRenderingScale();
                calcRenderingPos();
            }
        }
    }
}

void dGamepad_Fmap2DBack_c::allmap_move2(STControl* i_stick) {
    f32 min_x, min_y;
    f32 max_x, max_y;

    Mtx mtx;
    Vec corner0 = mpMapArea->getGlobalVtx(mpMapArea->getPanePtr(), &mtx, 0, true, 0);
    Vec corner3 = mpMapArea->getGlobalVtx(mpMapArea->getPanePtr(), &mtx, 3, true, 0);
    f32 scale_x = mDoGph_gInf_c::getWidthF() / FB_WIDTH;
    f32 scale_y = mDoGph_gInf_c::getHeightF() / FB_HEIGHT;
    f32 left = (corner0.x - mDoGph_gInf_c::getMinXF()) / scale_x;
    f32 top = corner0.y / scale_y;
    calcAllMapPosWorld(left, top, &min_x, &min_y);
    calcAllMapPosWorld(left + (corner3.x - corner0.x) / scale_x,
                       top + (corner3.y - corner0.y) / scale_y, &max_x, &max_y);

    if (isMapCursorActive()) {
        // HD: the arrow follows the finger, and stops at the edge once it leaves the map
        const f32* pos = getMapCursor()->getValue();
        f32 pos_x = pos[0];
        f32 pos_y = pos[1];
        mDoGph_touchToScreen(&pos_x, &pos_y);
        if (!g_mapNotMirrored) {
            pos_x = getMirrorPosX(pos_x, 0.0f);
        }
        f32 last_x = field_0x11bc;
        f32 last_y = field_0x11c0;
        calcAllMapPosWorld(pos_x, pos_y, &field_0x11bc, &field_0x11c0);
        if (field_0x11bc >= min_x && field_0x11bc <= max_x && field_0x11c0 >= min_y &&
            field_0x11c0 <= max_y)
        {
            control_xpos = field_0x11bc - mArrowPos3DX;
            control_ypos = field_0x11c0 - mArrowPos3DZ;
        } else if (last_x >= min_x && last_x <= max_x && last_y >= min_y && last_y <= max_y) {
            f32 x = field_0x11bc;
            f32 y = field_0x11c0;
            if (field_0x11bc < min_x) {
                x = min_x;
            }
            if (field_0x11bc > max_x) {
                x = max_x;
            }
            if (field_0x11c0 < min_y) {
                y = min_y;
            }
            if (field_0x11c0 > max_y) {
                y = max_y;
            }
            control_xpos = x - mArrowPos3DX;
            control_ypos = y - mArrowPos3DZ;
        }
    }

    if (mArrowPos3DX + control_xpos < min_x) {
        control_xpos = min_x - mArrowPos3DX;
    }

    if (mArrowPos3DX + control_xpos > max_x) {
        control_xpos = max_x - mArrowPos3DX;
    }

    if (mArrowPos3DZ + control_ypos < min_y) {
        control_ypos = min_y - mArrowPos3DZ;
    }

    if (mArrowPos3DZ + control_ypos > max_y) {
        control_ypos = max_y - mArrowPos3DZ;
    }

    calcRenderingScale();
    calcRenderingPos();
    calcAllMapPos();

    f32 pos_x, pos_y;
    calcAllMapPos2D((mArrowPos3DX + control_xpos) - mStageTransX,
                    (mArrowPos3DZ + control_ypos) - mStageTransZ, &pos_x, &pos_y);

    mSelectRegion = 0xff;
    for (int i = 7; i >= 0; i--) {
        int val = field_0x1230[i];
        if (val != 0xff && val != 7) {
            const ResTIMG* image = mpAreaTex[val]->getTexture(0)->getTexInfo();
            u8 pixel = dMeter2Info_getPixel(
                pos_x, pos_y, (mRegionMinMapX[val] + field_0xf0c[val] + mTransX),
                (mRegionMinMapY[val] + field_0xf2c[val] + mTransZ), (mRegionMapSizeX[val] * mZoom),
                (mRegionMapSizeY[val] * mZoom), image);
            if (pixel) {
                mSelectRegion = val;
            }
        }
        if (mSelectRegion != 0xff)
            break;
    }
}

void dGamepad_Fmap2DBack_c::regionMapMove(STControl* i_stick) {
    f32 min_x, min_y, max_x, max_y;

    Mtx mtx;
    Vec corner0 = mpMapArea->getGlobalVtx(mpMapArea->getPanePtr(), &mtx, 0, true, 0);
    Vec corner3 = mpMapArea->getGlobalVtx(mpMapArea->getPanePtr(), &mtx, 3, true, 0);
    f32 scale_x = mDoGph_gInf_c::getWidthF() / FB_WIDTH;
    f32 scale_y = mDoGph_gInf_c::getHeightF() / FB_HEIGHT;
    f32 left = (corner0.x - mDoGph_gInf_c::getMinXF()) / scale_x;
    f32 top = corner0.y / scale_y;
    calcAllMapPosWorld(left, top, &min_x, &min_y);
    calcAllMapPosWorld(left + (corner3.x - corner0.x) / scale_x,
                       top + (corner3.y - corner0.y) / scale_y, &max_x, &max_y);

    if (isMapCursorActive()) {
        // HD: the arrow follows the finger, and stops at the edge once it leaves the map
        const f32* pos = getMapCursor()->getValue();
        f32 pos_x = pos[0];
        f32 pos_y = pos[1];
        mDoGph_touchToScreen(&pos_x, &pos_y);
        if (!g_mapNotMirrored) {
            pos_x = getMirrorPosX(pos_x, 0.0f);
        }
        f32 last_x = field_0x11bc;
        f32 last_y = field_0x11c0;
        calcAllMapPosWorld(pos_x, pos_y, &field_0x11bc, &field_0x11c0);
        if (field_0x11bc >= min_x && field_0x11bc <= max_x && field_0x11c0 >= min_y &&
            field_0x11c0 <= max_y)
        {
            control_xpos = field_0x11bc - mArrowPos3DX;
            control_ypos = field_0x11c0 - mArrowPos3DZ;
        } else if (last_x >= min_x && last_x <= max_x && last_y >= min_y && last_y <= max_y) {
            f32 x = field_0x11bc;
            f32 y = field_0x11c0;
            if (field_0x11bc < min_x) {
                x = min_x;
            }
            if (field_0x11bc > max_x) {
                x = max_x;
            }
            if (field_0x11c0 < min_y) {
                y = min_y;
            }
            if (field_0x11c0 > max_y) {
                y = max_y;
            }
            control_xpos = x - mArrowPos3DX;
            control_ypos = y - mArrowPos3DZ;
        }
    }

    if (mArrowPos3DX + control_xpos < min_x) {
        control_xpos = min_x - mArrowPos3DX;
    }
    if (mArrowPos3DX + control_xpos > max_x) {
        control_xpos = max_x - mArrowPos3DX;
    }
    if (mArrowPos3DZ + control_ypos < min_y) {
        control_ypos = min_y - mArrowPos3DZ;
    }
    if (mArrowPos3DZ + control_ypos > max_y) {
        control_ypos = max_y - mArrowPos3DZ;
    }

    calcRenderingScale();
    calcRenderingPos();

    f32 pos_x, pos_y;
    calcAllMapPos2D(mArrowPos3DX + control_xpos - mStageTransX,
                    mArrowPos3DZ + control_ypos - mStageTransZ, &pos_x, &pos_y);

    mSelectRegion = 0xff;
    int region = mRegionCursor;
    if (region != 0xff && region != 7) {
        const ResTIMG* image = mpAreaTex[region]->getTexture(0)->getTexInfo();
        u8 pix = dMeter2Info_getPixel(
            pos_x, pos_y, mRegionMinMapX[region] + field_0xf0c[region] + mTransX,
            mRegionMinMapY[region] + field_0xf2c[region] + mTransZ, mRegionMapSizeX[region] * mZoom,
            mRegionMapSizeY[region] * mZoom, image);
        if (pix) {
            mSelectRegion = region;
        }
    }
}

void dGamepad_Fmap2DBack_c::stageMapMove(STControl* i_stick, u8 param_1, bool param_2) {
    UNUSED(param_1);
    
    UNUSED(i_stick);

    f32  min_x, min_y, max_x, max_y;
    bool bVar6 = false;
    f32 trans_x = mStageTransX;
    f32 trans_z = mStageTransZ;

    if (isMapCursorActive()) {
        // HD: the map can be dragged with the finger
        const f32* pos = getMapCursor()->getValue();
        f32 pos_x = pos[0];
        f32 pos_y = pos[1];
        mDoGph_touchToScreen(&pos_x, &pos_y);
        Mtx mtx;
        Vec corner0 = mpMapArea->getGlobalVtx(mpMapArea->getPanePtr(), &mtx, 0, true, 0);
        Vec corner3 = mpMapArea->getGlobalVtx(mpMapArea->getPanePtr(), &mtx, 3, true, 0);
        if (!(getMapCursor()->mFlags & dHdUiEntry_c::FLAG_SINGLE) && pos_x >= corner0.x &&
            pos_x <= corner3.x && pos_y >= corner0.y && pos_y <= corner3.y &&
            !dMeter2Info_isTouchKeyCheck(12) && field_0x1238 != 0)
        {
            if (!g_mapNotMirrored) {
                pos_x = getMirrorPosX(pos_x, 0.0f);
            }
            f32 world_x, world_y;
            calcAllMapPosWorld(pos_x, pos_y, &world_x, &world_y);
            if (field_0x1238 == 1) {
                field_0x11c4 = world_x;
                field_0x11c8 = world_y;
                field_0x11cc = mStageTransX;
                field_0x11d0 = mStageTransZ;
                field_0x1238 = 2;
                Z2GetAudioMgr()->seStart(Z2SE_SY_MAP_DPD_HOLD_ON, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
                dMeter2Info_set2DVibration();
                dMeter2Info_setMapDrugFlag(1);
            } else {
                mStageTransX = field_0x11cc - (world_x - field_0x11c4);
                mStageTransZ = field_0x11d0 - (world_y - field_0x11c8);
                bVar6 = true;
            }
        }
    } else if (field_0x1238 != 1) {
        if (field_0x1238 == 2) {
            Z2GetAudioMgr()->seStart(Z2SE_SY_MAP_DPD_HOLD_OFF, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            dMeter2Info_setMapDrugFlag(0);
        }
        field_0x1238 = 1;
    }

    if (!param_2) {
        return;
    }

    f32 center_x, center_y;
    f32 area_x = getMapAreaGlobalCenterPosX();
    f32 area_y = getMapAreaGlobalCenterPosY();
    calcAllMapPosWorld(area_x, area_y, &center_x, &center_y);
    calcAllMapPosWorld(getMapScissorAreaLX(), getMapScissorAreaLY(), &min_x, &min_y);

    if (g_fmapHIO.mScrollRangeDebugON) {
        min_x = g_fmapHIO.mRegionScrollRangeMinX[mRegionCursor];
        min_y = g_fmapHIO.mRegionScrollRangeMinZ[mRegionCursor];
        max_x = g_fmapHIO.mRegionScrollRangeMaxX[mRegionCursor];
        max_y = g_fmapHIO.mRegionScrollRangeMaxZ[mRegionCursor];
    } else {
        min_x = mRegionScrollMinX[mRegionCursor];
        min_y = mRegionScrollMinZ[mRegionCursor];
        max_x = mRegionScrollMaxX[mRegionCursor];
        max_y = mRegionScrollMaxZ[mRegionCursor];
    }

    if (center_x < min_x - mStageTransX) {
        mStageTransX = -(center_x - min_x);
    }
    if (center_x > max_x - mStageTransX) {
        mStageTransX = -(center_x - max_x);
    }
    if (center_y < min_y - mStageTransZ) {
        mStageTransZ = -(center_y - min_y);
    }
    if (center_y > max_y - mStageTransZ) {
        mStageTransZ = -(center_y - max_y);
    }

    if (bVar6 && (trans_x != mStageTransX || trans_z != mStageTransZ)) {
        Z2GetAudioMgr()->seStartLevel(Z2SE_SY_MAP_SCROLL, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    }

    field_0xfd8 = mStageTransX - field_0xfd0;
    field_0xfdc = mStageTransZ - field_0xfd4;
    control_xpos = mStageTransX + (field_0x11b4 - mArrowPos3DX);
    control_ypos = mStageTransZ + (field_0x11b8 - mArrowPos3DZ);

    calcRenderingScale();
    calcRenderingPos();

    field_0x122d = 0;
    if (mStageTransX > -(center_x - min_x)) {
        field_0x122d |= (u8)(g_mapNotMirrored ? 1 : 4);
    }
    if (mStageTransX < -(center_x - max_x)) {
        field_0x122d |= (u8)(g_mapNotMirrored ? 4 : 1);
    }
    if (mStageTransZ > -(center_y - min_y)) {
        field_0x122d |= (u8)8;
    }
    if (mStageTransZ < -(center_y - max_y)) {
        field_0x122d |= (u8)2;
    }

    mpMeterHaihai->_execute(0);
}

void dGamepad_Fmap2DBack_c::btkAnimeLoop(f32 i_step) {
    if (mpBaseAnm) {
        mAnmFrame += i_step;
        if (mAnmFrame >= mpBaseAnm->getFrameMax()) {
            mAnmFrame -= mpBaseAnm->getFrameMax();
        }
        mpBaseAnm->setFrame(mAnmFrame);
    } else {
        mAnmFrame = 0.0f;
    }

    mpBaseScreen->search(MULTI_CHAR('gold00_0'))->setAnimation(mpBaseAnm);
    mpBaseScreen->search(MULTI_CHAR('gold00_1'))->setAnimation(mpBaseAnm);
    mpBaseScreen->animation();
}

void dGamepad_Fmap2DBack_c::setBaseBackAlpha(u8 param_0) {
    mpMapBlack->setAlpha(param_0);
}

static mDoGph_gInf_c::csr_c* l_csr;
static dCsr_mng_c::csr_c* l_touchCsr;
static dCsr_mng_c::bloObj_c* l_touchObj;

void dGamepad_Fmap2DTop_c::setTitleNameString(u32 param_0) {
    static const u64 title_name[7] = {
        MULTI_CHAR('ffont01'), MULTI_CHAR('ffontl3'), MULTI_CHAR('ffontl4'), MULTI_CHAR('ffontl5'),
        MULTI_CHAR('ffontb3'), MULTI_CHAR('ffontb4'), MULTI_CHAR('ffontb5'),
    };
    for (int i = 0; i < 7; i++) {
        J2DTextBox* text = static_cast<J2DTextBox*>(mpTitleScreen->search(title_name[i]));
        if (param_0 == 0) {
            strcpy(text->getStringPtr(), "");
        } else {
            dMeter2Info_getStringKanji(param_0, text->getStringPtr(), NULL);
        }
    }
}

void dGamepad_Fmap2DTop_c::setHIO(bool param_0) {
    if (mTitlePosX != g_fmapHIO.mTitlePosX || mTitlePosY != g_fmapHIO.mTitlePosY) {
        mTitlePosX = g_fmapHIO.mTitlePosX;
        mTitlePosY = g_fmapHIO.mTitlePosY;
        mpNamePane->paneTrans(mTitlePosX, mTitlePosY);
    }

    if (mTitleScale != g_fmapHIO.mTitleScale) {
        mTitleScale = g_fmapHIO.mTitleScale;
        mpNamePane->scale(mTitleScale, mTitleScale);
    }

    if (mSubTitlePosX != g_fmapHIO.mSubTitlePosX || mSubTitlePosY != g_fmapHIO.mSubTitlePosY) {
        mSubTitlePosX = g_fmapHIO.mSubTitlePosX;
        mSubTitlePosY = g_fmapHIO.mSubTitlePosY;
        mpSubPane->paneTrans(mSubTitlePosX, mSubTitlePosY);
    }

    if (mSubTitleScale != g_fmapHIO.mSubTitleScale) {
        mSubTitleScale = g_fmapHIO.mSubTitleScale;
        mpSubPane->scale(mSubTitleScale, mSubTitleScale);
    }

    if (mpAnalogStick) {
        if (mAreaMovementPosX != g_fmapHIO.mAreaMovementPosX
            || mAreaMovementPosY != g_fmapHIO.mAreaMovementPosY)
        {
            mAreaMovementPosX = g_fmapHIO.mAreaMovementPosX;
            mAreaMovementPosY = g_fmapHIO.mAreaMovementPosY;
            mpAnalogStick->paneTrans(mAreaMovementPosX, mAreaMovementPosY);
        }

        if (mAreaMovementScale != g_fmapHIO.mAreaMovementScale) {
            mAreaMovementScale = g_fmapHIO.mAreaMovementScale;
            mpAnalogStick->scale(mAreaMovementScale, mAreaMovementScale);
        }
    }

    if (mpDpad) {
        if (mClosingPosX != g_fmapHIO.mClosingPosX || mClosingPosY != g_fmapHIO.mClosingPosY) {
            mClosingPosX = g_fmapHIO.mClosingPosX;
            mClosingPosY = g_fmapHIO.mClosingPosY;
            mpDpad->paneTrans(mClosingPosX, mClosingPosY);
        }

        if (mClosingScale != g_fmapHIO.mClosingScale) {
            mClosingScale = g_fmapHIO.mClosingScale;
            mpDpad->scale(mClosingScale, mClosingScale);
        }
    }
}

dGamepad_Fmap2DTop_c::dGamepad_Fmap2DTop_c(JKRExpHeap* i_heap) {
    mpHeap = i_heap;
    mTransX = 0.0f;
    mTransY = 0.0f;
    mpScrnExplain = NULL;
    mpPortalBin = NULL;

    mpTitleScreen = new J2DScreen();
    mpTitleScreen->setPriority("zelda_map_screen_title_revo.blo", 0x1020000,
                               dComIfGp_getPadFmapResArchive());
    dPaneClass_showNullPane(mpTitleScreen);
    mpTitleRoot = new CPaneMgrAlphaMorf(mpTitleScreen, 'ROOT', 2, NULL);

    for (int i = 0; i < 2; i++) {
        mpArrowLAlpha[i] = NULL;
        mpArrowRAlpha[i] = NULL;
    }
    mpAnalogStick = NULL;
    mpDpad = NULL;

    mpNamePane = new CPaneMgr(mpTitleScreen, MULTI_CHAR('name_n'), 0, NULL);
    mpSubPane = new CPaneMgr(mpTitleScreen, MULTI_CHAR('sub_n_n'), 0, NULL);
    if (dMeter2Info_getMapStatus() == 9) {
        mpNamePane->hide();
        mpSubPane->hide();
    }

    mTitlePosX = mTitlePosY = 0.0f;
    mTitleScale = 1.0f;
    mSubTitlePosX = mSubTitlePosY = 0.0f;
    mSubTitleScale = 1.0f;
    mAreaMovementPosX = mAreaMovementPosY = 0.0f;
    mAreaMovementScale = 1.0f;
    mClosingPosX = mClosingPosY = 0.0f;
    mClosingScale = 1.0f;

    OSInitFastCast();
    void* anm = JKRGetNameResource("zelda_map_screen_title_revo.btk", dComIfGp_getPadFmapResArchive());
    mpTitleAnm = static_cast<J2DAnmTextureSRTKey*>(J2DAnmLoaderDataBase::load(anm));
    mpTitleAnm->searchUpdateMaterialID(mpTitleScreen);
    mAnmFrame = 0.0f;

    static const u64 area_name[2] = {MULTI_CHAR('i_name_s'), MULTI_CHAR('i_name')};
    static const u64 farea_name[2] = {MULTI_CHAR('f_name_1'), MULTI_CHAR('f_name2')};
    for (int i = 0; i < 2; i++) {
        static_cast<J2DTextBox*>(mpTitleScreen->search(farea_name[i]))->setFont(mDoExt_getRubyFont());
        static_cast<J2DTextBox*>(mpTitleScreen->search(farea_name[i]))->setString(0x40, "");
        mpTitleScreen->search(area_name[i])->hide();
    }

    static const u64 title_ruby[7] = {
        MULTI_CHAR('sfont00'), MULTI_CHAR('sfontl0'), MULTI_CHAR('sfontl1'), MULTI_CHAR('sfontl2'),
        MULTI_CHAR('sfontb0'), MULTI_CHAR('sfontb1'), MULTI_CHAR('sfontb2'),
    };
    static const u64 title_name[7] = {
        MULTI_CHAR('ffont01'), MULTI_CHAR('ffontl3'), MULTI_CHAR('ffontl4'), MULTI_CHAR('ffontl5'),
        MULTI_CHAR('ffontb3'), MULTI_CHAR('ffontb4'), MULTI_CHAR('ffontb5'),
    };
    for (int i = 0; i < 7; i++) {
        static_cast<J2DTextBox*>(mpTitleScreen->search(title_name[i]))->setFont(mDoExt_getRubyFont());
        static_cast<J2DTextBox*>(mpTitleScreen->search(title_name[i]))->setString(0x40, "");
        mpTitleScreen->search(title_ruby[i])->hide();
    }
    setTitleNameString(0x3e0);

    l_csr = new dComIfG_inf_c::baseCsr_c(0, "LEGACY_cursor");
    static_cast<dComIfG_inf_c::baseCsr_c*>(l_csr)->create();
    l_touchCsr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    l_touchCsr->set(l_csr, 2, 0, 0);
    dCsr_mng_c::entryCsr(l_touchCsr);
    l_touchObj = new dCsr_mng_c::bloObj_c();
    l_touchObj->create(mpTitleScreen, 2, 0, 0);
    dCsr_mng_c::entryObj(l_touchObj);

    J2DPane* poe_count = mpTitleScreen->search(MULTI_CHAR('poecnt_n'));
    J2DTextBox* poe_text =
        static_cast<J2DTextBox*>(mpTitleScreen->search(MULTI_CHAR('poecnt_t')));
    if (poe_text != NULL) {
        poe_text->setFont(mDoExt_getMesgFont());
        poe_text->setString(0x20, "");
    }
    if (poe_count != NULL) {
        poe_count->hide();
    }

    setHIO(true);
}

void dGamepad_Fmap2DTop_c::deleteExplain() {
    if (mpScrnExplain != NULL) {
        delete mpScrnExplain;
        mpScrnExplain = NULL;
    }
}

dGamepad_Fmap2DTop_c::~dGamepad_Fmap2DTop_c() {
    dCsr_mng_c::releaseObj(l_touchObj);
    delete l_touchObj;
    l_touchObj = NULL;
    dCsr_mng_c::releaseCsr(l_touchCsr);
    delete l_touchCsr;
    l_touchCsr = NULL;
    delete l_csr;
    l_csr = NULL;

    deleteExplain();
    delete mpTitleScreen;
    mpTitleScreen = NULL;
    delete mpTitleRoot;
    mpTitleRoot = NULL;
    delete mpNamePane;
    mpNamePane = NULL;
    delete mpSubPane;
    mpSubPane = NULL;
    if (mpAnalogStick != NULL) {
        delete mpAnalogStick;
        mpAnalogStick = NULL;
    }
    if (mpDpad != NULL) {
        delete mpDpad;
        mpDpad = NULL;
    }
    for (int i = 0; i < 2; i++) {
        if (mpArrowLAlpha[i] != NULL) {
            delete mpArrowLAlpha[i];
            mpArrowLAlpha[i] = NULL;
        }
        if (mpArrowRAlpha[i] != NULL) {
            delete mpArrowRAlpha[i];
            mpArrowRAlpha[i] = NULL;
        }
    }
    delete mpTitleAnm;
    mpTitleAnm = NULL;
}

void dGamepad_Fmap2DTop_c::_execute() {
    setHIO(false);

    // the panes are measured again each frame
    l_touchObj->m_is_calc = FALSE;
    l_touchObj->calc();
    if (l_touchCsr->isTouchEnd(mpTitleScreen->search(MULTI_CHAR('N_items')))) {
        g_padScreen->setMode(1, true);
    }
}

void dGamepad_Fmap2DTop_c::draw() {
    J2DOrthoGraph* ctx = static_cast<J2DOrthoGraph*>(dComIfGp_getCurrentGrafPort());
    ctx->setup2D();
    u32 scissor_left, scissor_top, scissor_width, scissor_height;
    GXGetScissor(&scissor_left, &scissor_top, &scissor_width, &scissor_height);
    ctx->scissor(mTransX, 0.0f, FB_WIDTH, FB_HEIGHT);
    ctx->setScissor();
    mpTitleScreen->draw(mTransX, mTransY, ctx);
    ctx->scissor(scissor_left, scissor_top, scissor_width, scissor_height);
    ctx->setScissor();
    if (mpScrnExplain) {
        mpScrnExplain->draw(ctx);
    }
}

void dGamepad_Fmap2DTop_c::spotAnimeLoop(J2DAnmTextureSRTKey* i_anm, f32 i_step) {
    if (i_anm) {
        mAnmFrame += i_step;
        if (mAnmFrame >= i_anm->getFrameMax()) {
            mAnmFrame -= i_anm->getFrameMax();
        }
        i_anm->setFrame(mAnmFrame);
    } else {
        mAnmFrame = 0.0f;
    }

    mpTitleScreen->search(MULTI_CHAR('spot_0'))->setAnimation(i_anm);
    mpTitleScreen->animation();
}

void dGamepad_Fmap2DTop_c::setSpotAlpha(u8 i_alpha) {
    mpTitleScreen->search(MULTI_CHAR('spot_0'))->setAlpha(i_alpha);
}

void dGamepad_Fmap2DTop_c::setAreaNameString(u32 param_0) {
    static const u64 farea_name[2] = {MULTI_CHAR('f_name_1'), MULTI_CHAR('f_name2')};
    for (int i = 0; i < 2; i++) {
        J2DTextBox* text = static_cast<J2DTextBox*>(mpTitleScreen->search(farea_name[i]));
        if (param_0 == 0) {
            strcpy(text->getStringPtr(), "");
        } else {
            dMeter2Info_getStringKanji(param_0, text->getStringPtr(), NULL);
        }
    }
}

void dGamepad_Fmap2DTop_c::setPoeCountString(int i_region) {
    J2DPane* pane = mpTitleScreen->search(MULTI_CHAR('poecnt_n'));
    J2DTextBox* text = static_cast<J2DTextBox*>(mpTitleScreen->search(MULTI_CHAR('poecnt_t')));
    int found = 0;
    int all = 0;

    if (daNpcT_chkEvtBit(0x1c8)) {
        dHd_getPoeCount(i_region, &found, &all);
        if (pane != NULL) {
            if (all > 0 && text != NULL) {
                char buf[8];
                sprintf(buf, "%d/%d", found, all);
                text->setFont(mDoExt_getSubFont());
                text->setString(buf);
                pane->show();
            } else {
                pane->hide();
            }
        }
    } else if (pane != NULL) {
        pane->hide();
    }
}

bool dGamepad_Fmap2DTop_c::checkWarpAcceptCannon() {
        /* dSv_event_flag_c::F_0786 - Kakariko Village - Forced conversation with Shad when he sees the sky cannon */
    if (dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[786])
            /* dSv_event_flag_c::F_0785 - Kakariko Village - Shad leaves after attempting to warp sky cannon */
        && !dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[785]))
    {
        return false;
    }

    return true;
}

bool dGamepad_Fmap2DTop_c::checkWarpAcceptRegion(int i_region) {
    if (g_fmapHIO.mAllRegionsUnlocked) {
        return true;
    }

    if (mpPortalBin) {
        dMenu_Fmap_portal_data_c* portal_data = (dMenu_Fmap_portal_data_c*)mpPortalBin;
        dMenu_Fmap_portal_data_c::data* portals = portal_data->mData;
        for (int i = 0; i < portal_data->mCount; i++) {
            if (i_region + 1 == portals[i].mRegionNo
                && dComIfGs_isStageSwitch(portals[i].mStageNo, portals[i].mSwitchNo))
            {
                return true;
            }
        }
    }

    return false;
}

bool dGamepad_Fmap2DTop_c::checkWarpAcceptRegion4() {
    if (dComIfGp_getNowLevel() == 4 && !checkWarpAcceptRegion(3)) {
        return false;
    }

        /* dSv_event_flag_c::M_071 - Cutscene - [cutscene: 20] Zant appears (during Midna's desperate hour) */
    if (dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[104])
            /* dSv_event_flag_c::F_0250 - Cutscene - [cutscene: 21] reunion with Zelda / Midna revived (Hyrule Castle barrier appears) */
        && !dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[250]))
    {
        return false;
    }

    return true;
}

bool dGamepad_Fmap2DTop_c::checkPlayerWarpAccept() {
    if (checkWarpAcceptCannon() == FALSE) {
        return FALSE;
    } else if (checkWarpAcceptRegion4() == FALSE) {
        return FALSE;
    } else {
        return daPy_getLinkPlayerActorClass()->checkAcceptDungeonWarpAlink(0);
    }
}
