#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_map.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRAramArchive.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "d/actor/d_a_npc.h"
#include "d/d_com_inf_game.h"
#include "d/d_hd_trial.h"
#include "d/d_input_action.h"
#include "d/d_map.h"
#include "d/d_menu_fmap.h"
#include "d/d_menu_map_common.h"
#include "d/d_msg_string.h"
#include "d/d_pane_class.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_graphic.h"
#include <cmath>
#include <cstdio>
#include <cstring>

// HD: this file is new. It is the map of the field on the GamePad while the game is played.

// HD: how many souls of a region are found
void dHd_getPoeCount(int i_region, int* o_found, int* o_all);

int stricmp(const char* i_a, const char* i_b);
void JMAVECLerp(const Vec* i_a, const Vec* i_b, Vec* o_out, f32 i_rate);

// from the coordinates of the screens (808 x 448) to pixels of the GamePad
static const f32 PAD_SCALE_X = 854.0f / 808.0f;
static const f32 PAD_SCALE_Y = 480.0f / 448.0f;

static const int LEVEL_TRIAL = 10;  // the Cave of Shadows

static int getRoomNo() {
    fopAc_ac_c* player = dComIfGp_getLinkPlayer();
    if (player != NULL && player->current.roomNo > -1) {
        return player->current.roomNo;
    }
    return dComIfGp_getStartStageRoomNo();
}

static u8 getLevel() {
    return dComIfG_getHdTrial() != NULL ? LEVEL_TRIAL : dComIfGp_getNowLevel();
}

dGamepad_Fmap_c::dGamepad_Fmap_c(dCsr_mng_c::csr_c* i_csr) {
    mpCsr = i_csr;
    mpMapPicture = NULL;
    mpMapPane = NULL;
    mpMapScreen = NULL;
    mpMap = NULL;
    mpAnmCsr = NULL;
    mpBaseScreen = NULL;
    mpTouchObj = NULL;
    mpHeap = JKRCreateExpHeap(0x200000, mDoExt_getZeldaHeap(), false);
    mpString = new dMsgString_c();
    mWorldNameNo = 0;
    memset(mLevelNameNo, 0, sizeof(mLevelNameNo));
    memset(mSpot, 0, sizeof(mSpot));
    mIsDrag = false;
    mIsCenterMoved = false;
    mDragY = 0.0f;
    mDragX = 0.0f;
    mPlayerPos = cXyz::Zero;
    mCenter = cXyz::Zero;
    mCenterRate = 0.0f;
}

void dGamepad_Fmap_c::close() {
    if (mpTouchObj != NULL) {
        dCsr_mng_c::releaseObj(mpTouchObj);
        delete mpTouchObj;
        mpTouchObj = NULL;
    }
    delete mpAnmCsr;
    mpAnmCsr = NULL;
    delete mpMapPicture;
    mpMapPicture = NULL;
    delete mpMap;
    mpMap = NULL;
    mpMapPane = NULL;
    delete mpMapScreen;
    mpMapScreen = NULL;
    delete mpBaseScreen;
    mpBaseScreen = NULL;
    mWorldNameNo = 0;
    memset(mLevelNameNo, 0, sizeof(mLevelNameNo));
    memset(mSpot, 0, sizeof(mSpot));
}

dGamepad_Fmap_c::~dGamepad_Fmap_c() {
    close();
    delete mpString;
    mpString = NULL;
    mpHeap->destroy();
    mpHeap = NULL;
}

int dGamepad_Fmap_c::getSpotNo(const char* i_stage, int i_roomNo) {
    for (int i = 0; i < SPOT_MAX; i++) {
        if (stricmp(mSpot[i].mStageName, i_stage) == 0 &&
            (mSpot[i].mRoomNo == 0xff || mSpot[i].mRoomNo == i_roomNo))
        {
            return i;
        }
    }
    return -1;
}

void dGamepad_Fmap_c::moveText() {
    u8 level = getLevel();
    u8 room_no = getRoomNo();
    bool is_new = level != mLevel || room_no != mRoomNo ||
                  stricmp(mStageName, dComIfGp_getStartStageName()) != 0;

    int region = level - 1;
    if (is_new) {
        if (region >= 0 && region < LEVEL_MAX) {
            mpString->getString(mLevelNameNo[region], mpLevelText, NULL, NULL, NULL, 0);
        }
        u32 spot = getSpotNo(dComIfGp_getStartStageName(), room_no);
        if (spot < SPOT_MAX) {
            mpString->getString(mSpot[spot].mNameNo, mpSpotText, NULL, NULL, NULL, 0);
        }
    }

    int found = 0;
    int all = 0;
    if (daNpcT_chkEvtBit(0x1c8) && dComIfG_getHdTrial() == NULL) {
        dHd_getPoeCount(region, &found, &all);
    }
    if (mPoeFound != found || mPoeAll != all || is_new) {
        J2DPane* poe_count = mpMapScreen->search(MULTI_CHAR('poecnt_n'));
        J2DTextBox* poe_text = static_cast<J2DTextBox*>(mpMapScreen->search(MULTI_CHAR('poecnt_t')));
        if (poe_count != NULL) {
            if (all > 0 && poe_text != NULL) {
                char buf[8];
                sprintf(buf, "%d/%d", found, all);
                poe_text->setString(buf);
                poe_count->show();
            } else {
                poe_count->hide();
            }
        }
        mPoeAll = all;
        mPoeFound = found;
    }

    mpBaseScreen->search(MULTI_CHAR('zoom_out'))->setAlpha(mpMap->getZoom() == 0 ? 0x5c : 0xff);
    mpBaseScreen->search(MULTI_CHAR('zoom_in'))->setAlpha(mpMap->getZoom() == 1 ? 0x5c : 0xff);

    if (is_new) {
        mLevel = level;
        mRoomNo = room_no;
        strcpy(mStageName, dComIfGp_getStartStageName());
    }
}

void dGamepad_Fmap_c::move(bool i_isShown) {
    if (mpMap == NULL || !i_isShown) {
        return;
    }

    JKRHeap* heap = mDoExt_setCurrentHeap(mpHeap);
    moveText();

    Vec player_pos = dMapInfo_n::getMapPlayerPos();
    Vec center;
    JMAVECLerp(&player_pos, &mCenter, &center, mCenterRate);
    mpMap->_move(center.x, center.z, dComIfGp_roomControl_getStayNo(), center.y);

    if (mIsCenterMoved) {
        // until the player walks on
        mIsCenterMoved = PSVECSquareDistance(&mPlayerPos, &player_pos) < 25.0f;
    } else {
        f32 rate = mCenterRate - 0.1f;
        mCenterRate = rate >= 0.0f ? rate : 0.0f;
    }

    if (mpMap->getZoom() != 0 && dComIfGs_getOptPointer() && mpTouchObj->isLinked() &&
        mpCsr->m_action.get()->checkHold())
    {
        J2DPane* pane = mpMapScreen->search(MULTI_CHAR('center_n'));
        CPaneMgr mgr;
        Mtx mtx;
        Vec min = mgr.getGlobalVtx(pane, &mtx, 0, true, 0);
        Vec max = mgr.getGlobalVtx(pane, &mtx, 3, true, 0);

        dInputStick_c pos = {0.0f, 0.0f};
        pos = mpCsr->m_action.get()->getStick();
        mDoGph_touchToScreen(&pos.x, &pos.y);
        if (!g_mapNotMirrored) {
            f32 middle = min.x + (max.x - min.x) * 0.5f;
            pos.x = middle + middle - pos.x;
        }

        if (mIsDrag) {
            f32 x = mCenter.x + (mDragX - pos.x) * mpMap->getCmPerTexel();
            f32 z = mCenter.z + (mDragY - pos.y) * mpMap->getCmPerTexel();
            x = dMpath_c::getMinX() - x >= 0.0f ? dMpath_c::getMinX() : x;
            mCenter.x = x - dMpath_c::getMaxX() >= 0.0f ? dMpath_c::getMaxX() : x;
            z = dMpath_c::getMinZ() - z >= 0.0f ? dMpath_c::getMinZ() : z;
            mCenter.z = z - dMpath_c::getMaxZ() >= 0.0f ? dMpath_c::getMaxZ() : z;
            mDragX = pos.x;
            mDragY = pos.y;
            mCenterRate = 1.0f;
            mDoAud_seStartLevel(Z2SE_SY_MAP_SCROLL, NULL, 0, 0);
        } else if (pos.x >= min.x && pos.x <= max.x && pos.y >= min.y && pos.y <= max.y) {
            mIsDrag = true;
            mDragX = pos.x;
            mDragY = pos.y;
            JMAVECLerp(&player_pos, &mCenter, &mCenter, mCenterRate);
            mCenterRate = 1.0f;
            mDoAud_seStart(Z2SE_SY_MAP_DPD_HOLD_ON, NULL, 0, 0);
            if (!mIsCenterMoved) {
                mPlayerPos = player_pos;
                mIsCenterMoved = true;
            }
        }
    } else {
        if (mIsDrag) {
            mDoAud_seStart(Z2SE_SY_MAP_DPD_HOLD_OFF, NULL, 0, 0);
        }
        mIsDrag = false;
        mIsCenterMoved &= mpMap->getZoom() != 0;
    }

    mpTouchObj->m_is_calc = false;
    mpTouchObj->calc();
    if (mpCsr->m_pointed_obj != NULL) {
        J2DPane* pane = ((dCsr_mng_c::bloObj_c*)mpCsr->m_pointed_obj)->m_pane_handle;
        if (pane->mInfoTag == MULTI_CHAR('N_zoom_I')) {
            if (mpMap->getZoom() == 0) {
                mpMap->setZoom(1);
                g_dComIfG_gameInfo.info.getPlayer().getPlayerStatusA().setMapZoom(mpMap->getZoom());
                mDoAud_seStart(Z2SE_SY_MAP_ZOOMIN, NULL, 0, 0);
            }
        } else if (pane->mInfoTag == MULTI_CHAR('N_zoom_O')) {
            if (mpMap->getZoom() == 1) {
                mpMap->setZoom(0);
                g_dComIfG_gameInfo.info.getPlayer().getPlayerStatusA().setMapZoom(mpMap->getZoom());
                mDoAud_seStart(Z2SE_SY_MAP_ZOOMOUT, NULL, 0, 0);
            }
        }
    }

    mDoExt_setCurrentHeap(heap);
}

void dGamepad_Fmap_c::draw(bool i_isFrame) {
    if (mpMap == NULL) {
        return;
    }

    mpMap->_draw(true);
    J2DGrafContext* graf = dComIfGp_getCurrentGrafPort();
    graf->setPort();
    if (i_isFrame) {
        mpBaseScreen->draw(0.0f, 0.0f, dComIfGp_getCurrentGrafPort());
    }
    if (mpMapPicture != NULL && mpMapPane != NULL) {
        // the map lies on whole pixels of the GamePad
        Vec pos = mpMapPane->getGlbVtx(0);
        f32 x = (f32)floor((pos.x + 100.0f) * PAD_SCALE_X) * (1.0f / PAD_SCALE_X) - 100.0f;
        f32 y = (f32)floor(pos.y * PAD_SCALE_Y) * (1.0f / PAD_SCALE_Y);
        f32 width = mpMapPicture->getTexture(0)->getWidth() * (1.0f / PAD_SCALE_X);
        f32 height = mpMapPicture->getTexture(0)->getHeight() * (1.0f / PAD_SCALE_Y);
        mpMapPicture->draw(x, y, width, height, false, false, false);
    }
    mpMapScreen->draw(0.0f, 0.0f, dComIfGp_getCurrentGrafPort());
}

void dGamepad_Fmap_c::readFieldData() {
    u8 buf[0x800] ATTRIBUTE_ALIGN(32);
    dComIfGp_getFieldMapArchive2()->readResource(buf, sizeof(buf), "dat/field.dat");
    dMenu_Fmap_field_data_c* field = (dMenu_Fmap_field_data_c*)buf;
    mWorldNameNo = field->mWorldNameNo;

    dMenu_Fmap_field_region_data_c* region =
        (dMenu_Fmap_field_region_data_c*)(buf + field->mRegionDataOffset);
    for (int i = 0; i < region->mCount; i++) {
        u32 no = region->mData[i].mTextureReadNum - 1;
        if (no < 9) {
            mLevelNameNo[no] = region->mData[i].mTitleName;
        }
    }

    dMenuMapCommon_c::Stage_c* stage = (dMenuMapCommon_c::Stage_c*)(buf + field->mStageDataOffset);
    for (int i = 0; i < stage->mCount && i < SPOT_MAX; i++) {
        strcpy(mSpot[i].mStageName, stage->mData[i].mName);
        mSpot[i].mRoomNo = stage->mData[i].mRoomNo;
        mSpot[i].mNameNo = stage->mData[i].mAreaName;
        mSpot[i].field_0x9 = stage->mData[i].mRegionNo;
    }
    dComIfGp_getFieldMapArchive2()->removeResource(buf);

    // the two regions that are not in the file
    mLevelNameNo[8] = 0x592;
    mLevelNameNo[9] = 0x19d;
}

void dGamepad_Fmap_c::create() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpHeap);
    readFieldData();

    mpBaseScreen = new J2DScreen();
    mpBaseScreen->setPriority("zelda_map_base_revo.blo", 0x20000, dComIfGp_getPadFmapResArchive());
    mpMapScreen = new J2DScreen();
    mpMapScreen->setPriority("zelda_map_map.blo", 0x20000, dComIfGp_getPadFmapResArchive());
    mpMapScreen->search(MULTI_CHAR('center_n'))->hide();
    mpMapScreen->search(MULTI_CHAR('map_icon'))->hide();
    mpMapPane = mpMapScreen->search(MULTI_CHAR('map_aria'));
    mpMapPane->hide();

    if (dComIfGp_getLanguage() != 0) {
        mpLevelText = static_cast<J2DTextBox*>(mpBaseScreen->search(MULTI_CHAR('f_t_00')));
        mpSpotText = static_cast<J2DTextBox*>(mpBaseScreen->search(MULTI_CHAR('t_spot1')));
        mpBaseScreen->search(MULTI_CHAR('t_t00'))->hide();
        mpBaseScreen->search(MULTI_CHAR('t_spot0'))->hide();
    } else {
        mpLevelText = static_cast<J2DTextBox*>(mpBaseScreen->search(MULTI_CHAR('t_t00')));
        mpSpotText = static_cast<J2DTextBox*>(mpBaseScreen->search(MULTI_CHAR('t_spot0')));
        mpBaseScreen->search(MULTI_CHAR('f_t_00'))->hide();
        mpBaseScreen->search(MULTI_CHAR('t_spot1'))->hide();
    }

    mLevel = getLevel();
    strcpy(mStageName, dComIfGp_getStartStageName());
    mRoomNo = getRoomNo();

    mpLevelText->setFont(mDoExt_getSubFont());
    mpLevelText->setString(0x20, "");
    u32 region = mLevel - 1;
    if (region < LEVEL_MAX) {
        mpString->getString(mLevelNameNo[region], mpLevelText, NULL, NULL, NULL, 0);
    }
    if (dComIfG_getHdTrial() != NULL && dComIfGp_getLanguage() == 5) {
        J2DTextBox::TFontSize size;
        mpLevelText->getFontSize(size);
        mpLevelText->setFontSize(size.mSizeX * 0.95f, size.mSizeY);
    }

    mpSpotText->setFont(mDoExt_getSubFont());
    mpSpotText->setString(0x20, "");
    u32 spot = getSpotNo(mStageName, mRoomNo);
    if (spot <= SPOT_MAX) {
        mpString->getString(mSpot[spot].mNameNo, mpSpotText, NULL, NULL, NULL, 0);
    }

    mpMapScreen->search(MULTI_CHAR('poecnt_n'))->hide();
    static_cast<J2DTextBox*>(mpMapScreen->search(MULTI_CHAR('poecnt_t')))->setFont(mDoExt_getSubFont());

    mpMapPicture = new J2DPicture();
    CPaneMgr mgr;
    Mtx mtx;
    Vec min = mgr.getGlobalVtx(mpMapPane, &mtx, 0, true, 0);
    Vec max = mgr.getGlobalVtx(mpMapPane, &mtx, 3, true, 0);
    int width = (max.x - min.x) * PAD_SCALE_X;
    int height = (max.y - min.y) * PAD_SCALE_Y;
    mpMap = new dMap_c(width, height, width, height, 1);
    mpMap->mIsWideLine = false;
    mpMapPicture->changeTexture(mpMap->getResTIMGPointer(), 0);

    mpAnmCsr = new dComIfG_inf_c::baseCsr_c(0, "LEGACY_cursor");
    static_cast<dComIfG_inf_c::baseCsr_c*>(mpAnmCsr)->create();
    mpTouchObj = new dCsr_mng_c::bloObj_c();
    mpTouchObj->create(mpBaseScreen, 2, 0, 0);

    mpMapScreen->search(MULTI_CHAR('poecnt_n'))->hide();
    static_cast<J2DTextBox*>(mpMapScreen->search(MULTI_CHAR('poecnt_t')))->setFont(mDoExt_getSubFont());

    mPoeFound = 0;
    mPoeAll = 0;
    mDragX = 0.0f;
    mIsDrag = false;
    mDragY = 0.0f;
    mIsCenterMoved = false;
    mPlayerPos = cXyz::Zero;
    mCenter = cXyz::Zero;
    mCenterRate = 0.0f;
    mDoExt_setCurrentHeap(heap);
}

void dGamepad_Fmap_c::open() {
    close();
    create();
}
