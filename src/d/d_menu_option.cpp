/**
 * d_menu_option.cpp
 * Menu - Options
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_menu_option.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "SSystem/SComponent/c_lib.h"
#include "d/d_com_inf_game.h"
#include "d/d_hd_pad.h"
#include "d/d_input_action.h"
#include "d/d_lib.h"
#include "d/d_meter2_info.h"
#include "d/d_meter_HIO.h"
#include "d/d_msg_string.h"
#include "d/d_pane_class.h"
#include "d/d_select_cursor.h"
#include "m_Do/m_Do_Reset.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_graphic.h"
#include "m_Re/m_Re_controller_pad.h"
#include <cstring>

// HD: this file is new, only the outline of the class is left of the old menu.

extern "C" {
void GX2SetTVGamma(f32 i_gamma);
void GX2SetDRCGamma(f32 i_gamma);
}

// the controller the actions are read from; the names are ours
struct dInputPad_c {
    /* 0x00 */ u8 field_0x0[8];
    virtual ~dInputPad_c();
    virtual int getType();
};
dInputPad_c* dInputMap_getPad(dInputMap_c* i_map);

// the four directions of the pad: they always say 0
int func_02BEBC88(int);
int func_02BEBC90(int);
int func_02BEBC98(int);
int func_02BEBCA0(int);

// how strongly an action answers: one number, or one for each axis (-1 turns it around)
struct dInputScale_c {
    /* 0x00 */ union {
        f32 mValue;
        dInputStick_c* mAxis;
    };
};

class dInputScaleRef_c;
void dInputMap_findScale(dInputMap_c* i_map, dInputScaleRef_c* o_scale, const char* i_name);

class dInputScaleRef_c {
public:
    dInputScaleRef_c(const char* i_name) {
        mName = i_name;
        mMap = 0;
        dInputMap_findScale(g_inputMaps[0], this, i_name);
    }

    dInputScale_c* get() {
        dInputMap_c* map = g_inputMaps[mMap];
        if (map->mVersion != (u32)mVersion) {
            dInputMap_findScale(map, this, mName);
        }
        return mScale;
    }

    /* 0x0 */ dInputScale_c* mScale;
    /* 0x4 */ const char* mName;
    /* 0x8 */ s16 mMap;
    /* 0xA */ s16 mVersion;
};

static void dMo_setCameraInvert(u8 i_invert) {
    static dInputScaleRef_c l_camera("CameraControl");

    dInputStick_c* scale = l_camera.get()->mAxis;
    scale->x = (i_invert & 1) ? -1.0f : 1.0f;
    scale->y = (i_invert & 2) ? -1.0f : 1.0f;

    dSv_player_config_c& config = g_dComIfG_gameInfo.info.getPlayer().getConfig();
    config.setCameraControl((config.getCameraControl() & ~3) | (i_invert & 3));
}

static void dMo_setSwimInvert(u8 i_invert) {
    static dInputScaleRef_c l_swim("SwimInvert");

    dInputStick_c* scale = l_swim.get()->mAxis;
    scale->x = (i_invert & 1) ? -1.0f : 1.0f;
    scale->y = (i_invert & 2) ? -1.0f : 1.0f;

    dSv_player_config_c& config = g_dComIfG_gameInfo.info.getPlayer().getConfig();
    config.setCameraControl((config.getCameraControl() & ~0xC) | ((i_invert & 3) << 2));
}

static inline void dMo_setAim(u8 i_aim) {
    dSv_player_config_c& config = g_dComIfG_gameInfo.info.getPlayer().getConfig();
    config.setCameraControl((config.getCameraControl() & ~0x10) | ((i_aim & 1) << 4));
}

static inline void dMo_setMotionControl(u8 i_off) {
    static dInputScaleRef_c l_motion("CameraMotionControl");

    l_motion.get()->mValue = i_off == 0 ? 2.0f : 0.0f;
    g_dComIfG_gameInfo.info.getPlayer().getConfig().setMotionControl(i_off);
}

static inline void dMo_setBrightness(u8 i_brightness) {
    // the TV and the GamePad
    f32 tvGamma[6] = {0.8f, 0.9f, 1.0f, 1.1f, 1.2f, 1.3f};
    f32 drcGamma[6] = {0.91f, 1.112f, 1.333f, 1.4f, 1.466f, 1.533f};

    g_dComIfG_gameInfo.info.getPlayer().getConfig().setBrightness(i_brightness);
    GX2SetTVGamma(tvGamma[i_brightness - 1]);
    GX2SetDRCGamma(drcGamma[i_brightness - 1]);
}

dMenu_OptionRow::dMenu_OptionRow(int i_index, int i_value, u32 i_nameID, const u32* i_valueID,
                                 J2DScreen* i_screen, dMsgString_c* i_string) {
    mType = TYPE_UNSELECT_e;
    mValue = i_value;
    mIndex = i_index;
    // HD does not clear mValueNum before it counts
    for (int i = 0; i < VALUE_MAX_e; i++) {
        if (i_valueID[i] == 0) {
            break;
        }
        mValueID[i] = i_valueID[i];
        mValueNum++;
    }
    mpString = i_string;

    mpRoot = i_screen->search(MULTI_CHAR('menu_000') + mIndex);

    mpNameText = (J2DTextBox*)i_screen->search(MULTI_CHAR('text_tl0') + mIndex);
    if (mpNameText != NULL) {
        mpNameText->setFont(mDoExt_getMesgFont());
        mpNameText->setString(0x40, "");
        mpString->getString(i_nameID, mpNameText, NULL, NULL, NULL, 0);
    }

    mpValueText = (J2DTextBox*)i_screen->search(MULTI_CHAR('text_it0') + mIndex);
    if (mpValueText != NULL) {
        mpValueText->setFont(mDoExt_getMesgFont());
        mpValueText->setString(0x40, "");
        mpString->getString(mValueID[mValue], mpValueText, NULL, NULL, NULL, 0);
    }

    mpFrame = i_screen->search(MULTI_CHAR('bttn_0_0') + mIndex);
    mpSelectFrame = i_screen->search(MULTI_CHAR('bttn_1_0') + mIndex);
    mpLeftArrow0 = i_screen->search(MULTI_CHAR('arwL_0_0') + mIndex);
    mpLeftArrow1 = i_screen->search(MULTI_CHAR('arwL_1_0') + mIndex);
    mpRightArrow0 = i_screen->search(MULTI_CHAR('arwR_0_0') + mIndex);
    mpRightArrow1 = i_screen->search(MULTI_CHAR('arwR_1_0') + mIndex);
    mpTouchPane[TOUCH_ROW_e] = i_screen->search(MULTI_CHAR('N_itm_00') + mIndex);
    mpTouchPane[TOUCH_LEFT_e] = i_screen->search(MULTI_CHAR('N_ar_l00') + mIndex);
    mpTouchPane[TOUCH_RIGHT_e] = i_screen->search(MULTI_CHAR('N_ar_r00') + mIndex);
}

dMenu_OptionRow::~dMenu_OptionRow() {
    mpString = NULL;
    mpNameText = NULL;
    mDoExt_removeMesgFont();
    mpValueText = NULL;
    mDoExt_removeMesgFont();
    mpRoot = NULL;
    mpFrame = NULL;
    mpSelectFrame = NULL;
    mpLeftArrow0 = NULL;
    mpLeftArrow1 = NULL;
    mpRightArrow0 = NULL;
    mpRightArrow1 = NULL;
    for (int i = 0; i < TOUCH_MAX_e; i++) {
        mpTouchPane[i] = NULL;
    }
}

void dMenu_OptionRow::setType(int i_type) {
    mType = i_type;
    update();
}

void dMenu_OptionRow::setValue(int i_value) {
    mValue = i_value;
    update();
}

void dMenu_OptionRow::addPosY(f32 i_offset) {
    mpRoot->translate(mpRoot->getTranslateX(), mpRoot->getTranslateY() + i_offset);
}

J2DPane* dMenu_OptionRow::getTouchPane(int i_no) {
    return mpTouchPane[i_no]->isVisible() ? mpTouchPane[i_no] : NULL;
}

void dMenu_OptionRow::update() {
    switch (mType) {
    case TYPE_SELECT_e:
        mpLeftArrow0->show();
        mpLeftArrow1->hide();
        mpRightArrow0->show();
        mpRightArrow1->hide();
        mpSelectFrame->show();
        mpFrame->hide();
        break;
    case TYPE_HIDE_e:
        mpNameText->hide();
        mpValueText->hide();
        mpLeftArrow0->hide();
        mpLeftArrow1->hide();
        mpRightArrow0->hide();
        mpRightArrow1->hide();
        mpSelectFrame->hide();
        mpFrame->hide();
        break;
    default:
        mpLeftArrow0->hide();
        mpLeftArrow1->hide();
        mpRightArrow0->hide();
        mpRightArrow1->hide();
        mpSelectFrame->hide();
        mpFrame->show();
        break;
    }

    if (mpValueText != NULL) {
        mpString->getString(mValueID[mValue], mpValueText, NULL, NULL, NULL, 0);
    }
}

dMenu_OptionRowSlider::dMenu_OptionRowSlider(int i_index, int i_value, u32 i_nameID,
                                             const u32* i_valueID, J2DScreen* i_screen,
                                             dMsgString_c* i_string)
    : dMenu_OptionRow(i_index, i_value, i_nameID, i_valueID, i_screen, i_string) {
    mpSelectKnob = i_screen->search(MULTI_CHAR('bttn_1_0') + mIndex);
    mpKnob = i_screen->search(MULTI_CHAR('bttn_2_0') + mIndex);
}

dMenu_OptionRowSlider::~dMenu_OptionRowSlider() {}

void dMenu_OptionRowSlider::update() {
    switch (mType) {
    case TYPE_SELECT_e:
        // no arrow at the end of the slider
        if (mValue == 0) {
            mpLeftArrow0->hide();
            mpTouchPane[TOUCH_LEFT_e]->hide();
        } else {
            mpLeftArrow0->show();
            mpTouchPane[TOUCH_LEFT_e]->show();
        }
        mpLeftArrow1->hide();
        if (mValue == VALUE_LAST_e) {
            mpRightArrow0->hide();
            mpTouchPane[TOUCH_RIGHT_e]->hide();
        } else {
            mpRightArrow0->show();
            mpTouchPane[TOUCH_RIGHT_e]->show();
        }
        mpRightArrow1->hide();
        mpFrame->show();
        break;
    case TYPE_HIDE_e:
        mpLeftArrow0->hide();
        mpLeftArrow1->hide();
        mpRightArrow0->hide();
        mpRightArrow1->hide();
        mpFrame->hide();
        break;
    default:
        mpLeftArrow0->hide();
        mpLeftArrow1->hide();
        mpRightArrow0->hide();
        mpRightArrow1->hide();
        mpFrame->show();
        break;
    }

    if (mpSelectKnob != NULL && mpKnob != NULL) {
        f32 posX = 37.5f * mValue + mpFrame->getTranslateX() - 93.0f;
        mpSelectKnob->translate(posX, mpSelectKnob->getTranslateY());
        mpKnob->translate(posX, mpKnob->getTranslateY());
    }
}

dMenu_OptionTouch_c::~dMenu_OptionTouch_c() {
    if (mpBloObj != NULL) {
        dCsr_mng_c::releaseObj(mpBloObj);
        delete mpBloObj;
    }
    if (mpCsr != NULL) {
        dCsr_mng_c::releaseCsr(mpCsr);
        delete mpCsr;
    }
    delete mpBaseCsr;
}

void dMenu_OptionTouch_c::create() {
    mpBaseCsr = new dComIfG_inf_c::baseCsr_c(0, "LEGACY_cursor");
    mpBaseCsr->create();
    mpCsr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    mpCsr->set(mpBaseCsr, 2, 0, 0);
    dCsr_mng_c::entryCsr(mpCsr);
    mpBloObj = new dCsr_mng_c::bloObj_c();
}

void dMenu_OptionTouch_c::setScreen(J2DScreen* i_screen) {
    mpScreen = i_screen;
    mpBloObj->create(mpScreen, 2, 0, 0);
    dCsr_mng_c::entryObj(mpBloObj);
}

bool dMenu_OptionTouch_c::update() {
    mpBloObj->m_is_calc = FALSE;
    mpBloObj->calc();
    dCsr_mng_c::bloObj_c* obj = (dCsr_mng_c::bloObj_c*)mpCsr->m_pointed_obj;
    if (obj != NULL && obj->m_pane_handle != NULL) {
        mTag = obj->m_pane_handle->mInfoTag;
        return true;
    }
    return false;
}

typedef void (dMenu_Option_c::*initFunc)();
static initFunc init[] = {
    &dMenu_Option_c::atten_init,
    &dMenu_Option_c::ruby_init,
    &dMenu_Option_c::camera_init,
    &dMenu_Option_c::swim_init,
    &dMenu_Option_c::aim_init,
    &dMenu_Option_c::vib_init,
    &dMenu_Option_c::motion_init,
    &dMenu_Option_c::bright_init,
    &dMenu_Option_c::change_init,
    &dMenu_Option_c::end_init,
};

typedef void (dMenu_Option_c::*moveFunc)();
static moveFunc process[] = {
    &dMenu_Option_c::atten_move,
    &dMenu_Option_c::ruby_move,
    &dMenu_Option_c::camera_move,
    &dMenu_Option_c::swim_move,
    &dMenu_Option_c::aim_move,
    &dMenu_Option_c::vib_move,
    &dMenu_Option_c::motion_move,
    &dMenu_Option_c::bright_move,
    &dMenu_Option_c::change_move,
    &dMenu_Option_c::end_move,
};

dMenu_Option_c::dMenu_Option_c(JKRArchive* i_archive, STControl* i_stick) {
    dMw_openMenuUi();
    mpStick = i_stick;
    mpTouch = NULL;
    mQuitStatus = 1;
    mpArchive = NULL;
    mpMount = NULL;
}

dMenu_Option_c::~dMenu_Option_c() {
    dMw_closeMenuUi();
}

void dMenu_Option_c::_create() {
    mIsRubyRow = dComIfGp_getRegion() == 1;

    dInputPad_c* pad = dInputMap_getPad(g_inputMaps[0]);
    field_0xa2 = pad != NULL && pad->getType() == 1;

    mpFont = mDoExt_getMesgFont();
    mpString = new dMsgString_c();

    mpScreen = new J2DScreen();
    mpScreen->setPriority("zelda_option_select_menu_revo.blo", 0x20000, mpArchive);
    mpBackScreen = new J2DScreen();
    mpBackScreen->setPriority("zelda_option_base.blo", 0x20000, mpArchive);
    mpScreenIcon = new J2DScreen();
    mpScreenIcon->setPriority("zelda_collect_soubi_do_icon_parts_revo.blo", 0x20000, mpArchive);

    mpButtonAB[0] = new CPaneMgr(mpScreenIcon, MULTI_CHAR('g_abtn_n'), 0, NULL);
    mpButtonText[0] = new CPaneMgr(mpScreenIcon, MULTI_CHAR('a_text_n'), 0, NULL);
    mpButtonAB[1] = new CPaneMgr(mpScreenIcon, MULTI_CHAR('g_bbtn_n'), 0, NULL);
    mpButtonText[1] = new CPaneMgr(mpScreenIcon, MULTI_CHAR('b_text_n'), 0, NULL);
    dPaneClass_showNullPane(mpScreenIcon);

    mAButtonID = 0;
    mBButtonID = 0;
    ((J2DTextBox*)mpScreenIcon->search(MULTI_CHAR('cont_at1')))->setFont(mDoExt_getMesgFont());
    ((J2DTextBox*)mpScreenIcon->search(MULTI_CHAR('cont_bt1')))->setFont(mDoExt_getMesgFont());
    ((J2DTextBox*)mpScreenIcon->search(MULTI_CHAR('cont_at1')))->setString(0x20, "");
    ((J2DTextBox*)mpScreenIcon->search(MULTI_CHAR('cont_bt1')))->setString(0x20, "");
    ((J2DTextBox*)mpScreenIcon->search(MULTI_CHAR('cont_at')))->setFont(mDoExt_getMesgFont());
    ((J2DTextBox*)mpScreenIcon->search(MULTI_CHAR('cont_bt')))->setFont(mDoExt_getMesgFont());
    ((J2DTextBox*)mpScreenIcon->search(MULTI_CHAR('cont_at')))->setString(0x20, "");
    ((J2DTextBox*)mpScreenIcon->search(MULTI_CHAR('cont_bt')))->setString(0x20, "");
    setAButtonString(0x40C);
    setBButtonString(0x3F9);

    ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti");
    mpBlackTex = new J2DPicture(timg);
    mpBlackTex->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0, 0, 0, 255));
    mpBlackTex->setAlpha(0);
    field_0x6c = 0.0f;

    screenSet();

    mIsSave = 0;
    mProcess = ROW_ATTEN_e;
    mSelectRow = ROW_ATTEN_e;
    field_0x70 = JUtility::TColor(0xF1, 0xD0, 0x3B, 0xFF);
    field_0x74 = JUtility::TColor(0xD9, 0xD9, 0xD9, 0xFF);
    field_0x78 = JUtility::TColor(0xE6, 0xE4, 0xAA, 0xFF);
    field_0x7c = JUtility::TColor(0xC2, 0xBE, 0x6B, 0xFF);

    mpTouch = new dMenu_OptionTouch_c();
    mpTouch->create();
    mpTouch->setScreen(mpScreen);

    initialize();
    setHIO();
    update();
}

void dMenu_Option_c::_delete() {
    for (int i = 0; i < ROW_MAX_e; i++) {
        delete mpRow[i];
        mpRow[i] = NULL;
    }

    delete mpString;
    mpString = NULL;

    delete mpScreen;
    mpScreen = NULL;

    delete mpBackScreen;
    mpBackScreen = NULL;

    delete mpScreenIcon;
    mpScreenIcon = NULL;

    delete mpTouch;
    mpTouch = NULL;

    for (int i = 0; i < 2; i++) {
        if (mpButtonAB[i] != NULL) {
            delete mpButtonAB[i];
            mpButtonAB[i] = NULL;
        }

        if (mpButtonText[i] != NULL) {
            delete mpButtonText[i];
            mpButtonText[i] = NULL;
        }
    }

    delete mpBlackTex;
    mpBlackTex = NULL;

    delete mpDrawCursor;
    mpDrawCursor = NULL;

    for (int i = 0; i < 2; i++) {
        delete mpParent[i];
        mpParent[i] = NULL;
    }

    if (mpMount != NULL) {
        mpMount->getArchive()->unmount();
        delete mpMount;
        mpMount = NULL;
    }

    if (mpArchive != NULL) {
        mpArchive->unmount();
        mpArchive = NULL;
    }
    dComIfGp_setOptionResArchive(NULL);
}

void dMenu_Option_c::_move() {
    mpStick->checkTrigger();
    (this->*process[mProcess])();
    (this->*init[mProcess])();

    bool isBack = dMw_B_TRIGGER();
    if (mDoGph_gInf_c::getFader()->getStatus() == 1) {
        if (dMw_A_TRIGGER() && mProcess != PROC_CHANGE_e && mProcess != PROC_END_e &&
            mReCPd::getTrigStart(PAD_1) == 0 && mReCPd::getTrigB(PAD_1) == 0 &&
            func_02BEBC88(PAD_1) == 0 && func_02BEBC90(PAD_1) == 0 &&
            func_02BEBC98(PAD_1) == 0 && func_02BEBCA0(PAD_1) == 0)
        {
            mProcess = PROC_END_e;
            mIsSave = 1;
            (this->*init[PROC_END_e])();
            Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_NEXT, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            dMeter2Info_set2DVibration();
            update();
            return;
        }

        if (isBack && mProcess != PROC_CHANGE_e && mProcess != PROC_END_e &&
            mReCPd::getTrigStart(PAD_1) == 0 && mReCPd::getTrigA(PAD_1) == 0 &&
            func_02BEBC88(PAD_1) == 0 && func_02BEBC90(PAD_1) == 0 &&
            func_02BEBC98(PAD_1) == 0 && func_02BEBCA0(PAD_1) == 0)
        {
            mIsSave = 0;
            mProcess = PROC_END_e;
            Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_BACK, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            dMeter2Info_set2DVibration();
            (this->*init[mProcess])();
        }
    }
    update();
}

void dMenu_Option_c::_draw() {
    if (mpArchive != NULL) {
        J2DGrafContext* ctx = dComIfGp_getCurrentGrafPort();
        mpBlackTex->setAlpha(0xFF);
        mpBlackTex->draw(mDoGph_gInf_c::getMinXF(), mDoGph_gInf_c::getMinYF(),
                         mDoGph_gInf_c::getWidthF(), mDoGph_gInf_c::getHeightF(), 0, 0, 0);
        mpBackScreen->draw(0.0f, 0.0f, ctx);
        mpBlackTex->setAlpha((f32)g_drawHIO.mOptionScreen.mBackgroundAlpha * field_0x6c);
        mpBlackTex->draw(mDoGph_gInf_c::getMinXF(), mDoGph_gInf_c::getMinYF(),
                         mDoGph_gInf_c::getWidthF(), mDoGph_gInf_c::getHeightF(), 0, 0, 0);
        mpScreen->draw(0.0f, 0.0f, ctx);
        mpDrawCursor->draw();
        mpScreenIcon->draw(0.0f, 0.0f, ctx);
    }
}

bool dMenu_Option_c::isSync() {
    if (mpMount != NULL && !mpMount->sync()) {
        return false;
    }
    return true;
}

bool dMenu_Option_c::_open() {
    if (mpMount == NULL) {
        mpMount = mDoDvdThd_mountArchive_c::create("/res/LayoutRevo/optresR.arc", 0, NULL);
    }
    if (!mpMount->sync()) {
        return false;
    }

    if (dComIfGp_getOptionResArchive() == NULL) {
        dComIfGp_setOptionResArchive(mpMount->getArchive());
        mpArchive = dComIfGp_getOptionResArchive();
        delete mpMount;
        mpMount = NULL;
        _create();
    }

    // HD opens at once
    mFrame = g_drawHIO.mOptionScreen.mCloseFrames;
    mQuitStatus = 2;
    mProcess = ROW_ATTEN_e;
    atten_init();
    for (int i = 0; i < 2; i++) {
        mpParent[i]->setAlphaRate(1.0f);
    }
    cursorAnime(1.0f);
    mpDrawCursor->onPlayAnime(0);
    update();
    return true;
}

bool dMenu_Option_c::_close() {
    mFrame = 0;
    mQuitStatus = 0;
    for (int i = 0; i < 2; i++) {
        mpParent[i]->scale(0.0f, 0.0f);
        mpParent[i]->setAlphaRate(0.0f);
    }
    cursorAnime(0.0f);
    update();
    return true;
}

void dMenu_Option_c::rowInit(u8 i_row) {
    mpDrawCursor->setAlphaRate(1.0f);
    setCursorPos(i_row);
    setAButtonString(0x40C);
    setBButtonString(0x3F9);
}

void dMenu_Option_c::atten_init() {
    rowInit(ROW_ATTEN_e);
}

void dMenu_Option_c::ruby_init() {
    rowInit(ROW_RUBY_e);
}

void dMenu_Option_c::camera_init() {
    rowInit(ROW_CAMERA_e);
}

void dMenu_Option_c::swim_init() {
    rowInit(ROW_SWIM_e);
}

void dMenu_Option_c::aim_init() {
    rowInit(ROW_AIM_e);
}

void dMenu_Option_c::vib_init() {
    rowInit(ROW_VIB_e);
}

void dMenu_Option_c::motion_init() {
    rowInit(ROW_MOTION_e);
}

void dMenu_Option_c::bright_init() {
    rowInit(ROW_BRIGHT_e);
}

void dMenu_Option_c::change_init() {
    setAButtonString(0x40C);
    setBButtonString(0x3F9);
}

void dMenu_Option_c::end_init() {
    setAButtonString(0);
    setBButtonString(0);
}

void dMenu_Option_c::touchMove(u8 i_row) {
    for (int i = 0; i < ROW_MAX_e; i++) {
        dMenu_OptionRow* row = mpRow[i];
        if (row == NULL || row->getType() == dMenu_OptionRow::TYPE_HIDE_e) {
            continue;
        }

        if (i == i_row) {
            mTouchWait = mTouchWait - 1 < 0 ? 0 : mTouchWait - 1;
            if (mTouchWait <= 0) {
                J2DPane* left = row->getTouchPane(dMenu_OptionRow::TOUCH_LEFT_e);
                J2DPane* right = row->getTouchPane(dMenu_OptionRow::TOUCH_RIGHT_e);
                if (left != NULL && mpTouch->isTouch(left)) {
                    mIsLeft = 1;
                    mSelectRow = i;
                    mChangeTimer = 2;
                    mTouchWait = 5;
                    mProcess = PROC_CHANGE_e;
                } else if (right != NULL && mpTouch->isTouch(right)) {
                    mIsRight = 1;
                    mSelectRow = i;
                    mChangeTimer = 2;
                    mTouchWait = 5;
                    mProcess = PROC_CHANGE_e;
                }
            }
        } else {
            J2DPane* pane = row->getTouchPane(dMenu_OptionRow::TOUCH_ROW_e);
            if (pane != NULL && mpTouch->isTouch(pane)) {
                mProcess = i;
                mSelectRow = i;
                Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_OPTION, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
            }
        }
    }
}

bool dMenu_Option_c::checkLeftTrigger() {
    return dHdPad_isMenuLeft();
}

bool dMenu_Option_c::checkRightTrigger() {
    return dHdPad_isMenuRight();
}

void dMenu_Option_c::rowMove(u8 i_row, u8 i_prev, u8 i_next) {
    mIsLeft = 0;
    mIsRight = 0;

    if (mpTouch->update()) {
        touchMove(i_row);
        if (i_row != mProcess) {
            return;
        }
    } else {
        bool isUp = dHdPad_isMenuUp();
        bool isDown = dHdPad_isMenuDown();
        if (isUp) {
            mSelectRow = i_prev;
            mProcess = i_prev;
            Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_OPTION, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f,
                                     0);
        } else if (isDown) {
            mSelectRow = i_next;
            mProcess = i_next;
            Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_OPTION, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f,
                                     0);
        } else {
            mIsLeft = checkLeftTrigger();
            mIsRight = checkRightTrigger();
        }
    }

    if (mIsRight) {
        mSelectRow = i_row;
        mChangeTimer = 2;
        mProcess = PROC_CHANGE_e;
    } else if (mIsLeft) {
        mSelectRow = i_row;
        mChangeTimer = -2;
        mProcess = PROC_CHANGE_e;
    }
}

void dMenu_Option_c::atten_move() {
    rowMove(ROW_ATTEN_e, ROW_BRIGHT_e,
            mpRow[ROW_RUBY_e]->getType() == dMenu_OptionRow::TYPE_HIDE_e ? ROW_CAMERA_e :
                                                                          ROW_RUBY_e);
}

void dMenu_Option_c::ruby_move() {
    rowMove(ROW_RUBY_e, ROW_ATTEN_e, ROW_CAMERA_e);
}

void dMenu_Option_c::camera_move() {
    rowMove(ROW_CAMERA_e,
            mpRow[ROW_RUBY_e]->getType() == dMenu_OptionRow::TYPE_HIDE_e ? ROW_ATTEN_e :
                                                                          ROW_RUBY_e,
            ROW_SWIM_e);
}

void dMenu_Option_c::swim_move() {
    rowMove(ROW_SWIM_e, ROW_CAMERA_e, ROW_AIM_e);
}

void dMenu_Option_c::aim_move() {
    rowMove(ROW_AIM_e, ROW_SWIM_e, ROW_VIB_e);
}

void dMenu_Option_c::vib_move() {
    rowMove(ROW_VIB_e, ROW_AIM_e, ROW_MOTION_e);
}

void dMenu_Option_c::motion_move() {
    rowMove(ROW_MOTION_e, ROW_VIB_e, ROW_BRIGHT_e);
}

void dMenu_Option_c::bright_move() {
    rowMove(ROW_BRIGHT_e, ROW_MOTION_e, ROW_ATTEN_e);
}

void dMenu_Option_c::changeValue(u8 i_row, u8 i_left) {
    switch (i_row) {
    case ROW_ATTEN_e:
        mAttention = mAttention == 0;
        mpRow[i_row]->setValue(mAttention);
        Z2GetAudioMgr()->seStart(Z2SE_SY_OPTION_SWITCH, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        break;
    case ROW_RUBY_e:
        mRuby = mRuby ^ 1;
        mpRow[i_row]->setValue(mRuby);
        Z2GetAudioMgr()->seStart(Z2SE_SY_OPTION_SWITCH, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        break;
    case ROW_CAMERA_e:
        mCameraInvert = ((i_left ? mCameraInvert - 1 : mCameraInvert + 1) + 4) % 4;
        mpRow[i_row]->setValue(mCameraInvert);
        Z2GetAudioMgr()->seStart(Z2SE_SY_OPTION_SWITCH, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        break;
    case ROW_SWIM_e:
        mSwimInvert = ((i_left ? mSwimInvert - 1 : mSwimInvert + 1) + 4) % 4;
        mpRow[i_row]->setValue(mSwimInvert);
        Z2GetAudioMgr()->seStart(Z2SE_SY_OPTION_SWITCH, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        break;
    case ROW_AIM_e:
        mAim = mAim ^ 1;
        mpRow[i_row]->setValue(mAim);
        Z2GetAudioMgr()->seStart(Z2SE_SY_OPTION_SWITCH, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        break;
    case ROW_VIB_e:
        mVibration = mVibration == 0;
        mpRow[i_row]->setValue(mVibration);
        Z2GetAudioMgr()->seStart(Z2SE_SY_OPTION_SWITCH, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        break;
    case ROW_MOTION_e:
        mMotionControl = mMotionControl == 0;
        mpRow[i_row]->setValue(mMotionControl);
        Z2GetAudioMgr()->seStart(Z2SE_SY_OPTION_SWITCH, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        break;
    case ROW_BRIGHT_e:
        if (i_left && mBrightness > BRIGHT_MIN_e) {
            mBrightness--;
        } else if (mIsRight && mBrightness < BRIGHT_MAX_e) {
            mBrightness++;
        } else {
            break;
        }
        mpRow[i_row]->setValue(mBrightness - 1);
        Z2GetAudioMgr()->seStart(Z2SE_SY_OPTION_SWITCH, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        dMo_setBrightness(mBrightness);
        break;
    }
}

void dMenu_Option_c::change_move() {
    if (mChangeTimer < 0) {
        mChangeTimer++;
        if (mChangeTimer != 0) {
            return;
        }
    } else if (mChangeTimer > 0) {
        mChangeTimer--;
        if (mChangeTimer != 0) {
            return;
        }
    }

    mProcess = mSelectRow;
    if (mIsLeft || mIsRight) {
        changeValue(mSelectRow, mIsLeft);
    }
    mIsLeft = 0;
    mIsRight = 0;
}

void dMenu_Option_c::saveConfig() {
    if (mIsSave == 1) {
        dSv_player_config_c& config = g_dComIfG_gameInfo.info.getPlayer().getConfig();
        config.setAttentionType(mAttention);
        if (mIsRubyRow) {
            config.setRuby(mRuby);
        }
        dMo_setCameraInvert(mCameraInvert);
        dMo_setSwimInvert(mSwimInvert);
        dMo_setAim(mAim);
        config.setVibration(mVibration == 0);
        dMo_setMotionControl(mMotionControl);
        dMo_setBrightness(mBrightness);
    } else {
        dMo_setBrightness(mOldBrightness);
    }
}

void dMenu_Option_c::end_move() {
    if (field_0x6c != 0.0f) {
        cLib_addCalc2(&field_0x6c, 0.0f, 0.4f, 0.5f);
        if (fabsf(field_0x6c) < 0.1f) {
            field_0x6c = 0.0f;
        }
    }

    if (field_0x6c == 0.0f) {
        mQuitStatus = 3;
        saveConfig();
        mpDrawCursor->offPlayAnime(0);
    }
}

void dMenu_Option_c::loadConfig() {
    dSv_player_config_c& config = g_dComIfG_gameInfo.info.getPlayer().getConfig();
    mAttention = config.getAttentionType();
    mRuby = config.getRuby() != 0;
    mCameraInvert = config.getCameraControl() & 3;
    mSwimInvert = (config.getCameraControl() >> 2) & 3;
    mAim = (config.getCameraControl() >> 4) & 1;
    mVibration = config.getVibration() == 0;
    mMotionControl = config.getMotionControl();
    mOldBrightness = config.getBrightness();
    mBrightness = mOldBrightness;
}

void dMenu_Option_c::initialize() {
    loadConfig();
    mFrame = 0;
    mChangeTimer = 0;
    mTouchWait = 0;
}

void dMenu_Option_c::createRow(int i_row) {
    static const u32 name_id[ROW_MAX_e] = {0x548, 0x54B, 0x565, 0x56C, 0x92, 0x570, 0x571, 0x556};
    static const u32 value_id[ROW_MAX_e][dMenu_OptionRow::VALUE_MAX_e] = {
        {0x549, 0x54A, 0, 0},         {0x54D, 0x54C, 0, 0}, {0x566, 0x567, 0x56E, 0x56F},
        {0x566, 0x567, 0x56E, 0x56F}, {0x93, 0x94, 0, 0},   {0x54D, 0x54C, 0, 0},
        {0x54D, 0x54C, 0, 0},         {0, 0, 0, 0},
    };

    if (i_row == ROW_BRIGHT_e) {
        mpRow[ROW_BRIGHT_e] = new dMenu_OptionRowSlider(ROW_BRIGHT_e, 0, name_id[ROW_BRIGHT_e],
                                                        value_id[ROW_BRIGHT_e], mpScreen, mpString);
    } else {
        mpRow[i_row] =
            new dMenu_OptionRow(i_row, 0, name_id[i_row], value_id[i_row], mpScreen, mpString);
    }
}

void dMenu_Option_c::screenSet() {
    mpDrawCursor = new dSelect_cursor_c(2, 1.0f, NULL);
    mpDrawCursor->setAlphaRate(0.0f);
    mpDrawCursor->setScale(0.0f);
    mpDrawCursor->setParam(0.98f, 0.63f, 0.03f, 0.42f, 0.525f);
    mpDrawCursor->offPlayAnime(0);

    mpParent[0] = new CPaneMgr(mpScreen, MULTI_CHAR('n_all'), 2, NULL);
    mpParent[1] = new CPaneMgr(mpBackScreen, MULTI_CHAR('n_all'), 2, NULL);

    mpTitleText = (J2DTextBox*)mpBackScreen->search(MULTI_CHAR('f_t00'));
    mpTitleText->setFont(mDoExt_getRubyFont());
    mpTitleText->setString(0x40, "");
    mpString->getString(0x547, mpTitleText, NULL, NULL, NULL, 0);

    createRow(ROW_ATTEN_e);
    createRow(ROW_RUBY_e);
    createRow(ROW_CAMERA_e);
    createRow(ROW_SWIM_e);
    createRow(ROW_AIM_e);
    createRow(ROW_VIB_e);
    createRow(ROW_MOTION_e);
    createRow(ROW_BRIGHT_e);

    // the other lines share the place of the one that only Japan has
    if (!mIsRubyRow) {
        mpRow[ROW_RUBY_e]->setType(dMenu_OptionRow::TYPE_HIDE_e);
        mpRow[ROW_ATTEN_e]->addPosY(18.0f);
        mpRow[ROW_CAMERA_e]->addPosY(-20.0f);
        mpRow[ROW_SWIM_e]->addPosY(-16.0f);
        mpRow[ROW_AIM_e]->addPosY(-12.0f);
        mpRow[ROW_VIB_e]->addPosY(-8.0f);
        mpRow[ROW_MOTION_e]->addPosY(-4.0f);
        mpRow[ROW_BRIGHT_e]->addPosY(0.0f);
    }

    for (int i = 0; i < 2; i++) {
        mpParent[i]->setAlphaRate(0.0f);
    }
}

void dMenu_Option_c::setHIO() {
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

u8 dMenu_Option_c::getSelectType() {
    if (mProcess < ROW_MAX_e) {
        return mProcess;
    }
    if (mSelectRow < ROW_MAX_e) {
        return mSelectRow;
    }
    return ROW_ATTEN_e;
}

void dMenu_Option_c::setSelectRow(int i_row) {
    for (int i = 0; i < ROW_MAX_e; i++) {
        if (mpRow[i]->getType() != dMenu_OptionRow::TYPE_HIDE_e) {
            mpRow[i]->setType(i == i_row ? dMenu_OptionRow::TYPE_SELECT_e :
                                           dMenu_OptionRow::TYPE_UNSELECT_e);
        }
    }
}

void dMenu_Option_c::setCursorPos(u8 i_row) {
    if (mpRow[i_row] != NULL && mpRow[i_row]->getFrame() != NULL) {
        CPaneMgr paneMgr;
        Vec pos = paneMgr.getGlobalVtxCenter(mpRow[i_row]->getFrame(), true, 0);
        mpDrawCursor->setPos(pos.x - 1.0f, pos.y, mpRow[i_row]->getFrame(), false);
    }
}

void dMenu_Option_c::update() {
    u8 row = getSelectType();
    setSelectRow(row);
    setCursorPos(row);
    mpRow[ROW_ATTEN_e]->setValue(mAttention);
    mpRow[ROW_RUBY_e]->setValue(mRuby);
    mpRow[ROW_CAMERA_e]->setValue(mCameraInvert);
    mpRow[ROW_SWIM_e]->setValue(mSwimInvert);
    mpRow[ROW_AIM_e]->setValue(mAim);
    mpRow[ROW_VIB_e]->setValue(mVibration);
    mpRow[ROW_MOTION_e]->setValue(mMotionControl);
    mpRow[ROW_BRIGHT_e]->setValue(mBrightness - 1);
}

void dMenu_Option_c::cursorAnime(f32 i_value) {
    mpDrawCursor->setAlphaRate(i_value);
    mpDrawCursor->setScale(i_value);
}

void dMenu_Option_c::setAButtonString(u16 i_stringID) {
    static const u64 text_tag[2] = {MULTI_CHAR('cont_at1'), MULTI_CHAR('cont_at')};

    if (i_stringID != mAButtonID) {
        mAButtonID = i_stringID;
        for (int i = 0; i < 2; i++) {
            J2DTextBox* textBox = (J2DTextBox*)mpScreenIcon->search(text_tag[i]);
            if (i_stringID == 0) {
                strcpy(textBox->getStringPtr(), "");
            } else {
                dMeter2Info_getStringKanji(i_stringID, textBox->getStringPtr(), NULL);
            }
        }
    }
}

void dMenu_Option_c::setBButtonString(u16 i_stringID) {
    static const u64 text_tag[2] = {MULTI_CHAR('cont_bt1'), MULTI_CHAR('cont_bt')};

    if (i_stringID != mBButtonID) {
        mBButtonID = i_stringID;
        for (int i = 0; i < 2; i++) {
            J2DTextBox* textBox = (J2DTextBox*)mpScreenIcon->search(text_tag[i]);
            if (i_stringID == 0) {
                strcpy(textBox->getStringPtr(), "");
            } else {
                dMeter2Info_getStringKanji(i_stringID, textBox->getStringPtr(), NULL);
            }
        }
    }
}
