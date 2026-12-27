#include "d/dolzel_rel.h" // IWYU pragma: keep

#include "d/actor/d_a_title.h"
#include "d/d_hd_screen.h"
#include "d/d_input_action.h"
#include "d/d_msg_scrn_base.h"
#include "d/d_map_gx.h"
#include "d/d_s_logo.h"
#include "d/d_s_play.h"
#include "d/d_demo.h"
#include "d/d_pane_class_alpha.h"
#include "d/d_menu_collect.h"
#include "DebugAutoTest.h"
#include "m_Do/m_Do_MemCard.h"
#include "m_Do/m_Do_MemCardRWmng.h"
#include "m_Do/m_Do_Reset.h"
#include "m_Do/m_Do_controller_pad.h"
#include "d/d_com_inf_game.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "f_op/f_op_overlap_mng.h"
#include "f_op/f_op_msg_mng.h"
#include "f_op/f_op_scene_mng.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "m_Do/m_Do_graphic.h"
#include <cstring>

// HD: three groups of position and size, not only the one of "Press Start"
class daTit_HIO_c {
public:
    daTit_HIO_c();

    /* 0x00 */ s8 id;
    /* 0x04 */ f32 mPSScaleX;
    /* 0x08 */ f32 mPSScaleY;
    /* 0x0C */ f32 mPSPosX;
    /* 0x10 */ f32 mPSPosY;
    /* 0x14 */ f32 field_0x14;
    /* 0x18 */ f32 field_0x18;
    /* 0x1C */ f32 field_0x1c;
    /* 0x20 */ f32 field_0x20;
    /* 0x24 */ f32 field_0x24;
    /* 0x28 */ f32 field_0x28;
    /* 0x2C */ f32 field_0x2c;
    /* 0x30 */ f32 field_0x30;
    /* 0x34 */ f32 field_0x34;
    /* 0x38 */ f32 field_0x38;
    /* 0x3C */ f32 field_0x3c;
    /* 0x40 */ f32 field_0x40;
    /* 0x44 */ u8 mAppear;
    /* 0x45 */ u8 mArrow;
    /* 0x46 */ u8 field_0x46;

    virtual ~daTit_HIO_c() {}
};

// HD: what the reader for figures (amiibo) found when the game was started with one
struct dHdNfpQuickStart_c {
    /* 0x00 */ u8 mUserId[0x10];
    /* 0x10 */ s8 mPlace;  // low half: the file, high half: the controller; negative: none
};

int dHdNfp_getState();
bool dHdNfp_start();
void dHdNfp_stop();
void dHdNfp_init();
dHdNfpQuickStart_c* dHdNfp_getQuickStart();

// the system's account library
extern "C" s32 GetUuid__Q2_2nn3actFP7ACTUuid(u8* o_id);

int l_defaultCallback(dHdDialog_c* i_dialog, void* i_arg);
bool dHdUiMgr_isRegist(dHdUiMgr_c* i_mgr, dHdUiHandle_c* i_handle);
int dHdController_findUser(dHdController_c* i_controller, dInputState_c* i_state);  // which controller did it
void dHdPad_startRumble(const u16* i_wave, int i_mode);
void dComIfGp_setHeartColorChange(bool i_change);
void dScnName_openGame(u8 i_dataNo, bool i_isSaved);
void DebugAutoTest_Title();
extern u8 l_fileSelFlag_10163795;  // the start with a figure is allowed
extern int l_demoSkip_1011DB64;

static dHdUiHandle_c l_titleUi;

static daTit_HIO_c g_daTitHIO;

static u8 const lit_3772[12] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

#if VERSION == VERSION_GCN_PAL
static char const l_arcName[] = "TitlePal";
#else
static char const l_arcName[] = "Title";
#endif

daTit_HIO_c::daTit_HIO_c() {
    mPSScaleX = 1.0f;
    mPSScaleY = 1.0f;

    // HD: the place depends on the language
    switch (dComIfGp_getLanguage()) {
    case 0:
    case 1:
    case 4:
    case 5:
    case 8:
        mPSPosX = 302.0f;
        break;
    case 2:
        mPSPosX = 327.0f;
        break;
    case 3:
        mPSPosX = 309.0f;
        break;
    }

    mPSPosY = 218.0f;
    field_0x14 = 1.0f;
    field_0x18 = -78.0f;
    field_0x1c = -1.0f;
    field_0x20 = 1.0f;
    field_0x24 = 9.0f;
    field_0x28 = -2.0f;
    field_0x2c = 1.0f;
    field_0x30 = 40.0f;
    field_0x34 = -2.0f;
    field_0x38 = 1.0f;
    field_0x3c = 69.0f;
    field_0x40 = -1.0f;
    mAppear = 15;
    mArrow = 60;
    field_0x46 = 15;
}

int daTitle_c::CreateHeap() {
    J3DModelData* modelData = (J3DModelData*)dComIfG_getObjectRes(l_arcName, 10);
    JUT_ASSERT(258, modelData);
    mpModel = mDoExt_J3DModel__create(modelData, 0x80000, 0x11000285);

    if (mpModel == NULL) {
        return 0;
    }

    int res = mBck.init((J3DAnmTransform*)dComIfG_getObjectRes(l_arcName, 7), 1, 0, 2.0f, 0, -1, false);
    JUT_ASSERT(276, res == 1);

    res = mBpk.init(modelData, (J3DAnmColor*)dComIfG_getObjectRes(l_arcName, 13), 1, 0, 2.0f, 0, -1);
    JUT_ASSERT(283, res == 1);

    res = mBrk.init(modelData, (J3DAnmTevRegKey*)dComIfG_getObjectRes(l_arcName, 16), 1, 0, 2.0f, 0, -1);
    JUT_ASSERT(290, res == 1);

    res = mBtk.init(modelData, (J3DAnmTextureSRTKey*)dComIfG_getObjectRes(l_arcName, 19), 1, 0, 2.0f, 0, -1);
    JUT_ASSERT(297, res == 1);

    return 1;
}

static procFunc daTitleProc[7] = {
    &daTitle_c::loadWait_proc, &daTitle_c::logoDispWait, &daTitle_c::logoDispAnm,
    &daTitle_c::keyWait, &daTitle_c::nextScene_proc, &daTitle_c::fastLogoDisp,
    &daTitle_c::quickStart,
};

int daTitle_c::create() {
    fopAcM_ct(this, daTitle_c);
    
    int phase_state = dComIfG_resLoad(&mPhaseReq, l_arcName);
    if (phase_state != cPhs_COMPLEATE_e) {
        return phase_state;
    }

    if (!fopAcM_entrySolidHeap(this, createHeapCallBack, 0x4000)) {
        return cPhs_ERROR_e;
    }

    mpMount = mDoDvdThd_mountArchive_c::create("/res/Layout/Title2D.arc", 0, NULL);
    mIsDispLogo = 0;
    field_0x5f9 = 0;

    m2DHeap = JKRCreateExpHeap(0x8000, mDoExt_getGameHeap(), false);
    JUT_ASSERT(345, m2DHeap != NULL);

    // HD
    g_mapNotMirrored = true;
    dComIfGp_setHeartColorChange(false);
    mpDialog = new dHdDialog_c(2, 1, -77.5f, 433.5f);
    mpDialog->setType(4);
    mpDialog->setCallback(dialogCallback, this);
    mQuickStartState = QUICK_START_NONE_e;

    loadWait_init();

    if (dHdNfp_getState() == 0) {
        dHdNfp_init();
    }

    g_daTitHIO.id = mDoHIO_CREATE_CHILD("タイトルロゴ", &g_daTitHIO);

    return phase_state;
}

// HD: the start with a figure (amiibo). The file it names is loaded behind the logo.
static int l_compareId(const u8* i_a, const u8* i_b, u32 i_size) {
    for (u32 i = 0; i < i_size; i++) {
        if (i_a[i] != i_b[i]) {
            return i_a[i] - i_b[i];
        }
    }
    return 0;
}

// whether the file can be played: its sum is right and it has a name
static bool l_isValidSave(void* i_data) {
    if (!mDoMemCdRWm_TestCheckSumGameData(i_data)) {
        return false;
    }

    dSv_save_c save;
    memcpy(&save, i_data, sizeof(dSv_save_c));
    return strlen(save.getPlayer().getPlayerInfo().getPlayerName()) != 0;
}

void daTitle_c::quickStartInit() {
    dHdNfpQuickStart_c* data = dHdNfp_getQuickStart();
    int controller = (data->mPlace >> 4) > 0 ? dHdController_c::HYBRID_PRO_e : dHdController_c::DRC_e;

    if (data->mPlace < 0 || (data->mPlace & 0xF) >= 3) {
        setQuickStartProc();
        mQuickStartState = QUICK_START_NO_FILE_e;
        return;
    }

    u8 id[0x10];
    if (GetUuid__Q2_2nn3actFP7ACTUuid(id) >= 0 && l_compareId(id, data->mUserId, sizeof(id)) != 0) {
        setQuickStartProc();
        mQuickStartState = QUICK_START_OTHER_USER_e;
        return;
    }

    mQuickStartState = QUICK_START_LOAD_e;
    dHdController_c::setRequest(controller);
    mQuickStartController = controller;
    g_mDoMemCd_control.load(data->mPlace & 0xF, FALSE);
    setQuickStartProc();
}

void daTitle_c::quickStartEnd() {
    if (mProcID == 6) {
        mQuickStartState = QUICK_START_NONE_e;
        mProcID = mQuickStartProc;
    }
}

// the parts of the system's result codes
static u32 l_getResultModule(s32 i_result) {
    return (i_result & (((i_result >> 27) & 3) == 3 ? 0x7F00000 : 0x1FF00000)) >> 20;
}

static int l_getResultCode(s32 i_result) {
    return i_result & (((i_result >> 27) & 3) == 3 ? 0x3FF : 0xFFFFF);
}

int daTitle_c::dialogCallback(dHdDialog_c* i_dialog, void* i_arg) {
    daTitle_c* i_this = (daTitle_c*)i_arg;
    s32 result = i_dialog->mResult;

    if (result >= 0) {
        if (i_this->mProcID != 6) {
            i_this->quickStartInit();
        }

        if (i_this->mQuickStartState <= QUICK_START_OPEN_e) {
            return 0;
        }

        int message = 0x5F9;
        if (i_this->mQuickStartState == QUICK_START_OTHER_USER_e) {
            message = 0x5FB;
        } else if (i_this->mQuickStartState == QUICK_START_CONTROLLER_e) {
            message = 0x156;
        }

        if (i_dialog->mpWindow->mMessage == 0x156 &&
            dHdController_c::getInstance()->isConnected(dHdController_c::PRO_e))
        {
            dHdDialog_c::startSe(6);
            i_this->mQuickStartState = QUICK_START_LOAD_e;
            return 0;
        }

        if (message == 0x5F9 && i_dialog->mpWindow->mMessage == message) {
            if (!mDoRst::isReset()) {
                dHdDialog_c::startSe(6);
                mDoRst::onReset();
                i_this->quickStartEnd();
            }
            return 1;
        }

        dHdDialog_c::startSe(5);
        i_dialog->mpWindow->setText(message);
        i_dialog->mpWindow->setButtons(dHdDialogWindow_c::TEXT_NONE_e, dHdDialogWindow_c::TEXT_NONE_e,
                                       dHdDialogWindow_c::TEXT_NONE_e, -1);
        i_dialog->open(1);
        if (message == 0x5FB) {
            i_dialog->field_0x30 = true;
            i_this->quickStartEnd();
        }
        return 1;
    }

    if (l_getResultModule(result) == 0x1B && l_getResultCode(result) >= 0xFF00 && l_getResultCode(result) < 0x10400) {
        if (!l_defaultCallback(i_dialog, i_arg) && !mDoRst::isReset()) {
            mDoRst::onReset();
        }
        return 1;
    }

    if (l_getResultModule(result) == 0x7E && l_getResultCode(result) >= 3 && l_getResultCode(result) < 4) {
        if (!mDoRst::isReset()) {
            dHdDialog_c::startSe(6);
            mDoRst::onReset();
        }
        return 1;
    }

    return l_defaultCallback(i_dialog, i_arg);
}

int daTitle_c::createHeapCallBack(fopAc_ac_c* actor) {
    daTitle_c* i_this = (daTitle_c*)actor;
    return i_this->CreateHeap();
}

int daTitle_c::Execute() {
    mDoGph_gInf_c::resetDimming();

    // HD: a figure is only looked for while the logo is there
    bool isFade = mDoGph_gInf_c::getFader()->getStatus() != 1;
    bool isWait = mProcID != 0 && mProcID != 4 && mProcID != 6;
    mpDialog->move(l_fileSelFlag_10163795 && isWait && !isFade && !fopOvlpM_IsPeek() && !mDoRst::isReset());

    if (fopOvlpM_IsPeek()) {
        return 1;
    }

    dMenu_Collect3D_c::setViewPortOffsetY(0.0f);

    if (mDoRst::isReset()) {
        return 1;
    }

    (this->*daTitleProc[mProcID])();
    KeyWaitAnm();
    l_demoSkip_1011DB64 = 0;

    return 1;
}

void daTitle_c::KeyWaitAnm() {
    if (field_0x5f9 != 0) {
        if (field_0x604 == 0) {
            if (field_0x5fa != 0) {
                field_0x600->alphaAnime(g_daTitHIO.mArrow, 0, 255, 0);
            } else {
                field_0x600->alphaAnimeLoop(g_daTitHIO.mArrow, 255, 128, 0);
            }

            if (field_0x600->getAlpha() == 255) {
                if (field_0x5fa != 0) {
                    field_0x5fa = 0;
                }
                field_0x604 = g_daTitHIO.field_0x46;
            }
        }

        if (field_0x604 != 0) {
            field_0x604--;
        }
    }
}

void daTitle_c::loadWait_init() {
    mProcID = 0;
}

void daTitle_c::loadWait_proc() {
    if (mpMount->sync()) {
        mpHeap = mDoExt_setCurrentHeap(m2DHeap);

        mpFont = mDoExt_getMesgFont();

        mTitle.Scr = new J2DScreen();
        JUT_ASSERT(529, mTitle.Scr != NULL);

        // HD: one layout for all controllers, with one text for "Press Start" and one more
        mTitle.Scr->setPriority("zelda_press_start_ab_revo.blo", 0x100000, mpMount->getArchive());

        J2DTextBox* text[2];
        text[0] = (J2DTextBox*)mTitle.Scr->search(MULTI_CHAR('t_s_00'));
        text[1] = (J2DTextBox*)mTitle.Scr->search('t_o');

        for (int i = 0; i < 2; i++) {
            text[i]->setFont(mpFont);
            text[i]->setString("");
            fopMsgM_messageGet(text[i]->getStringPtr(), 100);
        }

        field_0x600 = new CPaneMgrAlpha(mTitle.Scr, MULTI_CHAR('n_all'), 2, NULL);
        field_0x600->setAlpha(0);

        JKRSetCurrentHeap(mpHeap);
        logoDispWaitInit();
    }
}

void daTitle_c::logoDispWaitInit() {
    mProcID = 1;

    // HD
    if (l_titleUi.mpEntry == NULL) {
        dHdUiHandle_c handle;
        handle.mpName = "FrontEnd";
        handle.field_0x08 = 0;
        g_dHdUiMgr->find(&handle, "FrontEnd");
        l_titleUi = handle;
    }
    g_dHdUiMgr->regist(&l_titleUi);
    dHdController_c::getInstance()->select(5);
}

void daTitle_c::logoDispWait() {
    // HD: a named input
    static dInputAction_c l_finishAttract("Finish Attract");

    if (l_finishAttract.get()->checkHold() && (mpDialog == NULL || !mpDialog->isActive())) {
        fastLogoDispInit();
    } else if (DebugAutoTest_IsRunning()) {
        DebugAutoTest_Title();
    } else if (getDemoPrm() == 1) {
        logoDispAnmInit();
    }
}

void daTitle_c::logoDispAnmInit() {
    mBck.setPlaySpeed(1.0f);
    mBpk.setPlaySpeed(1.0f);
    mBrk.setPlaySpeed(1.0f);
    mBtk.setPlaySpeed(1.0f);
    mIsDispLogo = 1;
    mProcID = 2;
}

void daTitle_c::logoDispAnm() {
    mBck.play();
    mBpk.play();
    mBrk.play();
    mBtk.play();

    if (mBrk.isStop() && mBtk.isStop() && mBck.isStop() && mBpk.isStop()) {
        field_0x600->alphaAnimeStart(0);
        field_0x604 = 0;
        field_0x5f9 = 1;
        field_0x5fa = 1;
        keyWaitInit();
    }
}

void daTitle_c::keyWaitInit() {
    mProcID = 3;
}

void daTitle_c::keyWait() {
    // HD: a named input, and the controller that was used is remembered
    static dInputAction_c l_startGame("Start Game");

    if (l_startGame.get()->checkTrig() && (mpDialog == NULL || !mpDialog->isActive())) {
        int user = dHdController_findUser(dHdController_c::getInstance(), l_startGame.get());
        dHdController_c::getInstance()->field_0x18 = user;

        if (dComIfGs_checkOptVibration()) {
            static u8 l_wave[4];
            l_wave[0] = 0;
            l_wave[1] = 8;
            l_wave[2] = 0xFB;
            l_wave[3] = 0x40;
            dHdPad_startRumble((const u16*)l_wave, 0);
        }

        mDoAud_seStart(Z2SE_TITLE_ENTER, NULL, 0, 0);
        g_dHdUiMgr->release(&l_titleUi);
        nextScene_init();
    }
}

void daTitle_c::nextScene_init() {
    mProcID = 4;
}

void daTitle_c::nextScene_proc() {
    scene_class* playScene;

    if (!fopOvlpM_IsPeek() && !mDoRst::isReset()) {
        playScene = fopScnM_SearchByID(dStage_roomControl_c::getProcID());
        JUT_ASSERT(706, playScene != NULL);

        #if DEBUG
        if (!dScnLogo_c::isOpeningCut())
        #endif
        {
            fopScnM_ChangeReq(playScene, fpcNm_NAME_SCENE_e, 0, 5);
        }
        #if DEBUG
        else {
            fopScnM_ChangeReq(playScene, fpcNm_MENU_SCENE_e, 0, 5);
            dComIfGs_init();
            dComIfG_playerStatusD();
        }
        #endif

    }
}

void daTitle_c::fastLogoDispInit() {
    mBck.setFrame(mBck.getEndFrame() - 1.0f);
    mBpk.setFrame(mBpk.getEndFrame() - 1.0f);
    mBrk.setFrame(mBrk.getEndFrame() - 1.0f);
    mBtk.setFrame(mBtk.getEndFrame() - 1.0f);

    field_0x600->alphaAnimeStart(0);
    field_0x604 = 0;
    mWaitTimer = 30;
    mProcID = 5;
}

void daTitle_c::fastLogoDisp() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
        return;
    }

    field_0x5f9 = 1;
    field_0x5fa = 1;
    mIsDispLogo = 1;
    keyWaitInit();
}

// HD: waits for the file of the figure, then goes into the game
void daTitle_c::quickStart() {
    if (fopOvlpM_IsPeek() || mDoRst::isReset() || mQuickStartState != QUICK_START_LOAD_e) {
        return;
    }

    int slot = -1;
    s32 result = mDoMemCd_LoadSync(&slot, mQuickStartSave, sizeof(mQuickStartSave));
    if (result == 0) {
        return;
    }

    bool isValid = result == 1 && l_isValidSave(mQuickStartSave);
    if (!isValid) {
        dSv_save_c save;
        save.init();
        memcpy(mQuickStartSave, &save, sizeof(dSv_save_c));
    }

    dHdDialog_c::startSe(0);
    dHdController_c::setRequest((s8)mQuickStartController);
    dScnName_openGame(slot, isValid);
    mQuickStartState = QUICK_START_OPEN_e;
}

int daTitle_c::getDemoPrm() {
    dDemo_actor_c* demoActor = dDemo_c::getActor(demoActorID);
    dDemo_prm_c* prm;
    if (demoActor != NULL && demoActor->checkEnable(1) && (prm = demoActor->getPrm())) {
        JStudio::stb::TParseData_fixed<49> parser(prm->getData());
        TValueIterator_raw<u8> iter = parser.begin();
        return *iter;
    }

    return -1;
}

int daTitle_c::Draw() {
    // HD: nothing is drawn before the logo appears, and the logo is not turned in the mirrored game
    if (mIsDispLogo) {
        J3DModelData* modelData = mpModel->getModelData();
        cMtx_trans(mpModel->getBaseTRMtx(), 0.0f, 0.0f, -430.0f);
        if (g_mapNotMirrored) {
            mpModel->getBaseScale()->x = -1.0f;
        }

        mBck.entry(modelData);
        mBpk.entry(modelData);
        mBrk.entry(modelData);
        mBtk.entry(modelData);

        dComIfGd_setListItem3D();
        mDoExt_modelUpdateDL(mpModel);
        dComIfGd_setList();
        dComIfGd_set2DOpaTop(&mTitle);
    }

    dHdScreen_setMenuOnly(1);
    return 1;
}

int daTitle_c::Delete() {
    mDoHIO_DELETE_CHILD(g_daTitHIO.id);

    // HD
    if (dHdNfp_getState() != 2) {
        dHdNfp_stop();
    }
    if (dHdUiMgr_isRegist(g_dHdUiMgr, &l_titleUi)) {
        g_dHdUiMgr->release(&l_titleUi);
    }

    dComIfG_resDelete(&mPhaseReq, l_arcName);
    delete mTitle.Scr;
    delete field_0x600;
    
    mpMount->getArchive()->removeResourceAll();
    JKRUnmountArchive(mpMount->getArchive());
    delete mpMount;

    delete mpDialog;
    mpDialog = NULL;

    if (m2DHeap != NULL) {
        m2DHeap->destroy();
    }

    return 1;
}

static int daTitle_Draw(daTitle_c* i_this) {
    return i_this->Draw();
}

static int daTitle_Execute(daTitle_c* i_this) {
    return i_this->Execute();
}

static int daTitle_Delete(daTitle_c* i_this) {
    fpc_ProcID id = fopAcM_GetID(i_this);
    return i_this->Delete();
}

static int daTitle_Create(fopAc_ac_c* i_this) {
    daTitle_c* a_this = (daTitle_c*)i_this;
    fpc_ProcID id = fopAcM_GetID(i_this);
    return a_this->create();
}

void dDlst_daTitle_c::draw() {
    J2DGrafContext* ctx = dComIfGp_getCurrentGrafPort();
    Scr->draw(0.0f, 0.0f, ctx);
}

static actor_method_class l_daTitle_Method = {
    (process_method_func)daTitle_Create,
    (process_method_func)daTitle_Delete,
    (process_method_func)daTitle_Execute,
    (process_method_func)NULL,
    (process_method_func)daTitle_Draw,
};

actor_process_profile_definition g_profile_TITLE = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 7,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_TITLE_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daTitle_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_TITLE_e,
    /* Actor SubMtd */ &l_daTitle_Method,
    /* Status       */ fopAcStts_UNK_0x40000_e | fopAcStts_UNK_0x4000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};
