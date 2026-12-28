#include "d/d_hd_los.h"
#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_menu_save.h"
#include "d/d_los_record.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include <cstdio>
#include <cstring>
#include "d/d_com_inf_game.h"
#include "d/d_lib.h"
#include "d/d_select_cursor.h"
#include "d/d_file_sel_info.h"
#include "d/d_file_sel_warning.h"
#include "d/d_meter2_info.h"
#include "d/d_meter_HIO.h"
#include "d/d_msg_string.h"
#include "m_Do/m_Do_MemCard.h"
#include "m_Do/m_Do_MemCardRWmng.h"
#include "m_Do/m_Do_Reset.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_graphic.h"
#include "d/d_msg_scrn_explain.h"
#include "JSystem/J2DGraph/J2DAnmLoader.h"
#include "f_op/f_op_msg_mng.h"
#include "d/actor/d_a_player.h"
#include "d/d_map_path_dmap.h"
#include "d/d_cursor_mng.h"
#include "d/d_hd_pad.h"
#include "d/d_hd_screen.h"
#include "JSystem/J2DGraph/J2DPicture.h"

// HD: 5 places
static int SelStartFrameTbl[5] = {59, 99, 139, 179, 219};
static int SelEndFrameTbl[5] = {69, 109, 149, 189, 229};
static int SelOpenStartFrameTbl[3] = {249, 448, 648};
static int SelOpenEndFrameTbl[3] = {259, 460, 659};

static int YnSelStartFrameTbl[2][2] = {
    {2150, 3181},
    {2139, 3171},
};

static int YnSelEndFrameTbl[2][2] = {{2138, 3171}, {2150, 3181}};

dMs_HIO_c g_msHIO;

static dComIfG_inf_c::baseCsr_c* l_baseCsr;
static dCsr_mng_c::csr_c* l_csr;
static dCsr_mng_c::bloObj_c* l_obj;
static int l_useType = -1;  // -1: what the caller of setUseType() wants

extern "C" int SYSSwitchToEManual();  // the electronic manual of the console
int func_02BDE9B0();
int func_02BDE9F8();
static dFigureData_c* getFigureData() {
    return (dFigureData_c*)dHdNfp_getQuickStart();
}

// HD: keeps the player's place and goes to the trial that a figure opens; the name is ours
void dMenu_save_setReturnPlace() {
    dSv_savePoint_c& savePoint = g_dComIfG_gameInfo.info.getSavedata().getSavePoint();
    savePoint.init();
    fopAc_ac_c* player = dComIfGp_getLinkPlayer();
    if (player != NULL) {
        s8 floor = dMapInfo_c::calcFloorNo(player->current.pos.y, true, player->current.roomNo);
        int layer = dComIfG_play_c::getLayerNo(0);
        savePoint.set(dComIfGp_getStartStageName(), &player->current.pos, player->current.roomNo,
                      floor, dComIfGp_getStartStageLayer(), dComIfGp_getStartStagePoint(), layer);
    }

    dComIfGp_setNextStage("D_SB11", 0, dHdLos_getRoomNo(1), -1, 0.0f, 0, 1, 0, 0, 1, 0);
    g_dComIfG_gameInfo.info.getRestart().setLastSceneInfo(20.0f, 0, 0);
    dComIfGs_setTurnRestart(dComIfGs_getTurnRestartPos(), 0, 0,
                            daPy_py_c::setParamData(0, 1, 0xCA, 0));
    dComIfGs_setLife(dComIfGs_getMaxLife());
}

dMs_HIO_c::dMs_HIO_c() {
    mDisplayWaitFrames = 15;
    mCardWaitFrames = 90;
    mEffectDispFrames = 5;
    mCharSwitchFrames = 5;
    mSelectIcon = 5;
    mSelectFrames = 5;
    mFadeOutTimer = 15;
    mTitleMsgCheck = false;
    field_0xd = 0;
    mErrorMsgCheck = false;
    field_0xf = 0;
}

dMenu_save_c::dMenu_save_c() {
    dMw_openMenuUi();
    mWarning = NULL;
    mpAmiibo = NULL;
    mpReport = NULL;
    mpDialog = NULL;
    mSelIcon = NULL;

    for (int i = 0; i < 5; i++) {
        mpSelWakuMoyo[i] = NULL;
        mpSelWakuGold[i] = NULL;
        mpSelWakuGold2[i] = NULL;
        mpBookWaku[i] = NULL;
        mpSelData[i] = NULL;
    }

    for (int i = 0; i < 3; i++) {
        mFileInfo[i] = NULL;
    }
    mpSelectMoveBase = NULL;

    for (int i = 0; i < 2; i++) {
        mpNoYes[i] = NULL;
        mNoYesBase[i] = NULL;
        mNoYesGold[i] = NULL;
        mNoYesGold2[i] = NULL;
        mpHeaderTxtPane[i] = NULL;
        mpErrTxtPane[i] = NULL;
        mpNoYesTxt[i] = NULL;
    }

    field_0x40 = NULL;
    field_0x44 = NULL;
    field_0x48 = NULL;
    mpFileWakuAnm = NULL;
    mpFileWakuRotAnm = NULL;
    field_0x150 = NULL;
    field_0x158 = NULL;
    field_0x160 = NULL;
    field_0x4c = NULL;
    field_hd_0x58 = NULL;
    mQuestionBck = NULL;
    mAmiiboBck = NULL;
    mReportBck = NULL;
    mIsPopHeader = 0;
    mHeaderTxtPane2 = NULL;
    mEManualTxtPane = NULL;
    mExitTxtPane = NULL;
    mGuideAbtnPane = NULL;
    mGuideBbtnPane = NULL;
    mGuideAtxtPane = NULL;
    mGuideBtxtPane = NULL;
    field_hd_0x106a = 0;
    mpBBtnIcon = NULL;
    mpABtnIcon = NULL;
    mpBackTxt = NULL;
    mpConfirmTxt = NULL;
    mpArchive = NULL;

    mDisplayMenu = false;
    mpMount = NULL;
    field_0x21a2 = 0;
    field_0x21a1 = 0;
}

dMenu_save_c::~dMenu_save_c() {
    dMw_closeMenuUi();
}

void dMenu_save_c::_create() {
    OSReport("dMenu_save_c: %d bytes free\n", dComIfGp_getExpHeap2D()->getTotalFreeSize());
    stick = new STControl(2, 2, 1, 1, 0.9f, 0.5f, 0, 0x2000);
    mpMount = mDoDvdThd_mountArchive_c::create("/res/Layout/saveres.arc", 0, NULL);
    displayInit();
    g_msHIO.field_0x4 = -1;
}

void dMenu_save_c::screenSet() {
    static u64 l_tagName0[5] = {MULTI_CHAR('w_sel_00'), MULTI_CHAR('w_sel_01'), MULTI_CHAR('w_sel_02'), MULTI_CHAR('w_sel_03'), MULTI_CHAR('w_sel_04')};
    static u64 l_tagName000[2] = {MULTI_CHAR('w_no_t'), MULTI_CHAR('w_yes_t')};
    static u64 l_tagName000U[2] = {MULTI_CHAR('f_no_t'), MULTI_CHAR('f_yes_t')};
    static u64 l_tagName00[2] = {MULTI_CHAR('w_modo'), MULTI_CHAR('w_kete')};
    static u64 l_tagName00U[2] = {MULTI_CHAR('f_modo'), MULTI_CHAR('f_kete')};
    static u64 l_tagName3[5] = {MULTI_CHAR('w_moyo00'), MULTI_CHAR('w_moyo01'), MULTI_CHAR('w_moyo02'), MULTI_CHAR('w_moyo02'), MULTI_CHAR('w_moyo02')};
    static u64 l_tagName4[5] = {MULTI_CHAR('w_gold00'), MULTI_CHAR('w_gold01'), MULTI_CHAR('w_gold02'), MULTI_CHAR('w_gold02'), MULTI_CHAR('w_gold02')};
    static u64 l_tagName5[5] = {MULTI_CHAR('w_go2_00'), MULTI_CHAR('w_go2_01'), MULTI_CHAR('w_go2_02'), MULTI_CHAR('w_go2_02'), MULTI_CHAR('w_go2_02')};
    static u64 l_tagName9[2] = {MULTI_CHAR('w_no_m'), MULTI_CHAR('w_yes_m')};
    static u64 l_tagName10[2] = {MULTI_CHAR('w_no_g'), MULTI_CHAR('w_yes_g')};
    static u64 l_tagName11[2] = {MULTI_CHAR('w_no_gr'), MULTI_CHAR('w_yes_gr')};
    static u64 l_tagName12[5] = {MULTI_CHAR('w_go_g00'), MULTI_CHAR('w_go_g01'), MULTI_CHAR('w_go_g02'), MULTI_CHAR('w_go_g03'), MULTI_CHAR('w_go_g04')};
    static u64 l_tagName21[2] = {MULTI_CHAR('t_for'), MULTI_CHAR('t_for1')};
    static u64 l_tagName211[10] = {MULTI_CHAR('tmoyou00'), MULTI_CHAR('tmoyou01'), MULTI_CHAR('tmoyou02'), MULTI_CHAR('tmoyou03'), MULTI_CHAR('tmoyou04'),
                                MULTI_CHAR('tmoyou05'), MULTI_CHAR('tmoyou06'), MULTI_CHAR('tmoyou07'), MULTI_CHAR('tmoyou08'), MULTI_CHAR('tmoyou09')};
    static u64 l_tagName21J[2] = {MULTI_CHAR('w_tabi_s'), MULTI_CHAR('w_tabi_x')};
    static u64 l_tagName20J[2] = {MULTI_CHAR('w_er_msg'), MULTI_CHAR('w_er_msR')};
    static u64 l_tagName20[2] = {MULTI_CHAR('er_for0'), MULTI_CHAR('er_for1')};
    static u64 l_tagName13[3] = {MULTI_CHAR('w_dat_i0'), MULTI_CHAR('w_dat_i1'), MULTI_CHAR('w_dat_i2')};
    static u8 l_msgNum0[2] = {0x08, 0x07};
    static u8 l_msgNum[2] = {0x54, 0x55};

    mSaveSel.Scr = new J2DScreen();
    mSaveSel.Scr->setPriority("zelda_file_select2.blo", 0x1100000, mpArchive);
    dPaneClass_showNullPane(mSaveSel.Scr);

    l_baseCsr = new dComIfG_inf_c::baseCsr_c(1, "LEGACY_cursor");
    l_baseCsr->create();
    l_csr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    l_csr->set(l_baseCsr, 2, 0, 0);
    dCsr_mng_c::entryCsr(l_csr);
    l_obj = new dCsr_mng_c::bloObj_c();
    l_obj->create(mSaveSel.Scr, 2, 0, 0);
    dCsr_mng_c::entryObj(l_obj);

    mSaveSel.font[0] = mDoExt_getMesgFont();
    mSaveSel.font[1] = mDoExt_getSubFont();
    mSaveSel.mMsgString = new dMsgString_c();

    void* bck = JKRGetNameResource("zelda_file_select2.bck", mpArchive);
    field_0x40 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    field_0x44 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    field_hd_0x58 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    field_0x48 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    field_0x4c = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mQuestionBck = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mAmiiboBck = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mReportBck = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    field_0x40->searchUpdateMaterialID(mSaveSel.Scr);
    field_0x44->searchUpdateMaterialID(mSaveSel.Scr);
    field_hd_0x58->searchUpdateMaterialID(mSaveSel.Scr);
    field_0x48->searchUpdateMaterialID(mSaveSel.Scr);
    field_0x4c->searchUpdateMaterialID(mSaveSel.Scr);

    mpSelectMoveBase = new CPaneMgr(mSaveSel.Scr, MULTI_CHAR('w_move_n'), 0, NULL);
    field_0xa0 = mSaveSel.Scr->search(MULTI_CHAR('wmenu_n'));
    mQuestionPane = mSaveSel.Scr->search(MULTI_CHAR('N_pop'));

    mQuestionTxt = (J2DTextBox*)mSaveSel.Scr->search(MULTI_CHAR('er_for2'));
    mQuestionTxt->setString(0x400, "");
    mQuestionTxt->setFont(mDoExt_getMesgFont());

    mGameOverTxt = (J2DTextBox*)mSaveSel.Scr->search(MULTI_CHAR('t_gmov_1'));
    mGameOverTxt->setString(0x200, "");
    mGameOverTxt->setFont(mDoExt_getMesgFont());

    for (int i = 0; i < 5; i++) {
        mpSelData[i] = new CPaneMgr(mSaveSel.Scr, l_tagName0[i], 0, NULL);
    }

    mpNoYes[0] = new CPaneMgr(mSaveSel.Scr, MULTI_CHAR('w_no_n'), 0, NULL);
    mpNoYes[1] = new CPaneMgr(mSaveSel.Scr, MULTI_CHAR('w_yes_n'), 0, NULL);

    for (int i = 0; i < 2; i++) {
        // HD: the language is asked at run time
        if (dComIfGp_getLanguage() != 0) {
            mpNoYesTxt[i] = new CPaneMgr(mSaveSel.Scr, l_tagName000U[i], 0, NULL);
            mSaveSel.Scr->search(l_tagName000[i])->hide();
        } else {
            mpNoYesTxt[i] = new CPaneMgr(mSaveSel.Scr, l_tagName000[i], 0, NULL);
            mSaveSel.Scr->search(l_tagName000U[i])->hide();
        }
        ((J2DTextBox*)mpNoYesTxt[i]->getPanePtr())->setFont(mSaveSel.font[0]);

        char message[32];
        fopMsgM_messageGet(message, l_msgNum0[i]);
        ((J2DTextBox*)mpNoYesTxt[i]->getPanePtr())->setString(message);
    }

    // HD: new, the texts for the manual and to leave
    if (dComIfGp_getLanguage() != 0) {
        mSaveSel.Scr->search(MULTI_CHAR('w_eman_t'))->hide();
        mEManualTxtPane = new CPaneMgr(mSaveSel.Scr->search(MULTI_CHAR('f_eman_t')), 0, NULL);
        mSaveSel.Scr->search(MULTI_CHAR('w_exit_t'))->hide();
        mExitTxtPane = new CPaneMgr(mSaveSel.Scr->search(MULTI_CHAR('f_exit_t')), 0, NULL);
    } else {
        mSaveSel.Scr->search(MULTI_CHAR('f_eman_t'))->hide();
        mEManualTxtPane = new CPaneMgr(mSaveSel.Scr->search(MULTI_CHAR('w_eman_t')), 0, NULL);
        mSaveSel.Scr->search(MULTI_CHAR('f_exit_t'))->hide();
        mExitTxtPane = new CPaneMgr(mSaveSel.Scr->search(MULTI_CHAR('w_exit_t')), 0, NULL);
    }

    char text[64];
    fopMsgM_messageGet(text, 0x148);
    ((J2DTextBox*)mEManualTxtPane->getPanePtr())->setFont(mDoExt_getMesgFont());
    ((J2DTextBox*)mEManualTxtPane->getPanePtr())->setString(text);
    fopMsgM_messageGet(text, 0x154);
    ((J2DTextBox*)mExitTxtPane->getPanePtr())->setFont(mDoExt_getMesgFont());
    ((J2DTextBox*)mExitTxtPane->getPanePtr())->setString(text);

    mSaveSel.Scr->search(MULTI_CHAR('GC_btn_n'))->hide();
    mSaveSel.Scr->search(MULTI_CHAR('Wi_btn_n'))->show();

    mpBBtnIcon = new CPaneMgrAlpha(mSaveSel.Scr, MULTI_CHAR('w_n_b'), 2, NULL);
    mpABtnIcon = new CPaneMgrAlpha(mSaveSel.Scr, MULTI_CHAR('w_n_ab_n'), 2, NULL);
    if (dComIfGp_getLanguage() != 0) {
        mpBackTxt = new CPaneMgrAlpha(mSaveSel.Scr, MULTI_CHAR('f_modo'), 2, NULL);
        mpConfirmTxt = new CPaneMgrAlpha(mSaveSel.Scr, MULTI_CHAR('f_kete'), 2, NULL);
    } else {
        mpBackTxt = new CPaneMgrAlpha(mSaveSel.Scr, MULTI_CHAR('w_modo'), 2, NULL);
        mpConfirmTxt = new CPaneMgrAlpha(mSaveSel.Scr, MULTI_CHAR('w_kete'), 2, NULL);
    }

    mpBackTxt->setAlpha(0);
    mpConfirmTxt->setAlpha(0);
    mpBBtnIcon->setAlpha(128);
    mpABtnIcon->setAlpha(128);

    for (int i = 0; i < 2; i++) {
        J2DTextBox* tbox[2];
        if (dComIfGp_getLanguage() != 0) {
            tbox[i] = (J2DTextBox*)mSaveSel.Scr->search(l_tagName00U[i]);
            mSaveSel.Scr->search(l_tagName00[i])->hide();
        } else {
            tbox[i] = (J2DTextBox*)mSaveSel.Scr->search(l_tagName00[i]);
            mSaveSel.Scr->search(l_tagName00U[i])->hide();
        }
        tbox[i]->setFont(mSaveSel.font[0]);

        char message[32];
        fopMsgM_messageGet(message, l_msgNum[i]);
        tbox[i]->setString(message);
    }

    const void* bpk = JKRFileLoader::getGlbResource("zelda_file_select2.bpk", mpArchive);
    mpFileWakuAnm = (J2DAnmColorKey*)J2DAnmLoaderDataBase::load(bpk);
    mpFileWakuAnm->searchUpdateMaterialID(mSaveSel.Scr);
    mFileWakuAnmFrame = 0;

    const void* btk = JKRFileLoader::getGlbResource("zelda_file_select2_02.btk", mpArchive);
    mpFileWakuRotAnm = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(btk);
    mpFileWakuRotAnm->searchUpdateMaterialID(mSaveSel.Scr);
    mFileWakuRotAnmFrame = 0;

    for (int i = 0; i < 5; i++) {
        mpBookWaku[i] = new CPaneMgr(mSaveSel.Scr, l_tagName12[i], 0, NULL);
        mpBookWaku[i]->setAlpha(0);
    }

    for (int i = 0; i < 5; i++) {
        mpSelWakuMoyo[i] = new CPaneMgr(mSaveSel.Scr, l_tagName3[i], 0, NULL);
        mpSelWakuGold[i] = new CPaneMgr(mSaveSel.Scr, l_tagName4[i], 0, NULL);
        mpSelWakuGold2[i] = new CPaneMgr(mSaveSel.Scr, l_tagName5[i], 0, NULL);

        mpSelWakuMoyo[i]->getPanePtr()->setAnimation(mpFileWakuAnm);
        mpSelWakuGold[i]->getPanePtr()->setAnimation(mpFileWakuAnm);
        mpSelWakuGold2[i]->getPanePtr()->setAnimation(mpFileWakuAnm);
        mpSelWakuGold[i]->getPanePtr()->setAnimation(mpFileWakuRotAnm);
        mpSelWakuGold2[i]->getPanePtr()->setAnimation(mpFileWakuRotAnm);
    }

    for (int i = 0; i < 2; i++) {
        mNoYesBase[i] = new CPaneMgr(mSaveSel.Scr, l_tagName9[i], 0, NULL);
        mNoYesGold[i] = new CPaneMgr(mSaveSel.Scr, l_tagName10[i], 0, NULL);
        mNoYesGold2[i] = new CPaneMgr(mSaveSel.Scr, l_tagName11[i], 0, NULL);

        mNoYesBase[i]->getPanePtr()->setAnimation(mpFileWakuAnm);
        mNoYesGold[i]->getPanePtr()->setAnimation(mpFileWakuAnm);
        mNoYesGold2[i]->getPanePtr()->setAnimation(mpFileWakuAnm);
        mNoYesGold[i]->getPanePtr()->setAnimation(mpFileWakuRotAnm);
        mNoYesGold2[i]->getPanePtr()->setAnimation(mpFileWakuRotAnm);
        mNoYesBase[i]->setAlpha(0);
        mNoYesGold[i]->setAlpha(0);
        mNoYesGold2[i]->setAlpha(0);
    }

    field_0x150 = (J2DAnmColorKey*)J2DAnmLoaderDataBase::load(bpk);
    field_0x150->searchUpdateMaterialID(mSaveSel.Scr);

    const void* btk2 = JKRFileLoader::getGlbResource("zelda_file_select2.btk", mpArchive);
    field_0x158 = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(btk2);
    field_0x158->searchUpdateMaterialID(mSaveSel.Scr);

    const void* brk = JKRFileLoader::getGlbResource("zelda_file_select2.brk", mpArchive);
    field_0x160 = (J2DAnmTevRegKey*)J2DAnmLoaderDataBase::load(brk);
    field_0x160->searchUpdateMaterialID(mSaveSel.Scr);

    field_0x154 = 0;
    field_0x15c = 0;
    field_0x164 = 0;

    if (dComIfGp_getLanguage() != 0) {
        mSaveSel.Scr->search(MULTI_CHAR('w_tabi_s'))->hide();
        mSaveSel.Scr->search(MULTI_CHAR('w_tabi_x'))->hide();

        for (int i = 0; i < 10; i++) {
            mSaveSel.Scr->search(l_tagName211[i])->hide();
        }
    } else {
        mSaveSel.Scr->search(MULTI_CHAR('t_for'))->hide();
        mSaveSel.Scr->search(MULTI_CHAR('t_for1'))->hide();
    }

    for (int i = 0; i < 2; i++) {
        mpHeaderTxtPane[i] = new CPaneMgrAlpha(mSaveSel.Scr, dComIfGp_getLanguage() != 0 ? l_tagName21[i] : l_tagName21J[i], 0, NULL);

        J2DTextBox* header = (J2DTextBox*)mpHeaderTxtPane[i]->getPanePtr();
        header->setFont(mSaveSel.font[1]);
        header->setString(0x200, "");
        header->setFontSize(27.0f, 27.0f);
        header->setLineSpace(20.0f);
        header->setCharSpace(dComIfGp_getLanguage() != 0 ? 0.0f : 2.0f);
        mpHeaderTxt[i] = header->getStringPtr();
    }

    mpHeaderTxtPane[0]->setAlpha(255);
    mpHeaderTxtPane[1]->setAlpha(0);

    mSaveSel.Scr->search(MULTI_CHAR('w_tabi_1'))->hide();
    mHeaderTxtPane2 = new CPaneMgrAlpha(mSaveSel.Scr, MULTI_CHAR('t_for2'), 0, NULL);
    J2DTextBox* header2 = (J2DTextBox*)mHeaderTxtPane2->getPanePtr();
    header2->setFont(mSaveSel.font[1]);
    header2->setString(0x40, "");
    header2->setFontSize(27.0f, 27.0f);
    header2->setLineSpace(20.0f);
    header2->setCharSpace(dComIfGp_getLanguage() != 0 ? 0.0f : 2.0f);
    mHeaderTxtPane2->setAlpha(255);
    mHeaderTxtType = 0;

    field_0xb4 = mSaveSel.Scr->search(MULTI_CHAR('w_er_n'));
    if (dComIfGp_getLanguage() != 0) {
        mSaveSel.Scr->search(MULTI_CHAR('w_er_msg'))->hide();
        mSaveSel.Scr->search(MULTI_CHAR('w_er_msR'))->hide();
    } else {
        mSaveSel.Scr->search(MULTI_CHAR('er_for0'))->hide();
        mSaveSel.Scr->search(MULTI_CHAR('er_for1'))->hide();
    }

    for (int i = 0; i < 2; i++) {
        mpErrTxtPane[i] = new CPaneMgrAlpha(mSaveSel.Scr, dComIfGp_getLanguage() != 0 ? l_tagName20[i] : l_tagName20J[i], 0, NULL);

        ((J2DTextBox*)mpErrTxtPane[i]->getPanePtr())->setFont(mSaveSel.font[0]);
        ((J2DTextBox*)mpErrTxtPane[i]->getPanePtr())->setString(0x200, "");
        if (dComIfGp_getLanguage() != 0) {
            ((J2DTextBox*)mpErrTxtPane[i]->getPanePtr())->resize(440.0f, 198.0f);
            ((J2DTextBox*)mpErrTxtPane[i]->getPanePtr())->setFontSize(21.0f, 21.0f);
            ((J2DTextBox*)mpErrTxtPane[i]->getPanePtr())->setLineSpace(21.0f);
            ((J2DTextBox*)mpErrTxtPane[i]->getPanePtr())->setCharSpace(1.0f);
        } else {
            ((J2DTextBox*)mpErrTxtPane[i]->getPanePtr())->setFontSize(21.0f, 21.0f);
            ((J2DTextBox*)mpErrTxtPane[i]->getPanePtr())->setLineSpace(22.0f);
            ((J2DTextBox*)mpErrTxtPane[i]->getPanePtr())->setCharSpace(2.0f);
        }
        mpErrTxt[i] = ((J2DTextBox*)mpErrTxtPane[i]->getPanePtr())->getStringPtr();
        mpErrTxtPane[i]->show();
    }

    mErrTxtType = 0;
    mpErrTxtPane[mErrTxtType]->setAlpha(255);
    mpErrTxtPane[mErrTxtType ^ 1]->setAlpha(0);

    mSelectedFile = dComIfGs_getDataNum();
    mSelIcon = new dSelect_cursor_c(0, 1.0f, NULL);
    mSelIcon->setParam(0.96f, 0.94f, 0.03f, 0.7f, 0.7f);

    Vec pos;
    pos = mpBookWaku[mSelectedFile]->getGlobalVtxCenter(mpBookWaku[mSelectedFile]->getPanePtr(), true, 0);
    mSelIcon->setPos(pos.x, pos.y, mpBookWaku[mSelectedFile]->getPanePtr(), true);
    mSelIcon->setAlphaRate(0.0f);

    J2DPane* pane = mSaveSel.Scr->search(MULTI_CHAR('Nm_02'));
    pane->setAnimation(field_0x40);
    field_0x64 = 0;
    field_0x50 = 1;
    field_0x40->setFrame(field_0x50);
    pane->animationTransform();
    pane->setAnimation((J2DAnmTransform*)NULL);

    mpHeaderTxtPane[0]->getPanePtr()->scale(1.0f, 1.0f);
    mpHeaderTxtPane[1]->getPanePtr()->scale(1.0f, 1.0f);

    for (int i = 0; i < 3; i++) {
        mFileInfo[i] = new dFile_info_c(mpArchive, 1);
        mFileInfo[i]->setBasePane(mSaveSel.Scr->search(l_tagName13[i]));
        mpDataBase[i] = mFileInfo[i]->getDatBase();
        mpNoDataBase[i] = mFileInfo[i]->getNoDatBase();
        mpDataBase[i]->getPanePtr()->scale(1.0f, 1.0f);
        mpNoDataBase[i]->getPanePtr()->scale(1.0f, 1.0f);
    }

    // HD: new
    mAmiiboPane = mSaveSel.Scr->search(MULTI_CHAR('amiibo_n'));
    mAmiiboTitlePane = mSaveSel.Scr->search(MULTI_CHAR('a_title'));
    mReportPane = mSaveSel.Scr->search(MULTI_CHAR('losrpt_n'));
    mpAmiibo = new dFile_amiibo_c(mpArchive);
    mpAmiibo->setBasePane(mAmiiboPane);
    mpReport = new dLos_record_c(mpArchive, 0);
    mpReport->setBasePane(mReportPane);
    mpReport->mpAmiibo = mpAmiibo;
    mpDialog = new dHdDialog_c(2, 4, -77.5f, 433.5f);

    mWarning = new dFile_warning_c(mpArchive, 0);
}


void dMenu_save_c::initialize() {
    displayInit();
}

void dMenu_save_c::displayInit() {
    field_0x1bf = 1;
    field_0x1c0 = 0;
    field_0x64 = 0;
    field_0xd2 = 0;
    field_0x9c = 0;
    field_0x17a = 0;
    field_0x19c = 0;
    field_0x19d = 0;
    field_0x1a8 = 0;
    field_0x1a9 = 0;
    mMenuProc = PROC_SAVE_WAIT;
    mSaveStatus = 1;
    mEndStatus = 2;
}

bool dMenu_save_c::_open() {
    if (!mpMount->sync()) {
        return false;
    }

    if (mpArchive == NULL) {
        mpArchive = mpMount->getArchive();
        screenSet();
        screenSetGuide();

        if (mUseType == TYPE_ENDING || mUseType == TYPE_DEFAULT) {
            mDisplayMenu = true;
            field_0x1bf = 0;
        }

        mpMount->destroy();
        mpMount = NULL;
    }

    mYesNoCursor = CURSOR_NO;
    field_0x2190 = 1;
    ketteiTxtDispAnmInit(0);
    modoruTxtDispAnmInit(0);

    // HD: every use has its own first window
    switch (mUseType) {
    case TYPE_DEFAULT:
    case TYPE_ENDING:
        mMenuProc = PROC_MEMCARD_CHECK;
        break;
    case TYPE_RETRY: {
        mDisplayMenu = true;
        mYesNoPrevCursor = 1;
        mYesNoCursor = CURSOR_NO;
        mSaveSel.Scr->search(MULTI_CHAR('w_mg_n'))->hide();
        mSaveSel.Scr->search(MULTI_CHAR('w_dmbas0'))->hide();
        mSaveSel.Scr->search(MULTI_CHAR('w_dmhibi'))->hide();
        mSaveSel.Scr->search(MULTI_CHAR('wmenu_n'))->translate(-511.0f, 355.0f);

        char message[64];
        fopMsgM_messageGet(message, 0x154);
        ((J2DTextBox*)mpNoYesTxt[1]->getPanePtr())->setString(message);
        fopMsgM_messageGet(message, 0x155);
        ((J2DTextBox*)mpNoYesTxt[0]->getPanePtr())->setString(message);
        ketteiTxtDispAnmInit(1);
        yesnoMenuMoveAnmInitSet(2089, 2099, 1);
        mMenuProc = PROC_RETRY_QUESTION0;
        break;
    }
    case TYPE_WHITE_EVENT:
    case TYPE_BLACK_EVENT:
        mDisplayMenu = true;
        mYesNoPrevCursor = 0;
        mYesNoCursor = CURSOR_YES;
        questionTxtSet(0x3CE);  // "Do you want to save?"
        mSaveSel.Scr->search(MULTI_CHAR('w_mg_n'))->hide();
        questionMoveAnmInitSet(3000, 3010);
        yesnoMenuMoveAnmInitSet(2109, 2119, 1);
        mMenuProc = PROC_SAVE_QUESTION0;
        break;
    case TYPE_AMIIBO: {
        mDisplayMenu = true;
        mYesNoPrevCursor = 0;
        mYesNoCursor = CURSOR_YES;
        headerTxtSet(0x19D);

        char message[64];
        fopMsgM_messageGet(message, 0x19E);
        ((J2DTextBox*)mpNoYesTxt[1]->getPanePtr())->setString(message);
        fopMsgM_messageGet(message, 0x19F);
        ((J2DTextBox*)mpNoYesTxt[0]->getPanePtr())->setString(message);
        mAmiiboPane->hide();
        mpAmiibo->field_0x0 = 0;
        mAmiiboTimer = 50;
        field_hd_0x106c = (int)mSaveSel.Scr->search(MULTI_CHAR('w_mg_n'))->getTranslateY();

        if (getFigureData()->mLife > 0) {
            mAmiiboTitlePane->hide();
        } else {
            amiiboMoveAnmInitSet(4000, 4010);
            mSaveSel.Scr->search(MULTI_CHAR('w_mg_n'))->hide();
            mAmiiboTitlePane->scale(0.0f, 0.0f);
            mIsPopHeader = 1;
        }
        mMenuProc = PROC_AMIIBO_OPEN;
        break;
    }
    case TYPE_REPORT:
        mDisplayMenu = true;
        mYesNoPrevCursor = 0;
        mYesNoCursor = CURSOR_YES;
        headerTxtSet(0x4EA);
        acceptTxtSet(0x425);
        backTxtSet(0);
        amiiboMoveAnmInitSet(4020, 4030);
        reportMoveAnmInitSet(4020, 4030);
        mpAmiibo->setNum(getFigureData(), 1);
        mpReport->init();
        mMenuProc = PROC_REPORT_OPEN;
        break;
    }

    mSaveStatus = 2;

    if (dMeter2Info_getMiniGameItemSetFlag() != 0) {
        dMeter2Info_resetMiniGameItem(true);
    }

    return true;
}

int dMenu_save_c::_close() {
    mMenuProc = PROC_SAVE_WAIT;
    mSaveStatus = 0;
    return 1;
}

void dMenu_save_c::_delete() {
    delete stick;

    if (mSaveSel.mMsgString != NULL) {
        delete mSaveSel.mMsgString;
    }

    if (mSaveSel.Scr != NULL) {
        delete mSaveSel.Scr;
    }

    for (int i = 0; i < 5; i++) {
        if (mpSelWakuMoyo[i] != NULL) {
            delete mpSelWakuMoyo[i];
        }

        if (mpSelWakuGold[i] != NULL) {
            delete mpSelWakuGold[i];
        }

        if (mpSelWakuGold2[i] != NULL) {
            delete mpSelWakuGold2[i];
        }

        if (mpBookWaku[i] != NULL) {
            delete mpBookWaku[i];
        }

        if (mpSelData[i] != NULL) {
            delete mpSelData[i];
        }
    }

    for (int i = 0; i < 3; i++) {
        if (mFileInfo[i] != NULL) {
            delete mFileInfo[i];
        }
    }

    if (mpAmiibo != NULL) {
        delete mpAmiibo;
    }

    if (mpReport != NULL) {
        delete mpReport;
    }

    if (mpSelectMoveBase != NULL) {
        delete mpSelectMoveBase;
    }

    if (mpDialog != NULL) {
        delete mpDialog;
    }

    for (int i = 0; i < 2; i++) {
        if (mpNoYes[i] != NULL) {
            delete mpNoYes[i];
        }

        if (mNoYesBase[i] != NULL) {
            delete mNoYesBase[i];
        }

        if (mNoYesGold[i] != NULL) {
            delete mNoYesGold[i];
        }

        if (mNoYesGold2[i] != NULL) {
            delete mNoYesGold2[i];
        }

        if (mpHeaderTxtPane[i] != NULL) {
            delete mpHeaderTxtPane[i];
        }

        if (mpErrTxtPane[i] != NULL) {
            delete mpErrTxtPane[i];
        }

        if (mpNoYesTxt[i] != NULL) {
            delete mpNoYesTxt[i];
        }
    }

    if (mHeaderTxtPane2 != NULL) {
        delete mHeaderTxtPane2;
    }

    if (field_0x40 != NULL) {
        delete field_0x40;
    }

    if (field_0x44 != NULL) {
        delete field_0x44;
    }

    if (field_hd_0x58 != NULL) {
        delete field_hd_0x58;
    }

    if (field_0x48 != NULL) {
        delete field_0x48;
    }

    if (mQuestionBck != NULL) {
        delete mQuestionBck;
    }

    if (mAmiiboBck != NULL) {
        delete mAmiiboBck;
    }

    if (mReportBck != NULL) {
        delete mReportBck;
    }

    if (mpFileWakuAnm != NULL) {
        delete mpFileWakuAnm;
    }

    if (mpFileWakuRotAnm != NULL) {
        delete mpFileWakuRotAnm;
    }

    if (field_0x150 != NULL) {
        delete field_0x150;
    }

    if (field_0x158 != NULL) {
        delete field_0x158;
    }

    if (field_0x160 != NULL) {
        delete field_0x160;
    }

    if (field_0x4c != NULL) {
        delete field_0x4c;
    }

    if (mpBBtnIcon != NULL) {
        delete mpBBtnIcon;
    }

    if (mpABtnIcon != NULL) {
        delete mpABtnIcon;
    }

    if (mpBackTxt != NULL) {
        delete mpBackTxt;
    }

    if (mpConfirmTxt != NULL) {
        delete mpConfirmTxt;
    }

    if (mSelIcon != NULL) {
        delete mSelIcon;
    }

    if (mWarning != NULL) {
        delete mWarning;
    }

    if (mGuideAbtnPane != NULL) {
        delete mGuideAbtnPane;
    }

    if (mGuideAtxtPane != NULL) {
        delete mGuideAtxtPane;
    }

    if (mGuideBbtnPane != NULL) {
        delete mGuideBbtnPane;
    }

    if (mGuideBtxtPane != NULL) {
        delete mGuideBtxtPane;
    }

    if (mEManualTxtPane != NULL) {
        delete mEManualTxtPane;
    }

    if (mExitTxtPane != NULL) {
        delete mExitTxtPane;
    }

    if (l_obj != NULL) {
        dCsr_mng_c::releaseObj(l_obj);
        delete l_obj;
        l_obj = NULL;
    }

    if (l_csr != NULL) {
        dCsr_mng_c::releaseCsr(l_csr);
        delete l_csr;
        l_csr = NULL;
    }

    if (l_baseCsr != NULL) {
        delete l_baseCsr;
    }
    l_baseCsr = NULL;

    mDoExt_removeMesgFont();
    mDoExt_removeSubFont();

    if (mpArchive != NULL) {
        mpArchive->removeResourceAll();
        mpArchive->unmount();
    }
}

typedef void (dMenu_save_c::*menuProcFunc)();
menuProcFunc MenuSaveProc[82] = {
    &dMenu_save_c::saveQuestion0,
    &dMenu_save_c::saveQuestion,
    &dMenu_save_c::saveQuestion2,
    &dMenu_save_c::saveQuestion21,
    &dMenu_save_c::saveQuestion3,
    &dMenu_save_c::saveQuestion4,
    &dMenu_save_c::saveGuideOpen,
    &dMenu_save_c::saveGuideFade,
    &dMenu_save_c::saveGuide,
    &dMenu_save_c::memCardCheck,
    &dMenu_save_c::backSaveQuestion,
    &dMenu_save_c::backSaveQuestion2,
    &dMenu_save_c::memCardErrMsgWaitKey,
    &dMenu_save_c::IPLSelectDisp1,
    &dMenu_save_c::IPLSelectDisp2,
    &dMenu_save_c::memCardErrGoIPLSel,
    &dMenu_save_c::IPLSelect2Disp,
    &dMenu_save_c::memCardErrGoIPLSel2,
    &dMenu_save_c::memCardErrGotoIPL,
    &dMenu_save_c::makeGameFileSelDisp,
    &dMenu_save_c::memCardMakeGameFileSel,
    &dMenu_save_c::makeGameFileDisp,
    &dMenu_save_c::memCardMakeGameFile,
    &dMenu_save_c::memCardMakeGameFileWait,
    &dMenu_save_c::memCardCommandEnd,
    &dMenu_save_c::memCardCommandEnd2,
    &dMenu_save_c::memCardDataLoadWait,
    &dMenu_save_c::memCardDataSaveWait,
    &dMenu_save_c::memCardDataSaveWait2,
    &dMenu_save_c::gameContinueDisp,
    &dMenu_save_c::gameContinue,
    &dMenu_save_c::gameContinue2,
    &dMenu_save_c::gameContinue3,
    &dMenu_save_c::overwriteDisp,
    &dMenu_save_c::overwriteSelect,
    &dMenu_save_c::quitDisp,
    &dMenu_save_c::saveEnd,
    &dMenu_save_c::endingNoSave,
    &dMenu_save_c::endingNoSave2,
    &dMenu_save_c::endingDataCheck,
    &dMenu_save_c::saveWait,
    &dMenu_save_c::manualOpen,
    &dMenu_save_c::messageChange,
    &dMenu_save_c::retryQuestion0,
    &dMenu_save_c::retryQuestion1,
    &dMenu_save_c::retryQuestion2,
    &dMenu_save_c::openSaveSelect,
    &dMenu_save_c::openSaveSelect2,
    &dMenu_save_c::openSaveSelect3,
    &dMenu_save_c::saveSelect,
    &dMenu_save_c::saveSelectMoveAnime,
    &dMenu_save_c::selectDataOpenMove,
    &dMenu_save_c::saveYesNoSelect,
    &dMenu_save_c::yesNoCursorMoveAnm,
    &dMenu_save_c::saveYesNoCancelMove,
    &dMenu_save_c::saveMoveDisp,
    &dMenu_save_c::saveMoveDisp2,
    &dMenu_save_c::msgWindowInitOpen,
    &dMenu_save_c::msgWindowOpen,
    &dMenu_save_c::msgWindowClose,
    &dMenu_save_c::errYesNoCursorMoveAnm,
    &dMenu_save_c::amiiboOpen,
    &dMenu_save_c::amiiboSelect,
    &dMenu_save_c::amiiboLoad,
    &dMenu_save_c::amiiboClose,
    &dMenu_save_c::reportOpen,
    &dMenu_save_c::reportWait,
    &dMenu_save_c::reportSelect,
    &dMenu_save_c::reportCursorShow,
    &dMenu_save_c::reportQuestion,
    &dMenu_save_c::reportCancel,
    &dMenu_save_c::reportSend,
    &dMenu_save_c::reportWaitNone,
    &dMenu_save_c::reportCursorShow2,
    &dMenu_save_c::reportQuestion2,
    &dMenu_save_c::reportAccept,
    &dMenu_save_c::nandStateCheck,
    &dMenu_save_c::dataInitSel,
    &dMenu_save_c::dataInitDisp,
    &dMenu_save_c::dataInitWait,
    &dMenu_save_c::dataInitEnd,
    &dMenu_save_c::dataError,
};

void dMenu_save_c::_move() {
    if (!mDoRst::isReset() || field_0x21a0 != 0) {
        if (mpDialog != NULL) {
            mpDialog->move(mMenuProc == PROC_REPORT_WAIT_NONE);
        }

        // HD: the menu waits for the window of the system
        if (!mpDialog->isActive()) {
            (this->*MenuSaveProc[mMenuProc])();
        }
        saveSelAnm();

        if (l_obj != NULL) {
            l_obj->m_is_calc = 0;
            l_obj->calc();
        }

        if (mWarning != NULL) {
            mWarning->_move();
        }

        if (mMenuSaveExplain.mpScrn != NULL) {
            mMenuSaveExplain.mpScrn->animation();
        }
    }
}

void dMenu_save_c::saveSelAnm() {
    if (mDisplayMenu) {
        selFileWakuAnm();
        bookIconAnm();
        mSaveSel.Scr->animation();
    }
}

void dMenu_save_c::selFileWakuAnm() {
    mFileWakuAnmFrame += 2;
    if (mFileWakuAnmFrame >= mpFileWakuAnm->getFrameMax()) {
        mFileWakuAnmFrame -= mpFileWakuAnm->getFrameMax();
    }
    mpFileWakuAnm->setFrame(mFileWakuAnmFrame);

    mFileWakuRotAnmFrame += 2;
    if (mFileWakuRotAnmFrame >= mpFileWakuRotAnm->getFrameMax()) {
        mFileWakuRotAnmFrame -= mpFileWakuRotAnm->getFrameMax();
    }
    mpFileWakuRotAnm->setFrame(mFileWakuRotAnmFrame);
}

void dMenu_save_c::bookIconAnm() {
    field_0x154 += 2;
    if (field_0x154 >= field_0x150->getFrameMax()) {
        field_0x154 -= field_0x150->getFrameMax();
    }
    field_0x150->setFrame(field_0x154);

    field_0x15c += 2;
    if (field_0x15c >= field_0x158->getFrameMax()) {
        field_0x15c -= field_0x158->getFrameMax();
    }
    field_0x158->setFrame(field_0x15c);

    field_0x164 += 2;
    if (field_0x164 >= field_0x160->getFrameMax()) {
        field_0x164 -= field_0x160->getFrameMax();
    }
    field_0x160->setFrame(field_0x164);
}

void dMenu_save_c::saveQuestion() {
    if (errYesNoSelect(1, 0)) {
        if (mYesNoCursor == CURSOR_YES) {
            field_0x1c0 = 1;

            J2DPane* pane = mSaveSel.Scr->search(MULTI_CHAR('Nm_02'));
            pane->setAnimation(field_0x40);

            field_0xd2 = 0;
            field_0x9c = 0;
            field_0x17a = 0;

            strcpy(mpHeaderTxt[mHeaderTxtType], "");
            strcpy(mpHeaderTxt[mHeaderTxtType ^ 1], "");
            field_0x64 = 0;
            field_0x50 = 1;
            field_0x40->setFrame(field_0x50);
            pane->animationTransform();
            pane->setAnimation((J2DAnmTransform*)NULL);
            mpHeaderTxtPane[0]->getPanePtr()->scale(1.0f, 1.0f);
            mpHeaderTxtPane[1]->getPanePtr()->scale(1.0f, 1.0f);
            questionMoveAnmInitSet(3010, 3000);
            yesnoMenuMoveAnmInitSet(2099, 2089, 1);
            mMenuProc = PROC_SAVE_QUESTION2;
        } else {
            ketteiTxtDispAnmInit(0);
            modoruTxtDispAnmInit(0);

            switch (mUseType) {
            case TYPE_WHITE_EVENT:
                mEndStatus = 1;
                mSaveStatus = 3;
                mMenuProc = PROC_SAVE_WAIT;
                break;
            case TYPE_BLACK_EVENT:
                field_0x2190 = 0;
                questionTxtSet(0x4E4);  // To save your progress, press START then choose Save
                yesnoMenuMoveAnmInitSet(2099, 2089, 0);
                mMenuProc = PROC_SAVE_GUIDE_OPEN;
                break;
            }
        }
    }
}

void dMenu_save_c::saveQuestion2() {
    bool yesnoAnmComplete = yesnoMenuMoveAnm();
    bool questionAnmComplete = questionMoveAnm();

    if (yesnoAnmComplete == true && questionAnmComplete == true) {
        mSaveSel.Scr->search(MULTI_CHAR('w_mg_n'))->show();
        mMenuProc = PROC_MEMCARD_CHECK;
    }
}

void dMenu_save_c::saveQuestion21() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
        return;
    }

    mMenuProc = PROC_SAVE_QUESTION3;
}

void dMenu_save_c::saveQuestion3() {
    mDisplayMenu = true;
    mWaitTimer = g_msHIO.mFadeOutTimer;
    mDoGph_gInf_c::startFadeIn(mWaitTimer);
    field_0x21a0 = 0;
    mMenuProc = PROC_SAVE_QUESTION4;
}

void dMenu_save_c::saveQuestion4() {
    if (mDoRst::isReset()) {
        return;
    }

    if (mWaitTimer != 0) {
        mWaitTimer--;
        return;
    }

    field_0x1bf = 0;
    mMenuProc = PROC_MEMCARD_CHECK;
}

void dMenu_save_c::saveGuide() {
    stick->checkTrigger();

    if (dMw_A_TRIGGER()) {
        mEndStatus = 1;
        mSaveStatus = 3;
        mMenuProc = PROC_SAVE_WAIT;
    }
}

void dMenu_save_c::memCardCheck() {
    g_mDoMemCd_control.chekNANDFile();
    mMenuProc = PROC_NAND_STATE_CHECK;
}

void dMenu_save_c::memCardErrMsgWaitKey() {
    if (cAPICPad_ANY_BUTTON(PAD_1) && dMeter2Info_getMsgKeyWaitTimer() == 0) {
        if (mErrProc == PROC_CLOSE) {
            closeSelect();
        } else {
            if (mpErrFunc != NULL) {
                (this->*mpErrFunc)();
            }
            mMenuProc = mErrProc;
        }
    }
}

void dMenu_save_c::backSaveQuestionInitSet() {
    field_0x2190 = 1;
    mYesNoCursor = CURSOR_YES;
    questionTxtSet(0x3CE);  // Do you want to save?
    selectDataBaseMoveAnmInitSet(33, 1);
}

void dMenu_save_c::backSaveQuestion() {
    if (selectDataBaseMoveAnm() == true) {
        mSaveSel.Scr->search(MULTI_CHAR('w_mg_n'))->hide();
        questionMoveAnmInitSet(3000, 3010);
        yesnoMenuMoveAnmInitSet(2109, 2119, 1);
        mMenuProc = PROC_SAVE_QUESTION0;
    }
}

void dMenu_save_c::backSaveQuestion2() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
        return;
    }

    if (mUseType == TYPE_BLACK_EVENT && field_0x21a2 == 1) {
        field_0x2190 = 0;
        mYesNoCursor = CURSOR_YES;
        msgTxtSet(0x4E4, true);  // To save your progress, press START then choose Save
    } else {
        backSaveQuestionInitSet();
    }

    mDoGph_gInf_c::startFadeIn(1);
    field_0x21a0 = 0;
    field_0x1c0 = 0;
    field_0x1bf = 1;
    mDisplayMenu = false;

    if (mUseType == TYPE_BLACK_EVENT && field_0x21a2 == 1) {
        mMenuProc = PROC_SAVE_GUIDE_OPEN;
    } else {
        mMenuProc = PROC_SAVE_QUESTION0;
    }
}

void dMenu_save_c::closeSelect() {
    mDoAud_seStart(Z2SE_SY_MENU_BACK, NULL, 0, 0);
    mSelIcon->setAlphaRate(0.0f);

    // HD: also hides the frames of the books
    if (mPrevSelFile != 0xFF) {
        mpBookWaku[mPrevSelFile]->alphaAnime(1, mpBookWaku[mPrevSelFile]->getAlpha(), 0, 1);
    }

    if (mLastSelFile != 0xFF) {
        mpBookWaku[mLastSelFile]->alphaAnime(1, mpBookWaku[mLastSelFile]->getAlpha(), 0, 1);
    }

    if (mSelectedFile != 0xFF) {
        mpBookWaku[mSelectedFile]->alphaAnime(1, mpBookWaku[mSelectedFile]->getAlpha(), 0, 1);
    }

    if (mUseType != TYPE_WHITE_EVENT && mUseType != TYPE_BLACK_EVENT) {
        mEndStatus = 1;
        mSaveStatus = 3;
        if (dMeter2Info_getMiniGameItemSetFlag() != 0) {
            dMeter2Info_setMiniGameItem(dMeter2Info_getMiniGameItemSetFlag());
        }
        mMenuProc = PROC_SAVE_WAIT;
    } else {
        backSaveQuestionInitSet();
        field_0x21a2 = 0;
        mMenuProc = PROC_BACK_SAVE_QUESTION;
    }
}

void dMenu_save_c::closeSelect2() {
    mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
    mSelIcon->setAlphaRate(0.0f);
    mWaitTimer = g_msHIO.mFadeOutTimer;
    mDoGph_gInf_c::startFadeOut(mWaitTimer);
    field_0x21a0 = 1;
    field_0x21a2 = 1;
    mMenuProc = PROC_SAVE_GUIDE_FADE;
}

void dMenu_save_c::iplSelInitSet() {
    errorTxtSet(0xF0D);  // Would you like to manage the saved data?
    mYesNoCursor = CURSOR_NO;
    mTouchNum = 0;
    ketteiTxtDispAnmInit(1);
    yesnoMenuMoveAnmInitSet(2999, 3009, 0);
}

void dMenu_save_c::IPLSelectDisp1() {
    if (errorTxtChangeAnm() == true) {
        mpErrFunc = &dMenu_save_c::iplSelInitSet;
        mErrProc = PROC_IPL_SELECT_DISP2;
        mMenuProc = PROC_MEMCARD_ERRMSG_WAIT_KEY;
    }
}

void dMenu_save_c::IPLSelectDisp2() {
    bool txtAnmComplete = errorTxtChangeAnm();
    bool moveAnmComplete = yesnoMenuMoveAnm();
    bool ketteiAnmComplete = ketteiTxtDispAnm();

    if (txtAnmComplete == true && moveAnmComplete == true && ketteiAnmComplete == true) {
        yesnoCursorShow();
        mMenuProc = PROC_MEMCARD_ERR_GO_IPL_SEL;
    }
}

void dMenu_save_c::memCardErrGoIPLSel() {
    if (errYesNoSelect(1, 0)) {
        if (mYesNoCursor != CURSOR_NO) {
            errorTxtSet(0xF10);  // The current game data will not be saved
            mYesNoPrevCursor = mYesNoCursor;
            mYesNoCursor = CURSOR_NO;
            yesnoSelectAnmSet(1);
            mMenuProc = PROC_IPL_SELECT2_DISP;
        } else {
            closeSelect();
        }
    }
}

void dMenu_save_c::IPLSelect2Disp() {
    bool txtAnmComplete = errorTxtChangeAnm();
    bool moveAnmComplete = yesnoSelectMoveAnm(1);
    bool wakuAnmComplete = yesnoWakuAlpahAnm(mYesNoPrevCursor);

    if (txtAnmComplete == true && moveAnmComplete == true && wakuAnmComplete == true) {
        yesnoCursorShow();
        mMenuProc = PROC_MEMCARD_ERR_GO_IPL_SEL2;
    }
}

void dMenu_save_c::memCardErrGoIPLSel2() {
    if (errYesNoSelect(1, 0)) {
        if (mYesNoCursor != CURSOR_NO) {
            mWaitTimer = g_msHIO.mFadeOutTimer;
            mDoGph_gInf_c::startFadeOut(mWaitTimer);
            field_0x21a0 = 1;
            mMenuProc = PROC_MEMCARD_ERR_GOTO_IPL;
        } else {
            closeSelect();
        }
    }
}

void dMenu_save_c::memCardErrGotoIPL() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
        return;
    }

    field_0x21a1 = 1;
    mDoGph_gInf_c::startFadeIn(0);
    field_0x21a0 = 0;
    mDoRst::onReturnToMenu();
}

void dMenu_save_c::gameFileMakeSelInitSet() {
    errorTxtSet(0xEE8);  // Create a save file?
    ketteiTxtDispAnmInit(1);
    mYesNoCursor = CURSOR_NO;
    yesnoMenuMoveAnmInitSet(2999, 3009, 0);
}

void dMenu_save_c::makeGameFileSelDisp() {
    bool txtChangeAnm = errorTxtChangeAnm();
    bool moveAnm = yesnoMenuMoveAnm();
    bool ketteiDispAnm = ketteiTxtDispAnm();

    if (txtChangeAnm == true && moveAnm == true && ketteiDispAnm == true) {
        yesnoCursorShow();
        mMenuProc = PROC_MEMCARD_MAKE_GAME_FILE_SEL;
    }
}

void dMenu_save_c::memCardMakeGameFileSel() {
    if (errYesNoSelect(1, 0)) {
        if (mYesNoCursor != CURSOR_NO) {
            field_0x1bf = 1;
            errorTxtSet(0xEEC);  // Creating a file...
            ketteiTxtDispAnmInit(0);
            field_0x9e = 0;
            yesnoMenuMoveAnmInitSet(3009, 2999, 0);
            mMenuProc = PROC_MAKE_GAME_FILE_DISP;
        } else {
            closeSelect();
        }
    }
}

void dMenu_save_c::makeGameFileDisp() {
    bool txtChangeAnm = errorTxtChangeAnm();
    bool moveAnm = yesnoMenuMoveAnm();
    bool ketteiDispAnm = ketteiTxtDispAnm();

    if (txtChangeAnm == true && moveAnm == true && ketteiDispAnm == true) {
        mWaitTimer = g_msHIO.mCardWaitFrames;
        setInitSaveData();
        dataSave();
        mMenuProc = PROC_MEMCARD_MAKE_GAME_FILE;
    }
}

void dMenu_save_c::memCardMakeGameFile() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
    }

    mCmdState = g_mDoMemCd_control.SaveSyncNAND();

    if (mCmdState != 0) {
        mMenuProc = PROC_MEMCARD_MAKE_GAME_FILE_WAIT;
    }
}

void dMenu_save_c::memCardMakeGameFileWait() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
        return;
    }

    if (mCmdState == 2) {
        errorTxtSet(0x3C6);  // An error might have occurred when creating a save file.
        mMenuProc = PROC_MEMCARD_COMMAND_END;
    } else if (mCmdState == 1) {
        dComIfGs_setNewFile(dComIfGs_getNewFile() | 1);
        errorTxtSet(0x3C7);  // A save file has been created.
        mMenuProc = PROC_MEMCARD_COMMAND_END;
    }
}

void dMenu_save_c::memCardCommandEnd() {
    if (errorTxtChangeAnm() == true) {
        mpErrFunc = NULL;
        mErrProc = PROC_NAND_STATE_CHECK;
        mMenuProc = PROC_MEMCARD_ERRMSG_WAIT_KEY;
        field_0x1bf = 0;
    }
}

void dMenu_save_c::memCardCommandEnd2() {
    bool headerTxtChanged = headerTxtChangeAnm();
    bool ketteiDispAnm = ketteiTxtDispAnm();
    bool modoruDispAnm = modoruTxtDispAnm();
    u32 check = mWarning->getStatus();

    if (headerTxtChanged == true && ketteiDispAnm == true && modoruDispAnm == true && check == 1) {
        mpErrFunc = NULL;
        mErrProc = PROC_NAND_STATE_CHECK;
        mMenuProc = PROC_MEMCARD_ERRMSG_WAIT_KEY;
        field_0x1bf = 0;
    }
}

void dMenu_save_c::memCardDataLoadWait() {
    int slot;
    int cardState = g_mDoMemCd_control.LoadSync(&slot, mSaveBuffer, sizeof(mSaveBuffer));

    if (cardState != 0) {
        if (cardState == 2) {
            field_0x1c0 = 0;
        }

        // HD: one slot after the other
        setSaveData(slot);
        if (slot < 2) {
            g_mDoMemCd_control.load(slot + 1, FALSE);
            mMenuProc = PROC_MEMCARD_DATA_LOAD_WAIT;
        } else {
            saveSelectOpenInit();
        }
    }
}

void dMenu_save_c::dataWrite() {
    int stageNo = dStage_stagInfo_GetSaveTbl(dComIfGp_getStageStagInfo());

    dComIfGs_putSave(stageNo);
    dComIfGs_setMemoryToCard(mSaveBuffer, 0);
    mDoMemCdRWm_SetCheckSumGameData(mSaveBuffer);
    dataSave();
}

void dMenu_save_c::memCardDataSaveWait() {
    mDoAud_seStartLevel(Z2SE_SY_FILE_SAVE_LEVEL, NULL, 0, 0);

    if (mWaitTimer != 0) {
        mWaitTimer--;
    }

    mCmdState = g_mDoMemCd_control.SaveSyncNAND();
    if (mCmdState != 0) {
        mMenuProc = PROC_MEMCARD_DATA_SAVE_WAIT2;
    }
}

void dMenu_save_c::memCardDataSaveWait2() {
    if (mWaitTimer != 0) {
        mDoAud_seStartLevel(Z2SE_SY_FILE_SAVE_LEVEL, NULL, 0, 0);
        mWaitTimer--;
        return;
    }

    if (mCmdState == 1) {
        mDoAud_seStart(Z2SE_SY_FILE_SAVE_OK, NULL, 0, 0);
        dComIfGs_setDataNum(mSelectedFile);

        if (mUseType == TYPE_WHITE_EVENT || mUseType == TYPE_BLACK_EVENT || mUseType == TYPE_AMIIBO) {
            headerTxtSet(0x530);  // Saved.
            mWarning->closeInit();
            ketteiTxtDispAnmInit(1);
            mMenuProc = PROC_SAVE_END;
            field_hd_0x106a = 100;
        } else {
            headerTxtSet(0x3CA);  // Saved. Continue Playing?
            mWarning->closeInit();
            mYesNoCursor = CURSOR_YES;
            yesnoMenuMoveAnmInitSet(2259, 2249, 1);
            ketteiTxtDispAnmInit(1);
            mMenuProc = PROC_GAME_CONTINUE_DISP;
        }
        setSaveData(mSelectedFile);
    } else if (mCmdState == 2) {
        mDoAud_seStart(Z2SE_SY_FILE_ERROR, NULL, 0, 0);
        headerTxtSet(0x3CD);  // An error might have occurred when saving.
        mWarning->closeInit();
        ketteiTxtDispAnmInit(1);
        modoruTxtDispAnmInit(1);
        mMenuProc = PROC_MEMCARD_COMMAND_END2;
    }
}

void dMenu_save_c::gameContinueDisp() {
    bool headerTxtChanged = headerTxtChangeAnm();
    bool moveAnm = yesnoMenuMoveAnm();
    bool ketteiDispAnm = ketteiTxtDispAnm();
    u32 check = mWarning->getStatus();

    if (headerTxtChanged == true && moveAnm == true && ketteiDispAnm == true && check == 1) {
        yesnoCursorShow();
        mMenuProc = PROC_GAME_CONTINUE;
    }
}

void dMenu_save_c::gameContinue() {
    if (errYesNoSelect(0, 1)) {
        if (mYesNoCursor == CURSOR_YES) {
            mDoAud_seStart(Z2SE_SY_CONTINUE_OK, NULL, 0, 0);

            switch (mUseType) {
            case TYPE_WHITE_EVENT:
                break;
            case TYPE_DEFAULT:
            case TYPE_ENDING:
            case TYPE_RETRY:
            case TYPE_BLACK_EVENT:
                mEndStatus = 1;
                if (dMeter2Info_getMiniGameItemSetFlag()) {
                    dMeter2Info_setMiniGameItem(dMeter2Info_getMiniGameItemSetFlag());
                }
                break;
            }
            mSelIcon->setAlphaRate(0.0f);
            mSaveStatus = 4;

            if (mUseType == TYPE_BLACK_EVENT) {
                closeSelect2();
            } else {
                mMenuProc = PROC_SAVE_WAIT;
            }
            return;
        }

        mDoAud_seStart(Z2SE_QUIT_GAME, NULL, 0, 0);

        if (mUseType == TYPE_RETRY || mUseType == TYPE_WHITE_EVENT) {
            mWaitTimer = 15;
            mMenuProc = PROC_GAME_CONTINUE3;
            return;
        }

        if (mUseType == TYPE_BLACK_EVENT) {
            mSaveStatus = 4;
            closeSelect2();
            return;
        }

        mWaitTimer = 30;
        mMenuProc = PROC_GAME_CONTINUE2;
    }
}

void dMenu_save_c::gameContinue2() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
        return;
    }

    mDoRst::onReset();
}

void dMenu_save_c::gameContinue3() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
        return;
    }

    mMenuProc = PROC_SAVE_WAIT;
    mSaveStatus = 3;
    mEndStatus = 0;
}

void dMenu_save_c::saveEnd() {
    bool headerTxtChanged = headerTxtChangeAnm();
    bool ketteiDispAnm = ketteiTxtDispAnm();
    u32 check = mWarning->getStatus();

    if (headerTxtChanged == true && ketteiDispAnm == true && check != 0) {
        if (mUseType == TYPE_BLACK_EVENT) {
            closeSelect2();
        } else if (mUseType == TYPE_AMIIBO) {
            mEndStatus = 2;
            restartInit();
            mSaveStatus = 3;
            mMenuProc = PROC_SAVE_WAIT;
            dMenu_save_setReturnPlace();
        } else {
            mEndStatus = 1;
            restartInit();
            mSaveStatus = 3;
            mMenuProc = PROC_SAVE_WAIT;
        }
    }
}

void dMenu_save_c::endingNoSave() {
    if (YesNoSelect()) {
        if (mYesNoCursor != CURSOR_NO) {
            mEndStatus = 0;
            mMenuProc = PROC_SAVE_WAIT;
            mSaveStatus = 3;
        } else {
            field_0x2190 = 1;
            mYesNoCursor = CURSOR_YES;
            msgTxtSet(0x3CF, false);  // Do you want to continue playing?
            mMenuProc = PROC_ENDING_NO_SAVE2;
        }
    }
}

void dMenu_save_c::endingNoSave2() {
    mYesNoCursor = CURSOR_NO;
    mMenuProc = PROC_SAVE_QUESTION0;
}

void dMenu_save_c::endingDataCheck() {
    mMenuProc = PROC_SAVE_WAIT;
    mSaveStatus = 3;
}

void dMenu_save_c::retryQuestion0() {
    if (Z2GetAudioMgr()->checkBgmIDPlaying(Z2BGM_GAME_OVER) != true) {
        if (yesnoMenuMoveAnm() == true) {
            yesnoCursorShow();
            mMenuProc = PROC_RETRY_QUESTION1;
        }
    }
}

void dMenu_save_c::retryQuestion1() {
    if (errYesNoSelect(0, 1)) {
        if (mYesNoCursor == CURSOR_NO) {
            mEndStatus = 1;
            restartInit();
            mSaveStatus = 3;
            mMenuProc = PROC_SAVE_WAIT;
        } else {
            mWaitTimer = 15;
            mMenuProc = PROC_GAME_CONTINUE3;
        }
    }
}

void dMenu_save_c::retryQuestion2() {
    if (errYesNoSelect(0, 1)) {
        if (mYesNoCursor == CURSOR_YES) {
            mWaitTimer = 15;
            mMenuProc = PROC_GAME_CONTINUE3;
        } else {
            field_0x2190 = 1;
            mYesNoCursor = CURSOR_YES;
            msgTxtSet(0x4BC, false);  // Retry?
            mYesNoCursor = CURSOR_YES;
            mYesNoPrevCursor = 0;
            mMenuProc = PROC_RETRY_QUESTION1;
            errCurMove(0, 0);
        }
    }
}

void dMenu_save_c::restartInit() {
    // if monkey lantern sequence not completed
    if (!dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[226])) {
        dComIfGs_offEventBit(dSv_event_flag_c::saveBitLabels[224]);  // Lantern stolen
        dComIfGs_offEventBit(dSv_event_flag_c::saveBitLabels[225]);  // Monkey dropped lantern
    }

    if (dComIfGs_isItemFirstBit(dItemNo_KANTERA_e) && dComIfGs_getItem(SLOT_1, true) == dItemNo_NONE_e) {
        dComIfGs_setItem(SLOT_1, dItemNo_KANTERA_e);
        dComIfGs_setOil(dMeter2Info_getOilGaugeBackUp());
    }

    if (dMeter2Info_getMiniGameItemSetFlag()) {
        dMeter2Info_setMiniGameItem(dMeter2Info_getMiniGameItemSetFlag());
    }
}

void dMenu_save_c::saveWait() {
    /* empty function */
}

void dMenu_save_c::messageChange() {
    /* empty function */
}

// HD: always says no, the window of the messages is gone
int dMenu_save_c::YesNoSelect() {
    return 0;
}

void dMenu_save_c::msgTxtSet(u16 msgID, bool param_1) {
    if (msgID == 0xFFFF) {
        mGameOverTxt->hide();
    } else {
        mSaveSel.mMsgString->getString(msgID, mGameOverTxt, NULL, mGameOverTxt->getFont(), NULL, 0);
        mGameOverTxt->show();
    }
}

void dMenu_save_c::openSaveSelect() {
    bool headerTxtChanged = headerTxtChangeAnm();

    bool dataMoveAnmComplete = true;
    if (field_0x64 == 0) {
        dataMoveAnmComplete = selectDataBaseMoveAnm();
    }

    bool errMoveAnmComplete = true;
    if (field_0xd2 != 0) {
        errMoveAnmComplete = errorMoveAnm();
    }

    bool yesnoMoveAnmComplete = true;
    if (field_0x9c != 0) {
        yesnoMoveAnmComplete = yesnoMenuMoveAnm();
    }

    if (headerTxtChanged == true && dataMoveAnmComplete == true && errMoveAnmComplete == true &&
        yesnoMoveAnmComplete == true) {
        headerTxtSet(0x4CA);  // Save to which log?
        mMenuProc = PROC_OPEN_SAVE_SELECT2;
    }
}

void dMenu_save_c::openSaveSelect2() {
    bool headerTxtChanged = headerTxtChangeAnm();

    if (mIsPopHeader) {
        // HD: the frame of the header comes in together with the text
        if (headerTxtChanged != true) {
            mSaveSel.Scr->search(MULTI_CHAR('w_mg_n'))->show();
            mSaveSel.Scr->search(MULTI_CHAR('w_mg_w07'))->setAlpha(mpHeaderTxtPane[mHeaderTxtType ^ 1]->getAlpha());
            mSaveSel.Scr->search(MULTI_CHAR('w_mgw03'))->setAlpha(mpHeaderTxtPane[mHeaderTxtType ^ 1]->getAlpha());
            return;
        }

        mSaveSel.Scr->search(MULTI_CHAR('w_mg_n'))->show();
        mSaveSel.Scr->search(MULTI_CHAR('w_mg_w07'))->setAlpha(255);
        mSaveSel.Scr->search(MULTI_CHAR('w_mgw03'))->setAlpha(255);
        mIsPopHeader = 0;
    }

    if (headerTxtChanged == true) {
        modoruTxtDispAnmInit(1);
        mSelectedFile = dComIfGs_getDataNum();
        mLastSelFile = mSelectedFile;
        mPrevSelFile = 0xFF;
        mpBookWaku[mSelectedFile]->alphaAnimeStart(0);
        mpSelData[mSelectedFile]->getPanePtr()->setAnimation(field_0x40);
        field_0x74[mSelectedFile] = SelStartFrameTbl[mSelectedFile];
        ketteiTxtDispAnmInit(1);
        mMenuProc = PROC_OPEN_SAVE_SELECT3;
    }
}

void dMenu_save_c::openSaveSelect3() {
    bool modoruTxtDisp = modoruTxtDispAnm();
    bool var_r30 = true;
    bool var_r29 = true;
    bool var_r28 = true;

    if (mSelectedFile != 0xFF) {
        var_r30 = mpBookWaku[mSelectedFile]->alphaAnime(g_msHIO.mEffectDispFrames, 0, 0xFF, 1);
        var_r29 = ketteiTxtDispAnm();

        if (field_0x74[mSelectedFile] != SelEndFrameTbl[mSelectedFile]) {
            field_0x74[mSelectedFile] += 2;

            if (field_0x74[mSelectedFile] > SelEndFrameTbl[mSelectedFile]) {
                field_0x74[mSelectedFile] = SelEndFrameTbl[mSelectedFile];
            }

            field_0x40->setFrame(field_0x74[mSelectedFile]);
            mpSelData[mSelectedFile]->getPanePtr()->animationTransform();
            var_r28 = false;
        }
    }

    if (modoruTxtDisp == true && var_r30 == true && var_r29 == true && var_r28 == true) {
        if (mSelectedFile != 0xFF) {
            mpSelData[mSelectedFile]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
            selFileCursorShow();
        }
        mTouchNum = mSelectedFile;
        mMenuProc = PROC_SAVE_SELECT;
    }
}

void dMenu_save_c::saveSelect() {
    if (mDoRst::isReset()) {
        return;
    }

    if (mSelectedFile != 0xFF) {
        mpBookWaku[mSelectedFile]->alphaAnimeLoop(60, 255, 64, 0);
    }
    stick->checkTrigger();

    u8 touch = 0xFF;
    u64 tag;
    if (getTouchTag(&tag)) {
        touch = setTouchFile(tag);
    } else if (isTouch() && l_csr->m_touch_pane != NULL) {
        touch = mTouchNum;
    } else {
        mTouchNum = 0xFF;
    }

    if (mSelectedFile != 0xFF &&
        (dMw_A_TRIGGER() || (mTouchNum == mSelectedFile && isTouch() && l_csr->isTouchEnd()))) {
        dMeter2Info_set2DVibrationM();

        if (mSelectedFile < 3) {
            saveSelectStart();
        } else if (mSelectedFile == 3) {
            mWaitTimer = 15;
            mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
            mMenuProc = PROC_MANUAL_OPEN;
        } else if (mSelectedFile == 4) {
            mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
            headerTxtSet(0x494);
            selectDataMoveAnmInitSet(2849, 2859);
            selectWakuAlpahAnmInit(mSelectedFile, 255, 0, g_msHIO.mSelectFrames);
            yesnoMenuMoveAnmInitSet(2089, 2099, 0);
            ketteiTxtDispAnmInit(1);
            questionMoveAnmInitSet(3000, 3010);
            questionTxtSet(0x146);
            mMenuProc = PROC_OVERWRITE_DISP;
        }
        return;
    }

    if (dMw_B_TRIGGER()) {
        closeSelect();
    } else if (touch != 0xFF) {
        mLastSelFile = mSelectedFile;
        mSelectedFile = touch;
        mPrevSelFile = 0xFF;
        if (mLastSelFile != mSelectedFile) {
            mDoAud_seStart(Z2SE_FILE_SELECT_CURSOR, NULL, 1, 0);
            dMeter2Info_set2DVibration();
            dataSelectAnmSet();
            mMenuProc = PROC_SAVE_SELECT_MOVE_ANM;
        }
    } else if (dHdPad_isMenuUp()) {
        if (mSelectedFile != 0) {
            mDoAud_seStart(Z2SE_FILE_SELECT_CURSOR, NULL, 0, 0);
            mLastSelFile = mSelectedFile;
            mPrevSelFile = 0xFF;
            // the manual and the way out are side by side below the last file
            if (mSelectedFile == 3 || mSelectedFile == 4) {
                mSelectedFile = 2;
            } else {
                mSelectedFile--;
            }
            dataSelectAnmSet();
            mMenuProc = PROC_SAVE_SELECT_MOVE_ANM;
        }
    } else if (dHdPad_isMenuDown()) {
        if (mSelectedFile < 3) {
            if (mSelectedFile < 2) {
                mDoAud_seStart(Z2SE_FILE_SELECT_CURSOR, NULL, 0, 0);
            } else {
                mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            }
            mLastSelFile = mSelectedFile;
            mPrevSelFile = 0xFF;
            mSelectedFile++;
            dataSelectAnmSet();
            mMenuProc = PROC_SAVE_SELECT_MOVE_ANM;
        }
    } else if (dHdPad_isMenuLeft()) {
        if (mSelectedFile == 4) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mLastSelFile = mSelectedFile;
            mPrevSelFile = 0xFF;
            mSelectedFile = 3;
            dataSelectAnmSet();
            mMenuProc = PROC_SAVE_SELECT_MOVE_ANM;
        }
    } else if (dHdPad_isMenuRight()) {
        if (mSelectedFile == 3) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mLastSelFile = mSelectedFile;
            mPrevSelFile = 0xFF;
            mSelectedFile = 4;
            dataSelectAnmSet();
            mMenuProc = PROC_SAVE_SELECT_MOVE_ANM;
        }
    }
}

void dMenu_save_c::saveSelectStart() {
    mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
    selectDataMoveAnmInitSet(SelOpenStartFrameTbl[mSelectedFile],
                             SelOpenEndFrameTbl[mSelectedFile]);
    mSelIcon->setAlphaRate(0.0f);
    selectWakuAlpahAnmInit(mSelectedFile, 255, 0, g_msHIO.mSelectFrames);
    mpBookWaku[mSelectedFile]->alphaAnimeStart(mpBookWaku[mSelectedFile]->getAlpha() * g_msHIO.mEffectDispFrames / 255);

    if (field_0x1aa[mSelectedFile] != 0) {
        field_0x1bf = 1;
        headerTxtSet(0x3A);  // Saving...
        mWarning->openInit();
        ketteiTxtDispAnmInit(0);
        modoruTxtDispAnmInit(0);
        mMenuProc = PROC_SAVE_MOVE_DISP2;
    } else {
        yesnoMenuMoveAnmInitSet(2089, 2099, 0);
        headerTxtSet(0x4CB);  // Overwrite this log?
        mMenuProc = PROC_SELECT_DATA_OPEN_MOVE;
    }
}

void dMenu_save_c::selectDataOpenMove() {
    bool headerTxtChanged = headerTxtChangeAnm();
    bool selDataAnmComplete = selectDataMoveAnm();
    bool yesnoAnmComplete = yesnoMenuMoveAnm();
    bool wakuAnmComplete = selectWakuAlpahAnm(mSelectedFile);
    bool bookAnmComplete = mpBookWaku[mSelectedFile]->alphaAnime(g_msHIO.mEffectDispFrames, 0, 255, 1);

    if (headerTxtChanged == true && selDataAnmComplete == true && yesnoAnmComplete == true &&
        wakuAnmComplete == true && bookAnmComplete == true) {
        yesnoCursorShow();
        mTouchNum = mYesNoCursor;
        mMenuProc = PROC_SAVE_YES_NO_SELECT;
    }
}

void dMenu_save_c::dataSelectAnmSet() {
    if (mSelectedFile != 0xFF) {
        mpSelData[mSelectedFile]->getPanePtr()->setAnimation(field_0x40);
        field_0x74[mSelectedFile] = SelStartFrameTbl[mSelectedFile];
        field_0x40->setFrame(field_0x74[mSelectedFile]);
        mpSelData[mSelectedFile]->getPanePtr()->animationTransform();
        mpBookWaku[mSelectedFile]->alphaAnimeStart(0);
    }

    if (mLastSelFile != 0xFF) {
        selectWakuAlpahAnmInit(mLastSelFile, 255, 0, g_msHIO.mSelectFrames);
        mpSelData[mLastSelFile]->getPanePtr()->setAnimation(field_0x44);
        field_0x74[mLastSelFile] = SelEndFrameTbl[mLastSelFile];
        field_0x44->setFrame(field_0x74[mLastSelFile]);
        mpSelData[mLastSelFile]->getPanePtr()->animationTransform();
        mpBookWaku[mLastSelFile]->alphaAnimeStart((255 - mpBookWaku[mLastSelFile]->getAlpha()) * g_msHIO.mEffectDispFrames / 255);
        mSelIcon->setAlphaRate(0.0f);
    }

    // HD: the one before that is still on its way back
    if (mPrevSelFile != 0xFF) {
        mpSelData[mPrevSelFile]->getPanePtr()->setAnimation(field_hd_0x58);
        field_hd_0x58->setFrame(field_0x74[mPrevSelFile]);
    }
}

void dMenu_save_c::saveSelectMoveAnime() {
    // HD: the cursor can go on while it still moves
    u8 next = mSelectedFile;
    if (dHdPad_isMenuUp()) {
        if (mSelectedFile != 0) {
            if (mSelectedFile == 3 || mSelectedFile == 4) {
                next = 2;
            } else {
                next = mSelectedFile - 1;
            }
        }
    } else if (dHdPad_isMenuDown()) {
        if (mSelectedFile < 3) {
            next = mSelectedFile + 1;
        }
    } else if (dHdPad_isMenuLeft()) {
        if (mSelectedFile == 4) {
            next = 3;
        }
    } else if (dHdPad_isMenuRight()) {
        if (mSelectedFile == 3) {
            next = 4;
        }
    }

    if (next != mSelectedFile) {
        if (next < 3) {
            mDoAud_seStart(Z2SE_FILE_SELECT_CURSOR, NULL, 0, 0);
        } else {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
        }

        // the third place is needed again: finish it at once
        if (mPrevSelFile != 0xFF) {
            mpBookWaku[mPrevSelFile]->alphaAnime(1, 255, 0, 1);
            field_0x74[mPrevSelFile] = SelStartFrameTbl[mPrevSelFile];
            field_hd_0x58->setFrame(field_0x74[mPrevSelFile]);
            mpSelData[mPrevSelFile]->getPanePtr()->animationTransform();
            mpSelData[mPrevSelFile]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }

        mPrevSelFile = mLastSelFile != next ? mLastSelFile : 0xFF;
        mLastSelFile = mSelectedFile;
        mSelectedFile = next;
        dataSelectAnmSet();
        return;
    }

    bool lastBookEnd = true;
    bool lastWakuEnd = true;
    bool lastMoveEnd = true;
    if (mLastSelFile != 0xFF) {
        lastBookEnd =
            mpBookWaku[mLastSelFile]->alphaAnime(g_msHIO.mEffectDispFrames, 255, 0, 1);
        lastWakuEnd = selectWakuAlpahAnm(mLastSelFile);

        if (field_0x74[mLastSelFile] != SelStartFrameTbl[mLastSelFile]) {
            field_0x74[mLastSelFile] -= 2;

            if (field_0x74[mLastSelFile] < SelStartFrameTbl[mLastSelFile]) {
                field_0x74[mLastSelFile] = SelStartFrameTbl[mLastSelFile];
            }

            field_0x44->setFrame(field_0x74[mLastSelFile]);
            mpSelData[mLastSelFile]->getPanePtr()->animationTransform();
            lastMoveEnd = false;
        }
    }

    bool prevBookEnd = true;
    bool prevWakuEnd = true;
    bool prevMoveEnd = true;
    if (mPrevSelFile != 0xFF) {
        prevBookEnd =
            mpBookWaku[mPrevSelFile]->alphaAnime(g_msHIO.mEffectDispFrames, 255, 0, 1);
        prevWakuEnd = selectWakuAlpahAnm(mPrevSelFile);

        if (field_0x74[mPrevSelFile] != SelStartFrameTbl[mPrevSelFile]) {
            field_0x74[mPrevSelFile] -= 2;

            if (field_0x74[mPrevSelFile] < SelStartFrameTbl[mPrevSelFile]) {
                field_0x74[mPrevSelFile] = SelStartFrameTbl[mPrevSelFile];
            }

            field_hd_0x58->setFrame(field_0x74[mPrevSelFile]);
            mpSelData[mPrevSelFile]->getPanePtr()->animationTransform();
            prevMoveEnd = false;
        }
    }

    bool bookEnd = true;
    if (mSelectedFile != 0xFF) {
        bookEnd = mpBookWaku[mSelectedFile]->alphaAnime(g_msHIO.mEffectDispFrames, 0, 255, 1);

        if (field_0x74[mSelectedFile] != SelEndFrameTbl[mSelectedFile]) {
            field_0x74[mSelectedFile] += 2;

            if (field_0x74[mSelectedFile] > SelEndFrameTbl[mSelectedFile]) {
                field_0x74[mSelectedFile] = SelEndFrameTbl[mSelectedFile];
            }

            field_0x40->setFrame(field_0x74[mSelectedFile]);
            mpSelData[mSelectedFile]->getPanePtr()->animationTransform();
            return;
        }
    }

    if (lastBookEnd && lastWakuEnd && lastMoveEnd && bookEnd && prevBookEnd && prevWakuEnd &&
        prevMoveEnd)
    {
        if (mSelectedFile != 0xFF) {
            mpSelData[mSelectedFile]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
            mpBookWaku[mSelectedFile]->alphaAnimeStart(0);
            selFileCursorShow();
        }

        if (mLastSelFile != 0xFF) {
            mpSelData[mLastSelFile]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }

        if (mPrevSelFile != 0xFF) {
            mpSelData[mPrevSelFile]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }
        mMenuProc = PROC_SAVE_SELECT;
    }
}

void dMenu_save_c::saveYesNoSelect() {
    if (mDoRst::isReset()) {
        return;
    }

    stick->checkTrigger();

    u8 touch = 0xFF;
    u64 tag;
    if (getTouchTag(&tag)) {
        touch = setTouchYesNo(tag);
    } else if (isTouch() && l_csr->m_touch_pane != NULL) {
        touch = mTouchNum;
    } else {
        mTouchNum = 0xFF;
    }

    if (mYesNoCursor != 0xFF &&
        (dMw_A_TRIGGER() || (mTouchNum == mYesNoCursor && isTouch() && l_csr->isTouchEnd()))) {
        dMeter2Info_set2DVibrationM();
        yesnoSelectStart();
    } else if (dMw_B_TRIGGER()) {
        yesnoCancelAnmSet();
    } else if (touch != 0xFF) {
        mYesNoPrevCursor = mYesNoCursor;
        mYesNoCursor = touch;
        if (mYesNoPrevCursor != mYesNoCursor) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 1, 0);
            dMeter2Info_set2DVibration();
            yesnoSelectAnmSet(0);
            mMenuProc = PROC_YES_NO_CURSOR_MOVE_ANM;
        }
    } else if (dHdPad_isMenuRight()) {
        if (mYesNoCursor != CURSOR_NO) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mYesNoPrevCursor = mYesNoCursor;
            mYesNoCursor = CURSOR_NO;
            yesnoSelectAnmSet(0);
            mMenuProc = PROC_YES_NO_CURSOR_MOVE_ANM;
        }
    } else if (dHdPad_isMenuLeft()) {
        if (mYesNoCursor != CURSOR_YES) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mYesNoPrevCursor = mYesNoCursor;
            mYesNoCursor = CURSOR_YES;
            yesnoSelectAnmSet(0);
            mMenuProc = PROC_YES_NO_CURSOR_MOVE_ANM;
        }
    }
}

void dMenu_save_c::yesnoSelectStart() {
    if (mYesNoCursor != CURSOR_NO) {
        mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
        mSelIcon->setAlphaRate(0.0f);
        yesnoMenuMoveAnmInitSet(2099, 2089, 0);
        field_0x1bf = 1;
        headerTxtSet(0x3A);  // Saving...
        mWarning->openInit();
        ketteiTxtDispAnmInit(0);
        modoruTxtDispAnmInit(0);
        mMenuProc = PROC_SAVE_MOVE_DISP;
    } else {
        yesnoCancelAnmSet();
    }
}

void dMenu_save_c::saveMoveDisp() {
    mDoAud_seStartLevel(Z2SE_SY_FILE_SAVE_LEVEL, NULL, 0, 0);

    bool headerTxtChanged = headerTxtChangeAnm();
    bool yesnoAnmComplete = yesnoMenuMoveAnm();
    bool ketteiAnmComplete = ketteiTxtDispAnm();
    bool modoruAnmComplete = modoruTxtDispAnm();
    u32 check = mWarning->getStatus();

    if (headerTxtChanged == true && yesnoAnmComplete == true && ketteiAnmComplete == true &&
        modoruAnmComplete == 1 && check == 1) {
        mWaitTimer = g_msHIO.mCardWaitFrames;
        dataWrite();
        mMenuProc = PROC_MEMCARD_DATA_SAVE_WAIT;
    }
}

void dMenu_save_c::saveMoveDisp2() {
    mDoAud_seStartLevel(Z2SE_SY_FILE_SAVE_LEVEL, NULL, 0, 0);

    bool headerTxtChanged = headerTxtChangeAnm();
    bool dataMoveAnm = selectDataMoveAnm();
    bool wakuAnmComplete = selectWakuAlpahAnm(mSelectedFile);
    bool ketteiAnmComplete = ketteiTxtDispAnm();
    bool modoruAnmComplete = modoruTxtDispAnm();
    u32 check = mWarning->getStatus();
    bool bookAnmComplete = mpBookWaku[mSelectedFile]->alphaAnime(g_msHIO.mEffectDispFrames, 0, 255, 1);

    if (headerTxtChanged == true && dataMoveAnm == true && wakuAnmComplete == true &&
        ketteiAnmComplete == true && modoruAnmComplete == true && check != 0 && bookAnmComplete == true) {
        mWaitTimer = g_msHIO.mCardWaitFrames;
        dataWrite();
        mMenuProc = PROC_MEMCARD_DATA_SAVE_WAIT;
    }
}

void dMenu_save_c::yesnoSelectAnmSet(u8 param_0) {
    if (mYesNoPrevCursor != 0xFF) {
        yesnoWakuAlpahAnmInit(mYesNoPrevCursor, 255, 0, g_msHIO.mSelectFrames);
        mpNoYes[mYesNoPrevCursor]->getPanePtr()->setAnimation(field_0x40);
        field_0x8c[mYesNoPrevCursor] = YnSelEndFrameTbl[mYesNoPrevCursor][param_0];
        field_0x40->setFrame(field_0x8c[mYesNoPrevCursor]);
        mpNoYes[mYesNoPrevCursor]->getPanePtr()->animationTransform();
        mSelIcon->setAlphaRate(0.0f);
    }

    if (mYesNoCursor != 0xFF) {
        mpNoYes[mYesNoCursor]->getPanePtr()->setAnimation(field_0x44);
        field_0x8c[mYesNoCursor] = YnSelStartFrameTbl[mYesNoCursor][param_0];
        field_0x44->setFrame(field_0x8c[mYesNoCursor]);
        mpNoYes[mYesNoCursor]->getPanePtr()->animationTransform();
    }
}

void dMenu_save_c::yesNoCursorMoveAnm() {
    bool selAnmComplete = yesnoSelectMoveAnm(0);
    bool wakuAnmComplete = yesnoWakuAlpahAnm(mYesNoPrevCursor);

    if (selAnmComplete == true && wakuAnmComplete == true) {
        yesnoCursorShow();
        mMenuProc = PROC_SAVE_YES_NO_SELECT;
    }
}

void dMenu_save_c::yesnoCancelAnmSet() {
    mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);
    mSelIcon->setAlphaRate(0.0f);
    headerTxtSet(0x4CA);
    selectDataMoveAnmInitSet(SelOpenEndFrameTbl[mSelectedFile],
                             SelOpenStartFrameTbl[mSelectedFile]);
    yesnoMenuMoveAnmInitSet(2099, 2089, 0);
    questionMoveAnmInitSet(mQuestionFrame == 3010 ? 3010 : 3000, 3000);
    mMenuProc = PROC_SAVE_YES_NO_CANCEL_MOVE;
}

void dMenu_save_c::saveYesNoCancelMove() {
    bool headerTxtChanged = headerTxtChangeAnm();
    bool yesnoAnmComplete = yesnoMenuMoveAnm();
    bool dataAnmComplete = selectDataMoveAnm();
    bool questionAnmComplete = questionMoveAnm();

    if (headerTxtChanged == true && yesnoAnmComplete == true && dataAnmComplete == true &&
        questionAnmComplete == true) {
        selFileCursorShow();
        mTouchNum = mSelectedFile;
        mMenuProc = PROC_SAVE_SELECT;
    }
}

void dMenu_save_c::headerTxtSet(u16 msgID) {
    if (msgID == 0xFFFF) {
        strcpy(mpHeaderTxt[mHeaderTxtType ^ 1], "");
    } else {
        mSaveSel.mMsgString->getString(
            msgID, (J2DTextBox*)mpHeaderTxtPane[mHeaderTxtType ^ 1]->getPanePtr(), NULL,
            mSaveSel.font[0], NULL, 0);
        mSaveSel.mMsgString->getString(msgID, (J2DTextBox*)mHeaderTxtPane2->getPanePtr(), NULL,
                                       mSaveSel.font[0], NULL, 0);
    }

    mpHeaderTxtPane[mHeaderTxtType]->alphaAnimeStart(0);
    mpHeaderTxtPane[mHeaderTxtType ^ 1]->alphaAnimeStart(0);
    mHeaderAnmComplete = false;
    mHeaderTxtPane2->alphaAnimeStart(255);
}

bool dMenu_save_c::headerTxtChangeAnm() {
    if (mHeaderAnmComplete) {
        return true;
    }

    bool changed = false;
    bool curHeaderAnmComplete =
        mpHeaderTxtPane[mHeaderTxtType]->alphaAnime(g_msHIO.mCharSwitchFrames, 255, 0, 0);
    bool newHeaderAnmComplete =
        mpHeaderTxtPane[mHeaderTxtType ^ 1]->alphaAnime(g_msHIO.mCharSwitchFrames, 0, 255, 0);
    int msgWaitTimer = dMeter2Info_getMsgKeyWaitTimer();

    if (curHeaderAnmComplete == true && newHeaderAnmComplete == true && msgWaitTimer == 0) {
        mHeaderTxtType ^= 1;
        mHeaderAnmComplete = true;
        changed = true;
    }

    return changed;
}

void dMenu_save_c::errDispInitSet(int param_0) {
    headerTxtSet(0xED7);
    mpErrTxtPane[mErrTxtType]->setAlpha(255);
    mpErrTxtPane[mErrTxtType ^ 1]->setAlpha(0);

    mSaveSel.mMsgString->getString(param_0, (J2DTextBox*)mpErrTxtPane[mErrTxtType]->getPanePtr(),
                                   NULL, mSaveSel.font[0], NULL, 0);

    if (field_0xd2 != 0) {
        errorMoveAnmInitSet(2859, 2849);
    }

    if (field_0x64 != 0) {
        selectDataBaseMoveAnmInitSet(33, 1);
    }

    if (field_0x9c != 0) {
        yesnoMenuMoveAnmInitSet(2099, 2089, 0);
    }

    modoruTxtDispAnmInit(0);
    ketteiTxtDispAnmInit(0);
    mSelIcon->setAlphaRate(0.0f);
    mMenuProc = PROC_MSG_WINDOW_INIT_OPEN;
}

void dMenu_save_c::msgWindowInitOpen() {
    bool headerTxtChanged = true;

    if (field_0x17a == 0) {
        headerTxtChanged = headerTxtChangeAnm();
    }

    bool dataAnmComplete = true;
    bool yesnoAnmComplete = true;
    bool errorAnmComplete = true;

    if (field_0x64 != 0) {
        dataAnmComplete = selectDataBaseMoveAnm();
    }

    if (field_0x9c != 0) {
        yesnoAnmComplete = yesnoMenuMoveAnm();
    }

    if (field_0xd2 != 0) {
        errorAnmComplete = errorMoveAnm();
    }

    bool modoruAnmComplete = modoruTxtDispAnm();
    bool ketteiAnmComplete = ketteiTxtDispAnm();

    if (headerTxtChanged == true && dataAnmComplete == true && yesnoAnmComplete == true && errorAnmComplete == true &&
        modoruAnmComplete == true && ketteiAnmComplete == true) {
        mSaveSel.Scr->clearAnmTransform();
        errorMoveAnmInitSet(2849, 2859);

        if (field_0x9e != 0) {
            yesnoMenuMoveAnmInitSet(2999, 3009, 0);
            ketteiTxtDispAnmInit(1);
        } else {
            ketteiTxtDispAnmInit(0);
        }

        field_0x17a = 1;
        mMenuProc = PROC_MSG_WINDOW_OPEN;
    }
}

void dMenu_save_c::msgWindowOpen() {
    bool errorAnmComplete = errorMoveAnm();
    bool yesnoAnmComplete = true;

    if (field_0x9e != 0) {
        yesnoAnmComplete = yesnoMenuMoveAnm();
    }

    bool ketteiAnmComplete = ketteiTxtDispAnm();

    if (errorAnmComplete == true && yesnoAnmComplete == true && ketteiAnmComplete == true) {
        if (field_0x9e != 0) {
            yesnoCursorShow();
        }

        mMenuProc = field_0x1b4;
    }
}

void dMenu_save_c::msgWindowClose() {
    bool errorAnmComplete = errorMoveAnm();
    bool yenoAnmComplete = true;

    if (field_0x9c != 0) {
        yenoAnmComplete = yesnoMenuMoveAnm();
    }

    if (errorAnmComplete == true && yenoAnmComplete == true) {
        field_0x9e = 0;

        if (mpErrFunc != NULL) {
            (this->*mpErrFunc)();
        } else {
            mMenuProc = field_0x1b4;
        }
    }
}

bool dMenu_save_c::errYesNoSelect(u8 param_0, u8 param_1) {
    if (mDoRst::isReset()) {
        return false;
    }

    stick->checkTrigger();

    u8 touch = 0xFF;
    u64 tag;
    if (getTouchTag(&tag)) {
        touch = setTouchYesNo(tag);
    } else if (isTouch() && l_csr->m_touch_pane != NULL) {
        touch = mTouchNum;
    } else {
        mTouchNum = 0xFF;
    }

    if (mYesNoCursor != 0xFF &&
        (dMw_A_TRIGGER() || (mTouchNum == mYesNoCursor && isTouch() && l_csr->isTouchEnd()))) {
        dMeter2Info_set2DVibrationM();

        if (param_1 == 0) {
            if (mYesNoCursor != CURSOR_NO) {
                mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
            } else {
                mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);
            }
        }

        mSelIcon->setAlphaRate(0.0f);
        return true;
    }

    if (touch != 0xFF) {
        mYesNoPrevCursor = mYesNoCursor;
        mYesNoCursor = touch;
        if (mYesNoPrevCursor != mYesNoCursor) {
            dMeter2Info_set2DVibration();
            errCurMove(param_0, 1);
        }
    } else if (dHdPad_isMenuRight()) {
        if (mYesNoCursor != CURSOR_NO) {
            mYesNoPrevCursor = mYesNoCursor;
            mYesNoCursor ^= 1;
            errCurMove(param_0, 0);
        }
    } else if (dHdPad_isMenuLeft()) {
        if (mYesNoCursor != CURSOR_YES) {
            mYesNoPrevCursor = mYesNoCursor;
            mYesNoCursor ^= 1;
            errCurMove(param_0, 0);
        }
    }

    return false;
}

void dMenu_save_c::errCurMove(u8 param_0, u8 param_1) {
    field_0x2195 = param_0;

    mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, param_1, 0);
    yesnoSelectAnmSet(param_0);
    field_0x1b3 = mMenuProc;
    mMenuProc = PROC_ERR_YES_NO_CURSOR_MOVE_ANM;
}

void dMenu_save_c::errYesNoCursorMoveAnm() {
    bool moveAnmComplete = yesnoSelectMoveAnm(field_0x2195);
    bool wakuAnmComplete = yesnoWakuAlpahAnm(mYesNoPrevCursor);

    if (moveAnmComplete == true && wakuAnmComplete == true) {
        yesnoCursorShow();
        mMenuProc = field_0x1b3;
    }
}

void dMenu_save_c::errorTxtSet(u16 msgID) {
    if (msgID == 0xFFFF) {
        strcpy(mpErrTxt[mErrTxtType ^ 1], "");
    } else {
        J2DTextBox* tbox = (J2DTextBox*)mpErrTxtPane[mErrTxtType ^ 1]->getPanePtr();
        mSaveSel.mMsgString->getString(msgID, tbox, NULL, mSaveSel.font[0], NULL, 0);
    }

    mpErrTxtPane[mErrTxtType]->alphaAnimeStart(0);
    mpErrTxtPane[mErrTxtType ^ 1]->alphaAnimeStart(0);
    mErrTxtAnmComplete = false;
}

bool dMenu_save_c::errorTxtChangeAnm() {
    if (mErrTxtAnmComplete) {
        return true;
    }

    bool anmComplete = false;
    bool errTxtAnm1Complete =
        mpErrTxtPane[mErrTxtType]->alphaAnime(g_msHIO.mCharSwitchFrames, 255, 0, 0);
    bool errTxtAnm2Complete =
        mpErrTxtPane[mErrTxtType ^ 1]->alphaAnime(g_msHIO.mCharSwitchFrames, 0, 255, 0);
    int msgWaitTimer = dMeter2Info_getMsgKeyWaitTimer();

    if (errTxtAnm1Complete == true && errTxtAnm2Complete == true && msgWaitTimer == 0) {
        mErrTxtType ^= 1;
        mErrTxtAnmComplete = true;
        anmComplete = true;
    }

    return anmComplete;
}

void dMenu_save_c::saveSelectOpenInit() {
    saveSelectOpenAnmSet();

    if (field_0xd2 != 0) {
        errorMoveAnmInitSet(2859, 2849);
    }

    if (field_0x9c != 0) {
        yesnoMenuMoveAnmInitSet(2099, 2089, 0);
    }

    headerTxtSet(0xFFFF);
    field_0x17a = 0;
    mDoAud_seStart(Z2SE_SY_FILE_MENU_SLIDE_IN, NULL, 0, 0);
    mMenuProc = PROC_OPEN_SAVE_SELECT;
}

void dMenu_save_c::selectDataBaseMoveAnmInitSet(int param_0, int param_1) {
    mpSelectMoveBase->getPanePtr()->setAnimation(field_0x40);
    mDataBaseMoveAnmFrame = param_0;
    mDataBaseMoveFrameMax = param_1;

    field_0x40->setFrame(mDataBaseMoveAnmFrame);
    mpSelectMoveBase->getPanePtr()->animationTransform();
}

bool dMenu_save_c::selectDataBaseMoveAnm() {
    if (mDataBaseMoveAnmFrame != mDataBaseMoveFrameMax) {
        if (mDataBaseMoveAnmFrame < mDataBaseMoveFrameMax) {
            mDataBaseMoveAnmFrame += 2;

            if (mDataBaseMoveAnmFrame > mDataBaseMoveFrameMax) {
                mDataBaseMoveAnmFrame = mDataBaseMoveFrameMax;
            }
        } else {
            mDataBaseMoveAnmFrame -= 2;

            if (mDataBaseMoveAnmFrame < mDataBaseMoveFrameMax) {
                mDataBaseMoveAnmFrame = mDataBaseMoveFrameMax;
            }
        }

        field_0x40->setFrame(mDataBaseMoveAnmFrame);
        mpSelectMoveBase->getPanePtr()->animationTransform();
        return false;
    } else {
#if VERSION == VERSION_GCN_JPN
        if (mDataBaseMoveAnmFrame == 33) {
            field_0x64 = 1;
        } else {
            field_0x64 = 0;
        }
#else
        if (mDataBaseMoveAnmFrame == 33) {
            field_0x64 = 1;
        } else {
            field_0x64 = 0;
        }
#endif

        mpSelectMoveBase->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        return true;
    }
}

void dMenu_save_c::saveSelectOpenAnmSet() {
    if (field_0x64 == 0) {
        selectDataBaseMoveAnmInitSet(1, 0x21);
    }
}

void dMenu_save_c::selectDataMoveAnmInitSet(int param_0, int param_1) {
    for (int i = 0; i < 5; i++) {
        mpSelData[i]->getPanePtr()->setAnimation(field_0x40);
    }

    field_0x74[mSelectedFile] = param_0;
    field_0x80 = param_1;
    field_0x40->setFrame(param_0);

    for (int i = 0; i < 5; i++) {
        mpSelData[i]->getPanePtr()->animationTransform();
    }
}

bool dMenu_save_c::selectDataMoveAnm() {
    if (field_0x74[mSelectedFile] != field_0x80) {
        if (field_0x74[mSelectedFile] < field_0x80) {
            field_0x74[mSelectedFile] += 2;

            if (field_0x74[mSelectedFile] > field_0x80) {
                field_0x74[mSelectedFile] = field_0x80;
            }
        } else {
            field_0x74[mSelectedFile] -= 2;

            if (field_0x74[mSelectedFile] < field_0x80) {
                field_0x74[mSelectedFile] = field_0x80;
            }
        }

        field_0x40->setFrame(field_0x74[mSelectedFile]);
        for (int i = 0; i < 5; i++) {
            mpSelData[i]->getPanePtr()->animationTransform();
        }

        return false;
    } else {
        for (int i = 0; i < 5; i++) {
            mpSelData[i]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }
        return true;
    }
}

void dMenu_save_c::yesnoMenuMoveAnmInitSet(int anmFrame, int frameMax, u8 param_2) {
    if (param_2 == 0 && field_0x9c == 0) {
        mYesNoCursor = CURSOR_NO;
        mYesNoPrevCursor = 1;
    }
    mTouchNum = mYesNoCursor;

    if (anmFrame == 2089 || anmFrame == 2109) {
        ((J2DTextBox*)mpNoYesTxt[mYesNoCursor]->getPanePtr())
            ->setWhite(JUtility::TColor(255, 255, 255, 255));
        ((J2DTextBox*)mpNoYesTxt[mYesNoPrevCursor]->getPanePtr())
            ->setWhite(JUtility::TColor(150, 150, 150, 255));
    }

    mSelIcon->setAlphaRate(0.0f);
    mpNoYes[0]->getPanePtr()->setAnimation(field_0x48);
    mpNoYes[1]->getPanePtr()->setAnimation(field_0x48);
    mYesNoMoveAnmFrame = anmFrame;
    mYesNoMoveAnmMax = frameMax;

    field_0x48->setFrame(mYesNoMoveAnmFrame);
    mpNoYes[0]->getPanePtr()->animationTransform();
    mpNoYes[1]->getPanePtr()->animationTransform();
}

bool dMenu_save_c::yesnoMenuMoveAnm() {
    if (mYesNoMoveAnmFrame != mYesNoMoveAnmMax) {
        if (mYesNoMoveAnmFrame < mYesNoMoveAnmMax) {
            mYesNoMoveAnmFrame += 2;

            if (mYesNoMoveAnmFrame > mYesNoMoveAnmMax) {
                mYesNoMoveAnmFrame = mYesNoMoveAnmMax;
            }
        } else {
            mYesNoMoveAnmFrame -= 2;

            if (mYesNoMoveAnmFrame < mYesNoMoveAnmMax) {
                mYesNoMoveAnmFrame = mYesNoMoveAnmMax;
            }
        }

        field_0x48->setFrame(mYesNoMoveAnmFrame);
        mpNoYes[0]->getPanePtr()->animationTransform();
        mpNoYes[1]->getPanePtr()->animationTransform();
        return false;
    } else {
        mpNoYes[0]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        mpNoYes[1]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);

        if (mYesNoMoveAnmFrame == 0x833 || mYesNoMoveAnmFrame == 0x847 || mYesNoMoveAnmFrame == 0x8C9 ||
            mYesNoMoveAnmFrame == 0xBC1) {
            field_0x9c = 1;

            if (mYesNoCursor != 0xFF) {
                mNoYesBase[mYesNoCursor]->setAlpha(255);
                mNoYesGold[mYesNoCursor]->setAlpha(255);
                mNoYesGold2[mYesNoCursor]->setAlpha(255);
            }
        } else {
            field_0x9c = 0;

            if (mYesNoCursor != 0xFF) {
                mNoYesBase[mYesNoCursor]->setAlpha(0);
                mNoYesGold[mYesNoCursor]->setAlpha(0);
                mNoYesGold2[mYesNoCursor]->setAlpha(0);
            }
        }

        return true;
    }
}

bool dMenu_save_c::yesnoSelectMoveAnm(u8 param_0) {
    bool ret = false;
    bool var_r30 = true;
    if (mYesNoPrevCursor != 0xFF) {
        if (field_0x8c[mYesNoPrevCursor] != YnSelStartFrameTbl[mYesNoPrevCursor][param_0]) {
            if (field_0x8c[mYesNoPrevCursor] < YnSelStartFrameTbl[mYesNoPrevCursor][param_0]) {
                field_0x8c[mYesNoPrevCursor] += 2;

                if (field_0x8c[mYesNoPrevCursor] > YnSelStartFrameTbl[mYesNoPrevCursor][param_0]) {
                    field_0x8c[mYesNoPrevCursor] = YnSelStartFrameTbl[mYesNoPrevCursor][param_0];
                }
            } else {
                field_0x8c[mYesNoPrevCursor] -= 2;

                if (field_0x8c[mYesNoPrevCursor] < YnSelStartFrameTbl[mYesNoPrevCursor][param_0]) {
                    field_0x8c[mYesNoPrevCursor] = YnSelStartFrameTbl[mYesNoPrevCursor][param_0];
                }
            }

            field_0x40->setFrame(field_0x8c[mYesNoPrevCursor]);
            mpNoYes[mYesNoPrevCursor]->getPanePtr()->animationTransform();
            var_r30 = false;
        }
    }

    bool var_r7 = true;
    if (mYesNoCursor != 0xFF) {
        if (field_0x8c[mYesNoCursor] != YnSelEndFrameTbl[mYesNoCursor][param_0]) {
            if (field_0x8c[mYesNoCursor] < YnSelEndFrameTbl[mYesNoCursor][param_0]) {
                field_0x8c[mYesNoCursor] += 2;

                if (field_0x8c[mYesNoCursor] > YnSelEndFrameTbl[mYesNoCursor][param_0]) {
                    field_0x8c[mYesNoCursor] = YnSelEndFrameTbl[mYesNoCursor][param_0];
                }
            } else {
                field_0x8c[mYesNoCursor] -= 2;

                if (field_0x8c[mYesNoCursor] < YnSelEndFrameTbl[mYesNoCursor][param_0]) {
                    field_0x8c[mYesNoCursor] = YnSelEndFrameTbl[mYesNoCursor][param_0];
                }
            }

            field_0x44->setFrame(field_0x8c[mYesNoCursor]);
            mpNoYes[mYesNoCursor]->getPanePtr()->animationTransform();
            var_r7 = false;
        }
    }

    // HD: waits for the text of the A button too
    bool isTxtEnd = ketteiTxtDispAnm();
    if (var_r30 == true && var_r7 == true && isTxtEnd == true) {
        if (mYesNoPrevCursor != 0xFF) {
            mpNoYes[mYesNoPrevCursor]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }

        if (mYesNoCursor != 0xFF) {
            mpNoYes[mYesNoCursor]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }
        ret = true;
    }

    return ret;
}

void dMenu_save_c::yesnoCursorShow() {
    if (mYesNoCursor != 0xFF) {
        ((J2DTextBox*)mpNoYesTxt[mYesNoCursor]->getPanePtr())
            ->setWhite(JUtility::TColor(255, 255, 255, 255));

        mNoYesBase[mYesNoCursor]->setAlpha(255);
        mNoYesGold[mYesNoCursor]->setAlpha(255);
        mNoYesGold2[mYesNoCursor]->setAlpha(255);

        Vec pos = mpNoYes[mYesNoCursor]->getGlobalVtxCenter(mpNoYes[mYesNoCursor]->getPanePtr(), true, 0);
        mSelIcon->setPos(pos.x - 1.5f, pos.y - 1.5f, mpNoYes[mYesNoCursor]->getPanePtr(), true);
        mSelIcon->setAlphaRate(1.0f);
        mSelIcon->setParam(0.98f, 0.84f, 0.07f, 0.7f, 0.7f);
    }
}

void dMenu_save_c::errorMoveAnmInitSet(int param_0, int param_1) {
    field_0xb4->setAnimation(field_0x4c);
    field_0xb8 = param_0;
    field_0xbc = param_1;
    field_0x4c->setFrame(field_0xb8);
    field_0xb4->animationTransform();
}

bool dMenu_save_c::errorMoveAnm() {
    if (field_0xb8 != field_0xbc) {
        if (field_0xb8 < field_0xbc) {
            field_0xb8 += 2;

            if (field_0xb8 > field_0xbc) {
                field_0xb8 = field_0xbc;
            }
        } else {
            field_0xb8 -= 2;

            if (field_0xb8 < field_0xbc) {
                field_0xb8 = field_0xbc;
            }
        }

        field_0x4c->setFrame(field_0xb8);
        field_0xb4->animationTransform();
        return 0;
    } else {
        field_0x4c->setFrame(field_0xbc);
        field_0xb4->animationTransform();
        field_0xb4->setAnimation((J2DAnmTransform*)NULL);

        if (field_0xbc == 2859) {
            field_0xd2 = 1;
        } else {
            field_0xd2 = 0;
        }
        return 1;
    }
}

void dMenu_save_c::modoruTxtDispAnmInit(u8 param_0) {
    backTxtSet(param_0 != 0 ? 0x3F9 : 0);
    field_0x1a8 = param_0;
    if ((param_0 != 0 || mpBackTxt->getAlpha() != 0) &&
        (param_0 != 1 || mpBackTxt->getAlpha() != 255)) {
        mpBackTxt->alphaAnimeStart(0);
        mpBBtnIcon->alphaAnimeStart(0);
        return;
    }

    mpBackTxt->alphaAnimeStart(g_msHIO.mCharSwitchFrames);
    mpBBtnIcon->alphaAnimeStart(g_msHIO.mCharSwitchFrames);
}

bool dMenu_save_c::modoruTxtDispAnm() {
    bool txtAnmComplete;
    bool btnAnmComplete;

    if (field_0x1a8 != 0) {
        txtAnmComplete = mpBackTxt->alphaAnime(g_msHIO.mCharSwitchFrames, 0, 255, 0);
        btnAnmComplete = mpBBtnIcon->alphaAnime(g_msHIO.mCharSwitchFrames, 128, 255, 0);
    } else {
        txtAnmComplete = mpBackTxt->alphaAnime(g_msHIO.mCharSwitchFrames, 255, 0, 0);
        btnAnmComplete = mpBBtnIcon->alphaAnime(g_msHIO.mCharSwitchFrames, 255, 128, 0);
    }

    if (txtAnmComplete == true && btnAnmComplete == true) {
        return true;
    }

    return false;
}

void dMenu_save_c::ketteiTxtDispAnmInit(u8 param_0) {
    acceptTxtSet(param_0 != 0 ? 0x40C : 0);
    field_0x1a9 = param_0;
    if ((param_0 != 0 || mpConfirmTxt->getAlpha() != 0) &&
        (param_0 != 1 || mpConfirmTxt->getAlpha() != 255)) {
        mpConfirmTxt->alphaAnimeStart(0);
        mpABtnIcon->alphaAnimeStart(0);
        return;
    }

    mpConfirmTxt->alphaAnimeStart(g_msHIO.mCharSwitchFrames);
    mpABtnIcon->alphaAnimeStart(g_msHIO.mCharSwitchFrames);
}

bool dMenu_save_c::ketteiTxtDispAnm() {
    bool txtAnmComplete;
    bool btnAnmComplete;

    if (field_0x1a9 != 0) {
        txtAnmComplete = mpConfirmTxt->alphaAnime(g_msHIO.mCharSwitchFrames, 0, 255, 0);
        btnAnmComplete = mpABtnIcon->alphaAnime(g_msHIO.mCharSwitchFrames, 128, 255, 0);
    } else {
        txtAnmComplete = mpConfirmTxt->alphaAnime(g_msHIO.mCharSwitchFrames, 255, 0, 0);
        btnAnmComplete = mpABtnIcon->alphaAnime(g_msHIO.mCharSwitchFrames, 255, 128, 0);
    }

    if (txtAnmComplete == true && btnAnmComplete == true) {
        return true;
    }

    return false;
}

void dMenu_save_c::selectWakuAlpahAnmInit(u8 param_0, u8 param_1, u8 param_2, u8 param_3) {
    mpSelWakuMoyo[param_0]->alphaAnimeStart(0);
    mpSelWakuGold[param_0]->alphaAnimeStart(0);
    mpSelWakuGold2[param_0]->alphaAnimeStart(0);
    field_0x104[param_0] = param_1;
    field_0x107[param_0] = param_2;
    field_0x10a[param_0] = param_3;
}

bool dMenu_save_c::selectWakuAlpahAnm(u8 param_0) {
    bool anmComplete = false;
    bool moyoAnmComplete = mpSelWakuMoyo[param_0]->alphaAnime(
        field_0x10a[param_0], field_0x104[param_0], field_0x107[param_0], 0);
    bool goldAnmComplete = mpSelWakuGold[param_0]->alphaAnime(
        field_0x10a[param_0], field_0x104[param_0], field_0x107[param_0], 0);
    bool gold2AnmComplete = mpSelWakuGold2[param_0]->alphaAnime(
        field_0x10a[param_0], field_0x104[param_0], field_0x107[param_0], 0);

    if (moyoAnmComplete == true && goldAnmComplete == true && gold2AnmComplete == true) {
        anmComplete = true;
    }

    return anmComplete;
}

void dMenu_save_c::selFileCursorShow() {
    mpSelWakuMoyo[mSelectedFile]->getPanePtr()->scale(1.0f, 1.0f);
    mpSelWakuGold[mSelectedFile]->getPanePtr()->scale(1.0f, 1.0f);
    mpSelWakuGold2[mSelectedFile]->getPanePtr()->scale(1.0f, 1.0f);

    mpSelWakuMoyo[mSelectedFile]->setAlpha(255);
    mpSelWakuGold[mSelectedFile]->setAlpha(255);
    mpSelWakuGold2[mSelectedFile]->setAlpha(255);

    Vec pos = mpBookWaku[mSelectedFile]->getGlobalVtxCenter(mpBookWaku[mSelectedFile]->getPanePtr(), true, 0);
    mSelIcon->setAlphaRate(1.0f);
    mSelIcon->setPos(pos.x - 1.5f, pos.y - 1.5f, mpBookWaku[mSelectedFile]->getPanePtr(), true);

    if (mSelectedFile <= 2) {
        mSelIcon->setParam(0.82f, 0.7f, 0.03f, 0.7f, 0.7f);
    } else {
        mSelIcon->setParam(0.78f, 0.53f, 0.07f, 0.7f, 0.7f);
    }
}

void dMenu_save_c::yesnoWakuAlpahAnmInit(u8 yesnoIdx, u8 startAlpha, u8 endAlpha, u8 anmTimer) {
    if (yesnoIdx != 0xFF) {
        mNoYesBase[yesnoIdx]->alphaAnimeStart(0);
        mNoYesGold[yesnoIdx]->alphaAnimeStart(0);
        mNoYesGold2[yesnoIdx]->alphaAnimeStart(0);
        mNoYesWakuStartAlpha[yesnoIdx] = startAlpha;
        mNoYesWakuEndAlpha[yesnoIdx] = endAlpha;
        mNoYesWakuAnmTimer[yesnoIdx] = anmTimer;
        mpNoYesTxt[yesnoIdx]->colorAnimeStart(0);
    }
}

bool dMenu_save_c::yesnoWakuAlpahAnm(u8 yesnoIdx) {
    if (yesnoIdx == 0xFF) {
        return true;
    }

    bool anmComplete = false;
    bool baseAnmComplete = mNoYesBase[yesnoIdx]->alphaAnime(mNoYesWakuAnmTimer[yesnoIdx],
                                                            mNoYesWakuStartAlpha[yesnoIdx],
                                                            mNoYesWakuEndAlpha[yesnoIdx], 0);

    bool goldAnmComplete = mNoYesGold[yesnoIdx]->alphaAnime(mNoYesWakuAnmTimer[yesnoIdx],
                                                            mNoYesWakuStartAlpha[yesnoIdx],
                                                            mNoYesWakuEndAlpha[yesnoIdx], 0);

    bool gold2AnmComplete = mNoYesGold2[yesnoIdx]->alphaAnime(mNoYesWakuAnmTimer[yesnoIdx],
                                                              mNoYesWakuStartAlpha[yesnoIdx],
                                                              mNoYesWakuEndAlpha[yesnoIdx], 0);

    bool txtAnmComplete = mpNoYesTxt[yesnoIdx]->colorAnime(
        mNoYesWakuAnmTimer[yesnoIdx], mpNoYesTxt[yesnoIdx]->getInitBlack(),
        mpNoYesTxt[yesnoIdx]->getInitBlack(), JUtility::TColor(255, 255, 255, 255),
        JUtility::TColor(150, 150, 150, 255), 0);

    if (baseAnmComplete == true && goldAnmComplete == true && gold2AnmComplete == true &&
        txtAnmComplete == true) {
        anmComplete = true;
    }

    return anmComplete;
}

void dMenu_save_c::dataSave() {
    g_mDoMemCd_control.save(mSelectedFile, mSaveBuffer, sizeof(mSaveBuffer));
}

// HD: one slot at a time, out of the buffer it was loaded to
void dMenu_save_c::setSaveData(int i_slot) {
    dSv_save_c* save = (dSv_save_c*)mSaveBuffer;
    int saveStatus = mFileInfo[i_slot]->setSaveData(save, save->getPlayer().getPlayerStatusA().isDataValid(), i_slot);

    if (saveStatus == -1) {
        field_0x1ad[i_slot] = 1;
        field_0x1aa[i_slot] = 0;
    } else {
        field_0x1aa[i_slot] = saveStatus;
        field_0x1ad[i_slot] = 0;

        if (dComIfGs_getNewFile() != 0 && field_0x1aa[i_slot] == 2) {
            field_0x1aa[i_slot] = 1;
        }
    }

    if (field_0x1ad[i_slot] != 0 || field_0x1aa[i_slot] == 1) {
        mpDataBase[i_slot]->setAlpha(0);
        mpNoDataBase[i_slot]->setAlpha(255);
    } else {
        mpDataBase[i_slot]->setAlpha(255);
        mpNoDataBase[i_slot]->setAlpha(0);
    }

    if (field_0x1aa[i_slot] == 2) {
        field_0x1aa[i_slot] = 1;
    }
}

void dMenu_save_c::setInitSaveData() {
    dComIfGs_setInitDataToCard(mSaveBuffer, 0);
    mDoMemCdRWm_SetCheckSumGameData(mSaveBuffer);
}

void dMenu_save_c::saveQuestion0() {
    bool yesnoAnmComplete = yesnoMenuMoveAnm();
    bool questionAnmComplete = questionMoveAnm();

    if (yesnoAnmComplete == true && questionAnmComplete == true) {
        mYesNoCursor = CURSOR_YES;
        yesnoCursorShow();
        ketteiTxtDispAnmInit(1);
        modoruTxtDispAnmInit(0);
        mMenuProc = PROC_SAVE_QUESTION;
    }
}

void dMenu_save_c::saveGuideOpen() {
    if (yesnoMenuMoveAnm() == true) {
        ketteiTxtDispAnmInit(1);
        mMenuProc = PROC_SAVE_GUIDE;
    }
}

void dMenu_save_c::saveGuideFade() {
    if (--mWaitTimer == 0) {
        mpDataBase[mSelectedFile]->hide();
        questionTxtSet(0x4E4);  // To save your progress, press START then choose Save
        mQuestionBck->setFrame(3010.0f);
        mQuestionPane->animationTransform();
        mSaveSel.Scr->search(MULTI_CHAR('w_mg_n'))->hide();
        mDoGph_gInf_c::startFadeIn(g_msHIO.mFadeOutTimer);
        field_0x21a0 = 0;
        ketteiTxtDispAnmInit(1);
        mMenuProc = PROC_SAVE_GUIDE;
    }
}

// HD: what the console's storage says about our files
void dMenu_save_c::nandStateCheck() {
    switch (g_mDoMemCd_control.getStatusNAND()) {
    case 1:
        g_mDoMemCd_control.load(0, FALSE);
        mMenuProc = PROC_MEMCARD_DATA_LOAD_WAIT;
        break;
    case 0:
        errDispInitSet(0xF13);
        field_0x9e = 0;
        mpErrFunc = &dMenu_save_c::gameFileMakeSelInitSet;
        field_0x1b4 = PROC_MEMCARD_ERRMSG_WAIT_KEY;
        mErrProc = PROC_MAKE_GAME_FILE_SEL_DISP;
        break;
    case 4:
    case 6:
        errDispInitSet(0xF02);
        field_0x9e = 1;
        field_0x1b4 = PROC_DATA_INIT_SEL;
        break;
    case 5:
        errDispInitSet(0xF01);
        field_0x9e = 0;
        mpErrFunc = &dMenu_save_c::errMsgClose;
        field_0x1b4 = PROC_MEMCARD_ERRMSG_WAIT_KEY;
        mErrProc = PROC_DATA_ERROR;
        break;
    case 7:
        errDispInitSet(0xF0B);
        field_0x9e = 0;
        mpErrFunc = &dMenu_save_c::iplSelInitSet;
        field_0x1b4 = PROC_MEMCARD_ERRMSG_WAIT_KEY;
        mErrProc = PROC_IPL_SELECT_DISP2;
        break;
    case 8:
        errDispInitSet(0xF0C);
        field_0x9e = 0;
        mpErrFunc = &dMenu_save_c::iplSelInitSet;
        field_0x1b4 = PROC_MEMCARD_ERRMSG_WAIT_KEY;
        mErrProc = PROC_IPL_SELECT_DISP2;
        break;
    }
}

void dMenu_save_c::dataInitSel() {
    if (errYesNoSelect(1, 0)) {
        if (mYesNoCursor != CURSOR_NO) {
            errorTxtSet(0xF08);
            ketteiTxtDispAnmInit(0);
            field_0x9e = 0;
            yesnoMenuMoveAnmInitSet(3009, 2999, 0);
            mMenuProc = PROC_DATA_INIT_DISP;
        } else {
            closeSelect();
        }
    }
}

void dMenu_save_c::dataInitDisp() {
    bool txtChangeAnm = errorTxtChangeAnm();
    bool moveAnm = yesnoMenuMoveAnm();
    bool ketteiDispAnm = ketteiTxtDispAnm();

    if (txtChangeAnm == true && moveAnm == true && ketteiDispAnm == true) {
        mWaitTimer = g_msHIO.mCardWaitFrames;
        setInitSaveData();
        dataSave();
        mMenuProc = PROC_DATA_INIT_WAIT;
    }
}

void dMenu_save_c::dataInitWait() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
    }

    mCmdState = g_mDoMemCd_control.SaveSyncNAND();

    if (mCmdState != 0 && mWaitTimer == 0) {
        if (mCmdState == 1) {
            errorTxtSet(0xF09);
        } else if (mCmdState == 2) {
            errorTxtSet(0xF0A);
        }
        mMenuProc = PROC_DATA_INIT_END;
    }
}

void dMenu_save_c::dataInitEnd() {
    if (errorTxtChangeAnm() == true) {
        mErrProc = PROC_NAND_STATE_CHECK;
        mMenuProc = PROC_MEMCARD_ERRMSG_WAIT_KEY;
    }
}

void dMenu_save_c::dataError() {}

void dMenu_save_c::errMsgClose() {
    closeSelect();
}

void dMenu_save_c::overwriteDisp() {
    bool headerTxtChanged = headerTxtChangeAnm();
    bool selDataAnmComplete = selectDataMoveAnm();
    bool yesnoAnmComplete = yesnoMenuMoveAnm();
    bool wakuAnmComplete = selectWakuAlpahAnm(mSelectedFile);
    bool questionAnmComplete = questionMoveAnm();

    if (headerTxtChanged == true && selDataAnmComplete == true && yesnoAnmComplete == true &&
        wakuAnmComplete == true && questionAnmComplete == true) {
        yesnoCursorShow();
        mMenuProc = PROC_OVERWRITE_SELECT;
    }
}

void dMenu_save_c::overwriteSelect() {
    bool isBack = dMw_B_TRIGGER();
    bool isSelect = errYesNoSelect(0, 1);

    if (isBack || isSelect) {
        if (isBack || mYesNoCursor == CURSOR_NO) {
            mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);
            mSelIcon->setAlphaRate(0.0f);
            headerTxtSet(0x4CA);  // Save to which log?
            selectDataMoveAnmInitSet(2859, 2849);
            yesnoMenuMoveAnmInitSet(2099, 2089, 0);
            questionMoveAnmInitSet(3010, 3000);
            mMenuProc = PROC_SAVE_YES_NO_CANCEL_MOVE;
        } else {
            mDoAud_seStart(Z2SE_QUIT_GAME, NULL, 0, 0);
            yesnoMenuMoveAnmInitSet(2099, 2089, 0);
            questionMoveAnmInitSet(3010, 3000);
            mMenuProc = PROC_QUIT_DISP;
        }
    }
}

void dMenu_save_c::quitDisp() {
    bool yesnoAnmComplete = yesnoMenuMoveAnm();
    bool questionAnmComplete = questionMoveAnm();

    if (yesnoAnmComplete == true && questionAnmComplete == true) {
        yesnoCursorShow();
        mWaitTimer = 0;
        mMenuProc = PROC_GAME_CONTINUE2;
    }
}

void dMenu_save_c::manualOpen() {
    if (--mWaitTimer == 0) {
        SYSSwitchToEManual();
        mMenuProc = PROC_SAVE_SELECT;
    }
}

// HD: the pane under the touch
bool dMenu_save_c::getTouchTag(u64* o_tag) {
    if (!isTouch() || l_csr->m_pointed_obj == NULL) {
        return false;
    }

    J2DPane* pane = ((dCsr_mng_c::bloObj_c*)l_csr->m_pointed_obj)->m_pane_handle;
    if (pane == NULL) {
        return false;
    }

    *o_tag = pane->mInfoTag;
    return true;
}

u8 dMenu_save_c::setTouchYesNo(u64 i_tag) {
    static u64 const l_yesnoTag[2] = {MULTI_CHAR('N_no'), MULTI_CHAR('N_w_yes')};

    for (int i = 0; i < 2; i++) {
        if (i_tag == l_yesnoTag[i]) {
            mTouchNum = i;
            return mTouchNum;
        }
    }

    mTouchNum = 0xFF;
    return mTouchNum;
}

u8 dMenu_save_c::setTouchFile(u64 i_tag) {
    static u64 const l_fileTag[5] = {MULTI_CHAR('N_sel_00'), MULTI_CHAR('N_sel_01'), MULTI_CHAR('N_sel_02'), MULTI_CHAR('N_sel_03'), MULTI_CHAR('N_sel_04')};

    for (int i = 0; i < 5; i++) {
        if (i_tag == l_fileTag[i]) {
            mTouchNum = i;
            return mTouchNum;
        }
    }

    mTouchNum = 0xFF;
    return mTouchNum;
}

// HD: the texts next to the pictures of the buttons
void dMenu_save_c::acceptTxtSet(u16 i_msgId) {
    if (i_msgId == 0) {
        for (int i = 0; i < 2; i++) {
            strcpy(mAcceptTxt[i]->getStringPtr(), "");
        }
        mAcceptBtn->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(150, 150, 150, 255));
    } else {
        for (int i = 0; i < 2; i++) {
            dMeter2Info_getStringKanji(i_msgId, mAcceptTxt[i]->getStringPtr(), NULL);
        }
        mAcceptBtn->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(255, 255, 255, 255));
    }
}

void dMenu_save_c::backTxtSet(u16 i_msgId) {
    if (i_msgId == 0) {
        for (int i = 0; i < 2; i++) {
            strcpy(mBackTxt[i]->getStringPtr(), "");
        }
        mBackBtn->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(150, 150, 150, 255));
    } else {
        for (int i = 0; i < 2; i++) {
            dMeter2Info_getStringKanji(i_msgId, mBackTxt[i]->getStringPtr(), NULL);
        }
        mBackBtn->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(255, 255, 255, 255));
    }
}

// HD: the window for a question over the whole screen
void dMenu_save_c::questionTxtSet(u16 i_msgId) {
    if (i_msgId != 0xFFFF) {
        mSaveSel.mMsgString->getString(i_msgId, mQuestionTxt, NULL, mQuestionTxt->getFont(), NULL, 0);
        mSaveSel.field_0x14 = mQuestionTxt;
    } else {
        mSaveSel.field_0x14 = NULL;
    }
}

void dMenu_save_c::questionMoveAnmInitSet(int i_frame, int i_frameMax) {
    mQuestionPane->setAnimation(mQuestionBck);
    mQuestionFrame = i_frame;
    mQuestionFrameMax = i_frameMax;
    mQuestionBck->setFrame(mQuestionFrame);
    mQuestionPane->animationTransform();
}

bool dMenu_save_c::questionMoveAnm() {
    if (mQuestionFrame == mQuestionFrameMax) {
        return true;
    }

    if (mQuestionFrame < mQuestionFrameMax) {
        mQuestionFrame += 2;
        if (mQuestionFrame > mQuestionFrameMax) {
            mQuestionFrame = mQuestionFrameMax;
        }
    } else {
        mQuestionFrame -= 2;
        if (mQuestionFrame < mQuestionFrameMax) {
            mQuestionFrame = mQuestionFrameMax;
        }
    }

    mQuestionBck->setFrame(mQuestionFrame);
    mQuestionPane->animationTransform();
    return false;
}

void dMenu_save_c::amiiboMoveAnmInitSet(int i_frame, int i_frameMax) {
    mAmiiboPane->setAnimation(mAmiiboBck);
    mAmiiboTitlePane->setAnimation(mAmiiboBck);
    mAmiiboFrame = i_frame;
    mAmiiboFrameMax = i_frameMax;
    mAmiiboBck->setFrame(mAmiiboFrame);
    mAmiiboPane->animationTransform();
    mAmiiboTitlePane->animationTransform();
}

bool dMenu_save_c::amiiboMoveAnm() {
    if (mAmiiboFrame == mAmiiboFrameMax) {
        return true;
    }

    if (mAmiiboFrame < mAmiiboFrameMax) {
        mAmiiboFrame += 2;
        if (mAmiiboFrame > mAmiiboFrameMax) {
            mAmiiboFrame = mAmiiboFrameMax;
        }
    } else {
        mAmiiboFrame -= 2;
        if (mAmiiboFrame < mAmiiboFrameMax) {
            mAmiiboFrame = mAmiiboFrameMax;
        }
    }

    mAmiiboBck->setFrame(mAmiiboFrame);
    mAmiiboPane->animationTransform();
    mAmiiboTitlePane->animationTransform();
    return false;
}

void dMenu_save_c::reportMoveAnmInitSet(int i_frame, int i_frameMax) {
    mReportPane->setAnimation(mReportBck);
    mReportFrame = i_frame;
    mReportFrameMax = i_frameMax;
    mReportBck->setFrame(mReportFrame);
    mReportPane->animationTransform();
}

bool dMenu_save_c::reportMoveAnm() {
    if (mReportFrame == mReportFrameMax) {
        return true;
    }

    if (mReportFrame < mReportFrameMax) {
        mReportFrame += 2;
        if (mReportFrame > mReportFrameMax) {
            mReportFrame = mReportFrameMax;
        }
    } else {
        mReportFrame -= 2;
        if (mReportFrame < mReportFrameMax) {
            mReportFrame = mReportFrameMax;
        }
    }

    mReportBck->setFrame(mReportFrame);
    mReportPane->animationTransform();
    return false;
}

// HD: new
void dMenu_save_c::amiiboOpen() {
    J2DPane* pane = mSaveSel.Scr->search(MULTI_CHAR('w_mg_n'));
    bool headerTxtChanged = headerTxtChangeAnm();
    bool amiiboAnmComplete = amiiboMoveAnm();

    if (mAmiiboTimer != 0) {
        if (dHdNfp_getQuickStart()->mLife > 0) {
            // the message goes up to make room for the window with the hearts
            int time = mAmiiboTimer - 1;
            if (time > 20) {
                time = 20;
            }
            pane->translate(pane->getTranslateX(), field_hd_0x106c + time * 190 / 20);
        }
        mAmiiboTimer--;
        if (mAmiiboTimer != 0) {
            return;
        }
        ketteiTxtDispAnmInit(1);
        modoruTxtDispAnmInit(1);
        yesnoMenuMoveAnmInitSet(2109, 2119, 1);
        if (mpAmiibo->setNum(getFigureData(), false)) {
            amiiboMoveAnmInitSet(4000, 4010);
            mAmiiboPane->show();
            mpAmiibo->field_0x0 = 1;
        }
    }

    bool yesnoAnmComplete = yesnoMenuMoveAnm();
    bool modoruTxtComplete = modoruTxtDispAnm();
    if (yesnoAnmComplete == true && headerTxtChanged == true && modoruTxtComplete == true &&
        amiiboAnmComplete == true)
    {
        yesnoCursorShow();
        mMenuProc = PROC_AMIIBO_SELECT;
    }
}

void dMenu_save_c::amiiboSelect() {
    bool isBack = dMw_B_TRIGGER();
    bool isSelected = errYesNoSelect(1, 0);

    if (isSelected && mYesNoCursor == CURSOR_YES) {
        yesnoMenuMoveAnmInitSet(2099, 2089, 0);
        amiiboMoveAnmInitSet(4010, 4000);
        mMenuProc = PROC_AMIIBO_LOAD;
    } else if ((isSelected && mYesNoCursor == CURSOR_NO) || isBack) {
        if (isBack) {
            mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);
        }
        yesnoMenuMoveAnmInitSet(2099, 2089, 0);
        amiiboMoveAnmInitSet(4010, 4000);
        mMenuProc = PROC_AMIIBO_CLOSE;
    }
}

void dMenu_save_c::amiiboLoad() {
    bool yesnoAnmComplete = yesnoMenuMoveAnm();
    bool amiiboAnmComplete = amiiboMoveAnm();

    if (yesnoAnmComplete == true && amiiboAnmComplete == true) {
        char message[64];
        fopMsgM_messageGet(message, 7);
        ((J2DTextBox*)mpNoYesTxt[1]->getPanePtr())->setString(message);
        fopMsgM_messageGet(message, 8);
        ((J2DTextBox*)mpNoYesTxt[0]->getPanePtr())->setString(message);

        mMenuProc = PROC_MEMCARD_CHECK;
        if (mIsPopHeader) {
            mAmiiboTitlePane->hide();
        }
    }
}

void dMenu_save_c::reportOpen() {
    bool headerTxtChanged = headerTxtChangeAnm();
    bool amiiboAnmComplete = amiiboMoveAnm();
    bool reportAnmComplete = reportMoveAnm();

    if (headerTxtChanged == true && amiiboAnmComplete == true && reportAnmComplete == true) {
        mMenuProc = PROC_REPORT_WAIT;
    }
}

void dMenu_save_c::reportWait() {
    mpReport->move();

    if (mpReport->mMode == dLos_record_c::MODE_END) {
        acceptTxtSet(0x40C);

        // the new record takes the place of the old one
        dSv_losRecord_c& record = g_dComIfG_gameInfo.info.getSavedata().getTagUse().mLosRecord;
        dHdTrial_c* trial = dComIfG_getHdTrial();
        record.mTime = dComIfG_getTimerNowTimeMs();
        record.mDamage = trial->mDamage;
        record.mFloor = dHdLos_getFloor(dComIfGs_getRestartRoomNo());
        record.mLife = dComIfGs_getLife();
        record.mMaxLife = dComIfGs_getMaxLife();
        record.mCombo = trial->mWolfLockHitNum;
        for (int i = 0; i < 3; i++) {
            record.mFigureNum[i] = dLos_record_c::getFigureNum(i);
        }

        if (mpReport->isNewRecord()) {
            yesnoMenuMoveAnmInitSet(2089, 2099, 0);
            mpReport->setMessage(0x4ED);
            mMenuProc = PROC_REPORT_CURSOR_SHOW;
        } else {
            mpReport->showCloseButton();
            mMenuProc = PROC_REPORT_SELECT;
        }
    }
}

void dMenu_save_c::reportSelect() {
    bool isAccept = dMw_A_TRIGGER();
    bool isBack = dMw_B_TRIGGER();

    CPaneMgr pane(mpReport->getCloseButton(), 0, NULL);
    Vec pos = pane.getGlobalVtxCenter(true, 0);
    mSelIcon->setAlphaRate(1.0f);
    mSelIcon->setPos(pos.x - 1.5f, pos.y - 1.5f, mpReport->getCloseButton(), true);
    mSelIcon->setParam(0.82f, 0.7f, 0.03f, 0.7f, 0.7f);

    if (isAccept || isBack) {
        if (dMeter2Info_getMenuWindowClass()->isSaveRequest()) {
            dataWrite();
        }
        mDoAud_seStart(Z2SE_SY_CONTINUE_OK, NULL, 0, 0);
        dComIfGs_gameStart();
        mMenuProc = PROC_SAVE_WAIT;
    }
}

void dMenu_save_c::amiiboClose() {
    bool yesnoAnmComplete = yesnoMenuMoveAnm();
    bool amiiboAnmComplete = amiiboMoveAnm();

    if (yesnoAnmComplete == true && amiiboAnmComplete == true) {
        mEndStatus = 1;
        mSaveStatus = 3;
        mMenuProc = PROC_SAVE_WAIT;
    }
}

void dMenu_save_c::reportCursorShow() {
    if (yesnoMenuMoveAnm() == true) {
        yesnoCursorShow();
        mMenuProc = PROC_REPORT_QUESTION;
    }
}

void dMenu_save_c::reportQuestion() {
    if (errYesNoSelect(0, 1)) {
        if (!dMeter2Info_getMenuWindowClass()->isSaveRequest()) {
            mEndStatus = 1;
            mSaveStatus = 3;
            mMenuProc = PROC_SAVE_WAIT;
        } else if (mYesNoCursor == CURSOR_NO) {
            mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);
            yesnoMenuMoveAnmInitSet(2099, 2089, 0);
            mpReport->clearMessage();
            mMenuProc = PROC_REPORT_CANCEL;
        } else {
            mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
            yesnoMenuMoveAnmInitSet(2099, 2089, 0);
            mpReport->clearMessage();
            mMenuProc = PROC_REPORT_SEND;
        }
    }
}

void dMenu_save_c::reportCancel() {
    if (yesnoMenuMoveAnm() == true) {
        mpReport->setMessage(0x4EE);
        yesnoMenuMoveAnmInitSet(2089, 2099, 0);
        backTxtSet(0x3F9);
        mMenuProc = PROC_REPORT_CURSOR_SHOW2;
    }
}

static void setReportMessage(dHdDialog_c* i_dialog, int i_message) {
    i_dialog->setText(i_message);
    i_dialog->setButtons(dHdDialogWindow_c::TEXT_NONE_e, dHdDialogWindow_c::TEXT_NONE_e,
                         dHdDialogWindow_c::TEXT_NONE_e, -1);
    i_dialog->open(1);
}

static void reportAskAgain(dMenu_save_c* i_save) {
    i_save->mpReport->setMessage(0x4EE);
    i_save->yesnoMenuMoveAnmInitSet(2089, 2099, 0);
    i_save->mMenuProc = dMenu_save_c::PROC_REPORT_CURSOR_SHOW2;
}

// HD: the figure (amiibo) gets what was reached in the Cave of Shadows. This hears how it went.
static int l_reportCallback(dHdDialog_c* i_dialog, void* i_save) {
    dMenu_save_c* save = (dMenu_save_c*)i_save;
    nn::Result result = i_dialog->mResult;

    if (result.isSuccess()) {
        if (i_dialog->getMessage() == 0x620 || i_dialog->getMessage() == 0x621) {
            save->dataWrite();
            save->mMenuProc = dMenu_save_c::PROC_SAVE_WAIT;
            dComIfGs_gameStart();
            return 0;
        }
        dHdDialog_c::startSe(9);
        // the first time with a word more about it
        u8& isExplained = g_dComIfG_gameInfo.info.getSavedata().getTagUse().field_0x163[0];
        if (!isExplained) {
            setReportMessage(i_dialog, 0x620);
            isExplained = true;
        } else {
            setReportMessage(i_dialog, 0x621);
        }
        return 1;
    }

    if (result.isIn(nn::Result::MODULE_NFP_e, 0x11D00, 0x12200)) {
        if (i_dialog->getMessage() == 0x622) {
            setReportMessage(i_dialog, 0x61F);
            i_dialog->setContinue();
            return 1;
        }
        dHdDialog_c::startSe(1);
        setReportMessage(i_dialog, 0x622);
        return 1;
    }

    if (result.isIn(nn::Result::MODULE_GAME_e, 3, 4)) {
        dHdDialog_c::startSe(7);
        reportAskAgain(save);
        i_dialog->setType(0);
        return 0;
    }

    if (l_defaultCallback(i_dialog, i_save)) {
        return 1;
    }
    if (!i_dialog->mResult.isSuccess()) {
        reportAskAgain(save);
        i_dialog->setType(0);
        return 0;
    }
    dHdDialog_c::startSe(5);
    setReportMessage(i_dialog, 0x61F);
    i_dialog->setContinue();
    return 1;
}

void dMenu_save_c::reportSend() {
    if (yesnoMenuMoveAnm() == true) {
        const dSv_losRecord_c& record = g_dComIfG_gameInfo.info.getSavedata().getTagUse().mLosRecord;
        dHdNfp_getQuickStart()->mLevel = record.mFloor;
        dHdNfp_getQuickStart()->mLife = record.mLife;
        dHdNfp_getQuickStart()->mMaxLife = record.mMaxLife;
        mpDialog->setType(5);
        mpDialog->setCallback(l_reportCallback, this);
        mpDialog->setWriteData(dHdNfp_WRITE_RECORD_e, dHdFigure_getTagId());
        dHdDialog_c::startSe(5);
        setReportMessage(mpDialog, 0x61F);
        mMenuProc = PROC_REPORT_WAIT_NONE;
    }
}

void dMenu_save_c::reportWaitNone() {}

void dMenu_save_c::reportCursorShow2() {
    if (yesnoMenuMoveAnm() == true) {
        yesnoCursorShow();
        mMenuProc = PROC_REPORT_QUESTION2;
    }
}

void dMenu_save_c::reportQuestion2() {
    bool isBack = dMw_B_TRIGGER();
    bool isSelected = errYesNoSelect(0, 1);

    if (isBack || (isSelected && mYesNoCursor == CURSOR_NO)) {
        mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);
        yesnoMenuMoveAnmInitSet(2099, 2089, 0);
        mpReport->clearMessage();
        backTxtSet(0);
        mMenuProc = PROC_REPORT_ACCEPT;
    } else if (isSelected) {
        mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
        mWaitTimer = 0;
        dataWrite();
        mMenuProc = PROC_SAVE_WAIT;
        dComIfGs_gameStart();
    }
}

void dMenu_save_c::reportAccept() {
    if (yesnoMenuMoveAnm() == true) {
        yesnoMenuMoveAnmInitSet(2089, 2099, 0);
        mpReport->setMessage(0x4ED);
        mMenuProc = PROC_REPORT_CURSOR_SHOW;
    }
}

// HD: puts both buttons back to where they start
void dMenu_save_c::yesnoReset(u8 i_type) {
    for (int i = 0; i < 2; i++) {
        mNoYesBase[i]->setAlpha(0);
        mNoYesGold[i]->setAlpha(0);
        mNoYesGold2[i]->setAlpha(0);
        field_0x40->setFrame(YnSelStartFrameTbl[i][i_type]);
        mpNoYes[i]->getPanePtr()->setAnimation(field_0x40);
        mpNoYes[i]->getPanePtr()->animationTransform();
        mpNoYes[i]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
    }
}

// HD: a debug value can set the use for every caller
void dMenu_save_c::setUseType(u8 type) {
    if (l_useType >= 0) {
        mUseType = l_useType;
    } else {
        mUseType = type;
    }
}

bool dMenu_save_c::isTouch() {
    return func_02BDE9B0() || func_02BDE9F8();
}

void dMenu_save_c::_draw() {}

void dMenu_save_c::_draw2() {
    if (field_0x21a1 == 0) {
        if (mDisplayMenu) {
            dComIfGd_set2DOpa(&mSaveSel);

            for (int i = 0; i < 3; i++) {
                mFileInfo[i]->_draw();
            }
            mpAmiibo->draw();
            mpReport->draw();
            dComIfGd_set2DOpa(mSelIcon);
            dComIfGd_set2DOpa(&mMenuSaveExplain);
        }

        if (mWarning != NULL) {
            mWarning->_draw();
        }
    }
}

dDlst_MenuSaveExplain_c::~dDlst_MenuSaveExplain_c() {
    delete mpScrn;
}

void dDlst_MenuSaveExplain_c::draw() {
    mpScrn->draw(0.0f, 0.0f, dComIfGp_getCurrentGrafPort());
}

void dDlst_MenuSave_c::draw() {
    Scr->draw(0.0f, 0.0f, dComIfGp_getCurrentGrafPort());
    if (field_0x14 != NULL) {
        mMsgString->drawOutFont(field_0x14, -1.0f);
    }
}

// HD: new, the guide with the A and B buttons
void dMenu_save_c::screenSetGuide() {
    mMenuSaveExplain.mpScrn = new J2DScreen();
    mMenuSaveExplain.mpScrn->setPriority("zelda_file_select_icon_parts_revo.blo", 0x20000, mpArchive);

    mGuideAbtnPane = new CPaneMgr(mMenuSaveExplain.mpScrn, MULTI_CHAR('g_abtn_n'), 0, NULL);
    mGuideAbtnPane->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX, g_drawHIO.mCollectScreen.mButtonAPosY);
    mGuideAbtnPane->scale(g_drawHIO.mCollectScreen.mButtonAScale, g_drawHIO.mCollectScreen.mButtonAScale);

    mGuideAtxtPane = new CPaneMgr(mMenuSaveExplain.mpScrn, MULTI_CHAR('a_text_n'), 0, NULL);
    mGuideAtxtPane->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX, g_drawHIO.mCollectScreen.mButtonATextPosY);
    mGuideAtxtPane->scale(g_drawHIO.mCollectScreen.mButtonATextScale, g_drawHIO.mCollectScreen.mButtonATextScale);

    // B is moved like A
    mGuideBbtnPane = new CPaneMgr(mMenuSaveExplain.mpScrn, MULTI_CHAR('g_bbtn_n'), 0, NULL);
    mGuideBbtnPane->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX, g_drawHIO.mCollectScreen.mButtonAPosY);
    mGuideBbtnPane->scale(g_drawHIO.mCollectScreen.mButtonAScale, g_drawHIO.mCollectScreen.mButtonAScale);

    mGuideBtxtPane = new CPaneMgr(mMenuSaveExplain.mpScrn, MULTI_CHAR('b_text_n'), 0, NULL);
    mGuideBtxtPane->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX, g_drawHIO.mCollectScreen.mButtonATextPosY);
    mGuideBtxtPane->scale(g_drawHIO.mCollectScreen.mButtonATextScale, g_drawHIO.mCollectScreen.mButtonATextScale);

    dPaneClass_showNullPane(mMenuSaveExplain.mpScrn);

    mAcceptTxt[0] = (J2DTextBox*)mMenuSaveExplain.mpScrn->search(MULTI_CHAR('cont_at1'));
    mBackTxt[0] = (J2DTextBox*)mMenuSaveExplain.mpScrn->search(MULTI_CHAR('cont_bt1'));
    mAcceptBtn = (J2DPicture*)mMenuSaveExplain.mpScrn->search(MULTI_CHAR('a_btn_cp'));
    mBackBtn = (J2DPicture*)mMenuSaveExplain.mpScrn->search(MULTI_CHAR('b_btn_cp'));
    mAcceptTxt[0]->setFont(mDoExt_getMesgFont());
    mBackTxt[0]->setFont(mDoExt_getMesgFont());
    mAcceptTxt[0]->setString(0x20, "");
    mBackTxt[0]->setString(0x20, "");

    mAcceptTxt[1] = (J2DTextBox*)mMenuSaveExplain.mpScrn->search(MULTI_CHAR('cont_at'));
    mBackTxt[1] = (J2DTextBox*)mMenuSaveExplain.mpScrn->search(MULTI_CHAR('cont_bt'));
    mAcceptBtn = (J2DPicture*)mMenuSaveExplain.mpScrn->search(MULTI_CHAR('a_btn_cp'));
    mBackBtn = (J2DPicture*)mMenuSaveExplain.mpScrn->search(MULTI_CHAR('b_btn_cp'));
    mAcceptTxt[1]->setFont(mDoExt_getMesgFont());
    mBackTxt[1]->setFont(mDoExt_getMesgFont());
    mAcceptTxt[1]->setString(0x20, "");
    mBackTxt[1]->setString(0x20, "");
}
