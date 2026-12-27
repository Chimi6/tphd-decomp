/**
 * d_menu_calibration.cpp
 * Wii Remote Calibration Option Menu
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_menu_calibration.h"
#include "d/d_com_inf_game.h"
#include "d/d_select_cursor.h"
#include "d/d_meter2_info.h"
#include "d/d_meter_HIO.h"
#include "d/d_msg_string.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "d/d_cursor_mng.h"
#include "d/d_hd_pad.h"
#include "d/d_menu_window.h"
#include "d/d_pane_class.h"
#include "m_Do/m_Do_graphic.h"
#include "m_Re/m_Re_controller_pad.h"
#include <cstring>

typedef void (dMenu_Calibration_c::*initFunc)();
static initFunc map_init_process[] = {
    &dMenu_Calibration_c::step1_wait_init, &dMenu_Calibration_c::step1_move_init,
    &dMenu_Calibration_c::step2_wait_init, &dMenu_Calibration_c::step2_move_init,
    &dMenu_Calibration_c::step3_wait_init, &dMenu_Calibration_c::step3_move_init,
};

typedef void (dMenu_Calibration_c::*moveFunc)();
static moveFunc map_move_process[] = {
    &dMenu_Calibration_c::step1_wait_move, &dMenu_Calibration_c::step1_move_move,
    &dMenu_Calibration_c::step2_wait_move, &dMenu_Calibration_c::step2_move_move,
    &dMenu_Calibration_c::step3_wait_move, &dMenu_Calibration_c::step3_move_move,
};

// HD: cursor of the touch screen
static dComIfG_inf_c::baseCsr_c* l_anmCsr;
static dCsr_mng_c::csr_c* l_csr;

/* puts a pane where the pointer is */
static void moveToPointer(CPaneMgr* i_pane, f32 i_baseX, f32 i_baseY) {
    const Vec2& pos = mReCPd::getDpd2DPos(PAD_1);
    i_pane->translate(pos.x - i_baseX, pos.y - i_baseY);
}

/* makes a pane as large as the distance to the screen says */
static void scaleToDistance(CPaneMgr* i_pane, u16 i_calibrateDist) {
    f32 dist = mReCPd::calibrateDist(i_calibrateDist);
    f32 scale = 0.0f;
    if (dist != 0.0f) {
        scale = mReCPd::m_pad[PAD_1].field_0x4[0].dist / dist;
    }
    i_pane->scale(scale, scale);
}

/* counts the frames of the blinking circles and gives their alpha */
static f32 getBlinkRate(s16* io_timer) {
    s16 frames = g_drawHIO.mCalibration.mFlashFrameNum;
    *io_timer = *io_timer + 1 < frames ? *io_timer + 1 : 0;

    s16 half = frames / 2;
    if (*io_timer < half) {
        return (f32)*io_timer / (f32)half;
    }
    return (f32)(frames - *io_timer) / (f32)half;
}

void dMenu_Calibration_c::screenSetMain() {
    static u64 const pos_tag[] = {
        MULTI_CHAR('mg_m2_n'), MULTI_CHAR('mg_m1_n'), MULTI_CHAR('mg_0_n'), MULTI_CHAR('mg_1_n'), MULTI_CHAR('mg_2_n'),
    };
    static u64 const text_tag[] = {
        MULTI_CHAR('mg_m2'), MULTI_CHAR('mg_m1'), MULTI_CHAR('mg_0'), MULTI_CHAR('mg_1'), MULTI_CHAR('mg_2'),
    };
    static u64 const text_ss_tag[] = {
        MULTI_CHAR('mg_m2ss'), MULTI_CHAR('mg_m1ss'), MULTI_CHAR('mg_0ss'), MULTI_CHAR('mg_1ss'), MULTI_CHAR('mg_2ss'),
    };
    static u64 const text_s_tag[] = {
        MULTI_CHAR('mg_m2s'), MULTI_CHAR('mg_m1s'), MULTI_CHAR('mg_0s'), MULTI_CHAR('mg_1s'), MULTI_CHAR('mg_2s'),
    };
    static u16 const text_id[] = {0x546, 0x545, 0x544, 0x543, 0x542};

    mpCalibrationMainScrn = new J2DScreen();
    mpCalibrationMainScrn->setPriority("zelda_calibration_main_parts.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mpCalibrationMainScrn);

    field_0x54 = new CPaneMgr(mpCalibrationMainScrn, MULTI_CHAR('n_all'), 2, NULL);
    field_0x58[0] = new CPaneMgr(mpCalibrationMainScrn, MULTI_CHAR('step_3'), 2, NULL);
    field_0x58[1] = new CPaneMgr(mpCalibrationMainScrn, MULTI_CHAR('step_1'), 2, NULL);
    field_0x58[2] = new CPaneMgr(mpCalibrationMainScrn, MULTI_CHAR('step_2'), 2, NULL);

    field_0x64 = new CPaneMgr(mpCalibrationMainScrn, MULTI_CHAR('b_point1'), 0, NULL);
    Vec point = field_0x64->getGlobalVtxCenter(true, 0);
    field_0xd4 = point.x;
    field_0xd8 = point.y;

    for (int i = 0; i < 5; i++) {
        field_0x68[i] = new CPaneMgr(mpCalibrationMainScrn, pos_tag[i], 0, NULL);

        J2DTextBox* text[3];
        text[0] = (J2DTextBox*)mpCalibrationMainScrn->search(text_tag[i]);
        text[1] = (J2DTextBox*)mpCalibrationMainScrn->search(text_ss_tag[i]);
        text[2] = (J2DTextBox*)mpCalibrationMainScrn->search(text_s_tag[i]);
        text[0]->getFontSize(field_0xac[i]);

        for (int j = 0; j < 3; j++) {
            text[j]->setFont(mDoExt_getMesgFont());
            text[j]->setString(8, "");
            mpMsgString->getString(text_id[i], text[j], NULL, NULL, NULL, 0);
        }
    }

    field_0x7c = new CPaneMgr(mpCalibrationMainScrn, MULTI_CHAR('orang_1n'), 2, NULL);
    field_0x80 = new CPaneMgr(mpCalibrationMainScrn, MULTI_CHAR('mg_1_n1'), 0, NULL);
    field_0x84 = new CPaneMgr(mpCalibrationMainScrn, MULTI_CHAR('mg_sel_c'), 0, NULL);
    ((J2DTextBox*)field_0x84->getPanePtr())->setFont(mDoExt_getMesgFont());
    ((J2DTextBox*)field_0x84->getPanePtr())->setString(8, "");
    mpMsgString->getString(text_id[mCalibrationValue + 2], (J2DTextBox*)field_0x84->getPanePtr(), NULL, NULL, NULL, 0);
    field_0x80->getPanePtr()->move(field_0x68[mCalibrationValue + 2]->getPanePtr()->getBounds().i.x,
                                   field_0x68[mCalibrationValue + 2]->getPanePtr()->getBounds().i.y);

    field_0x88 = new CPaneMgr(mpCalibrationMainScrn, MULTI_CHAR('obi_p'), 0, NULL);
    field_0xdc = field_0x88->getGlobalPosX() + field_0x88->getPanePtr()->getWidth() * 0.5f - field_0x88->getGlobalPosX();
    setBarWidth();

    field_0x8c = new CPaneMgr(mpCalibrationMainScrn, MULTI_CHAR('b_point'), 0, NULL);
    point = field_0x8c->getGlobalVtxCenter(true, 0);
    field_0xe0 = point.x;
    field_0xe4 = point.y;
    field_0x90 = new CPaneMgr(mpCalibrationMainScrn, MULTI_CHAR('orange_n'), 2, NULL);

    static u64 const step_tag[] = {MULTI_CHAR('step00'), MULTI_CHAR('step01'), MULTI_CHAR('step02')};
    for (int i = 0; i < 3; i++) {
        mpStepString[i] = (J2DTextBox*)mpCalibrationMainScrn->search(step_tag[i]);
        mpStepString[i]->setFont(mDoExt_getSubFont());
        mpStepString[i]->setString(0x20, "");
    }

    static u64 const explain_tag[] = {MULTI_CHAR('f_mg_00'), MULTI_CHAR('f_mg_01'), MULTI_CHAR('f_mg_02')};
    static u64 const explain_hide_tag[] = {MULTI_CHAR('mg_00'), MULTI_CHAR('mg_01'), MULTI_CHAR('mg_02')};
    for (int i = 0; i < 3; i++) {
        mpExplainString[i] = (J2DTextBox*)mpCalibrationMainScrn->search(explain_tag[i]);
        mpCalibrationMainScrn->search(explain_hide_tag[i])->hide();
        mpExplainString[i]->resize(mpExplainString[i]->getWidth() * 1.2f, mpExplainString[i]->getHeight());
        mpExplainString[i]->setFont(mDoExt_getMesgFont());
        mpExplainString[i]->setString(0x200, "");
    }

    for (int i = 0; i < 3; i++) {
        field_0x58[i]->setAlphaRate(0.0f);
    }

    l_anmCsr = new dComIfG_inf_c::baseCsr_c(0, "LEGACY_cursor");
    l_anmCsr->create();
    l_csr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    l_csr->set(l_anmCsr, 0, 0xFF, 0);
    dCsr_mng_c::entryCsr(l_csr);
}

void dMenu_Calibration_c::screenSetDoIcon() {
    static u64 const text_a_tag[] = {
        MULTI_CHAR('cont_at1'), MULTI_CHAR('cont_at2'), MULTI_CHAR('cont_at3'), MULTI_CHAR('cont_at4'), MULTI_CHAR('cont_at'),
    };
    static u64 const text_b_tag[] = {
        MULTI_CHAR('cont_bt1'), MULTI_CHAR('cont_bt2'), MULTI_CHAR('cont_bt3'), MULTI_CHAR('cont_bt4'), MULTI_CHAR('cont_bt'),
    };

    mpDoIconPartsScrn = new J2DScreen();
    mpDoIconPartsScrn->setPriority("zelda_collect_soubi_do_icon_parts_revo.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mpDoIconPartsScrn);

    field_0x94 = new CPaneMgr(mpDoIconPartsScrn, MULTI_CHAR('g_abtn_n'), 0, NULL);
    field_0x9c = new CPaneMgr(mpDoIconPartsScrn, MULTI_CHAR('a_text_n'), 0, NULL);
    field_0x98 = new CPaneMgr(mpDoIconPartsScrn, MULTI_CHAR('g_bbtn_n'), 0, NULL);
    field_0xa0 = new CPaneMgr(mpDoIconPartsScrn, MULTI_CHAR('b_text_n'), 0, NULL);

    for (int i = 0; i < 5; i++) {
        mpAButtonString[i] = (J2DTextBox*)mpDoIconPartsScrn->search(text_a_tag[i]);
        mpBButtonString[i] = (J2DTextBox*)mpDoIconPartsScrn->search(text_b_tag[i]);
        mpAButtonString[i]->setFont(mDoExt_getMesgFont());
        mpBButtonString[i]->setFont(mDoExt_getMesgFont());
        mpAButtonString[i]->setString(0x20, "");
        mpBButtonString[i]->setString(0x20, "");
    }
}

/* the bar in the middle of the screen, as wide as the sensor bar should look */
void dMenu_Calibration_c::setBarWidth() {
    field_0x88->getPanePtr()->resize(mCalibrateDist, field_0x88->getPanePtr()->getHeight());
    field_0x88->getPanePtr()->move((field_0x88->getInitPosX() + field_0xdc) - (f32)mCalibrateDist * 0.5f,
                                   field_0x88->getInitPosY());
}

dMenu_Calibration_c::~dMenu_Calibration_c() {
    dMw_closeMenuUi();

    delete mpMsgString;
    mpMsgString = NULL;
    delete mpSelectCursor;
    mpSelectCursor = NULL;
    delete mpCalibrationMainScrn;
    mpCalibrationMainScrn = NULL;
    delete field_0x54;
    field_0x54 = NULL;

    for (int i = 0; i < 3; i++) {
        delete field_0x58[i];
        field_0x58[i] = NULL;
    }

    for (int i = 0; i < 5; i++) {
        delete field_0x68[i];
        field_0x68[i] = NULL;
    }

    delete field_0x64;
    field_0x64 = NULL;
    delete field_0x7c;
    field_0x7c = NULL;
    delete field_0x80;
    field_0x80 = NULL;
    delete field_0x84;
    field_0x84 = NULL;
    delete field_0x88;
    field_0x88 = NULL;
    delete field_0x8c;
    field_0x8c = NULL;
    delete field_0x90;
    field_0x90 = NULL;

    dCsr_mng_c::releaseCsr(l_csr);
    delete l_csr;
    l_csr = NULL;
    delete l_anmCsr;
    l_anmCsr = NULL;

    delete mpDoIconPartsScrn;
    mpDoIconPartsScrn = NULL;

    if (field_0x94 != NULL) {
        delete field_0x94;
        field_0x94 = NULL;
    }

    if (field_0x9c != NULL) {
        delete field_0x9c;
        field_0x9c = NULL;
    }

    if (field_0x98 != NULL) {
        delete field_0x98;
        field_0x98 = NULL;
    }

    if (field_0xa0 != NULL) {
        delete field_0xa0;
        field_0xa0 = NULL;
    }
}

void dMenu_Calibration_c::_move() {
    u8 last_process = mProcess;
    (this->*map_move_process[mProcess])();

    if (last_process != mProcess) {
        (this->*map_init_process[mProcess])();
    }

    setHIO(false);
}

void dMenu_Calibration_c::_draw() {
    J2DGrafContext* graf = dComIfGp_getCurrentGrafPort();
    mpCalibrationMainScrn->draw(0.0f, 0.0f, graf);

    if (mProcess == PROC_STEP1_MOVE) {
        mpSelectCursor->draw();
    }

    mpDoIconPartsScrn->draw(0.0f, 0.0f, graf);
}

void dMenu_Calibration_c::step1_wait_move() {
    s16 open_frames = g_drawHIO.mCalibration.mOpenFrames;
    field_0xfa++;

    if (field_0xfa >= open_frames) {
        field_0x58[0]->setAlphaRate(1.0f);
        field_0x7c->setAlphaRate(0.0f);
        field_0x58[1]->setAlphaRate(0.0f);
        mpSelectCursor->setAlphaRate(1.0f);
        mpSelectCursor->onPlayAnime(0);
        mProcess = PROC_STEP1_MOVE;
    } else {
        f32 alpha_rate = (f32)field_0xfa / (f32)open_frames;

        field_0x58[0]->setAlphaRate(alpha_rate);
        field_0x7c->setAlphaRate(0.0f);
        mpSelectCursor->setAlphaRate(alpha_rate);

        if (field_0x58[1]->getAlphaRate() != 0.0f) {
            field_0x58[1]->setAlphaRate(1.0f - alpha_rate);
        }
    }

    moveToPointer(field_0x64, field_0xd4, field_0xd8);
}

void dMenu_Calibration_c::step1_move_init() {
    setAButtonString(1032);  // "Next"
    setBButtonString(1377);  // "Cancel"
}

void dMenu_Calibration_c::step1_move_move() {
    static u16 const text_id[] = {0x546, 0x545, 0x544, 0x543, 0x542};
    int oldValue = mCalibrationValue;

    if (mReCPd::getTrigA(PAD_1)) {
        mProcess = PROC_STEP2_WAIT;
        field_0xff = 0;
        Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_NEXT, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        dMeter2Info_set2DVibration();
    } else if (mReCPd::getTrigB(PAD_1)) {
        field_0x101 = 0;
        mStatus = 0;
        Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_BACK, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        dMeter2Info_set2DVibration();
    } else if (mReCPd::getTrigUp(PAD_1)) {
        if (mCalibrationValue < 2) {
            dHdPad_upPointerSetting();
            mCalibrationValue++;
            Z2GetAudioMgr()->seStart(Z2SE_SY_DPD_CALIB_SW, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
    } else if ((mReCPd::getTrig(PAD_1) & WPAD_BUTTON_DOWN)) {
        if (mCalibrationValue > -2) {
            dHdPad_downPointerSetting();
            mCalibrationValue--;
            Z2GetAudioMgr()->seStart(Z2SE_SY_DPD_CALIB_SW, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
    }

    if (oldValue != mCalibrationValue) {
        J2DTextBox* text = (J2DTextBox*)field_0x84->getPanePtr();
        mpMsgString->getString(text_id[mCalibrationValue + 2], text, NULL, NULL, NULL, 0);
        ((J2DTextBox*)field_0x84->getPanePtr())->setFontSize(field_0xac[mCalibrationValue + 2]);
        field_0x80->getPanePtr()->move(field_0x68[mCalibrationValue + 2]->getPanePtr()->getBounds().i.x,
                                       field_0x68[mCalibrationValue + 2]->getPanePtr()->getBounds().i.y);

        Vec pos = field_0x68[mCalibrationValue + 2]->getGlobalVtxCenter(true, 0);
        mpSelectCursor->setPos(pos.x, pos.y, field_0x68[mCalibrationValue + 2]->getPanePtr(), false);
    }

    moveToPointer(field_0x64, field_0xd4, field_0xd8);
    field_0x7c->setAlphaRate(getBlinkRate(&field_0xfc));
}

void dMenu_Calibration_c::step2_wait_init() {
    field_0xfa = 0;
    setAButtonString(0);
    setBButtonString(0);
    setStepString(1242);     // "STEP 2"
    setExplainString(1241);  // "Please adjust the orange bar so that it matches the exact size and
                             // position of the Sensor Bar."
    mpSelectCursor->offPlayAnime(0);
}

void dMenu_Calibration_c::step2_wait_move() {
    s16 open_frames = g_drawHIO.mCalibration.mOpenFrames;
    field_0xfa++;

    if (field_0xfa >= open_frames) {
        field_0x58[1]->setAlphaRate(1.0f);
        field_0x58[0]->setAlphaRate(0.0f);
        field_0x7c->setAlphaRate(0.0f);
        field_0x58[2]->setAlphaRate(0.0f);
        field_0x90->setAlphaRate(0.0f);

        if (field_0xff == 0) {
            mpSelectCursor->setAlphaRate(0.0f);
        }

        mProcess = PROC_STEP2_MOVE;
    } else {
        f32 alpha_rate = (f32)field_0xfa / (f32)open_frames;

        field_0x58[1]->setAlphaRate(alpha_rate);

        if (field_0x58[0]->getAlphaRate() != 0.0f) {
            field_0x58[0]->setAlphaRate(1.0f - alpha_rate);
            field_0x7c->setAlphaRate(1.0f - alpha_rate);
        }

        if (field_0x58[2]->getAlphaRate() != 0.0f) {
            field_0x58[2]->setAlphaRate(1.0f - alpha_rate);
            field_0x90->setAlphaRate(1.0f - alpha_rate);
        }

        if (field_0xff == 0) {
            mpSelectCursor->setAlphaRate(alpha_rate);
        }
    }
}

void dMenu_Calibration_c::step2_move_init() {
    setAButtonString(1032);  // "Next"
    setBButtonString(1017);  // "Back"
}

void dMenu_Calibration_c::step2_move_move() {
    u16 oldDist = mCalibrateDist;

    if (mReCPd::getTrigA(PAD_1)) {
        mProcess = PROC_STEP3_WAIT;
        field_0xff = 0;
        Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_NEXT, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        dMeter2Info_set2DVibration();
    } else if (mReCPd::getTrigB(PAD_1)) {
        mProcess = PROC_STEP1_WAIT;
        field_0xff = 1;
        Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_BACK, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        dMeter2Info_set2DVibration();
    } else if (mReCPd::getHoldRight(PAD_1)) {
        if (mCalibrateDist < mDoGph_gInf_c::getWidth() - 1) {
            mCalibrateDist += 2;
            Z2GetAudioMgr()->seStartLevel(Z2SE_SY_SENSOR_BAR_WIDTH, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
    } else if (mReCPd::getHoldLeft(PAD_1)) {
        if (mCalibrateDist > 1) {
            mCalibrateDist -= 2;
            Z2GetAudioMgr()->seStartLevel(Z2SE_SY_SENSOR_BAR_WIDTH, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
    }

    if (oldDist != mCalibrateDist) {
        setBarWidth();
    }
}

void dMenu_Calibration_c::step3_wait_init() {
    field_0xfa = 0;
    setAButtonString(0);
    setBButtonString(0);
    setStepString(1244);     // "STEP 3"
    setExplainString(1243);  // "Point the Wii Remote at the screen and adjust your distance from
                             // the screen until the blue circle overlaps the orange circle."
    field_0xfc = 0;

    field_0x90->setAlphaRate(0.0f);
}

void dMenu_Calibration_c::step3_wait_move() {
    s16 open_frames = g_drawHIO.mCalibration.mOpenFrames;
    field_0xfa++;

    if (field_0xfa >= open_frames) {
        field_0x58[2]->setAlphaRate(1.0f);
        field_0x90->setAlphaRate(0.0f);
        field_0x58[1]->setAlphaRate(0.0f);

        mProcess = PROC_STEP3_MOVE;
    } else {
        f32 alpha_rate = (f32)field_0xfa / (f32)open_frames;

        field_0x58[2]->setAlphaRate(alpha_rate);
        field_0x90->setAlphaRate(0.0f);

        if (field_0x58[1]->getAlphaRate() != 0.0f) {
            field_0x58[1]->setAlphaRate(1.0f - alpha_rate);
        }
    }

    moveToPointer(field_0x8c, field_0xe0, field_0xe4);
    scaleToDistance(field_0x8c, mCalibrateDist);
}

void dMenu_Calibration_c::step3_move_init() {
    setAButtonString(1378);  // "End"
    setBButtonString(1017);  // "Back"
}

void dMenu_Calibration_c::step3_move_move() {
    if (mReCPd::getTrigA(PAD_1)) {
        mStatus = 0;
        field_0x101 = 1;
        Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_BACK, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        dMeter2Info_set2DVibration();
        setCalibrationValue();
    } else if (mReCPd::getTrigB(PAD_1)) {
        mProcess = PROC_STEP2_WAIT;
        field_0xff = 1;
        Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_BACK, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        dMeter2Info_set2DVibration();
    }

    moveToPointer(field_0x8c, field_0xe0, field_0xe4);
    scaleToDistance(field_0x8c, mCalibrateDist);
    field_0x90->setAlphaRate(getBlinkRate(&field_0xfc));
}

void dMenu_Calibration_c::setCalibrationValue() {
    g_pointerSetting = (s8)mCalibrationValue;
    dComIfGs_setOptCalValue(mCalibrationValue);
    dComIfGs_setOptCalibrateDist(mCalibrateDist);
    field_0xec = mCalibrationValue;
    field_0xf6 = mCalibrateDist;
}

void dMenu_Calibration_c::setAButtonString(u16 i_stringID) {
    if (i_stringID == 0) {
        for (int i = 0; i < 5; i++) {
            strcpy(mpAButtonString[i]->getStringPtr(), "");
        }
    } else {
        for (int i = 0; i < 5; i++) {
            dMeter2Info_getStringKanji(i_stringID, mpAButtonString[i]->getStringPtr(), NULL);
        }
    }
}

void dMenu_Calibration_c::setBButtonString(u16 i_stringID) {
    if (i_stringID == 0) {
        for (int i = 0; i < 5; i++) {
            strcpy(mpBButtonString[i]->getStringPtr(), "");
        }
    } else {
        for (int i = 0; i < 5; i++) {
            dMeter2Info_getStringKanji(i_stringID, mpBButtonString[i]->getStringPtr(), NULL);
        }
    }
}

void dMenu_Calibration_c::setStepString(u16 i_stringID) {
    if (i_stringID == 0) {
        for (int i = 0; i < 3; i++) {
            strcpy(mpStepString[i]->getStringPtr(), "");
        }
    } else {
        for (int i = 0; i < 3; i++) {
            dMeter2Info_getStringKanji(i_stringID, mpStepString[i]->getStringPtr(), NULL);
        }
    }
}

void dMenu_Calibration_c::setExplainString(u16 i_stringID) {
    if (i_stringID == 0) {
        for (int i = 0; i < 3; i++) {
            strcpy(mpExplainString[i]->getStringPtr(), "");
        }
    } else {
        for (int i = 0; i < 3; i++) {
            mpMsgString->getString(i_stringID, mpExplainString[i], NULL, NULL, NULL, 0);
        }
    }
}

void dMenu_Calibration_c::setHIO(bool i_useHIO) {
    if (i_useHIO || g_drawHIO.mCalibration.mDebug) {
        field_0x7c->scale(g_drawHIO.mCalibration.mCircleScale, g_drawHIO.mCalibration.mCircleScale);
        field_0x90->scale(g_drawHIO.mCalibration.mCircleScale2,
                          g_drawHIO.mCalibration.mCircleScale2);
    }

    if (g_drawHIO.mCollectScreen.mButtonDebugON || i_useHIO) {
        if (field_0x94 != NULL) {
            field_0x94->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX,
                                  g_drawHIO.mCollectScreen.mButtonAPosY);
            field_0x94->scale(g_drawHIO.mCollectScreen.mButtonAScale,
                              g_drawHIO.mCollectScreen.mButtonAScale);
        }

        if (field_0x98 != NULL) {
            field_0x98->paneTrans(g_drawHIO.mCollectScreen.mButtonBPosX,
                                  g_drawHIO.mCollectScreen.mButtonBPosY);
            field_0x98->scale(g_drawHIO.mCollectScreen.mButtonBScale,
                              g_drawHIO.mCollectScreen.mButtonBScale);
        }

        if (field_0x9c != NULL) {
            field_0x9c->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX,
                                  g_drawHIO.mCollectScreen.mButtonATextPosY);
            field_0x9c->scale(g_drawHIO.mCollectScreen.mButtonATextScale,
                              g_drawHIO.mCollectScreen.mButtonATextScale);
        }

        if (field_0xa0 != NULL) {
            field_0xa0->paneTrans(g_drawHIO.mCollectScreen.mButtonBTextPosX,
                                  g_drawHIO.mCollectScreen.mButtonBTextPosY);
            field_0xa0->scale(g_drawHIO.mCollectScreen.mButtonBTextScale,
                              g_drawHIO.mCollectScreen.mButtonBTextScale);
        }
    }
}

void dMenu_Calibration_c::draw() {
    _draw();
}
