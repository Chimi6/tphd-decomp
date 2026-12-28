/**
 * d_menu_collect.cpp
 * Collection Menu
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_menu_collect.h"
#include "JSystem/J3DGraphLoader/J3DModelLoader.h"
#include "JSystem/J3DGraphLoader/J3DAnmLoader.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "JSystem/JKernel/JKRSolidHeap.h"
#include "d/actor/d_a_alink.h"
#include "d/actor/d_a_horse.h"
#include "d/actor/d_a_npc_maro.h"
#include "d/d_select_cursor.h"
#include "d/d_cursor_mng.h"
#include "d/d_hd_pad.h"
#include "d/d_map_gx.h"
#include "d/d_menu_fishing.h"
#include "d/d_menu_insect.h"
#include "d/d_menu_letter.h"
#include "d/d_menu_option.h"
#include "d/d_menu_save.h"
#include "d/d_menu_skill.h"
#include "d/d_meter_HIO.h"
#include "d/d_msg_class.h"
#include "d/d_msg_object.h"
#include "d/d_msg_scrn_base.h"
#include "d/d_msg_string.h"
#include "d/d_pane_class.h"
#include "d/d_item.h"
#include "d/d_lib.h"
#include "d/d_meter2_info.h"
#include <os.h>
#include <cstring>
#include "m_Do/m_Do_graphic.h"
#include "m_Do/m_Do_mtx.h"
#include "JSystem/J2DGraph/J2DAnmLoader.h"
#include "JSystem/J2DGraph/J2DGrafContext.h"
#include "d/d_menu_stamp.h"
#include "d/d_menu_window.h"
#include "JSystem/J3DGraphBase/J3DMaterial.h"

bool g_menu3DModel;

static dComIfG_inf_c::baseCsr_c* l_anmCsr;
static dCsr_mng_c::csr_c* l_csr;
static dCsr_mng_c::bloObj_c* l_bloObj;

#include "d/d_hd_los.h"
#include "d/d_hd_screen.h"
#include "d/d_hd_trial.h"

// HD: a figure cannot be read here: bosses, minigames, rides and the like
bool dMenu_Collect_isNoFigure() {
    if (strcmp(dComIfGp_getStartStageName(), "D_MN09A") == 0 ||
        strcmp(dComIfGp_getStartStageName(), "D_MN09B") == 0 ||
        strcmp(dComIfGp_getStartStageName(), "D_MN09C") == 0 ||
        strcmp(dComIfGp_getStartStageName(), "F_SP200") == 0)
    {
        return true;
    }

    int roomNo = dComIfGp_getStartStageRoomNo();
    if (strncmp(dComIfGp_getStartStageName(), "D_MN", 4) == 0 && roomNo >= 50 && roomNo <= 52) {
        return true;
    }
    if (strcmp(dComIfGp_getStartStageName(), "D_MN08A") == 0 && roomNo == 10) {
        return true;
    }
    if (strcmp(dComIfGp_getStartStageName(), "D_MN08D") == 0) {
        return true;
    }

    daAlink_c* link = (daAlink_c*)dComIfGp_getLinkPlayer();
    if (link != NULL) {
        if (roomNo == 1 && strcmp(dComIfGp_getStartStageName(), "F_SP112") == 0) {
            return true;
        }
        if (link->checkCanoeRide() && (strcmp(dComIfGp_getStartStageName(), "F_SP127") == 0 ||
                                       strcmp(dComIfGp_getStartStageName(), "F_SP115") == 0))
        {
            return true;
        }
    }

    daHorse_c* horse = dComIfGp_getHorseActor();
    if (horse != NULL && horse->checkRodeoMode()) {
        return true;
    }

    daNpc_Maro_c* maro = (daNpc_Maro_c*)fopAcM_SearchByName(fpcNm_NPC_MARO_e);
    if (strcmp(dComIfGp_getStartStageName(), "F_SP109") == 0 && maro != NULL &&
        maro->getType() == 8 && daNpcT_chkTmpBit(0x3C))
    {
        return true;
    }

    if (dComIfG_play_c::getLayerNo(0) == 0 && roomNo == 0 &&
        strcmp(dComIfGp_getStartStageName(), "F_SP115") == 0 && dComIfGs_isOneZoneSwitch(0, 3) &&
        link->checkCokkoGlide())
    {
        return true;
    }
    if (link->getSumouCameraMode()) {
        return true;
    }
    if (dComIfG_play_c::getLayerNo(0) == 0 && roomNo == 1 &&
        strcmp(dComIfGp_getStartStageName(), "F_SP114") == 0 &&
        (link->checkBoardRide() || link->checkBoardRestart()))
    {
        return true;
    }
    if (dComIfG_play_c::getLayerNo(0) == 0 && roomNo == 1 &&
        strcmp(dComIfGp_getStartStageName(), "F_SP117") == 0 && dComIfGs_isOneZoneSwitch(1, 1))
    {
        return true;
    }

    int timerMode = dComIfG_getTimerMode();
    return timerMode >= 2 && timerMode <= 6;
}

// HD: the floor of the Cave of Shadows that the player is on
int dMenu_Collect_getLosFloor() {
    int roomNo;
    fopAc_ac_c* player = dComIfGp_getLinkPlayer();
    if (player == NULL || (roomNo = fopAcM_GetRoomNo(player)) < 0) {
        roomNo = dComIfGp_getStartStageRoomNo();
    }
    return dHdLos_getFloor(roomNo);
}

typedef void (dMenu_Collect2D_c::*initFunc)();
static initFunc init[] = {
    &dMenu_Collect2D_c::wait_init,          &dMenu_Collect2D_c::save_open_init,
    &dMenu_Collect2D_c::save_move_init,     &dMenu_Collect2D_c::save_close_init,
    &dMenu_Collect2D_c::option_open_init,   &dMenu_Collect2D_c::option_move_init,
    &dMenu_Collect2D_c::option_close_init,  &dMenu_Collect2D_c::letter_open_init,
    &dMenu_Collect2D_c::letter_move_init,   &dMenu_Collect2D_c::letter_close_init,
    &dMenu_Collect2D_c::fishing_open_init,  &dMenu_Collect2D_c::fishing_move_init,
    &dMenu_Collect2D_c::fishing_close_init, &dMenu_Collect2D_c::skill_open_init,
    &dMenu_Collect2D_c::skill_move_init,    &dMenu_Collect2D_c::skill_close_init,
    &dMenu_Collect2D_c::insect_open_init,   &dMenu_Collect2D_c::insect_move_init,
    &dMenu_Collect2D_c::insect_close_init,  &dMenu_Collect2D_c::stamp_open_init,
    &dMenu_Collect2D_c::stamp_move_init,    &dMenu_Collect2D_c::stamp_close_init};

typedef void (dMenu_Collect2D_c::*collectProcFunc)();
static collectProcFunc process[] = {
    &dMenu_Collect2D_c::wait_proc,          &dMenu_Collect2D_c::save_open_proc,
    &dMenu_Collect2D_c::save_move_proc,     &dMenu_Collect2D_c::save_close_proc,
    &dMenu_Collect2D_c::option_open_proc,   &dMenu_Collect2D_c::option_move_proc,
    &dMenu_Collect2D_c::option_close_proc,  &dMenu_Collect2D_c::letter_open_proc,
    &dMenu_Collect2D_c::letter_move_proc,   &dMenu_Collect2D_c::letter_close_proc,
    &dMenu_Collect2D_c::fishing_open_proc,  &dMenu_Collect2D_c::fishing_move_proc,
    &dMenu_Collect2D_c::fishing_close_proc, &dMenu_Collect2D_c::skill_open_proc,
    &dMenu_Collect2D_c::skill_move_proc,    &dMenu_Collect2D_c::skill_close_proc,
    &dMenu_Collect2D_c::insect_open_proc,   &dMenu_Collect2D_c::insect_move_proc,
    &dMenu_Collect2D_c::insect_close_proc,  &dMenu_Collect2D_c::stamp_open_proc,
    &dMenu_Collect2D_c::stamp_move_proc,    &dMenu_Collect2D_c::stamp_close_proc,
};

// HD: the menus' own entry of the interface manager, in d_menu_window
void dMw_openMenuUi();
void dMw_closeMenuUi();

static dHdUiHandle_c l_collectUi;

dMenu_Collect2D_c::dMenu_Collect2D_c(JKRExpHeap* param_0, STControl* param_1, CSTControl* param_2) {
    mpHeap = param_0;
    mpStick = param_1;
    mpCStick = param_2;
    field_0xc = NULL;
    mIsWolf = daPy_py_c::checkNowWolf();
    mLinkGlobalCenterPos.set(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < 2; i++) {
        field_0x44[i] = 1.0f;
        field_0x4c[i] = 1.0f;
    }
    mBlueSmokePosX = 0.0f;
    mBlueSmokePosY = 0.0f;
    mBlueSmokeScale = 1.0f;
    mBlueSmokeAlpha = 1.0f;
    mHeartVesselPosX = 0.0f;
    mHeartVesselPosY = 0.0f;
    mHeartVesselScale = 1.0f;
    mHeartPiecePosX = 0.0f;
    mHeartPiecePosY = 0.0f;
    mHeartPieceScale = 1.0f;
    mpSubHeap = JKRCreateExpHeap(0x0005F000, mpHeap, 0);
    if (l_collectUi.mpEntry == NULL) {
        dHdUiHandle_c handle;
        handle.mpName = "Collection";
        handle.field_0x08 = 0;
        g_dHdUiMgr->find(&handle, "Collection");
        l_collectUi = handle;
    }
    dMw_openMenuUi();
    g_dHdUiMgr->regist(&l_collectUi);
}


dMenu_Collect2D_c::~dMenu_Collect2D_c() {
    g_dHdUiMgr->release(&l_collectUi);
    dMw_closeMenuUi();
    if (mpSubHeap) {
        mDoExt_destroyExpHeap(mpSubHeap);
        mpSubHeap = NULL;
    }
}

dMenu_CollectFrame_c::dMenu_CollectFrame_c(J2DPicture* i_picture) {
    mpTimg = (ResTIMG*)i_picture->getTexture(0)->getTexInfo();
    mWhite = i_picture->getWhite();
    mWidth = i_picture->getWidth();
    mHeight = i_picture->getHeight();
}

void dMenu_CollectFrame_c::apply(J2DPicture* i_picture) {
    i_picture->changeTexture(mpTimg, 0);
    i_picture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), mWhite);
    f32 moveX = i_picture->getWidth() - mWidth;
    f32 moveY = i_picture->getHeight() - mHeight;
    i_picture->add(moveX * 0.5f, moveY * 0.5f);
    i_picture->resize(mWidth, mHeight);
}

void dMenu_Collect2D_c::_create() {
    mpHeap->getTotalFreeSize();
    mpScreen = new J2DScreen();
    mpScreen->setPriority("zelda_collect_soubi_screen_revo.blo", 0x1020000,
                          dComIfGp_getCollectResArchive());
    mpClothesFrame[0] = (J2DPicture*)mpScreen->search(MULTI_CHAR('ar_01'));
    mpClothesFrame[1] = (J2DPicture*)mpScreen->search(MULTI_CHAR('ar_equip'));
    mpClothesFrame[2] = (J2DPicture*)mpScreen->search(MULTI_CHAR('ar_02'));
    mpShieldFrame[0] = (J2DPicture*)mpScreen->search(MULTI_CHAR('sh_01'));
    mpShieldFrame[1] = (J2DPicture*)mpScreen->search(MULTI_CHAR('sh_equip'));
    mpSwordFrame[0] = (J2DPicture*)mpScreen->search(MULTI_CHAR('sw_equip'));
    mpSwordFrame[1] = (J2DPicture*)mpScreen->search(MULTI_CHAR('sw_01'));
    mFrameOn = dMenu_CollectFrame_c(mpClothesFrame[1]);
    mFrameOff = dMenu_CollectFrame_c(mpClothesFrame[0]);
    dPaneClass_showNullPane(mpScreen);

    // HD: cursor for the GamePad
    l_anmCsr = new dComIfG_inf_c::baseCsr_c(0, "LEGACY_cursor");
    l_anmCsr->create();
    l_csr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    l_csr->set(l_anmCsr, 2, 0, 0);
    dCsr_mng_c::entryCsr(l_csr);
    l_bloObj = new dCsr_mng_c::bloObj_c();
    l_bloObj->create(mpScreen, 2, 0, 0);
    dCsr_mng_c::entryObj(l_bloObj);

    mpScreenIcon = new J2DScreen();
    mpScreenIcon->setPriority("zelda_collect_soubi_do_icon_parts_revo.blo", 0x20000,
                              dComIfGp_getCollectResArchive());
    mpButtonAB[0] = new CPaneMgr(mpScreenIcon, MULTI_CHAR('g_abtn_n'), 0, NULL);
    mpButtonText[0] = new CPaneMgr(mpScreenIcon, MULTI_CHAR('a_text_n'), 0, NULL);
    mpButtonAB[1] = new CPaneMgr(mpScreenIcon, MULTI_CHAR('g_bbtn_n'), 0, NULL);
    mpButtonText[1] = new CPaneMgr(mpScreenIcon, MULTI_CHAR('b_text_n'), 0, NULL);
    dPaneClass_showNullPane(mpScreenIcon);
    mpDraw2DTop = new dMenu_Collect2DTop_c(this);
    ResTIMG* image = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti");
    mpBlackTex = new J2DPicture(image);
    mpBlackTex->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0, 0, 0, 255));
    mpBlackTex->setAlpha(0);
    mpDrawCursor = new dSelect_cursor_c(2, 1.0f, NULL);
    mpString = new dMsgString_c();
    mpSaveScrn = NULL;
    mpOptionScrn = NULL;
    mpLetterScrn = NULL;
    mpFishingScrn = NULL;
    mpSkillScrn = NULL;
    mpInsectScrn = NULL;
    mpStampScrn = NULL;
    mProcess = 0;
    animationSet();
    screenSet();
    initialize();
    setHIO(true);
    g_menu3DModel = true;
}

void dMenu_Collect2D_c::_delete() {
    mpHeap->getTotalFreeSize();
    g_menu3DModel = false;
    dMeter2Info_setCollectCursorPosXY(mCursorX, mCursorY);
    if (l_bloObj != NULL) {
        dCsr_mng_c::releaseObj(l_bloObj);
        delete l_bloObj;
        l_bloObj = NULL;
    }
    dCsr_mng_c::releaseCsr(l_csr);
    delete l_csr;
    l_csr = NULL;
    delete l_anmCsr;
    l_anmCsr = NULL;
    delete mpScreen;
    mpScreen = NULL;
    delete mpScreenIcon;
    mpScreenIcon = NULL;
    for (int i = 0; i < 2; i++) {
        if (mpButtonAB[i]) {
            delete mpButtonAB[i];
            mpButtonAB[i] = NULL;
        }
        if (mpButtonText[i]) {
            delete mpButtonText[i];
            mpButtonText[i] = NULL;
        }
    }
    delete mpSaveLight;
    delete mpOptionLight;
    delete mpDraw2DTop;
    mpDraw2DTop = NULL;
    delete mpBlackTex;
    mpBlackTex = NULL;
    delete mpDrawCursor;
    mpDrawCursor = NULL;
    delete mpString;
    mpString = NULL;
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpSaveScrn) {
        mpSaveScrn->_delete();
        delete mpSaveScrn;
        mpSaveScrn = NULL;
        mpSubHeap->freeAll();
    }
    if (mpOptionScrn) {
        mpOptionScrn->_delete();
        delete mpOptionScrn;
        mpOptionScrn = NULL;
        mpSubHeap->freeAll();
    }
    if (mpLetterScrn) {
        delete mpLetterScrn;
        mpLetterScrn = NULL;
        mpSubHeap->freeAll();
    }
    if (mpStampScrn) {
        delete mpStampScrn;
        mpStampScrn = NULL;
        mpSubHeap->freeAll();
    }
    if (mpFishingScrn) {
        delete mpFishingScrn;
        mpFishingScrn = NULL;
        mpSubHeap->freeAll();
    }
    if (mpSkillScrn) {
        delete mpSkillScrn;
        mpSkillScrn = NULL;
        mpSubHeap->freeAll();
    }
    if (mpInsectScrn) {
        delete mpInsectScrn;
        mpInsectScrn = NULL;
        mpSubHeap->freeAll();
    }
    mDoExt_setCurrentHeap(heap);
    delete mpAnmKey;
    mpAnmKey = NULL;
    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 5; j++) {
            if (mpSelPm[i][j]) {
                delete mpSelPm[i][j];
                mpSelPm[i][j] = NULL;
            }
        }
    }
    delete mpLinkPm;
    mpLinkPm = NULL;
    delete mpMaskPm;
    mpMaskPm = NULL;
    delete mpModelBg;
    mpModelBg = NULL;
    delete mpHeartParent;
    mpHeartParent = NULL;
    delete mpHeartPiece;
    mpHeartPiece = NULL;
    dComIfGp_getCollectResArchive()->removeResourceAll();
}

void dMenu_Collect2D_c::initialize() {
    (this->*init[mProcess])();
}

bool dMenu_Collect2D_c::isFishIconVisible() {
    if (dComIfGs_getFishNum(0) || dComIfGs_getFishNum(1) || dComIfGs_getFishNum(2) ||
        dComIfGs_getFishNum(3) || dComIfGs_getFishNum(4) || dComIfGs_getFishNum(5) ||
        g_drawHIO.mFishListScreen.mDebug)
    {
        return true;
    }
    return false;
}

bool dMenu_Collect2D_c::isSkillIconVisible() {
        /* dSv_event_flag_c::F_0338 - Secret techniques - Obtained 1 secret techinques - Shield attack */
    if (dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[338]) ||
        /* dSv_event_flag_c::F_0339 - Secret techniques - Obtained 2 secret techinques */
        dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[339]) ||
        /* dSv_event_flag_c::F_0340 - Secret techniques - Obtained 3 secret techinques */
        dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[340]) ||
        /* dSv_event_flag_c::F_0341 - Secret techniques - Obtained 4 secret techinques */
        dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[341]) ||
        /* dSv_event_flag_c::F_0342 - Secret techniques - Obtained 5 secret techinques */
        dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[342]) ||
        /* dSv_event_flag_c::F_0343 - Secret techniques - Obtained 6 secret techinques */
        dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[343]) ||
        /* dSv_event_flag_c::F_0344 - Secret techniques - Obtained 7 secret techinques */
        dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[344]))
    {
        return true;
    }
    return false;
}

bool dMenu_Collect2D_c::isInsectIconVisible() {
    return dMenu_Insect_c::getGetInsectNum();
}

u8 dMenu_Collect2D_c::isStampIconVisible() {
    return dComIfGs_getStampNum() != 0;
}

void dMenu_Collect2D_c::screenSet() {
    static const u64 text_sv[3] = {MULTI_CHAR('sav_0'), MULTI_CHAR('sav_1'), MULTI_CHAR('sav_2')};
    static const u64 text_op[3] = {MULTI_CHAR('opt_0'), MULTI_CHAR('opt_1'), MULTI_CHAR('opt_2'),};
    static const u64 ftext_sv[3] = {MULTI_CHAR('f_sav_0'), MULTI_CHAR('f_sav_1'), MULTI_CHAR('f_sav_2')};
    static const u64 ftext_op[3] = {MULTI_CHAR('f_opt_0'), MULTI_CHAR('f_opt_1'), MULTI_CHAR('f_opt_2')};
    static const u64 text_a_tag[2] = {MULTI_CHAR('cont_at1'), MULTI_CHAR('cont_at')};
    static const u64 text_b_tag[2] = {MULTI_CHAR('cont_bt1'), MULTI_CHAR('cont_bt')};

#if REGION_JPN
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('t_t00')))->setFont(mDoExt_getRubyFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('t_t00')))->setString(0x20, "");
    dMeter2Info_getStringKanji(
        0x3E1, static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('t_t00')))->getStringPtr(), NULL);
    mpScreen->search(MULTI_CHAR('f_t00'))->hide();
#else
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('f_t00')))->setFont(mDoExt_getRubyFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('f_t00')))->setString(0x20, "");
    dMeter2Info_getStringKanji(
        0x3E1, static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('f_t00')))->getStringPtr(), NULL);
    mpScreen->search(MULTI_CHAR('t_t00'))->hide();
#endif

    for (int i = 0; i < 3; i++) {
#if REGION_JPN
        static_cast<J2DTextBox*>(mpScreen->search(text_sv[i]))->setFont(mDoExt_getMesgFont());
        static_cast<J2DTextBox*>(mpScreen->search(text_op[i]))->setFont(mDoExt_getMesgFont());
        static_cast<J2DTextBox*>(mpScreen->search(text_sv[i]))->setString(0x20, "");
        static_cast<J2DTextBox*>(mpScreen->search(text_op[i]))->setString(0x20, "");
        dMeter2Info_getStringKanji(
            0x60, static_cast<J2DTextBox*>(mpScreen->search(text_sv[i]))->getStringPtr(), NULL);
        dMeter2Info_getStringKanji(
            0x5F, static_cast<J2DTextBox*>(mpScreen->search(text_op[i]))->getStringPtr(), NULL);
        mpScreen->search(ftext_sv[i])->hide();
        mpScreen->search(ftext_op[i])->hide();
#else
        static_cast<J2DTextBox*>(mpScreen->search(ftext_sv[i]))->setFont(mDoExt_getMesgFont());
        static_cast<J2DTextBox*>(mpScreen->search(ftext_op[i]))->setFont(mDoExt_getMesgFont());
        static_cast<J2DTextBox*>(mpScreen->search(ftext_sv[i]))->setString(0x20, "");
        static_cast<J2DTextBox*>(mpScreen->search(ftext_op[i]))->setString(0x20, "");
        dMeter2Info_getStringKanji(
            0x60, static_cast<J2DTextBox*>(mpScreen->search(ftext_sv[i]))->getStringPtr(), NULL);
        dMeter2Info_getStringKanji(
            0x5F, static_cast<J2DTextBox*>(mpScreen->search(ftext_op[i]))->getStringPtr(), NULL);
        if (dComIfG_getHdTrial() != NULL) {
            // HD: the save entry can be switched off, then it is grey
            static_cast<J2DTextBox*>(mpScreen->search(ftext_sv[i]))
                ->setFontColor(JUtility::TColor(127, 127, 127, 255),
                               JUtility::TColor(127, 127, 127, 255));
        }
        mpScreen->search(text_sv[i])->hide();
        mpScreen->search(text_op[i])->hide();
#endif
    }

    for (int i = 0; i < 2; i++) {
        static_cast<J2DTextBox*>(mpScreenIcon->search(text_a_tag[i]))
            ->setFont(mDoExt_getMesgFont());
        static_cast<J2DTextBox*>(mpScreenIcon->search(text_b_tag[i]))
            ->setFont(mDoExt_getMesgFont());
        static_cast<J2DTextBox*>(mpScreenIcon->search(text_a_tag[i]))->setString(0x20, "");
        static_cast<J2DTextBox*>(mpScreenIcon->search(text_b_tag[i]))->setString(0x20, "");
    }

#if REGION_JPN
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n00')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n01')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n02')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n03')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n00')))->setString(0x20, "");
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n01')))->setString(0x20, "");
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n02')))->setString(0x20, "");
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n03')))->setString(0x20, "");
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('i_text1')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('i_text0')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('i_text1')))->setString(0x100, "");
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('i_text0')))->setString(0x100, "");

    mpScreen->search(MULTI_CHAR('item_n04'))->hide();
    mpScreen->search(MULTI_CHAR('item_n05'))->hide();
    mpScreen->search(MULTI_CHAR('item_n06'))->hide();
    mpScreen->search(MULTI_CHAR('item_n07'))->hide();
    mpScreen->search(MULTI_CHAR('f_text1'))->hide();
    mpScreen->search(MULTI_CHAR('f_text0'))->hide();
#else
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n04')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n05')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n06')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n07')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n04')))->setString(0x20, "");
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n05')))->setString(0x20, "");
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n06')))->setString(0x20, "");
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n07')))->setString(0x20, "");
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('f_text1')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('f_text0')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('f_text1')))->setString(0x100, "");
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('f_text0')))->setString(0x100, "");

    mpScreen->search(MULTI_CHAR('item_n00'))->hide();
    mpScreen->search(MULTI_CHAR('item_n01'))->hide();
    mpScreen->search(MULTI_CHAR('item_n02'))->hide();
    mpScreen->search(MULTI_CHAR('item_n03'))->hide();
    mpScreen->search(MULTI_CHAR('i_text1'))->hide();
    mpScreen->search(MULTI_CHAR('i_text0'))->hide();
#endif

    mpSaveLight = new CPaneMgr(mpScreen, MULTI_CHAR('wi_save1'), 0, NULL);
    mpOptionLight = new CPaneMgr(mpScreen, MULTI_CHAR('wi_opti1'), 0, NULL);
    mpSaveLight->setAlpha(0);
    mpOptionLight->setAlpha(0);

    memset(field_0x22d, 0, sizeof(field_0x22d));
    field_0x22d[6][1] = dComIfGs_isItemFirstBit(0x28) ||
                                (dComIfGs_isItemFirstBit(0x3F)
                                 /* dSv_event_flag_c::F_0026 - Ordon Village - gave wooden sword to talo on 3rd day */
                                 && !dComIfGs_isEventBit(0x302)) ?
                            true :
                            false;

    if (field_0x22d[6][1] != 0) {
        if (dComIfGs_isItemFirstBit(0x28)) {
            mpScreen->search(MULTI_CHAR('ken_00'))->hide();
            mpScreen->search(MULTI_CHAR('ken_01'))->show();
        } else if (dComIfGs_isItemFirstBit(0x3F)
                       /* dSv_event_flag_c::F_0026 - Ordon Village - gave wooden sword to talo on 3rd day */
                   && !dComIfGs_isEventBit(0x302)) {
            mpScreen->search(MULTI_CHAR('ken_00'))->show();
            mpScreen->search(MULTI_CHAR('ken_01'))->hide();
        }
    }

    field_0x22d[7][1] =
        dComIfGs_isItemFirstBit(0x29) || dComIfGs_isItemFirstBit(0x49) ? true : false;
    if (dComIfGs_getMaxLife() > 15) {
        field_0x22d[1][1] = 1;
    } else {
        field_0x22d[1][1] = 0;
    }
    field_0x22d[8][1] = dMenu_Collect3D_c::getMaskMdlVisible();

    field_0x22d[3][1] =
        dComIfGs_isItemFirstBit(0x2B) || dComIfGs_isItemFirstBit(0x2A) ? true : false;
    if (field_0x22d[3][1] != 0) {
        if (dComIfGs_isItemFirstBit(0x2B)) {
            mpScreen->search(MULTI_CHAR('tate_00'))->show();
            mpScreen->search(MULTI_CHAR('tate_01'))->hide();
        } else if (dComIfGs_isItemFirstBit(0x2A)) {
            mpScreen->search(MULTI_CHAR('tate_00'))->hide();
            mpScreen->search(MULTI_CHAR('tate_01'))->show();
        }
    }
    field_0x22d[4][1] = dComIfGs_isItemFirstBit(0x2C);
    if (dComIfGs_getSelectEquipClothes() != dItemNo_WEAR_CASUAL_e) {
        field_0x22d[5][0] = dComIfGs_isItemFirstBit(0x2F);
        field_0x22d[4][0] = dComIfGs_isItemFirstBit(0x31);
        field_0x22d[6][0] = dComIfGs_isItemFirstBit(0x30);
    }
    field_0x22d[0][2] = 1;
    if (checkItemGet(dItemNo_BOW_e, 1)) {
        field_0x22d[1][2] = 1;
    } else {
        field_0x22d[1][2] = 0;
    }
    if (isInsectIconVisible()) {
        field_0x22d[0][3] = 1;
    } else {
        field_0x22d[0][3] = 0;
    }
    field_0x22d[2][3] = isSkillIconVisible();
    if (dComIfGs_getCollectSmell() != dItemNo_NONE_e) {
        field_0x22d[3][2] = 1;
    } else {
        field_0x22d[3][2] = 0;
    }
    field_0x22d[2][2] = dComIfGs_getPohSpiritNum();
    if (isFishIconVisible()) {
        field_0x22d[1][3] = 1;
    } else {
        field_0x22d[1][3] = 0;
    }
    if (g_drawHIO.mLetterSelectScreen.mLetterNum > 0) {
        field_0x22d[3][3] = 1;
    } else {
        if (dMeter2Info_getRecieveLetterNum() > 0) {
            field_0x22d[3][3] = 1;
        } else {
            field_0x22d[3][3] = 0;
        }
    }
    field_0x22d[4][3] = isStampIconVisible();
    field_0x22d[0][4] = 1;
    field_0x22d[8][4] = 1;
    memset(field_0x184, 0, sizeof(field_0x184));
    if (dComIfGs_isItemFirstBit(0x28)) {
        field_0x184[6][1] = 0x18d;
    } else {
        field_0x184[6][1] = 0x1a4;
    }
    if (dComIfGs_isItemFirstBit(0x49)) {
        field_0x184[7][1] = 0x1ae;
    } else {
        field_0x184[7][1] = 0x18e;
    }
    field_0x184[1][1] = 0x186;
    if (field_0x22d[8][1] == 2) {
        if (dMenu_Collect3D_c::getMirrorNum() >= 4) {
            field_0x184[8][1] = 0x20c;
        } else {
            if (dMenu_Collect3D_c::getMirrorNum() >= 2) {
                field_0x184[8][1] = 0x20b;
            } else {
                field_0x184[8][1] = 0x20a;
            }
        }
    } else {
        if (dMenu_Collect3D_c::getCrystalNum() <= 1) {
            field_0x184[8][1] = 0x5aa;
        } else {
            field_0x184[8][1] = 0x5ab;
        }
    }
    if (dComIfGs_isItemFirstBit(0x2B)) {
        field_0x184[3][1] = 0x190;
    } else {
        field_0x184[3][1] = 0x18f;
    }
    field_0x184[4][1] = 0x191;
    field_0x184[5][0] = 0x194;
    field_0x184[4][0] = 0x196;
    field_0x184[6][0] = 0x195;
    // HD: bigger wallets, and one more
    if (dComIfGs_getRupeeMax() == 500) {
        field_0x184[0][2] = 0x199;
    } else if (dComIfGs_getRupeeMax() == 1000) {
        field_0x184[0][2] = 0x19a;
    } else if (dComIfGs_getRupeeMax() == 2000) {
        field_0x184[0][2] = 0x19b;
    } else {
        field_0x184[0][2] = 0x19c;
    }
    if (dComIfGs_getArrowMax() == QUIVER_MAX) {
        field_0x184[1][2] = 0x1b9;
    } else if (dComIfGs_getArrowMax() == BIG_QUIVER_MAX) {
        field_0x184[1][2] = 0x1ba;
    } else {
        field_0x184[1][2] = 0x1bb;
    }
    field_0x184[0][3] = 0x5b8;
    field_0x184[2][3] = 0x5b0;
    field_0x184[3][2] = dMsgObject_getSmellTypeMessageID();
    field_0x184[2][2] = 0x245;
    field_0x184[1][3] = 0x5a1;
    field_0x184[3][3] = 0x4c8;
    field_0x184[4][3] = 0xaf0;
    field_0x184[0][4] = 0x60;
    field_0x184[8][4] = 0x5f;
    memset(field_0x1d8, 0, sizeof(field_0x1d8));
    field_0x1d8[6][1] = field_0x184[6][1] + 0x100;
    field_0x1d8[7][1] = field_0x184[7][1] + 0x100;
    field_0x1d8[1][1] = field_0x184[1][1] + 0x100;
    if (field_0x22d[8][1] == 2) {
        if (dMenu_Collect3D_c::getMirrorNum() >= 4) {
            field_0x1d8[8][1] = 0x30c;
        } else {
            if (dMenu_Collect3D_c::getMirrorNum() >= 2) {
                field_0x1d8[8][1] = 0x30b;
            } else {
                field_0x1d8[8][1] = 0x30a;
            }
        }
    } else {
        if (dMenu_Collect3D_c::getCrystalNum() <= 1) {
            field_0x1d8[8][1] = 0x5ac;
        } else {
            field_0x1d8[8][1] = 0x5ad;
        }
    }
    field_0x1d8[3][1] = field_0x184[3][1] + 0x100;
    field_0x1d8[4][1] = field_0x184[4][1] + 0x100;
    field_0x1d8[5][0] = field_0x184[5][0] + 0x100;
    field_0x1d8[4][0] = field_0x184[4][0] + 0x100;
    field_0x1d8[6][0] = field_0x184[6][0] + 0x100;
    field_0x1d8[0][2] = field_0x184[0][2] + 0x100;
    field_0x1d8[1][2] = field_0x184[1][2] + 0x100;
    field_0x1d8[0][3] = 0x5b9;
    field_0x1d8[2][3] = 0x5b1;
    field_0x1d8[3][2] = dMsgObject_getSmellTypeMessageID() + 0x100;
    // HD: one more text for the soul number
    if (dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[694])) {
        field_0x1d8[2][2] = 0x12d9;
        /* dSv_event_flag_c::F_0456 - Castle Town - First time meeting with Jovani */
    } else if (dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[456])) {
        field_0x1d8[2][2] = 0x12d8;
    } else {
        field_0x1d8[2][2] = field_0x184[2][2] + 0x100;
    }
    field_0x1d8[1][3] = 0x5a2;
    field_0x1d8[3][3] = 0x4c9;
    field_0x1d8[4][3] = 0xaf1;
    field_0x1d8[0][4] = 0x4c5;
    field_0x1d8[8][4] = 0x4c6;
    mCursorX = dMeter2Info_getCollectCursorPosX();
    mCursorY = dMeter2Info_getCollectCursorPosY();
    if (dMenu_Collect3D_c::getMaskMdlVisible() == 0) {
        if (mCursorX == 8 && mCursorY == 1) {
            mCursorX = 6;
            mCursorY = 1;
        }
    }
    field_0x259 = mCursorX;
    field_0x25a = mCursorY;
    mCurrentAString = 0;
    mCurrentBString = 0;
    field_0x180 = 0;
    mItemNameString = 0;
    mEquippedSword = 0xff;
    mEquippedShield = 0xff;
    mEquippedClothes = 0xff;
    mSubWindowOpenCheck = 0;
    mKeyWait = 0;
    mTouchX = 0xff;
    mTouchY = 0xff;
    setEquipItemFrameColorSword(-1);
    setEquipItemFrameColorShield(-1);
    setEquipItemFrameColorClothes(-1);
    u8 i_copy;
    u8 j_copy;
    bool bVar18 = false;
    bool bVar2 = false;
    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 5; j++) {
            u64 tag = getItemTag(i, j, true);
            if (tag) {
                mpSelPm[i][j] = new CPaneMgr(mpScreen, tag, 0, NULL);
                if (!bVar18) {
                    i_copy = i;
                    j_copy = j;
                    bVar18 = true;
                }
                if (!bVar2) {
                    if (mCursorX == i && mCursorY == j) {
                        bVar2 = true;
                    }
                }
            } else {
                mpSelPm[i][j] = NULL;
            }
            tag = getItemTag(i, j, false);
            if (tag) {
                if (field_0x22d[i][j] != 0 || (i == 1 && j == 1)) {
                    mpScreen->search(tag)->show();
                } else {
                    mpScreen->search(tag)->hide();
                }
            }
        }
    }
    if (!bVar2) {
        mCursorX = i_copy;
        mCursorY = j_copy;
    }
    mpLinkPm = new CPaneMgr(mpScreen, MULTI_CHAR('linki_n'), 0, NULL);
    mLinkGlobalCenterPos.x = mpLinkPm->getInitGlobalCenterPosX();
    mLinkGlobalCenterPos.y = mpLinkPm->getInitGlobalCenterPosY();
    mLinkGlobalCenterPos.z = -1000.0f;
    mpMaskPm = new CPaneMgr(mpScreen, MULTI_CHAR('kamen_n'), 0, NULL);
    mpModelBg = new CPaneMgr(mpScreen, MULTI_CHAR('modelbgn'), 2, NULL);
    mpHeartParent = new CPaneMgr(mpScreen, MULTI_CHAR('heart_n'), 0, NULL);
    mpHeartPiece = new CPaneMgr(mpScreen, MULTI_CHAR('heart_kn'), 0, NULL);
    // HD: the texts are set again even if they are the current ones
    u16 current_a = mCurrentAString;
    mCurrentAString = 0xFFFF;
    setAButtonString(current_a);
    u16 current_b = mCurrentBString;
    mCurrentBString = 0xFFFF;
    setBButtonString(current_b);
    setItemNameString(mCursorX, mCursorY);
    cursorPosSet();
    setArrowMaxNum(dComIfGs_getArrowMax());
    setWalletMaxNum(dComIfGs_getRupeeMax());
    setSmellType();
    setHeartPiece();
    setPohMaxNum(dComIfGs_getPohSpiritNum());
    setStampNum(dComIfGs_getStampNum());
}

void dMenu_Collect2D_c::animationSet() {
    OSInitFastCast();
    void* resource =
        JKRGetNameResource("zelda_collect_soubi_screen_revo.btk", dComIfGp_getCollectResArchive());
    mpAnmKey = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(resource);
    mpAnmKey->searchUpdateMaterialID(mpScreen);
    field_0x34 = 0.0f;
    mFrame = 0.0f;
    field_0x3c = 0.0f;
}

void dMenu_Collect2D_c::btkAnimeLoop0(J2DAnmTextureSRTKey* i_SRTKey) {
    if (i_SRTKey != NULL) {
        mFrame++;
        if (mFrame >= i_SRTKey->getFrameMax()) {
            mFrame -= i_SRTKey->getFrameMax();
        }
        i_SRTKey->setFrame(mFrame);
    } else {
        mFrame = 0.0f;
    }
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('modelbg0')))->setAnimation(i_SRTKey);
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('modelbg1')))->setAnimation(i_SRTKey);
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('modelbg2')))->setAnimation(i_SRTKey);
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('modelbg3')))->setAnimation(i_SRTKey);
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('modelbg4')))->setAnimation(i_SRTKey);
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('modelbg5')))->setAnimation(i_SRTKey);
}

void dMenu_Collect2D_c::btkAnimeLoop1(J2DAnmColor* i_SRTKey) {
    if (i_SRTKey != NULL) {
        field_0x34++;
        if (field_0x34 >= i_SRTKey->getFrameMax()) {
            field_0x34 -= i_SRTKey->getFrameMax();
        }
        i_SRTKey->setFrame(field_0x34);
    } else {
        field_0x34 = 0.0f;
    }
    mpScreen->search(MULTI_CHAR('i_light'))->setAnimation(i_SRTKey);
    mpScreen->search(MULTI_CHAR('so_light'))->setAnimation(i_SRTKey);
}

void dMenu_Collect2D_c::btkAnimeLoop2(J2DAnmTextureSRTKey* i_SRTKey) {
    if (i_SRTKey != NULL) {
        field_0x3c++;
        if (field_0x3c >= i_SRTKey->getFrameMax()) {
            field_0x3c -= i_SRTKey->getFrameMax();
        }
        i_SRTKey->setFrame(field_0x3c);
    } else {
        field_0x3c = 0.0f;
    }
    mpScreen->search(MULTI_CHAR('spot2_05'))->setAnimation(i_SRTKey);
    mpScreen->search(MULTI_CHAR('spot_0'))->setAnimation(i_SRTKey);
}

void dMenu_Collect2D_c::setBackAlpha() {
    f32 alpha = mpBlackTex->getAlpha() / 150.0f;

    switch (mProcess) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        if (alpha < 1.0f) {
            alpha += 0.2f;
        }
        if (alpha > 1.0f) {
            alpha = 1.0f;
        }
        break;

    default:
        if (alpha > 0.0f) {
            alpha -= 0.2f;
        }
        if (alpha < 0.0f) {
            alpha = 0.0f;
        }
        break;
    }

    mpBlackTex->setAlpha(alpha * 150.0f);
}

// HD: moves the cursor to the item that is touched, true while something is touched
bool dMenu_Collect2D_c::touchMove() {
    if (l_bloObj != NULL) {
        l_bloObj->calc();
    }
    if (l_bloObj->m_pane_handle == NULL) {
        if (l_csr->m_touch_pane != NULL) {
            return true;
        }
        mTouchY = 0xff;
        mTouchX = 0xff;
        return false;
    }
    if (l_csr->m_pointed_obj != l_bloObj) {
        if (l_csr->m_touch_pane != NULL) {
            return true;
        }
        mTouchY = 0xff;
        mTouchX = 0xff;
        return false;
    }

    u8 x = 0xff;
    u8 y = 0xff;
    u64 tag = l_bloObj->m_pane_handle->mInfoTag;
    if (tag == MULTI_CHAR('N_ken_0')) {
        x = 6;
        y = 1;
    } else if (tag == MULTI_CHAR('N_ken_1')) {
        x = 7;
        y = 1;
    } else if (tag == MULTI_CHAR('N_tate_0')) {
        x = 3;
        y = 1;
    } else if (tag == MULTI_CHAR('N_tate_1')) {
        x = 4;
        y = 1;
    } else if (tag == MULTI_CHAR('N_fuku_0')) {
        x = 5;
        y = 0;
    } else if (tag == MULTI_CHAR('N_fuku_1')) {
        x = 4;
        y = 0;
    } else if (tag == MULTI_CHAR('N_fuku_2')) {
        x = 6;
        y = 0;
    } else if (tag == MULTI_CHAR('N_heart')) {
        x = 1;
        y = 1;
    } else if (tag == MULTI_CHAR('N_item_1')) {
        x = 0;
        y = 2;
    } else if (tag == MULTI_CHAR('N_item_0')) {
        x = 1;
        y = 2;
    } else if (tag == MULTI_CHAR('N_mushi')) {
        x = 0;
        y = 3;
    } else if (tag == MULTI_CHAR('N_maki')) {
        x = 2;
        y = 3;
    } else if (tag == MULTI_CHAR('N_wolf')) {
        x = 3;
        y = 2;
    } else if (tag == MULTI_CHAR('N_item_2')) {
        x = 2;
        y = 2;
    } else if (tag == MULTI_CHAR('N_fish')) {
        x = 1;
        y = 3;
    } else if (tag == MULTI_CHAR('N_letter')) {
        x = 3;
        y = 3;
    } else if (tag == MULTI_CHAR('N_stamp')) {
        x = 4;
        y = 3;
    } else if (tag == MULTI_CHAR('N_save')) {
        x = 0;
        y = 4;
    } else if (tag == MULTI_CHAR('N_optio')) {
        x = 8;
        y = 4;
    } else if (tag == MULTI_CHAR('N_mset_p') && field_0x22d[8][1] != 0) {
        x = 8;
        y = 1;
    }
    if (mTouchX != x || mTouchY != y) {
        mTouchX = x;
        mTouchY = y;
        if (x != 0xff && y != 0xff && getItemTag(x, y, true)) {
            mCursorX = x;
            mCursorY = y;
            return true;
        }
    }
    return false;
}

void dMenu_Collect2D_c::cursorMove() {
    u8 oldX = mCursorX;
    u8 oldY = mCursorY;
    bool touch = touchMove();

    if (touch && field_0x22d[mCursorX][mCursorY] != 0) {
        l_anmCsr->offNavi();
        mKeyWait = 5;
    } else {
        if (mKeyWait != 0) {
            mKeyWait--;
        } else {
            l_anmCsr->onNavi();
            mKeyWait = 0;
        }
        if (!touch && mTouchX == 0xff && mTouchY == 0xff) {
            mpStick->checkTrigger();
            if (dHdPad_isMenuRight()) {
                if (mCursorX < 8) {
                    if ((mCursorX == 5 && mCursorY == 2 && field_0x259 >= 3 && field_0x25a < 2) ||
                        (mCursorX == 1 && mCursorY == 1 && field_0x259 == 3 && field_0x25a == 1))
                    {
                        mCursorX = field_0x259;
                        mCursorY = field_0x25a;
                    } else {
                        do {
                            mCursorX++;
                            if (getItemTag(mCursorX, mCursorY, true)) {
                                break;
                            }
                            if (mCursorX >= 8) {
                                mCursorX = oldX;
                                break;
                            }
                        } while (true);
                    }
                }
            } else if (dHdPad_isMenuLeft() && mCursorX != 0) {
                if (mCursorX == 8 && mCursorY == 1 && field_0x259 >= 3 && field_0x25a < 2) {
                    mCursorX = field_0x259;
                    mCursorY = field_0x25a;
                } else {
                    do {
                        mCursorX--;
                        if (getItemTag(mCursorX, mCursorY, true)) {
                            break;
                        }
                        if (mCursorX == 0) {
                            mCursorX = oldX;
                            break;
                        }
                    } while (true);
                }
            }

            if (dHdPad_isMenuUp()) {
                if (mCursorY != 0) {
                    do {
                        mCursorY--;
                        if (mCursorY == 1) {
                            if (mCursorX <= 2) {
                                mCursorX = 1;
                            }
                        } else if (mCursorY == 0) {
                            if (mCursorX < 3) {
                                mCursorX = 3;
                                mCursorY = 1;
                            } else if (mCursorX > 7) {
                                mCursorX = 7;
                                mCursorY = 1;
                            }
                        } else if (mCursorY == 2 && mCursorX == 4) {
                            mCursorX = 3;
                        }
                        if (getItemTag(mCursorX, mCursorY, true)) {
                            break;
                        }
                        if (mCursorY == 0) {
                            mCursorY = oldY;
                            break;
                        }
                    } while (true);
                }
            } else if (dHdPad_isMenuDown() && mCursorY < 4) {
                if (mCursorX == 1 && mCursorY == 1 && field_0x25a > 1) {
                    mCursorX = field_0x259;
                    mCursorY = field_0x25a;
                } else {
                    do {
                        mCursorY++;
                        if (getItemTag(mCursorX, mCursorY, true)) {
                            break;
                        }
                        if (mCursorY >= 4) {
                            mCursorY = 4;
                            mCursorX = mCursorX < 8 ? 0 : 8;
                            break;
                        }
                    } while (true);
                }
            }
        }
    }

    if (mCursorX != oldX || mCursorY != oldY) {
        mpSaveLight->setAlpha(0);
        mpOptionLight->setAlpha(0);
        if (mCursorX == 0 && mCursorY == 4) {
            mpSaveLight->alphaAnimeStart(0);
        } else if (mCursorX == 8 && mCursorY == 4) {
            mpOptionLight->alphaAnimeStart(0);
        }
        field_0x259 = oldX;
        field_0x25a = oldY;
        s8 onPad = touch ? 1 : 0;  // HD: the sound comes from the GamePad
        if ((mCursorX == 8 || mCursorX == 0) && mCursorY == 4) {
            Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_OPTION, NULL, onPad, 0, 1.0f, 1.0f, -1.0f, -1.0f,
                                     0);
        } else {
            Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, onPad, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
        cursorPosSet();
        setItemNameString(mCursorX, mCursorY);
    }

    if (field_0x44[0] != g_drawHIO.mCollectScreen.mUnselectItemScale ||
        field_0x44[1] != g_drawHIO.mCollectScreen.mSelectItemScale ||
        field_0x4c[0] != g_drawHIO.mCollectScreen.mUnselectSaveOptionScale ||
        field_0x4c[1] != g_drawHIO.mCollectScreen.mSelectSaveOptionScale)
    {
        field_0x44[0] = g_drawHIO.mCollectScreen.mUnselectItemScale;
        field_0x44[1] = g_drawHIO.mCollectScreen.mSelectItemScale;
        field_0x4c[0] = g_drawHIO.mCollectScreen.mUnselectSaveOptionScale;
        field_0x4c[1] = g_drawHIO.mCollectScreen.mSelectSaveOptionScale;
        for (int i = 0; i < 9; i++) {
            for (int j = 0; j < 5; j++) {
                u64 tag = getItemTag(i, j, true);
                if (tag) {
                    J2DPane* pane = mpScreen->search(tag);
                    if ((i != 5 || j != 2) && ((i != 8 && i != 1) || j != 1)) {
                        if (i == mCursorX && j == mCursorY) {
                            pane->scale(g_drawHIO.mCollectScreen.mSelectItemScale,
                                        g_drawHIO.mCollectScreen.mSelectItemScale);
                        } else {
                            pane->scale(g_drawHIO.mCollectScreen.mUnselectItemScale,
                                        g_drawHIO.mCollectScreen.mUnselectItemScale);
                        }
                    }
                }
            }
        }
    }
}

void dMenu_Collect2D_c::cursorPosSet() {
    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 5; j++) {
            u64 tag = getItemTag(i, j, true);
            if (tag) {
                J2DPane* pane = mpScreen->search(tag);
                if ((i != 5 || j != 2) && ((i != 8 && i != 1) || j != 1)) {
                    if (i == mCursorX && j == mCursorY) {
                        pane->scale(g_drawHIO.mCollectScreen.mSelectItemScale,
                                    g_drawHIO.mCollectScreen.mSelectItemScale);
                    } else {
                        pane->scale(g_drawHIO.mCollectScreen.mUnselectItemScale,
                                    g_drawHIO.mCollectScreen.mUnselectItemScale);
                    }
                }
            }
        }
    }

    mpDrawCursor->setAlphaRate(1.0f);
    CPaneMgr* sel = mpSelPm[mCursorX][mCursorY];
    Vec pos = sel->getGlobalVtxCenter(true, 0);
    mpDrawCursor->setPos(pos.x - 1.75f, pos.y - 1.5f, sel->getPanePtr(), true);
    if (mCursorY == 4) {
        mpDrawCursor->setParam(1.0f, 1.0f, 0.05f, 0.5f, 0.5f * 1.2f);
    } else if (mCursorX == 1 && mCursorY == 1) {
        mpDrawCursor->setParam(1.0f, 1.0f, 0.03f, 0.6f, 0.6f * 1.2f);
    } else if (mCursorX == 8 && mCursorY == 1) {
        mpDrawCursor->setParam(0.8f, 0.85f, 0.03f, 0.6f, 0.6f * 1.2f);
    } else if ((mCursorY == 1 && (mCursorX == 6 || mCursorX == 7) && mCursorX == mSwordCursorX) ||
               (mCursorY == 1 && (mCursorX == 3 || mCursorX == 4) && mCursorX == mShieldCursorX) ||
               (mCursorY == 0 && (mCursorX == 4 || mCursorX == 5) && mCursorX == mClothesCursorX))
    {
        mpDrawCursor->setParam(1.21f, 0.913f, 0.1f, 0.7f, 0.7f * 1.2f);
    } else {
        mpDrawCursor->setParam(1.1f, 0.83f, 0.1f, 0.7f, 0.7f * 1.2f);
    }
}

void dMenu_Collect2D_c::changeSword() {
    switch (mCursorX) {
    case 6:
        if (dComIfGs_isItemFirstBit(dItemNo_SWORD_e)) {
            if (dComIfGs_getSelectEquipSword() != dItemNo_SWORD_e) {
                dMeter2Info_setSword(dItemNo_SWORD_e, false);
                setEquipItemFrameColorSword(0);
                mDoAud_seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0);
                dMeter2Info_set2DVibration();
            }
        } else if (dComIfGs_getSelectEquipSword() != dItemNo_WOOD_STICK_e) {
            dMeter2Info_setSword(dItemNo_WOOD_STICK_e, false);
            setEquipItemFrameColorSword(0);
            Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            dMeter2Info_set2DVibration();
        }
        break;
    case 7:
        if (dComIfGs_isItemFirstBit(dItemNo_LIGHT_SWORD_e)) {
            if (dComIfGs_getSelectEquipSword() != dItemNo_LIGHT_SWORD_e) {
                dMeter2Info_setSword(dItemNo_LIGHT_SWORD_e, false);
                setEquipItemFrameColorSword(1);
                Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f,
                                         0);
                dMeter2Info_set2DVibration();
            }
        } else if (dComIfGs_getSelectEquipSword() != dItemNo_MASTER_SWORD_e) {
            dMeter2Info_setSword(dItemNo_MASTER_SWORD_e, false);
            setEquipItemFrameColorSword(1);
            Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            dMeter2Info_set2DVibration();
        }
        break;
    case 8:
        if (dComIfGs_getSelectEquipSword() != dItemNo_LIGHT_SWORD_e) {
            dMeter2Info_setSword(dItemNo_LIGHT_SWORD_e, false);
            setEquipItemFrameColorSword(2);
            Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            dMeter2Info_set2DVibration();
        }
        break;
    }
    cursorPosSet();
}

void dMenu_Collect2D_c::changeShield() {
    switch (mCursorX) {
    case 3:
        if (dComIfGs_isItemFirstBit(dItemNo_SHIELD_e)) {
            if (dComIfGs_getSelectEquipShield() != dItemNo_SHIELD_e) {
                dMeter2Info_setShield(dItemNo_SHIELD_e, false);
                setEquipItemFrameColorShield(0);
                daAlink_getAlinkActorClass()->setShieldChange();
                Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f,
                                         0);
                dMeter2Info_set2DVibration();
            }
        } else if (dComIfGs_isItemFirstBit(dItemNo_WOOD_SHIELD_e)) {
            if (dComIfGs_getSelectEquipShield() != dItemNo_WOOD_SHIELD_e) {
                dMeter2Info_setShield(dItemNo_WOOD_SHIELD_e, false);
                setEquipItemFrameColorShield(0);
                daAlink_getAlinkActorClass()->setShieldChange();
                Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f,
                                         0);
                dMeter2Info_set2DVibration();
            }
        }
        break;
    case 4:
        if (dComIfGs_getSelectEquipShield() != dItemNo_HYLIA_SHIELD_e) {
            dMeter2Info_setShield(dItemNo_HYLIA_SHIELD_e, false);
            setEquipItemFrameColorShield(1);
            daAlink_getAlinkActorClass()->setShieldChange();
            Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            dMeter2Info_set2DVibration();
        }
        break;
    }
    cursorPosSet();
}

void dMenu_Collect2D_c::changeClothe() {
    switch (mCursorX) {
    case 5:
        if (dComIfGs_getSelectEquipClothes() != dItemNo_WEAR_KOKIRI_e) {
            dMeter2Info_setCloth(dItemNo_WEAR_KOKIRI_e, false);
            setEquipItemFrameColorClothes(1);
            daPy_getPlayerActorClass()->setClothesChange(0);
            Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            dMeter2Info_set2DVibration();
        }
        break;
    case 4:
        if (dComIfGs_getSelectEquipClothes() != dItemNo_WEAR_ZORA_e) {
            dMeter2Info_setCloth(dItemNo_WEAR_ZORA_e, false);
            setEquipItemFrameColorClothes(0);
            daPy_getPlayerActorClass()->setClothesChange(0);
            Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            dMeter2Info_set2DVibration();
        }
        break;
    case 6:
        if (dComIfGs_getSelectEquipClothes() != dItemNo_ARMOR_e) {
            dMeter2Info_setCloth(dItemNo_ARMOR_e, false);
            setEquipItemFrameColorClothes(2);
            daPy_getPlayerActorClass()->setClothesChange(0);
            Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            dMeter2Info_set2DVibration();
        }
        break;
    }
    cursorPosSet();
}

void dMenu_Collect2D_c::setArrowMaxNum(u8 param_0) {
    switch (param_0) {
    case 0:
        mpScreen->search(MULTI_CHAR('item_0_0'))->hide();
        mpScreen->search(MULTI_CHAR('item_0_1'))->hide();
        mpScreen->search(MULTI_CHAR('item_0_2'))->hide();
        break;
    case 30:
        mpScreen->search(MULTI_CHAR('item_0_0'))->show();
        mpScreen->search(MULTI_CHAR('item_0_1'))->hide();
        mpScreen->search(MULTI_CHAR('item_0_2'))->hide();
        break;
    case 60:
        mpScreen->search(MULTI_CHAR('item_0_0'))->hide();
        mpScreen->search(MULTI_CHAR('item_0_1'))->show();
        mpScreen->search(MULTI_CHAR('item_0_2'))->hide();
        break;
    case 100:
        mpScreen->search(MULTI_CHAR('item_0_0'))->hide();
        mpScreen->search(MULTI_CHAR('item_0_1'))->hide();
        mpScreen->search(MULTI_CHAR('item_0_2'))->show();
        break;
    }
}

void dMenu_Collect2D_c::setWalletMaxNum(u16 i_walletSize) {
    switch (i_walletSize) {
    case 500:
        mpScreen->search(MULTI_CHAR('item_1_0'))->show();
        mpScreen->search(MULTI_CHAR('item_1_1'))->hide();
        mpScreen->search(MULTI_CHAR('item_1_2'))->hide();
        mpScreen->search(MULTI_CHAR('item_1_3'))->hide();
        break;
    case 1000:
        mpScreen->search(MULTI_CHAR('item_1_0'))->hide();
        mpScreen->search(MULTI_CHAR('item_1_1'))->show();
        mpScreen->search(MULTI_CHAR('item_1_2'))->hide();
        mpScreen->search(MULTI_CHAR('item_1_3'))->hide();
        break;
    case 2000:
        mpScreen->search(MULTI_CHAR('item_1_0'))->hide();
        mpScreen->search(MULTI_CHAR('item_1_1'))->hide();
        mpScreen->search(MULTI_CHAR('item_1_2'))->show();
        mpScreen->search(MULTI_CHAR('item_1_3'))->hide();
        break;
    case 9999:
        mpScreen->search(MULTI_CHAR('item_1_0'))->hide();
        mpScreen->search(MULTI_CHAR('item_1_1'))->hide();
        mpScreen->search(MULTI_CHAR('item_1_2'))->hide();
        mpScreen->search(MULTI_CHAR('item_1_3'))->show();
        break;
    }
}

void dMenu_Collect2D_c::setSmellType() {
    static const u64 smell_tag[5] = {
        MULTI_CHAR('wolf_med'), MULTI_CHAR('wolf_chi'), MULTI_CHAR('wolf_fis'), MULTI_CHAR('wolf_iri'), MULTI_CHAR('wolf_pou'),
    };
    s32 smellType = -1;
    switch (dComIfGs_getCollectSmell()) {
    case dItemNo_SMELL_YELIA_POUCH_e:
        smellType = 3;
        break;
    case dItemNo_SMELL_POH_e:
        smellType = 4;
        break;
    case dItemNo_SMELL_FISH_e:
        smellType = 2;
        break;
    case dItemNo_SMELL_CHILDREN_e:
        smellType = 1;
        break;
    case dItemNo_SMELL_MEDICINE_e:
        smellType = 0;
        break;
    }
    for (int i = 0; i < 5; i++) {
        if (i == smellType) {
            mpScreen->search(smell_tag[i])->show();
        } else {
            mpScreen->search(smell_tag[i])->hide();
        }
    }
}

void dMenu_Collect2D_c::setHeartPiece() {
    static const u64 heart_tag[4] = {
        MULTI_CHAR('heart_1n'),
        MULTI_CHAR('heart_2n'),
        MULTI_CHAR('heart_3n'),
        MULTI_CHAR('heart_4n'),
    };
    s32 life = dComIfGs_getMaxLife() % 5;
    for (int i = 0; i < MAX_VISIBLE_HEARTPIECES; i++) {
        if (i < life) {
            mpScreen->search(heart_tag[i])->show();
        } else {
            mpScreen->search(heart_tag[i])->hide();
        }
    }
}

void dMenu_Collect2D_c::setPohMaxNum(u8 i_pohNum) {
    if (i_pohNum > MAX_POH_NUM) {
        i_pohNum = MAX_POH_NUM;
    }
    if (field_0x22d[0][2] != 0) {
        int div = i_pohNum / 100;
        s32 index = i_pohNum % 100;
        u8 check = 0;
        if (div > 0) {
            JKRArchive* archive = dComIfGp_getMain2DArchive();
            const char* textureName = dMeter2Info_getNumberTextureName(div);
            ResTIMG* timg = (ResTIMG*)archive->getResource('TIMG', textureName);
            static_cast<J2DPicture*>(mpScreen->search(MULTI_CHAR('item2_3')))->changeTexture(timg, 0);
            check = 1;
        } else {
            mpScreen->search(MULTI_CHAR('item2_3'))->hide();
        }
        div = index / 10;
        index = index % 10;
        if (div != 0 || check != 0) {
            JKRArchive* archive = dComIfGp_getMain2DArchive();
            const char* textureName2 = dMeter2Info_getNumberTextureName(div);
            ResTIMG* timg2 = (ResTIMG*)archive->getResource('TIMG', textureName2);
            static_cast<J2DPicture*>(mpScreen->search(MULTI_CHAR('item2_2')))->changeTexture(timg2, 0);
        } else {
            mpScreen->search(MULTI_CHAR('item2_2'))->hide();
        }
        JKRArchive* archive = dComIfGp_getMain2DArchive();
        const char* textureName3 = dMeter2Info_getNumberTextureName(index);
        ResTIMG* timg3 = (ResTIMG*)archive->getResource('TIMG', textureName3);
        static_cast<J2DPicture*>(mpScreen->search(MULTI_CHAR('item2_1')))->changeTexture(timg3, 0);
    } else {
        mpScreen->search(MULTI_CHAR('item2_3'))->hide();
        mpScreen->search(MULTI_CHAR('item2_2'))->hide();
        mpScreen->search(MULTI_CHAR('item2_1'))->hide();
    }
}

// HD: new, the number of stamps next to their icon
void dMenu_Collect2D_c::setStampNum(u8 i_num) {
    J2DPicture* tens = (J2DPicture*)mpScreen->search(MULTI_CHAR('stamp10'));
    if (i_num < 10) {
        tens->hide();
    } else {
        tens->show();
    }
    ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
        'TIMG', dMeter2Info_getNumberTextureName(i_num / 10));
    tens->changeTexture(timg, 0);

    J2DPicture* ones = (J2DPicture*)mpScreen->search(MULTI_CHAR('stamp01'));
    timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
        'TIMG', dMeter2Info_getNumberTextureName(i_num % 10));
    ones->changeTexture(timg, 0);
}

void dMenu_Collect2D_c::setEquipItemFrameColorSword(int i_frame) {
    if (i_frame == -1) {
        mEquippedSword = dComIfGs_getSelectEquipSword();

        switch (mEquippedSword) {
        case dItemNo_SWORD_e:
        case dItemNo_WOOD_STICK_e:
            i_frame = 0;
            break;

        case dItemNo_MASTER_SWORD_e:
            i_frame = 1;
            break;

        case dItemNo_LIGHT_SWORD_e:
            if (dComIfGs_isItemFirstBit(dItemNo_LIGHT_SWORD_e)) {
                i_frame = 1;
            }
            break;
        }
    }

    // HD: the frame picture is changed, not its colour
    for (int i = 0; i < 2; i++) {
        if (i == i_frame && field_0x22d[i + 6][1] != 0) {
            mFrameOn.apply(mpSwordFrame[i]);
        } else {
            mFrameOff.apply(mpSwordFrame[i]);
        }
    }
    mSwordCursorX = i_frame + 6;
}

void dMenu_Collect2D_c::setEquipItemFrameColorShield(int i_frame) {
    if (i_frame == -1) {
        mEquippedShield = dComIfGs_getSelectEquipShield();

        switch (mEquippedShield) {
        case dItemNo_SHIELD_e:
        case dItemNo_WOOD_SHIELD_e:
            i_frame = 0;
            break;

        case dItemNo_HYLIA_SHIELD_e:
            i_frame = 1;
            break;
        }
    }

    for (int i = 0; i < 2; i++) {
        if (i == i_frame && field_0x22d[i + 3][1] != 0) {
            mFrameOn.apply(mpShieldFrame[i]);
        } else {
            mFrameOff.apply(mpShieldFrame[i]);
        }
    }
    mShieldCursorX = i_frame + 3;
}

void dMenu_Collect2D_c::setEquipItemFrameColorClothes(int i_frame) {
    if (i_frame == -1) {
        if (mEquippedClothes == dComIfGs_getSelectEquipClothes()) {
            mClothesCursorX = i_frame + 4;
            return;
        }
        mEquippedClothes = dComIfGs_getSelectEquipClothes();

        switch (mEquippedClothes) {
        case dItemNo_WEAR_KOKIRI_e:
            i_frame = 1;
            break;

        case dItemNo_WEAR_ZORA_e:
            i_frame = 0;
            break;

        case dItemNo_ARMOR_e:
            i_frame = 2;
            break;
        }
    }

    for (int i = 0; i < 3; i++) {
        if (i == i_frame && field_0x22d[i + 4][0] != 0) {
            mFrameOn.apply(mpClothesFrame[i]);
        } else {
            mFrameOff.apply(mpClothesFrame[i]);
        }
    }
    mClothesCursorX = i_frame + 4;
}

void dMenu_Collect2D_c::setHIO(bool i_useHIO) {
    static const u64 kaz_n[9] = {
        MULTI_CHAR('uzu_00'), MULTI_CHAR('uzu_01'), MULTI_CHAR('uzu_02'), MULTI_CHAR('uzu_03'), MULTI_CHAR('uzu_04'), MULTI_CHAR('uzu_05'), MULTI_CHAR('uzu_06'), MULTI_CHAR('uzu_07'), MULTI_CHAR('hishi'),
    };

    if (mBlueSmokePosX != g_drawHIO.mCollectScreen.mBlueSmokePosX ||
        mBlueSmokePosY != g_drawHIO.mCollectScreen.mBlueSmokePosY)
    {
        mBlueSmokePosX = g_drawHIO.mCollectScreen.mBlueSmokePosX;
        mBlueSmokePosY = g_drawHIO.mCollectScreen.mBlueSmokePosY;
        mpModelBg->paneTrans(mBlueSmokePosX, mBlueSmokePosY);
    }

    if (mBlueSmokeScale != g_drawHIO.mCollectScreen.mBlueSmokeScale) {
        mBlueSmokeScale = g_drawHIO.mCollectScreen.mBlueSmokeScale;
        mpModelBg->scale(mBlueSmokeScale, mBlueSmokeScale);
    }

    if (mBlueSmokeAlpha != g_drawHIO.mCollectScreen.mBlueSmokeAlpha) {
        mBlueSmokeAlpha = g_drawHIO.mCollectScreen.mBlueSmokeAlpha;
        mpModelBg->setAlphaRate(mBlueSmokeAlpha);
    }

    if (mHeartVesselPosX != g_drawHIO.mCollectScreen.mHeartVesselPosX ||
        mHeartVesselPosY != g_drawHIO.mCollectScreen.mHeartVesselPosY)
    {
        mHeartVesselPosX = g_drawHIO.mCollectScreen.mHeartVesselPosX;
        mHeartVesselPosY = g_drawHIO.mCollectScreen.mHeartVesselPosY;
        mpHeartParent->paneTrans(mHeartVesselPosX, mHeartVesselPosY);
    }

    if (mHeartVesselScale != g_drawHIO.mCollectScreen.mHeartVesselScale) {
        mHeartVesselScale = g_drawHIO.mCollectScreen.mHeartVesselScale;
        mpHeartParent->scale(mHeartVesselScale, mHeartVesselScale);
    }

    if (mHeartPiecePosX != g_drawHIO.mCollectScreen.mHeartPiecePosX ||
        mHeartPiecePosY != g_drawHIO.mCollectScreen.mHeartPiecePosY)
    {
        mHeartPiecePosX = g_drawHIO.mCollectScreen.mHeartPiecePosX;
        mHeartPiecePosY = g_drawHIO.mCollectScreen.mHeartPiecePosY;
        mpHeartPiece->paneTrans(mHeartPiecePosX, mHeartPiecePosY);
    }

    if (mHeartPieceScale != g_drawHIO.mCollectScreen.mHeartPieceScale) {
        mHeartPieceScale = g_drawHIO.mCollectScreen.mHeartPieceScale;
        mpHeartPiece->scale(mHeartPieceScale, mHeartPieceScale);
    }

    if (g_drawHIO.mCollectScreen.mColorDebugON) {
        J2DPicture* basePicture = (J2DPicture*)mpScreen->search(MULTI_CHAR('nht_base'));
        basePicture->setBlackWhite(g_drawHIO.mCollectScreen.mVesselBack[0],
                                   g_drawHIO.mCollectScreen.mVesselFront[0]);

        for (int i = 0; i < 9; i++) {
            J2DPicture* kazPicture = (J2DPicture*)mpScreen->search(kaz_n[i]);
            kazPicture->setBlackWhite(g_drawHIO.mCollectScreen.mVesselBack[1],
                                      g_drawHIO.mCollectScreen.mVesselFront[1]);
        }
    }

    if (g_drawHIO.mCollectScreen.mButtonDebugON || i_useHIO) {
        if (mpButtonAB[0] != NULL) {
            mpButtonAB[0]->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX,
                                     g_drawHIO.mCollectScreen.mButtonAPosY);
            mpButtonAB[0]->scale(g_drawHIO.mCollectScreen.mButtonAScale,
                                 g_drawHIO.mCollectScreen.mButtonAScale);
        }
        if (mpButtonAB[1] != NULL) {
            mpButtonAB[1]->paneTrans(g_drawHIO.mCollectScreen.mButtonBPosX,
                                     g_drawHIO.mCollectScreen.mButtonBPosY);
            mpButtonAB[1]->scale(g_drawHIO.mCollectScreen.mButtonBScale,
                                 g_drawHIO.mCollectScreen.mButtonBScale);
        }
        if (mpButtonText[0] != NULL) {
            mpButtonText[0]->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX,
                                       g_drawHIO.mCollectScreen.mButtonATextPosY);
            mpButtonText[0]->scale(g_drawHIO.mCollectScreen.mButtonATextScale,
                                   g_drawHIO.mCollectScreen.mButtonATextScale);
        }
        if (mpButtonText[1] != NULL) {
            mpButtonText[1]->paneTrans(g_drawHIO.mCollectScreen.mButtonBTextPosX,
                                       g_drawHIO.mCollectScreen.mButtonBTextPosY);
            mpButtonText[1]->scale(g_drawHIO.mCollectScreen.mButtonBTextScale,
                                   g_drawHIO.mCollectScreen.mButtonBTextScale);
        }
    }
}

u64 dMenu_Collect2D_c::getItemTag(int i_tag1, int i_tag2, bool param_3) {
    // HD: another grid, 9 x 5
    static const u64 itemTag[5][9] = {
        {0, 0, 0, 0, MULTI_CHAR('fuku_n1'), MULTI_CHAR('fuku_n0'), MULTI_CHAR('fuku_n2'), 0, 0},
        {0, MULTI_CHAR('heart_kn'), 0, MULTI_CHAR('tate_n0'), MULTI_CHAR('tate_n1'), 0, MULTI_CHAR('ken_n0'), MULTI_CHAR('ken_n1'), MULTI_CHAR('kamen_n')},
        {MULTI_CHAR('item_1_n'), MULTI_CHAR('item_0_n'), MULTI_CHAR('item_2_n'), MULTI_CHAR('wolf_n'), 0, 0, 0, 0, 0},
        {MULTI_CHAR('kabu_6n'), MULTI_CHAR('fish_3_n'), MULTI_CHAR('maki_5_n'), MULTI_CHAR('lett_4_n'), MULTI_CHAR('stam_7_n'), 0, 0, 0, 0},
        {MULTI_CHAR('save_n'), 0, 0, 0, 0, 0, 0, 0, MULTI_CHAR('option_n')},
    };

    return itemTag[i_tag2][i_tag1];
}

void dMenu_Collect2D_c::wait_init() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);

    if (mpSaveScrn != NULL) {
        mpSaveScrn->_delete();
        delete mpSaveScrn;
        mpSaveScrn = NULL;
        mpSubHeap->freeAll();
    }

    if (mpOptionScrn != NULL) {
        mpOptionScrn->_delete();
        delete mpOptionScrn;
        mpOptionScrn = NULL;
        mpSubHeap->freeAll();
    }

    if (mpLetterScrn != NULL) {
        delete mpLetterScrn;
        mpLetterScrn = NULL;
        mpSubHeap->freeAll();
    }

    if (mpFishingScrn != NULL) {
        delete mpFishingScrn;
        mpFishingScrn = NULL;
        mpSubHeap->freeAll();
    }

    if (mpSkillScrn != NULL) {
        delete mpSkillScrn;
        mpSkillScrn = NULL;
        mpSubHeap->freeAll();
    }

    if (mpInsectScrn != NULL) {
        delete mpInsectScrn;
        mpInsectScrn = NULL;
        mpSubHeap->freeAll();
    }

    if (mpStampScrn != NULL) {
        delete mpStampScrn;
        mpStampScrn = NULL;
        mpSubHeap->freeAll();
    }

    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::wait_proc() {
    if (mCursorX == 0 && mCursorY == 4) {
        mpSaveLight->alphaAnimeLoop(60, 32, 255, 0);
    } else if (mCursorX == 8 && mCursorY == 4) {
        mpOptionLight->alphaAnimeLoop(60, 32, 255, 0);
    }

    if (dMw_A_TRIGGER() ||
        (l_csr->isTouchEnd() && mCursorX == mTouchX && mCursorY == mTouchY))
    {
        if (mCursorX == 0 && mCursorY == 4) {
            if (dComIfG_getHdTrial() != NULL) {
                mDoAud_seStart(Z2SE_SYS_ERROR, NULL, 0, 0);
                dMeter2Info_set2DVibrationM();
            } else if (mDoGph_gInf_c::getFader()->mStatus == 1) {
                mSubWindowOpenCheck = 1;
                Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_CHANGE_WINDOW, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
                dMeter2Info_set2DVibrationM();
            }
        } else if (mCursorX == 8 && mCursorY == 4) {
            if (mDoGph_gInf_c::getFader()->mStatus == 1) {
                mSubWindowOpenCheck = 3;
                Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_CHANGE_WINDOW, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
                dMeter2Info_set2DVibrationM();
            }
        } else if (mCursorX == 3 && mCursorY == 3) {
            if (field_0x22d[3][3] != 0 && mDoGph_gInf_c::getFader()->mStatus == 1) {
                mSubWindowOpenCheck = 4;
                dMeter2Info_set2DVibration();
            }
        } else if (mCursorX == 4 && mCursorY == 3) {
            if (field_0x22d[4][3] != 0 && mDoGph_gInf_c::getFader()->mStatus == 1) {
                mSubWindowOpenCheck = 5;
                dMeter2Info_set2DVibration();
            }
        } else if (mCursorX == 1 && mCursorY == 3) {
            if (isFishIconVisible() && mDoGph_gInf_c::getFader()->mStatus == 1) {
                mSubWindowOpenCheck = 6;
                dMeter2Info_set2DVibration();
            }
        } else if (mCursorX == 2 && mCursorY == 3) {
            if (isSkillIconVisible() && mDoGph_gInf_c::getFader()->mStatus == 1) {
                mSubWindowOpenCheck = 7;
                dMeter2Info_set2DVibration();
            }
        } else if (mCursorX == 0 && mCursorY == 3) {
            if (isInsectIconVisible() && mDoGph_gInf_c::getFader()->mStatus == 1) {
                mSubWindowOpenCheck = 8;
                dMeter2Info_set2DVibration();
            }
        } else if (field_0x22d[mCursorX][mCursorY] != 0 && !mIsWolf) {
            if (mCursorY == 1) {
                if (mCursorX == 6 || mCursorX == 7) {
                    if (daPy_getPlayerActorClass()->getSwordChangeWaitTimer() == 0) {
                        changeSword();
                    }
                } else if (mCursorX == 3 || mCursorX == 4) {
                    if (daPy_getPlayerActorClass()->getShieldChangeWaitTimer() == 0) {
                        changeShield();
                    }
                }
            } else if (mCursorY == 0 && mCursorX >= 4 && mCursorX <= 6) {
                if (daPy_getPlayerActorClass()->getClothesChangeWaitTimer() == 0) {
                    changeClothe();
                }
            }
        }
    } else {
        if (daPy_getPlayerActorClass()->getSwordChangeWaitTimer() == 0 &&
            daPy_getPlayerActorClass()->getShieldChangeWaitTimer() == 0 &&
            daPy_getPlayerActorClass()->getClothesChangeWaitTimer() == 0)
        {
            cursorMove();
        }
        if ((mCursorY == 1 &&
             (mCursorX == 6 || mCursorX == 7 || mCursorX == 3 || mCursorX == 4)) ||
            (mCursorY == 0 && mCursorX >= 4 && mCursorX <= 6))
        {
            if (field_0x22d[mCursorX][mCursorY] != 0 && !mIsWolf) {
                setAButtonString(0x436);
            } else {
                setAButtonString(0);
            }
        } else if ((mCursorX == 0 && mCursorY == 4) || (mCursorX == 8 && mCursorY == 4)) {
            setAButtonString(0x40C);
        } else if (field_0x22d[mCursorX][mCursorY] != 0) {
            if (mCursorX == 3 && mCursorY == 3) {
                if (field_0x22d[3][3] != 0) {
                    setAButtonString(0x3EE);
                }
            } else if (mCursorX == 4 && mCursorY == 3) {
                if (isStampIconVisible()) {
                    setAButtonString(0x3EE);
                }
            } else if (mCursorX == 1 && mCursorY == 3) {
                if (isFishIconVisible()) {
                    setAButtonString(0x3EE);
                }
            } else if (mCursorX == 2 && mCursorY == 3) {
                if (isSkillIconVisible()) {
                    setAButtonString(0x3EE);
                }
            } else if (mCursorX == 0 && mCursorY == 3) {
                if (isInsectIconVisible()) {
                    setAButtonString(0x3EE);
                }
            } else {
                setAButtonString(0);
            }
        } else {
            setAButtonString(0);
        }
        setBButtonString(0x3F9);
    }
}


void dMenu_Collect2D_c::save_open_init() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (!mpSaveScrn) {
        mpSaveScrn = new dMenu_save_c();
    }
    mpSaveScrn->setUseType(2);
    mpSaveScrn->_create();
    mpSaveScrn->initialize();
    setAButtonString(0);
    setBButtonString(0);
    mpDrawCursor->offPlayAllAnime();
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::save_open_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpSaveScrn->getSaveStatus() == 1) {
        mpSaveScrn->_open();
    }
    if (mpSaveScrn->getSaveStatus() == 2) {
        mProcess = 2;
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::save_move_init() {
    setAButtonString(0x040c);
    setBButtonString(0);
}

void dMenu_Collect2D_c::save_move_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpSaveScrn->getSaveStatus() == 2) {
        mpSaveScrn->_move();
    }
    if (mpSaveScrn->getSaveStatus() == 3) {
        mProcess = 3;
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::save_close_init() {
    setAButtonString(0);
    setBButtonString(0);
}

void dMenu_Collect2D_c::save_close_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpSaveScrn->getSaveStatus() == 3) {
        mpSaveScrn->_close();
    }
    if (mpSaveScrn->getSaveStatus() == 0) {
        mProcess = 0;
        mpDrawCursor->onPlayAllAnime();
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::option_open_init() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (!mpOptionScrn) {
        mpOptionScrn = new dMenu_Option_c(dComIfGp_getCollectResArchive(), mpStick);
    }
    mpOptionScrn->initialize();
    setAButtonString(0);
    setBButtonString(0);
    mpDrawCursor->offPlayAllAnime();
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::option_open_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpOptionScrn->getQuitStatus() == 1) {
        mpOptionScrn->_open();
    }
    if (mpOptionScrn->getQuitStatus() == 2) {
        mProcess = 5;
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::option_move_init() {
    setAButtonString(0x040c);
    setBButtonString(0x03f9);
}

void dMenu_Collect2D_c::option_move_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpOptionScrn->getQuitStatus() == 2) {
        mpOptionScrn->_move();
    }
    if (mpOptionScrn->getQuitStatus() == 3) {
        mProcess = 6;
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::option_close_init() {
    setAButtonString(0);
    setBButtonString(0);
}

void dMenu_Collect2D_c::option_close_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpOptionScrn->getQuitStatus() == 3) {
        mpOptionScrn->_close();
    }
    if (mpOptionScrn->getQuitStatus() == 0) {
        mProcess = 0;
        mpDrawCursor->onPlayAllAnime();
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::letter_open_init() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (!mpLetterScrn) {
        mpLetterScrn = new dMenu_Letter_c(mpSubHeap, mpStick, mpCStick);
    }
    setAButtonString(0);
    setBButtonString(0);
    mpDrawCursor->offPlayAllAnime();
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::letter_open_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpLetterScrn->getStatus() == 1) {
        mpLetterScrn->_open();
    }
    if (mpLetterScrn->getStatus() == 2) {
        mProcess = 8;
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::letter_move_init() {
    setAButtonString(0x040c);
    setBButtonString(0x03f9);
}

void dMenu_Collect2D_c::letter_move_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpLetterScrn->getStatus() == 2) {
        mpLetterScrn->_move();
    }
    if (mpLetterScrn->getStatus() == 3) {
        mProcess = 9;
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::letter_close_init() {
    setAButtonString(0);
    setBButtonString(0);
}

void dMenu_Collect2D_c::letter_close_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpLetterScrn->getStatus() == 3) {
        mpLetterScrn->_close();
    }
    if (mpLetterScrn->getStatus() == 0) {
        mProcess = 0;
        mpDrawCursor->onPlayAllAnime();
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::fishing_open_init() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (!mpFishingScrn) {
        mpFishingScrn = new dMenu_Fishing_c(mpSubHeap, mpStick, mpCStick);
    }
    setAButtonString(0);
    setBButtonString(0);
    mpDrawCursor->offPlayAllAnime();
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::fishing_open_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpFishingScrn->getStatus() == 1) {
        mpFishingScrn->_open();
    }
    if (mpFishingScrn->getStatus() == 2) {
        mProcess = 11;
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::fishing_move_init() {
    setAButtonString(0x040c);
    setBButtonString(0x03f9);
}

void dMenu_Collect2D_c::fishing_move_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpFishingScrn->getStatus() == 2) {
        mpFishingScrn->_move();
    }
    if (mpFishingScrn->getStatus() == 3) {
        mProcess = 12;
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::fishing_close_init() {
    setAButtonString(0);
    setBButtonString(0);
}

void dMenu_Collect2D_c::fishing_close_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpFishingScrn->getStatus() == 3) {
        mpFishingScrn->_close();
    }
    if (mpFishingScrn->getStatus() == 0) {
        mProcess = 0;
        mpDrawCursor->onPlayAllAnime();
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::skill_open_init() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (!mpSkillScrn) {
        mpSkillScrn = new dMenu_Skill_c(mpSubHeap, mpStick, mpCStick);
    }
    setAButtonString(0);
    setBButtonString(0);
    mpDrawCursor->offPlayAllAnime();
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::skill_open_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpSkillScrn->getStatus() == 1) {
        mpSkillScrn->_open();
    }
    if (mpSkillScrn->getStatus() == 2) {
        mProcess = 14;
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::skill_move_init() {
    setAButtonString(0x040c);
    setBButtonString(0x03f9);
}

void dMenu_Collect2D_c::skill_move_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpSkillScrn->getStatus() == 2) {
        mpSkillScrn->_move();
    }
    if (mpSkillScrn->getStatus() == 3) {
        mProcess = 15;
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::skill_close_init() {
    setAButtonString(0);
    setBButtonString(0);
}

void dMenu_Collect2D_c::skill_close_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpSkillScrn->getStatus() == 3) {
        mpSkillScrn->_close();
    }
    if (mpSkillScrn->getStatus() == 0) {
        mProcess = 0;
        mpDrawCursor->onPlayAllAnime();
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::insect_open_init() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (!mpInsectScrn) {
        mpInsectScrn = new dMenu_Insect_c(mpSubHeap, mpStick, mpCStick, 0);
    }
    setAButtonString(0);
    setBButtonString(0);
    mpDrawCursor->offPlayAllAnime();
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::insect_open_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpInsectScrn->getStatus() == 1) {
        mpInsectScrn->_open();
    }
    if (mpInsectScrn->getStatus() == 2) {
        mProcess = 17;
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::insect_move_init() {
    setAButtonString(0x040c);
    setBButtonString(0x03f9);
}

void dMenu_Collect2D_c::insect_move_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpInsectScrn->getStatus() == 2) {
        mpInsectScrn->_move();
    }
    if (mpInsectScrn->getStatus() == 3) {
        mProcess = 18;
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Collect2D_c::insect_close_init() {
    setAButtonString(0);
    setBButtonString(0);
}

void dMenu_Collect2D_c::insect_close_proc() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpSubHeap);
    if (mpInsectScrn->getStatus() == 3) {
        mpInsectScrn->_close();
    }
    if (mpInsectScrn->getStatus() == 0) {
        mProcess = 0;
        mpDrawCursor->onPlayAllAnime();
    }
    mDoExt_setCurrentHeap(heap);
}

// HD: the stamp screen does nothing here
void dMenu_Collect2D_c::stamp_open_init() {}

void dMenu_Collect2D_c::stamp_open_proc() {}

void dMenu_Collect2D_c::stamp_move_init() {}

void dMenu_Collect2D_c::stamp_move_proc() {}

void dMenu_Collect2D_c::stamp_close_init() {}

void dMenu_Collect2D_c::stamp_close_proc() {}

void dMenu_Collect2D_c::_move() {
    u8 last_process = mProcess;
    (this->*process[last_process])();
    if (mProcess != last_process) {
        (this->*init[mProcess])();
    }
    btkAnimeLoop0(mpAnmKey);
    mpScreen->animation();
    setBackAlpha();
    setHIO(false);
}


void dMenu_Collect2D_c::_draw() {
    J2DGrafContext* grafPort = dComIfGp_getCurrentGrafPort();
    grafPort->setup2D();
    mpScreen->draw(0.0f, 0.0f, grafPort);

    J2DTextBox* textBox1 = static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('f_text1')));
    J2DTextBox* textBox0 = static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('f_text0')));
    if (mItemNameString == 0) {
        strcpy(textBox1->getStringPtr(), "");
        strcpy(textBox0->getStringPtr(), "");
    } else {
        mpString->getString(mItemNameString, textBox1, NULL, NULL, NULL, 0);
        mpString->getString(mItemNameString, textBox0, NULL, NULL, NULL, 0);
        mpString->drawOutFontLocal(textBox0, -1.0f);

        if (mItemNameString == 0xaf1) {
            // HD: the number of stamps goes into the text
            char text[256];
            int num = dComIfGs_getStampNum();
            sprintf(text, textBox0->getStringPtr(), num, 50);
            strcpy(textBox1->getStringPtr(), text);
            strcpy(textBox0->getStringPtr(), text);
        }
    }
    mpDrawCursor->draw();
}

void dMenu_Collect2D_c::drawTop() {
    dComIfGd_set2DOpaTop(mpDraw2DTop);
}

bool dMenu_Collect2D_c::isKeyCheck() {
    if (mProcess || mKeyWait) {
        return true;
    }
    return false;
}

bool dMenu_Collect2D_c::isOutCheck() {
    return false;
}

void dMenu_Collect2D_c::setAButtonString(u16 i_stringID) {
    static const u64 text_a_tag[2] = {MULTI_CHAR('cont_at1'), MULTI_CHAR('cont_at')};

    if (i_stringID != mCurrentAString) {
        mCurrentAString = i_stringID;

        if (i_stringID == 0) {
            for (int i = 0; i < 2; i++) {
                char* stringPtr =
                    static_cast<J2DTextBox*>(mpScreenIcon->search(text_a_tag[i]))->getStringPtr();
                strcpy(stringPtr, "");
            }
            // HD: the button is grey without a text
            ((J2DPicture*)mpScreenIcon->search(MULTI_CHAR('a_btn_cp')))
                ->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0x80, 0x80, 0x80, 0xFF));
        } else {
            for (int i = 0; i < 2; i++) {
                char* stringPtr =
                    static_cast<J2DTextBox*>(mpScreenIcon->search(text_a_tag[i]))->getStringPtr();
                dMeter2Info_getStringKanji(i_stringID, stringPtr, NULL);
            }
            ((J2DPicture*)mpScreenIcon->search(MULTI_CHAR('a_btn_cp')))
                ->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0xFF, 0xFF, 0xFF, 0xFF));
        }
    }
}

void dMenu_Collect2D_c::setBButtonString(u16 i_stringID) {
    static const u64 text_b_tag[2] = {MULTI_CHAR('cont_bt1'), MULTI_CHAR('cont_bt')};

    if (i_stringID != mCurrentBString) {
        mCurrentBString = i_stringID;

        if (i_stringID == 0) {
            for (int i = 0; i < 2; i++) {
                char* stringPtr =
                    static_cast<J2DTextBox*>(mpScreenIcon->search(text_b_tag[i]))->getStringPtr();
                strcpy(stringPtr, "");
            }
            // HD: the button is grey without a text
            ((J2DPicture*)mpScreenIcon->search(MULTI_CHAR('b_btn_cp')))
                ->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0x80, 0x80, 0x80, 0xFF));
        } else {
            for (int i = 0; i < 2; i++) {
                char* stringPtr =
                    static_cast<J2DTextBox*>(mpScreenIcon->search(text_b_tag[i]))->getStringPtr();
                dMeter2Info_getStringKanji(i_stringID, stringPtr, NULL);
            }
            ((J2DPicture*)mpScreenIcon->search(MULTI_CHAR('b_btn_cp')))
                ->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0xFF, 0xFF, 0xFF, 0xFF));
        }
    }
}

void dMenu_Collect2D_c::setItemNameString(u8 param_0, u8 param_1) {
    if (field_0x22d[param_0][param_1] == 0) {
        setItemNameStringNull();
    } else {
        u32 uVar6 = field_0x184[param_0][param_1];
        mItemNameString = field_0x1d8[param_0][param_1];
        field_0x180 = uVar6;
        if (uVar6 == 0) {
            setItemNameStringNull();
        } else {
#if REGION_JPN
            char* stringPtr =
                static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n00')))->getStringPtr();
            dMeter2Info_getStringKanji(uVar6, stringPtr, NULL);
            stringPtr = static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n01')))->getStringPtr();
            dMeter2Info_getStringKanji(uVar6, stringPtr, NULL);
            stringPtr = static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n02')))->getStringPtr();
            dMeter2Info_getStringKanji(uVar6, stringPtr, NULL);
            stringPtr = static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n03')))->getStringPtr();
            dMeter2Info_getStringKanji(uVar6, stringPtr, NULL);
#else
            char* stringPtr =
                static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n04')))->getStringPtr();
            dMeter2Info_getStringKanji(uVar6, stringPtr, NULL);
            stringPtr = static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n05')))->getStringPtr();
            dMeter2Info_getStringKanji(uVar6, stringPtr, NULL);
            stringPtr = static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n06')))->getStringPtr();
            dMeter2Info_getStringKanji(uVar6, stringPtr, NULL);
            stringPtr = static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('item_n07')))->getStringPtr();
            dMeter2Info_getStringKanji(uVar6, stringPtr, NULL);
#endif
        }
    }
}

void dMenu_Collect2D_c::setItemNameStringNull() {
    mItemNameString = 0;
#if REGION_JPN
    J2DTextBox* textBox = (J2DTextBox*)mpScreen->search(MULTI_CHAR('item_n00'));
    strcpy(textBox->getStringPtr(), "");
    textBox = (J2DTextBox*)mpScreen->search(MULTI_CHAR('item_n01'));
    strcpy(textBox->getStringPtr(), "");
    textBox = (J2DTextBox*)mpScreen->search(MULTI_CHAR('item_n02'));
    strcpy(textBox->getStringPtr(), "");
    textBox = (J2DTextBox*)mpScreen->search(MULTI_CHAR('item_n03'));
#else
    J2DTextBox* textBox = (J2DTextBox*)mpScreen->search(MULTI_CHAR('item_n04'));
    strcpy(textBox->getStringPtr(), "");
    textBox = (J2DTextBox*)mpScreen->search(MULTI_CHAR('item_n05'));
    strcpy(textBox->getStringPtr(), "");
    textBox = (J2DTextBox*)mpScreen->search(MULTI_CHAR('item_n06'));
    strcpy(textBox->getStringPtr(), "");
    textBox = (J2DTextBox*)mpScreen->search(MULTI_CHAR('item_n07'));
#endif
    strcpy(textBox->getStringPtr(), "");
}

static dMenu_CollectPose_c l_wolfPose = {-0x510C, 580.0f, 0.0f, 0.0f};
static dMenu_CollectPose_c l_linkPose = {-0x5B1C, 550.0f, 0.0f, 0.0f};
static dMenu_CollectPose_c l_maskPose = {0, 600.0f, 0.0f, 0.0f};

static inline s16 getMirroredAngle(s16 i_angle, u32 i_isWolf) {
    s16 angle = i_angle - 0x27ad;
    if (i_isWolf) {
        angle -= 0x1a90;
    }
    return -angle;
}

dMenu_Collect3D_c::dMenu_Collect3D_c(JKRExpHeap* param_0, dMenu_Collect2D_c* param_1,
                                     CSTControl* param_2) {
    mpHeap = param_0;
    mpSolidHeap = NULL;
    mpCStick = param_2;
    mpCollect2D = param_1;
    mIsWolf = daPy_py_c::checkNowWolf();
    if (g_mapNotMirrored) {
        mLinkAngle = mIsWolf ? l_wolfPose.mAngle : l_linkPose.mAngle;
    } else {
        mLinkAngle = getMirroredAngle(mIsWolf ? l_wolfPose.mAngle : l_linkPose.mAngle, mIsWolf);
    }
    mMaskMirrorAnmFrameBrk = 0.0f;
    mMaskMirrorAnmFrameBck = 0.0f;
    mMaskMirrorOffsetY = 0.0f;
    mMaskMirrorOffsetX = 0.0f;
    mMaskMirrorScale = 1.0f;
}


dMenu_Collect3D_c::~dMenu_Collect3D_c() {
    if (mpSolidHeap) {
        mDoExt_destroySolidHeap(mpSolidHeap);
        mpSolidHeap = NULL;
    }
}


void dMenu_Collect3D_c::_create() {
    mpHeap->getTotalFreeSize();
    mpSolidHeap = mDoExt_createSolidHeapToCurrent(0x25800, mpHeap, 0x20);
    mDoExt_setCurrentHeap((JKRHeap*)mpSolidHeap);
    daAlink_c* linkActor = daAlink_getAlinkActorClass();
    if (linkActor != NULL) {
        linkActor->initStatusWindow();
    }
    u8 maskMdl = getMaskMdlVisible();
    if (maskMdl == 2) {
        createMirrorModel();
    } else if (maskMdl == 1) {
        createMaskModel();
    } else {
        mpModel = NULL;
        mpBckAnm = NULL;
        mpBrkAnm = NULL;
    }
    mpSolidHeap->adjustSize();
    mDoExt_restoreCurrentHeap();
    if (mpModel != NULL) {
        dKy_tevstr_init(&mTevStr, -1, 0xff);
        set_mtx();
    }
    _move(mpCollect2D->getCursorX(), mpCollect2D->getCursorY());
}

void dMenu_Collect3D_c::_delete() {
    if (daAlink_getAlinkActorClass()) {
        daAlink_getAlinkActorClass()->resetStatusWindow();
    }
}

void dMenu_Collect3D_c::_move(u8 param_0, u8 param_1) {
    cXyz itemPos;
    Vec linkPos = mpCollect2D->getpLink()->getGlobalVtxCenter(true, 0);
    f32 posX = linkPos.x;
    f32 posY;
    f32 posZ;
    if (mIsWolf) {
        posY = linkPos.y + 60.0f;
        posZ = l_wolfPose.mPosZ;
    } else {
        posY = linkPos.y + 90.0f;
        posZ = l_linkPose.mPosZ;
    }
    if (!g_mapNotMirrored) {
        if (mIsWolf) {
            posX -= 1.0f;
        } else {
            posX += 1.0f;
        }
        posY -= 3.0f;
    }
    toItem3Dpos(mIsWolf ? &l_wolfPose : &l_linkPose, posX, posY, posZ, &itemPos);
    if (param_0 == 5 && param_1 == 2) {
        mLinkAngle += 450;
    } else {
        s16 target = mIsWolf ? l_wolfPose.mAngle : l_linkPose.mAngle;
        if (!g_mapNotMirrored) {
            target = getMirroredAngle(target, mIsWolf);
        }
        cLib_addCalcAngleS(&mLinkAngle, target, 4, 0x800, 0x80);
    }
    if (daAlink_getAlinkActorClass() != NULL) {
        daAlink_getAlinkActorClass()->statusWindowExecute(&itemPos, mLinkAngle);
    }
    if (mpModel != NULL) {
        cXyz modelPos;
        Vec maskPos = mpCollect2D->getpMask()->getGlobalVtxCenter(true, 0);
        f32 offsetPosX =
            maskPos.x + g_drawHIO.mCollectScreen.mMaskMirrorPos.x + mMaskMirrorOffsetX;
        f32 offsetPosY =
            maskPos.y + g_drawHIO.mCollectScreen.mMaskMirrorPos.y + mMaskMirrorOffsetY;
        toItem3Dpos(&l_maskPose, offsetPosX, offsetPosY, 600.0f, &modelPos);
        mMaskMirrorPos.set(modelPos);
        mMaskMirrorAngle.set(g_drawHIO.mCollectScreen.mMaskMirrorAngle.x,
                        g_drawHIO.mCollectScreen.mMaskMirrorAngle.y,
                        g_drawHIO.mCollectScreen.mMaskMirrorAngle.z);
        animePlay();
        set_mtx();
    }
}

void dMenu_Collect3D_c::draw() {
    dComIfGd_setListItem3D();
    if (daAlink_getAlinkActorClass()) {
        daAlink_getAlinkActorClass()->statusWindowDraw();
    }
    if (mpModel) {
        g_env_light.settingTevStruct(TEVSTR_TYPE_COLLECTION_MODEL, &mMaskMirrorPos, &mTevStr);
        g_env_light.setLightTevColorType_MAJI(mpModel, &mTevStr);
        animeEntry();
        if (!g_mapNotMirrored) {
            flipCullMode(mpModel);
        }
        mDoExt_modelUpdateDL(mpModel);
    }
    dComIfGd_setList();
}

void dMenu_Collect3D_c::setJ3D(const char* param_0, const char* param_1, const char* param_2) {
    JKRArchive* resArchive = dComIfGp_getCollectResArchive();
    J3DModelData* modelData = J3DModelLoaderDataBase::load(
        resArchive->getResource('BMD ', param_0), 0x51020010);

    for (u16 i = 0; i < modelData->getMaterialNum(); i++) {
        J3DMaterialAnm* matAnm = new J3DMaterialAnm();
        modelData->getMaterialNodePointer(i)->change();
        modelData->getMaterialNodePointer(i)->setMaterialAnm(matAnm);
    }
    mpModel = new J3DModel(modelData, 0, 1);
    if (param_1 != NULL) {
        J3DAnmTransform* pbck = (J3DAnmTransform*)J3DAnmLoaderDataBase::load(
            resArchive->getResource('BCK ', param_1), J3DLOADER_UNK_FLAG0);
        mpBckAnm = new mDoExt_bckAnm();
        if (mpBckAnm == NULL || !mpBckAnm->init(pbck, 1, 2, 1.0f, 0, -1, false)) {
            return;
        }
    }
    if (param_2 != NULL) {
        J3DAnmTevRegKey* pbrk = (J3DAnmTevRegKey*)J3DAnmLoaderDataBase::load(
            resArchive->getResource('BRK ', param_2), J3DLOADER_UNK_FLAG0);
        pbrk->searchUpdateMaterialID(modelData);
        mpBrkAnm = new mDoExt_brkAnm();
        if (mpBrkAnm == NULL || !mpBrkAnm->init(modelData, pbrk, -1, 2, 1.0f, 0, -1)) {
            return;
        }
    }
}

void dMenu_Collect3D_c::set_mtx() {
    f32 finalScale = g_drawHIO.mCollectScreen.mMaskMirrorScale + mMaskMirrorScale;
    cXyz baseScale;
    baseScale.z = finalScale;
    baseScale.y = finalScale;
    baseScale.x = finalScale;
    mpModel->setBaseScale(baseScale);
    mDoMtx_stack_c::transS(mMaskMirrorPos.x, mMaskMirrorPos.y, mMaskMirrorPos.z);
    mDoMtx_stack_c::YrotM(mMaskMirrorAngle.y);
    mDoMtx_stack_c::XrotM(mMaskMirrorAngle.x);
    mDoMtx_stack_c::ZrotM(mMaskMirrorAngle.z);
    mpModel->setBaseTRMtx(mDoMtx_stack_c::get());
}


void dMenu_Collect3D_c::animePlay() {
    if (mpBrkAnm != NULL) {
        mMaskMirrorAnmFrameBrk += g_drawHIO.mCollectScreen.mMaskMirrorAnimSpeed;
        if (mMaskMirrorAnmFrameBrk >= mpBrkAnm->getEndFrame()) {
            mMaskMirrorAnmFrameBrk -= mpBrkAnm->getEndFrame();
        }
        mpBrkAnm->setFrame(mMaskMirrorAnmFrameBrk);
        mpBrkAnm->play();
    }
    if (mpBckAnm != NULL) {
        mMaskMirrorAnmFrameBck += g_drawHIO.mCollectScreen.mMaskMirrorAnimSpeed;
        if (mMaskMirrorAnmFrameBck >= mpBckAnm->getEndFrame()) {
            mMaskMirrorAnmFrameBck -= mpBckAnm->getEndFrame();
        }
        mpBckAnm->setFrame(mMaskMirrorAnmFrameBck);
        mpBckAnm->play();
    }
}


// HD: in the mirrored world the materials need their other side
void dMenu_Collect3D_c::flipCullMode(J3DModel* i_model) {
    if (!g_mapNotMirrored) {
        for (u16 i = 0; i < i_model->getModelData()->getMaterialNum(); i++) {
            J3DMatPacket* packet = i_model->getMatPacket(i);
            packet->setUserArea((uintptr_t)packet);
        }
    }
}

void dMenu_Collect3D_c::animeEntry() {
    if (mpBrkAnm != NULL) {
        mpBrkAnm->entry(mpModel->getModelData());
    }
    if (mpBckAnm != NULL) {
        mpBckAnm->entry(mpModel->getModelData());
    }
}

void dMenu_Collect3D_c::createMaskModel() {
    static const f32 m_kamen_offset_x[5] = {-14.0f, -14.0f, -14.0f, 1.3f, 6.5f};
    static const f32 m_kamen_offset_y[5] = {0.0f, 0.0f, 0.0f, 22.0f, 30.0f};
    static const f32 m_kamen_scale[5] = {2.6f, 2.6f, 2.2f, 1.8f, 1.8f};
    static char* bck_name[4] = {
        "md_mask_parts_spin_1.bck",
        "md_mask_parts_spin_2.bck",
        "md_mask_parts_spin_3.bck",
        "md_mask_parts_spin_4.bck",
    };
    static char* brk_name[4] = {
        "md_mask_parts_spin_1.brk",
        "md_mask_parts_spin_2_3.brk",
        "md_mask_parts_spin_2_3.brk",
        "md_mask_parts_spin_4.brk",
    };

    u8 crystalNum = getCrystalNum();
    mMaskMirrorOffsetX = m_kamen_offset_x[crystalNum];
    mMaskMirrorOffsetY = m_kamen_offset_y[crystalNum];
    mMaskMirrorScale = m_kamen_scale[crystalNum];
    mMaskMirrorPos.set(0.0f, 0.0f, 0.0f);
    mMaskMirrorAngle.set(0, 0, 0);
    mpModel = NULL;
    mpBckAnm = NULL;
    mpBrkAnm = NULL;
    if (crystalNum != 0) {
        setJ3D("md_mask_UI.bmd", bck_name[crystalNum - 1], brk_name[crystalNum - 1]);
        switch (crystalNum) {
        case 1:
            mpModel->getModelData()->getMaterialNodePointer(0)->getShape()->hide();
            mpModel->getModelData()->getMaterialNodePointer(1)->getShape()->hide();
        case 2:
            mpModel->getModelData()->getMaterialNodePointer(2)->getShape()->hide();
            mpModel->getModelData()->getMaterialNodePointer(3)->getShape()->hide();
        case 3:
            mpModel->getModelData()->getMaterialNodePointer(6)->getShape()->hide();
            mpModel->getModelData()->getMaterialNodePointer(7)->getShape()->hide();
            break;
        }
    }
}

void dMenu_Collect3D_c::createMirrorModel() {
    static const f32 m_mirror_offset_x[5] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    static const f32 m_mirror_offset_y[5] = {4.0f, 4.0f, 4.0f, 4.0f, 4.0f};
    static const f32 m_mirror_scale[5] = {0.6f, 0.6f, 0.6f, 0.6f, 0.6f};
    static char* bck_name[4] = {
        "kageri_mirrer_spin_1.bck",
        "kageri_mirrer_spin_2.bck",
        "kageri_mirrer_spin_3.bck",
        "kageri_mirrer_spin_4.bck",
    };
    static char* brk_name[4] = {
        "kageri_mirrer_spin_1.brk",
        "kageri_mirrer_spin_2_3_4.brk",
        "kageri_mirrer_spin_2_3_4.brk",
        "kageri_mirrer_spin_2_3_4.brk",
    };

    u8 mirrorNum = getMirrorNum();
    mMaskMirrorOffsetX = m_mirror_offset_x[mirrorNum];
    mMaskMirrorOffsetY = m_mirror_offset_y[mirrorNum];
    mMaskMirrorScale = m_mirror_scale[mirrorNum];
    mMaskMirrorPos.set(0.0f, 0.0f, 0.0f);
    mMaskMirrorAngle.set(0, 0, 0);
    mpModel = NULL;
    mpBckAnm = NULL;
    mpBrkAnm = NULL;
    if (mirrorNum != 0) {
        setJ3D("kageri_mirrer_UI.bmd", bck_name[mirrorNum - 1], brk_name[mirrorNum - 1]);
        switch (mirrorNum) {
        case 1:
            mpModel->getModelData()->getMaterialNodePointer(4)->getShape()->hide();
            mpModel->getModelData()->getMaterialNodePointer(5)->getShape()->hide();
            mpModel->getModelData()->getMaterialNodePointer(6)->getShape()->hide();
            mpModel->getModelData()->getMaterialNodePointer(7)->getShape()->hide();
        case 2:
            mpModel->getModelData()->getMaterialNodePointer(8)->getShape()->hide();
            mpModel->getModelData()->getMaterialNodePointer(9)->getShape()->hide();
            mpModel->getModelData()->getMaterialNodePointer(10)->getShape()->hide();
            mpModel->getModelData()->getMaterialNodePointer(11)->getShape()->hide();
        case 3:
            mpModel->getModelData()->getMaterialNodePointer(12)->getShape()->hide();
            mpModel->getModelData()->getMaterialNodePointer(13)->getShape()->hide();
            mpModel->getModelData()->getMaterialNodePointer(14)->getShape()->hide();
            mpModel->getModelData()->getMaterialNodePointer(15)->getShape()->hide();
            break;
        }
    }
}

u8 dMenu_Collect3D_c::getCrystalNum() {
    u8 count = 0;
    for (int i = 0; i < 4; i++) {
        if (!dComIfGs_isCollectCrystal(i)) {
            break;
        }
        count++;
    }
    return count;
}

u8 dMenu_Collect3D_c::getMirrorNum() {
    u8 count = 0;
    for (int i = 0; i < 4; i++) {
        if (!dComIfGs_isCollectMirror(i)) {
            break;
        }
        count++;
    }
    return count;
}

u8 dMenu_Collect3D_c::getMaskMdlVisible() {
    if ((getCrystalNum() == 0 && getMirrorNum() == 0) ||
         /* dSv_event_flag_c::M_071 - Cutscene - [cutscene: 20] Zant appears (during Midna's desperate hour) */
        (dComIfGs_isEventBit(0xC01) && !dComIfGs_isCollectMirror(0)) ||
         /* dSv_event_flag_c::F_0354 - Cutscene - [cutscene] Mirror complete */
        (dComIfGs_isEventBit(0x2B08) && !dComIfGs_isCollectCrystal(3)))
    {
        return 0;
    }
    if (dComIfGs_isCollectCrystal(3) || getMirrorNum() == 0) {
        return 1;
    }
    return 2;
}

f32 dMenu_Collect3D_c::mViewOffsetY = -100.0f;

void dMenu_Collect3D_c::setupItem3D(Mtx param_0) {
    GXSetViewport(0.0f, 0.0f, FB_WIDTH, FB_HEIGHT, 0.0f, 1.0f);
    mViewOffsetY = -100.0f;
    Mtx44 projection;
    C_MTXPerspective(projection, 45.0f, mDoGph_gInf_c::getAspect(), 1.0f, 100000.0f);
    GXSetProjection(projection, GX_PERSPECTIVE);
    calcViewMtx(param_0);
}

#pragma push
#pragma optimization_level 2
void dMenu_Collect3D_c::toItem3Dpos(const dMenu_CollectPose_c* i_pose, f32 param_0, f32 param_1, f32 param_2, cXyz* param_3) {
    Mtx adStack_98;
    Mtx auStack_c8;
    param_0 =
        (2.0f * ((param_0 + i_pose->mOffsetX - mDoGph_gInf_c::getMinXF()) / mDoGph_gInf_c::getWidthF()) - 1.0f);
    param_1 = (2.0f * ((param_1 + i_pose->mOffsetY) / 448.0f) - 1.0f);
    calcViewMtx(adStack_98);
    MTXInverse(adStack_98, auStack_c8);
    f32 tangent = tanf(0.39269909262657166f);
    f32 dVar12 = -param_2;
    cXyz cStack_d4((param_0 * param_2) * (mDoGph_gInf_c::getAspect() * tangent),
                   (tangent * (param_1 * dVar12)), dVar12);
    MTXMultVec(auStack_c8, &cStack_d4, param_3);
}
#pragma pop

void dMenu_Collect3D_c::calcViewMtx(Mtx param_0) {
    cXyz pos1(0.0f, 0.0f, -1000.0f);
    cXyz pos2(0.0f, 1.0f, 0.0f);
    mDoMtx_lookAt(param_0, &pos1, &cXyz::Zero, &pos2, 0);
    if (!g_mapNotMirrored) {
        mDoMtx_stack_c::scaleS(-1.0f, 1.0f, 1.0f);
        cMtx_concat(mDoMtx_stack_c::get(), param_0, param_0);
    }
}


void dMenu_Collect2DTop_c::draw() {
    J2DGrafContext* graf_port = dComIfGp_getCurrentGrafPort();
    graf_port->setup2D();
    mpCollect2D->getBlackTex()->draw(mDoGph_gInf_c::getMinXF(), mDoGph_gInf_c::getMinYF(),
                                     mDoGph_gInf_c::getWidthF(), mDoGph_gInf_c::getHeightF(),
                                     false, false, false);
    if (mpCollect2D->getSaveScreen() != NULL) {
        mpCollect2D->getSaveScreen()->_draw();
    }
    if (mpCollect2D->getOptionScreen() != NULL) {
        mpCollect2D->getOptionScreen()->_draw();
    }
    if (mpCollect2D->getLetterScreen() != NULL) {
        mpCollect2D->getLetterScreen()->_draw();
    }
    if (mpCollect2D->getFishingScreen() != NULL) {
        mpCollect2D->getFishingScreen()->_draw();
    }
    if (mpCollect2D->getSkillScreen() != NULL) {
        mpCollect2D->getSkillScreen()->_draw();
    }
    if (mpCollect2D->getInsectScreen() != NULL) {
        mpCollect2D->getInsectScreen()->_draw();
    }
    if (mpCollect2D->getIconScreen() != NULL) {
        mpCollect2D->getIconScreen()->draw(0.0f, 0.0f, graf_port);
    }
}

/* HD: the reader of the figures; the result of holding one to the GamePad arrives in l_readerCallback */
// a message without a question; the name is ours
static int setReaderMessage(dHdDialog_c* i_dialog, int i_message) {
    i_dialog->setText(i_message);
    i_dialog->setButtons(0x5F3, 0x5F3, 0x5F3, -1);
    i_dialog->open(1);
    return 1;
}

// the same after the figure has helped
static int setReaderResult(dHdDialog_c* i_dialog, int i_message) {
    setReaderMessage(i_dialog, i_message);
    i_dialog->setDelay(20);
    return 1;
}

static int closeReader() {
    dHdDialog_c::startSe(6);
    return 0;
}

static int fillLife(dHdDialog_c* i_dialog, dMenu_Collect_c* i_collect) {
    dHdDialog_c::startSe(0);
    dHdDialog_c::startSe(5);
    i_collect->setHeartSe(dComIfGs_getMaxLife() / 5 * 4 - dComIfGs_getLife());
    dComIfGs_setLife(dComIfGs_getMaxLife() / 5 * 4);
    return setReaderResult(i_dialog, 0x60D);
}

void dComIfGp_setHeartColorChange(bool i_change);

int l_readerCallback(dHdDialog_c* i_dialog, dMenu_Collect_c* i_collect) {
    nn::Result result = i_dialog->mResult;
    if (!result.isSuccess() && !result.isIn(nn::Result::MODULE_GAME_e, 2, 3)) {
        return l_defaultCallback(i_dialog, i_collect);
    }

    if (dHdNfp_getKind() == 2) {
        // all hearts, once a day
        if (i_dialog->getMessage() == 0x60D || i_dialog->getMessage() == 0x612 || i_dialog->getMessage() == 0x615) {
            return closeReader();
        }

        int use = g_dComIfG_gameInfo.info.getSavedata().getTagUse().use((dSv_tagId_s*)&dHdNfp_getTagInfo()->mTagId, TRUE);
        if (use == 0) {
            if (dComIfG_getHdTrial() != NULL) {
                int floor = dMenu_Collect_getLosFloor();
                for (int i = 0; i < 10; i++) {
                    if (dComIfG_getHdTrial()->mFigureList[i] < 0) {
                        dComIfG_getHdTrial()->mFigureList[i] = floor;
                        break;
                    }
                }
            }
            return fillLife(i_dialog, i_collect);
        }
        dHdDialog_c::startSe(5);
        return setReaderMessage(i_dialog, use == 2 ? 0x615 : 0x612);
    }

    if (dHdNfp_getKind() == 1) {
        // all arrows, once a day
        if (dComIfG_getHdTrial() != NULL) {
            if (i_dialog->getMessage() == 0x60C) {
                return closeReader();
            }
            dHdDialog_c::startSe(5);
            return setReaderMessage(i_dialog, 0x60C);
        }
        if (!checkItemGet(dItemNo_BOW_e, 1)) {
            if (i_dialog->getMessage() == 0x60F) {
                return closeReader();
            }
            dHdDialog_c::startSe(5);
            return setReaderMessage(i_dialog, 0x60F);
        }
        if (i_dialog->getMessage() == 0x60E || i_dialog->getMessage() == 0x612 || i_dialog->getMessage() == 0x615) {
            return closeReader();
        }

        int use = g_dComIfG_gameInfo.info.getSavedata().getTagUse().use((dSv_tagId_s*)&dHdNfp_getTagInfo()->mTagId, TRUE);
        if (use == 0) {
            dHdDialog_c::startSe(0);
            dHdDialog_c::startSe(5);
            i_collect->setArrowSe(dComIfGs_getArrowMax() - dComIfGs_getArrowNum());
            dComIfGs_setArrowNum(dComIfGs_getArrowMax());
            g_meter2_info.mSaveArrowNum = dComIfGs_getArrowMax();
            return setReaderResult(i_dialog, 0x60E);
        }
        dHdDialog_c::startSe(5);
        return setReaderMessage(i_dialog, use == 2 ? 0x615 : 0x612);
    }

    if (dHdNfp_getKind() == 3) {
        // the enemies hit harder
        if (i_dialog->getMessage() == 0x614) {
            return closeReader();
        }
        if (i_dialog->getMessage() == 0x610 || i_dialog->getMessage() == 0x611) {
            if (i_dialog->getSelect() == 0) {
                if (dComIfG_getHdTrial() != NULL) {
                    dComIfG_getHdTrial()->mFigureNum[1] = dMenu_Collect_getLosFloor();
                }
                dHdDialog_c::startSe(6);
                dHdDialog_c::startSe(3);
                dComIfGp_setHeartColorChange(1);
            } else {
                dHdDialog_c::startSe(7);
            }
            return 0;
        }
        if (!dComIfGp_isHeartColorChange()) {
            dHdDialog_c::startSe(0);
            dHdDialog_c::startSe(5);
            dHdDialog_c::startSe(2);
            i_dialog->setText(dComIfGs_getHeroMode() ? 0x611 : 0x610);
            i_dialog->setButtons(0x618, 0x619, 0x5F3, 1);
            i_dialog->open(1);
            i_dialog->setDelay(20);
            return 1;
        }
        dHdDialog_c::startSe(5);
        return setReaderMessage(i_dialog, 0x614);
    }

    if (dHdNfp_getKind() == dHdNfp_KIND_WOLF_LINK_e) {
        if (dComIfG_getHdTrial() != NULL) {
            // in the trial: the hearts that the figure has kept, once
            if (i_dialog->getMessage() == 0x60D || i_dialog->getMessage() == 0x613 || i_dialog->getMessage() == 0x622 ||
                i_dialog->getMessage() == 0x624)
            {
                return closeReader();
            }

            const nn::nfp::TagId* tag = dHdFigure_getTagId();
            if (!dHdNfp_isSameTag(dHdNfp_getTagInfo()->mTagId, *tag)) {
                dHdDialog_c::startSe(5);
                return setReaderMessage(i_dialog, 0x622);
            }

            if (dComIfG_getHdTrial()->mFigureNum[0] < 0) {
                dHdNfpData_c* data = dHdNfp_getQuickStart();
                if (data->mLife <= 0) {
                    dHdDialog_c::startSe(5);
                    return setReaderMessage(i_dialog, 0x624);
                }

                int life = dComIfGs_getMaxLife() / 5 * 4 - dComIfGs_getLife();
                if (life > data->mLife) {
                    life = data->mLife;
                }
                dHdDialog_c::startSe(0);
                dHdDialog_c::startSe(5);
                i_collect->setHeartSe(life);
                dComIfGs_setLife(dComIfGs_getLife() + life);
                dComIfG_getHdTrial()->mFigureNum[0] = dMenu_Collect_getLosFloor();
                return setReaderResult(i_dialog, 0x60D);
            }
            dHdDialog_c::startSe(5);
            return setReaderMessage(i_dialog, 0x613);
        }

        if (dMenu_Collect_isNoFigure()) {
            if (i_dialog->getMessage() == 0x5FA) {
                return closeReader();
            }
            dHdDialog_c::startSe(5);
            return setReaderMessage(i_dialog, 0x5FA);
        }

        // to the trial
        dHdDialog_c::startSe(0);
        dHdDialog_c::startSe(4);
        dHdFigure_setStart();
        i_collect->getCollect2D()->setSubWindowOpenCheck(9);
        return 0;
    }
    return l_defaultCallback(i_dialog, i_collect);
}

static int l_explainCallback(dHdDialog_c* i_dialog, dMenu_Collect_c* i_collect) {
    dHdDialog_c::startSe(6);
    i_dialog->setType(4);
    i_dialog->setCallback((dHdDialog_c::callback)l_readerCallback, i_collect);
    return 0;
}

dMenu_Collect_c::dMenu_Collect_c(JKRExpHeap* param_0, STControl* param_1, CSTControl* param_2) {
    mpDialog = new dHdDialog_c(4, 3, 308.0f, 421.0f);
    mpDialog->setType(4);
    mpDialog->setCallback((dHdDialog_c::callback)l_readerCallback, this);
    mpCollect2D = new dMenu_Collect2D_c(param_0, param_1, param_2);
    mpCollect3D = new dMenu_Collect3D_c(param_0, mpCollect2D, param_2);
    dComIfGp_getLinkPlayer()->hd_020CE894();
    mDialogCheck = true;
    mWait = 0;
    mArrowSe = 0;
    mHeartSe = 0;
}

dMenu_Collect_c::~dMenu_Collect_c() {
    if (mpCollect2D) {
        delete mpCollect2D;
        mpCollect2D = NULL;
    }
    if (mpCollect3D) {
        delete mpCollect3D;
        mpCollect3D = NULL;
    }
    delete mpDialog;
    mpDialog = NULL;
}

/* HD: explains the figures once each, as the story opens them, and moves the reader */
void dMenu_Collect_c::moveReader(bool i_canOpen) {
    if (mpDialog == NULL) {
        return;
    }

    if (i_canOpen && mDialogCheck) {
        dSv_tagUse_c* use = &dComIfGs_getSaveData()->getTagUse();
        int message = 0;
        if (!use->mExplained[0]) {
            if (dComIfGs_isEventBit(0x0610)) {
                use->mExplained[0] = 1;
                message = 0x609;
            }
        } else if (!use->mExplained[1]) {
            if (dComIfGs_isEventBit(0x7001) && dComIfGs_isEventBit(0x5420)) {
                use->mExplained[1] = 1;
                message = 0x60A;
            }
        } else if (!use->mExplained[2]) {
            if (dComIfGs_isEventBit(0x7002) && dComIfGs_isEventBit(0x7101)) {
                use->mExplained[2] = 1;
                message = 0x60B;
            }
        }
        if (message != 0) {
            dHdDialog_c::startSe(5);
            mpDialog->setCallback((dHdDialog_c::callback)l_explainCallback, this);
            mpDialog->setMessage(message, 0x5F3, 0x5F3, 0x5F3);
            mpDialog->open(0);
        }
        mDialogCheck = false;
    }

    mpDialog->move(i_canOpen && dComIfGs_isEventBit(0x0610));

    dSelect_cursor_c* cursor = mpCollect2D->getDrawCursor();
    if (mpDialog->isActive()) {
        cursor->setAlphaRate(0.0f);
    } else {
        cursor->setAlphaRate(1.0f);
    }
}

void dMenu_Collect_c::_create() {
    mpCollect2D->_create();
    mpCollect3D->_create();
    mDialogCheck = true;
    mWait = 0;
    mArrowSe = 0;
    mHeartSe = 0;
}

void dMenu_Collect_c::_delete() {
    mpCollect2D->_delete();
    mpCollect3D->_delete();
}

bool dMenu_Collect_c::isKeyCheck() {
    if (mpDialog != NULL && mpDialog->isActive()) {
        return true;
    }
    return mpCollect2D->isKeyCheck();
}

bool dMenu_Collect_c::isOutCheck() {
    return mpCollect2D->isOutCheck();
}

void dMenu_Collect_c::_move() {
    // HD: what a figure gave is heard one by one
    if ((mHeartSe > 0 || mArrowSe > 0) && !dHdDialog_c::isSeWait()) {
        if (mWait == 0) {
            if (mHeartSe > 0) {
                mDoAud_seStart(Z2SE_HEART_PIECE_GET, NULL, 0, 0);
                if (--mHeartSe > 0) {
                    mWait = 3;
                }
            } else {
                mDoAud_seStart(mArrowSe == 1 ? Z2SE_CONSUM_INC_CNT_2 : Z2SE_CONSUM_INC_CNT_1, NULL, 0, 0);
                if (--mArrowSe > 0) {
                    mWait = 1;
                }
            }
        } else {
            mWait--;
        }
    }

    if (mpDialog != NULL && mpDialog->isActive()) {
        return;
    }
    mpCollect2D->_move();
    mpCollect3D->_move(mpCollect2D->getCursorX(), mpCollect2D->getCursorY());
}

void dMenu_Collect_c::draw() {
    dComIfGd_set2DOpa(mpCollect2D);
    mpCollect3D->draw();
    mpCollect2D->drawTop();
}
