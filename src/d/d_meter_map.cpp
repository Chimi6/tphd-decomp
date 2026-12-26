/**
 * d_meter_map.cpp
 * 
*/

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_meter_map.h"
#include "JSystem/J2DGraph/J2DGrafContext.h"
#include "d/actor/d_a_player.h"
#include "d/d_input_action.h"
#include "d/d_map.h"
#include "d/d_menu_window.h"
#include "d/d_meter2_info.h"
#include "d/d_msg_object.h"
#include "f_op/f_op_overlap_mng.h"
#include "m_Do/m_Do_controller_pad.h"
#include "d/d_camera.h"
#include <cstring>

int func_02BEBC88(int);  // HD: the pad's "up", always 0
int func_02BEBC90(int);  // HD: the pad's "down", always 0

bool dMeterMap_c::isEnableDispMap() {
    bool minimapEnable = false;
    stage_stag_info_class* pstag = dComIfGp_getStage()->getStagInfo();

    if (pstag != NULL && getMapDispSizeTypeNo() != 0) {
        minimapEnable = dStage_stagInfo_GetMiniMap(pstag) != 0;
    }

    bool enableMap = false;
    if (minimapEnable && dMpath_c::isExistMapPathData()) {
        enableMap = true;
    }
    
    return enableMap;
}

int dMeterMap_c::getMapDispSizeTypeNo() {
    int uvar6 = 7;

    dStage_FileList_dt_c* fList =
        dComIfGp_roomControl_getStatusRoomDt(dComIfGp_roomControl_getStayNo())->getFileListInfo();
    if (fList != NULL) {
        uvar6 = dStage_FileList_dt_getMiniMap(fList);
    }

    u32 stageMapSizeTypeNo = dStage_stagInfo_GetMiniMap(dComIfGp_getStage()->getStagInfo());
    JUT_ASSERT(536, stageMapSizeTypeNo != MAP_SIZE_TYPE_STAGE);
    s32 mapDispType = dStage_stagInfo_GetUpButton(dComIfGp_getStage()->getStagInfo());

    if (mapDispType == 1) {
        uvar6 = 1;
        JUT_ASSERT(544, stageMapSizeTypeNo != MAP_SIZE_TYPE_SMALL);
        JUT_ASSERT(545, stageMapSizeTypeNo != MAP_SIZE_TYPE_BIG);
    } else if (uvar6 == 7) {
        uvar6 = stageMapSizeTypeNo;
    }

    int mapDispSizeType = 0;

    switch (uvar6) {
    case 0:
        break;
    case 1:
        if (mapDispType == 1) {
            mapDispSizeType = 4;
        } else {
            mapDispSizeType = 1;
        }
        break;
    case 2:
        if (mapDispType == 1) {
            JUT_ASSERT(573, mapDispType != dStage_stagInfo_c::UB_D_MAP);
            break;
        }

        mapDispSizeType = 2;
        break;
    case 3:
        if (mapDispType == 1) {
            mapDispSizeType = 5;
        } else {
            mapDispSizeType = 3;
        }
        break;
    }

    return mapDispSizeType;
}

bool dMeterMap_c::isEnableDispMapAndMapDispSizeTypeNo() {
    if (isEnableDispMap() && getMapDispSizeTypeNo()) {
        return true;
    }

    return false;
}

f32 dMeterMap_c::getMapDispEdgeBottomY_Layout() {
    return 421.0f;
}

bool dMeterMap_c::isEventRunCheck() {
    if (dComIfGp_event_runCheck()) {
        return true;
    }
    
    if (dMsgObject_isTalkNowCheck()) {
        return true;
    }

    if (dComIfGp_event_runCheck() != field_0x30) {
        return true;
    }

    return false;
}

f32 dMeterMap_c::getMapDispEdgeLeftX_Layout() {
    if (mDoGph_gInf_c::isWide()) {
        return mSlidePositionOffset - 38;
    }

    return mSlidePositionOffset + 35;
}

f32 dMeterMap_c::getMapDispEdgeTop() {
    f32 tmp = 0.0f;
    if (mMap != NULL) {
        tmp = mMap->getTexSizeY() -
              mMap->getTexelPerCm() * (mMap->getPackZ() + -mMap->getPackPlusZ()) -
              mMap->getTopEdgePlus();
    }
    f32 rv = getMapDispEdgeBottomY_Layout() - tmp;
    return rv;
}

s16 dMeterMap_c::getDispPosInside_OffsetX() {
    return 0;
}

s16 dMeterMap_c::getDispPosOutSide_OffsetX() {
    return mDoGph_gInf_c::getMinXF() - mSizeW + -36.0f;
}

void dMeterMap_c::setDispPosInsideFlg_SE_On() {
    if (isEnableDispMapAndMapDispSizeTypeNo()) {
        dComIfGp_mapShow();
        mMapIsInside = 1;
        field_0x2e = 7;
    }
}

void dMeterMap_c::setDispPosOutsideFlg_SE_On() {
    dComIfGp_mapHide();
    mMapIsInside = 0;
    field_0x2e = 7;
}

void dMeterMap_c::setMapAlpha(u8 i_alpha) {
    mMapAlpha = i_alpha;
}

bool dMeterMap_c::isMapOpenCheck() {
    if (dStage_stagInfo_GetUpButton(dComIfGp_getStage()->getStagInfo()) == 7) {
        return false;
    }

    return true;
}

dMeterMap_c::dMeterMap_c(J2DScreen* i_scrn) {
    _create(i_scrn);
}

dMeterMap_c::~dMeterMap_c() {
    _delete();
}

void dMeterMap_c::_create(J2DScreen* unused) {
    getMapDispSizeTypeNo();
    getMapDispSizeTypeNo();

    mSizeW = 122.0f;
    mSizeH = 116.0f;

    // HD: one size for all maps
    mMap = new dMap_c(290, 280, 290, 280, 0);
    mMap->mIsColorIcon = false;
    mMap->mIsHalfAlpha = true;

    mMapJ2DPicture = new J2DPicture(mMap->getResTIMGPointer());

    mIsCompass = dComIfGs_isDungeonItemCompass();
    mIsMap = dComIfGs_isDungeonItemMap();
    field_0x14 = 0;
    field_0x2a = 0;

    if (dComIfGp_checkMapShow()) {
        mMapIsInside = 1;

        if (!isEnableDispMapAndMapDispSizeTypeNo()) {
            mMapIsInside = 0;
        }

        if (!isMapOpenCheck()) {
            mMapIsInside = 0;
        }
    } else {
        mMapIsInside = 0;
    }

    dMeter2Info_setMapStatus(0);
    field_0x2e = 0;
    mSlidePositionOffset = 0;
    field_0x30 = 0;
    /* dSv_event_flag_c::M_085 - Twilight Hyrule Field - Midna dialogue right before Boss Bug's Tear of Light appears */
    field_0x2b = dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[118]);
}

void dMeterMap_c::setDispPosOutSide() {
    mMapIsInside = 0;
    mSlidePositionOffset = getDispPosOutSide_OffsetX();
}

void dMeterMap_c::setDispPosInSide() {
    mMapIsInside = 1;
    mSlidePositionOffset = getDispPosInside_OffsetX();
}

void dMeterMap_c::_delete() {
    if (mMapJ2DPicture != NULL) {
        delete mMapJ2DPicture;
    }

    if (mMap != NULL) {
        delete mMap;
    }

    if (isEnableDispMapAndMapDispSizeTypeNo()) {
        if (mMapIsInside != 0) {
            dComIfGp_mapShow();
        } else {
            dComIfGp_mapHide();
        }
    }
}

void dMeterMap_c::_move(u32 param_0) {
        /* dSv_event_flag_c::M_085 - Twilight Hyrule Field - Midna dialogue right before Boss Bug's Tear of Light appears */
    if (!field_0x2b && dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[118])) {
        if (strcmp(dComIfGp_getStartStageName(), "F_SP115") == 0) {
            /* dSv_event_flag_c::M_086 - Twilight Hyrule Field - Show Boss Bug's Tear of Light on the map */
            dComIfGs_onEventBit(dSv_event_flag_c::saveBitLabels[119]);
        } else {
            /* dSv_event_flag_c::M_085 - Twilight Hyrule Field - Midna dialogue right before Boss Bug's Tear of Light appears */
            field_0x2b = dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[118]);
            dMeter2Info_setPauseStatus(2);
        }
    }

    int stayNo = dComIfGp_roomControl_getStayNo();

    field_0x14 = param_0;
    field_0x2a = checkMoveStatus();

    if (field_0x2a == 1 || field_0x2a == 2 || field_0x2a == 3 ||
        dMeter2Info_getPauseStatus() == 7 || dMeter2Info_getPauseStatus() == 2 ||
        dMeter2Info_getPauseStatus() == 6 || dMeter2Info_getPauseStatus() == 4 ||
        dMeter2Info_getPauseStatus() == 3 || dMeter2Info_getPauseStatus() == 5)
    {
        ctrlShowMap();
    }

    if (mMapIsInside != 0) {
        s16 offset = getDispPosInside_OffsetX();
        if (mSlidePositionOffset != offset) {
            cLib_addCalcAngleS(&mSlidePositionOffset, offset, 2, 60, 10);
        }
    } else {
        cLib_addCalcAngleS(&mSlidePositionOffset, getDispPosOutSide_OffsetX(), 2, 60, 10);
    }

    Vec map_pos = dMapInfo_n::getMapPlayerPos();

    mDrawPosX = mSlidePositionOffset + getMapDispEdgeLeftX_Layout();
    mDrawPosY = getMapDispEdgeBottomY_Layout() - mSizeH;

    mMap->_move(map_pos.x, map_pos.z, stayNo, map_pos.y);
    field_0x30 = dComIfGp_event_runCheck();
}

void dMeterMap_c::_draw() {
    mMap->_draw(false);
    dComIfGd_set2DOpa(this);
}

void dMeterMap_c::draw() {
    if (mMap != NULL && mMap->isDraw()) {
        J2DGrafContext* graf = dComIfGp_getCurrentGrafPort();
        graf->setup2D();

        // HD: a fixed place, on whole pixels of the 1920x1080 screen
        static JGeometry::TVec2<f32> scale(1.0f, 1.0f);
        static JGeometry::TVec2<f32> pos(-87.375f, 435.5556f);

        f32 width = mMap->field_0x20 * (808.0f / 1920.0f) * scale.x;
        f32 height = mMap->field_0x22 * (448.0f / 1080.0f) * scale.y;
        f32 pos_x = pos.x + mSlidePositionOffset;
        f32 pos_y = pos.y - height;

        pos_x = (f32)floor((pos_x + 100.0f) * (1920.0f / 808.0f)) * (808.0f / 1920.0f) - 100.0f;
        pos_y = (f32)floor(pos_y * (1080.0f / 448.0f)) * (448.0f / 1080.0f);
        width = (f32)floor(width * (1920.0f / 808.0f)) * (808.0f / 1920.0f);
        height = (f32)floor(height * (1080.0f / 448.0f)) * (448.0f / 1080.0f);

        mMapJ2DPicture->setAlpha(mMapAlpha);
        mMapJ2DPicture->draw(pos_x, pos_y, width, height, false, false, false);
        mMapJ2DPicture->calcMtx();
    }
}

void dMeterMap_c::ctrlShowMap() {
    if (!dMeter2Info_isGameStatus(1)) {
        if (!isMapOpenCheck() && !isEventRunCheck()) {
            if (dMw_LEFT_TRIGGER() || dMw_LEFT_TRIGGER()  /* HD: right is the same button */) {
                Z2GetAudioMgr()->seStart(Z2SE_SYS_ERROR, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            }
            return;
        }

        if (dMeter2Info_getPauseStatus() == 1 || dMeter2Info_getPauseStatus() == 7 ||
            dMeter2Info_getPauseStatus() == 3 || dMeter2Info_getPauseStatus() == 5 ||
            dMeter2Info_getPauseStatus() == 2 || dMeter2Info_getPauseStatus() == 6)
        {
            if (dMeter2Info_getMapStatus() == 0 && isFmapScreen()) {
                switch (dMeter2Info_getPauseStatus()) {
                case 1:
                    dMeter2Info_setMapStatus(4);
                    break;
                case 7:
                    dMeter2Info_setMapStatus(7);
                    break;
                case 3:
                    dMeter2Info_setMapStatus(8);
                    break;
                case 5:
                    dMeter2Info_setMapStatus(9);
                    break;
                case 2:
                    dMeter2Info_setMapStatus(5);
                    break;
                case 6:
                    dMeter2Info_setMapStatus(3);
                    break;
                }

                dMeter2Info_setMapKeyDirection(0x400);
                Z2GetAudioMgr()->seStart(Z2SE_SY_MAP_OPEN_L, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                            -1.0f, 0);
            }
            dMeter2Info_resetPauseStatus();
        } else if (dMeter2Info_getPauseStatus() == 4) {
            dMeter2Info_resetPauseStatus();
            if (isDmapScreen()) {
                if (dMeter2Info_getMapStatus() == 0) {
                    dMeter2Info_setMapStatus(6);
                    dMeter2Info_setMapKeyDirection(0x400);
                    Z2GetAudioMgr()->seStart(Z2SE_SY_MAP_OPEN_S, NULL, 0, 0, 1.0f, 1.0f,
                                                -1.0f, -1.0f, 0);
                    dMeter2Info_set2DVibration();
                }
            }
        } else if (!func_02BEBC88(PAD_1) && !func_02BEBC90(PAD_1)) {
            keyCheck();
        }

        if (mIsCompass != dComIfGs_isDungeonItemCompass()) {
            if (!isDispPosInsideFlg()) {
                setDispPosInsideFlg_SE_On();
            }

            mIsCompass = dComIfGs_isDungeonItemCompass();
        }

        if (mIsMap != dComIfGs_isDungeonItemMap()) {
            if (!isDispPosInsideFlg()) {
                setDispPosInsideFlg_SE_On();
            }

            mIsMap = dComIfGs_isDungeonItemMap();
        }
    }
}

u8 dMeterMap_c::checkMoveStatus() {
    u8 rv;
    if (isShow(field_0x14)) {
        if (isEnableDispMapAndMapDispSizeTypeNo()) {
            if (isDispPosInsideFlg()) {
                rv = 1;
            } else {
                rv = 2;
            }
        } else {
            rv = 3;
        }
    } else {
        rv = 0;
    }
    return rv;
}

bool dMeterMap_c::isShow(u32 param_0) {
    if ((param_0 & 0x4000) || fopOvlpM_IsDoingReq() ||
        ((param_0 & 0x40) && dComIfGp_event_checkHind(0x100) &&
         !dComIfGp_event_chkEventFlag(0x40)) ||
        daPy_getPlayerActorClass()->getSumouMode() || (param_0 & 0x200000) || (param_0 & 0x100) ||
        (param_0 & 0x80) || (param_0 & 0x40000000) || (param_0 & 0x1000) || (param_0 & 0x100000) ||
        (param_0 & 0x20000) || (param_0 & 8) || (param_0 & 0x10) || (param_0 & 0x1000000) ||
        (param_0 & 0x800000) || (param_0 & 0x20) || (param_0 & 0x4000000) ||
        (param_0 & 0x10000000) || (param_0 & 0x800) || (param_0 & 0x20000000) ||
        daPy_getPlayerActorClass()->checkEnemyAttentionLock() || dMeter2Info_isGameStatus(2))
    {
        return false;
    }
    return true;
}

bool dMeterMap_c::isFmapScreen() {
    if (dStage_stagInfo_GetUpButton(dComIfGp_getStage()->getStagInfo()) == 0 ||
        dStage_stagInfo_GetUpButton(dComIfGp_getStage()->getStagInfo()) == 5 ||
        dStage_stagInfo_GetUpButton(dComIfGp_getStage()->getStagInfo()) == 3 ||
        dStage_stagInfo_GetUpButton(dComIfGp_getStage()->getStagInfo()) == 4 ||
        dStage_stagInfo_GetUpButton(dComIfGp_getStage()->getStagInfo()) == 6)
    {
        return true;
    }
    return false;
}

bool dMeterMap_c::isDmapScreen() {
    if (dStage_stagInfo_GetUpButton(dComIfGp_getStage()->getStagInfo()) == 1) {
        return true;
    }

    return false;
}

void dMeterMap_c::meter_map_move(u32 param_0) {
    if (isShow(param_0) && isMapOpenCheck()) {
        if (dMeter2Info_getPauseStatus() == 6) {
            if (!dMeter2Info_isSub2DStatus(1) && isFmapScreen()) {
                dMeter2Info_setMapStatus(3);
                dMeter2Info_setMapKeyDirection(0x400);
                Z2GetAudioMgr()->seStart(Z2SE_SY_MAP_OPEN_S, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f,
                                         0);
                dMeter2Info_set2DVibration();
            }
            dMeter2Info_resetPauseStatus();
        } else if (
            dMw_LEFT_TRIGGER() &&
            !dComIfGp_event_runCheck() &&
            !dMsgObject_isTalkNowCheck() &&
            (dMeter2Info_getMapStatus() == 0 || dMeter2Info_getMapStatus() == 1))
        {
            if (!dMeter2Info_isSub2DStatus(1)) {
                if (isFmapScreen() || isDmapScreen()) {
                    dMeter2Info_setMapStatus(2);
                    dMeter2Info_setMapKeyDirection(0x400);
                    Z2GetAudioMgr()->seStart(Z2SE_SY_MAP_OPEN_S, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                                -1.0f, 0);
                    dMeter2Info_set2DVibration();
                }
            }
        }
    }
}

void dMeterMap_c::keyCheck() {
    static dInputAction_c hud_map("HUD map");

    if (dMw_LEFT_TRIGGER() && !isEventRunCheck() &&
        (dMeter2Info_getMapStatus() == 0 || dMeter2Info_getMapStatus() == 1))
    {
        if (!dMeter2Info_isSub2DStatus(1) && (isFmapScreen() || isDmapScreen())) {
            dMeter2Info_setMapStatus(2);
            dMeter2Info_setMapKeyDirection(0x200);
            Z2GetAudioMgr()->seStart(Z2SE_SY_MAP_OPEN_L, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
    } else if ((hud_map.get()->checkTrig() || dMeter2Info_isTouchKeyCheck(13)) &&
               !dComIfGp_event_runCheck())
    {
        // HD: the small map has its own button, or is touched on the GamePad
        u32 is_touch = !hud_map.get()->checkTrig() && dMeter2Info_isTouchKeyCheck(13);

        if (isEnableDispMapAndMapDispSizeTypeNo()) {
            if (!isDispPosInsideFlg()) {
                setDispPosInsideFlg_SE_On();
                Z2GetAudioMgr()->seStart(Z2SE_SY_MAP_OPEN_S, NULL, is_touch, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
                dMeter2Info_set2DVibration();
            } else {
                setDispPosOutsideFlg_SE_On();
                Z2GetAudioMgr()->seStart(Z2SE_SY_MAP_CLOSE_S, NULL, is_touch, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
            }
        }
    }
}

// HD: new
bool dMeterMap_c::isDispMapInside() {
    return isMapOpenCheck() && isEnableDispMapAndMapDispSizeTypeNo() && !isDispPosInsideFlg();
}
