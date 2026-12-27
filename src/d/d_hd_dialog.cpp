#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_com_inf_game.h"
#include "d/d_hd_nfp.h"
#include "d/d_hd_screen.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JFramework/JFWDisplay.h"
#include "JSystem/JUtility/JUTFader.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "d/d_hd_pad.h"
#include "d/d_input_action.h"
#include "d/d_menu_window.h"
#include "d/d_msg_string.h"
#include "d/d_pane_class.h"
#include "d/d_select_cursor.h"
#include "f_op/f_op_actor_mng.h"
#include "m_Do/m_Do_Reset.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_dvd_thread.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_graphic.h"
#include <cmath>
#include <cstring>

// HD: this file is new. It is the message box of the system in the menus: the texts about the figures (amiibo),
// about controllers that are missing and about reports.

void dMw_openMenuUi();
void dMw_closeMenuUi();

int dHd_getDrawScreen();
void func_02BDE9C8(bool);
void dHdScreen_keepTV();   // 02AECDC4, 02AECE30: the picture behind the menus
void dHdScreen_keepPad();
void dHdAud_startSpeakerSe(Z2AudioMgr* i_mgr, int i_no);  // from the speaker of the GamePad
void dHdFader_drawPad(JUTFader* i_fader);  // the state of the TV's fader, without counting on
void dHdError_setResult(const nn::Result& i_result);

static dHdDialog_c* l_dialog;

int l_defaultCallback(dHdDialog_c* i_dialog, void* i_arg);

/* The window */

dHdDialogWindow_c::dHdDialogWindow_c() {
    mpScreen = NULL;
    mScreen = SCREEN_PAD_e;
    mpOtherScreen = NULL;
    mSelect = 0;
    mIsOpen = false;
    mIsArrow = false;
    mArrowTimer = 0;
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mDoExt_getJ2dHeap());
    mButtonNum = 0;
    mMessage = TEXT_NONE_e;
    mpText = NULL;
    mpOtherText = NULL;
    mpArrow = NULL;
    for (int i = 0; i < BUTTON_MAX_e; i++) {
        mpButton[i] = NULL;
        mpButtonLight[i] = NULL;
        mButtonMessage[i] = TEXT_NONE_e;
        mpButtonText[i] = NULL;
    }
    mpString = new dMsgString_c();
    mpCursor = new dSelect_cursor_c(0, 1.0f, NULL);
    mpMount = mDoDvdThd_mountArchive_c::create("/res/LayoutRevo/Amiibo.arc", 0, NULL);
    mDoExt_setCurrentHeap(heap);
    mAnm = ANM_NONE_e;
    mAnmGoal = ANM_NONE_e;
    for (int i = 0; i < POPUP_MAX_e; i++) {
        mpPopup[i] = NULL;
    }
}

void dHdDialogWindow_c::deletePopups() {
    for (int i = 0; i < POPUP_MAX_e; i++) {
        if (mpPopup[i] != NULL) {
            delete mpPopup[i];
            mpPopup[i] = NULL;
        }
    }
}

dHdDialogWindow_c::~dHdDialogWindow_c() {
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mDoExt_getJ2dHeap());
    deletePopups();
    for (int i = 0; i < BUTTON_MAX_e; i++) {
        delete mpButtonLight[i];
        mpButtonLight[i] = NULL;
        delete mpButton[i];
        mpButton[i] = NULL;
    }
    delete mpScreen;
    mpScreen = NULL;
    delete mpOtherScreen;
    mpOtherScreen = NULL;
    delete mpCursor;
    mpCursor = NULL;
    delete mpString;
    mpString = NULL;
    if (mpMount != NULL) {
        mpMount->getArchive()->removeResourceAll();
        mpMount->getArchive()->unmount();
        delete mpMount;
        mpMount = NULL;
    }
    mDoExt_setCurrentHeap(heap);
}

void dHdDialogWindow_c::setAnm(int i_anm) {
    mAnm = i_anm;
    mAnmTimer = 0;
}

// Starts the way from what is shown to i_goal.
void dHdDialogWindow_c::setAnmGoal(u32 i_goal) {
    switch (i_goal) {
    case ANM_NONE_e:
        if (mAnm == ANM_SMALL_OPEN_e || mAnm == ANM_SMALL_e) {
            setAnm(ANM_SMALL_CLOSE_e);
        } else if (mAnm == ANM_SMALL_TO_LARGE_e || mAnm == ANM_LARGE_OPEN_e || mAnm == ANM_LARGE_e) {
            setAnm(ANM_LARGE_CLOSE_e);
        }
        break;
    case ANM_1_e:
        setAnm(ANM_NONE_e);
        break;
    case ANM_SMALL_e:
        if (mAnm == ANM_LARGE_e || mAnm == ANM_LARGE_OPEN_e) {
            setAnm(ANM_LARGE_TO_SMALL_e);
        } else if (mAnm != ANM_LARGE_TO_SMALL_e && mAnm != ANM_SMALL_OPEN_e && mAnm != ANM_SMALL_e) {
            setAnm(ANM_SMALL_OPEN_e);
        }
        break;
    case ANM_LARGE_e:
        if (mAnm == ANM_SMALL_OPEN_e || mAnm == ANM_SMALL_e) {
            setAnm(ANM_SMALL_TO_LARGE_e);
        } else if (mAnm == ANM_SMALL_CLOSE_e || mAnm == ANM_LARGE_CLOSE_e ||
                   (mAnm != ANM_SMALL_TO_LARGE_e && mAnm != ANM_LARGE_OPEN_e && mAnm != ANM_LARGE_e))
        {
            setAnm(ANM_LARGE_OPEN_e);
        }
        break;
    }
}

void dHdDialogWindow_c::fadePopup(int i_popup, int i_isIn, int i_time, int i_length) {
    f32 rate = (f32)i_time / (f32)i_length;
    if (i_isIn) {
        mpPopup[i_popup]->setAlpha((u8)(int)(255.0f * rate));
    } else {
        mpPopup[i_popup]->setAlpha((u8)(int)(255.0f - 255.0f * rate));
    }
    mpPopup[i_popup]->show();
}

// The wave runs from one size to the other, and is thin at both ends.
void dHdDialogWindow_c::swingPopup(int i_popup, int i_time, int i_length, f32 i_start, f32 i_end) {
    if (mpPopup[i_popup] == NULL) {
        return;
    }
    f32 rate = (f32)(i_time % i_length) / (f32)i_length;
    f32 scale = rate * (i_end - i_start) + i_start;
    mpPopup[i_popup]->getPanePtr()->scale(scale, scale);
    if (mAnm == ANM_SMALL_e || mAnm == ANM_LARGE_e) {
        if (rate < 0.25f) {
            mpPopup[i_popup]->setAlpha((u8)(int)(255.0f * rate * 4.0f));
        } else if (rate > 0.75f) {
            mpPopup[i_popup]->setAlpha((u8)(int)(255.0f * (1.0f - (rate - 0.75f) * 4.0f)));
        } else {
            mpPopup[i_popup]->setAlpha(255);
        }
    }
}

void dHdDialogWindow_c::updateAnm() {
    if (mIsOpen) {
        setAnmGoal(mAnmGoal);
    } else if (mAnm != ANM_NONE_e) {
        setAnm(ANM_NONE_e);
    }
    if (mpPopup[POPUP_FRAME_e] == NULL || mpPopup[POPUP_SMALL_e] == NULL || mpPopup[POPUP_SMALL_BACK_e] == NULL) {
        return;
    }

    mAnmTimer++;
    mSwingTimer++;
    switch (mAnm) {
    case ANM_NONE_e:
        for (int i = 0; i < POPUP_MAX_e; i++) {
            mpPopup[i]->hide();
        }
        break;
    case ANM_SMALL_OPEN_e:
        fadePopup(POPUP_FRAME_e, true, mAnmTimer, 15);
        fadePopup(POPUP_SMALL_e, true, mAnmTimer, 15);
        fadePopup(POPUP_SMALL_BACK_e, true, mAnmTimer, 15);
        swingPopup(POPUP_SMALL_e, mSwingTimer, 35, 0.5f, 1.0f);
        if (mAnmTimer >= 15) {
            setAnm(ANM_SMALL_e);
        }
        break;
    case ANM_SMALL_e:
        fadePopup(POPUP_FRAME_e, true, 1, 1);
        fadePopup(POPUP_SMALL_e, true, 1, 1);
        fadePopup(POPUP_SMALL_BACK_e, true, 1, 1);
        swingPopup(POPUP_SMALL_e, mSwingTimer, 35, 0.5f, 1.0f);
        break;
    case ANM_SMALL_CLOSE_e:
        fadePopup(POPUP_FRAME_e, false, mAnmTimer, 7);
        fadePopup(POPUP_SMALL_e, false, mAnmTimer, 7);
        fadePopup(POPUP_SMALL_BACK_e, false, mAnmTimer, 7);
        swingPopup(POPUP_SMALL_e, mSwingTimer, 35, 0.5f, 1.0f);
        if (mAnmTimer >= 7) {
            setAnm(ANM_NONE_e);
        }
        break;
    case ANM_SMALL_TO_LARGE_e:
        fadePopup(POPUP_SMALL_e, false, mAnmTimer, 7);
        fadePopup(POPUP_SMALL_BACK_e, false, mAnmTimer, 7);
        swingPopup(POPUP_SMALL_e, mSwingTimer, 35, 0.5f, 1.0f);
        if (mAnmTimer >= 7) {
            setAnm(ANM_LARGE_OPEN_e);
        }
        break;
    case ANM_LARGE_TO_SMALL_e:
        fadePopup(POPUP_LARGE_e, false, mAnmTimer, 7);
        fadePopup(POPUP_LARGE_BACK_e, false, mAnmTimer, 7);
        fadePopup(POPUP_FRAME_e, false, mAnmTimer, 7);
        swingPopup(POPUP_LARGE_e, mSwingTimer, 35, 0.5f, 1.0f);
        if (mAnmTimer >= 7) {
            setAnm(ANM_SMALL_OPEN_e);
        }
        break;
    case ANM_LARGE_OPEN_e:
        fadePopup(POPUP_LARGE_e, true, mAnmTimer, 7);
        fadePopup(POPUP_LARGE_BACK_e, true, mAnmTimer, 7);
        if (mpPopup[POPUP_FRAME_e]->getPanePtr()->getAlpha() < 255) {
            fadePopup(POPUP_FRAME_e, true, mAnmTimer, 7);
        }
        swingPopup(POPUP_LARGE_e, mSwingTimer, 23, 1.3f, 0.8f);
        if (mAnmTimer >= 7) {
            setAnm(ANM_LARGE_e);
        }
        break;
    case ANM_LARGE_e:
        fadePopup(POPUP_FRAME_e, true, 1, 1);
        fadePopup(POPUP_LARGE_e, true, 1, 1);
        fadePopup(POPUP_LARGE_BACK_e, true, 1, 1);
        swingPopup(POPUP_LARGE_e, mSwingTimer, 23, 1.3f, 0.8f);
        break;
    case ANM_LARGE_CLOSE_e:
        fadePopup(POPUP_FRAME_e, false, mAnmTimer, 30);
        fadePopup(POPUP_LARGE_e, false, mAnmTimer, 30);
        fadePopup(POPUP_LARGE_BACK_e, false, mAnmTimer, 30);
        swingPopup(POPUP_LARGE_e, mSwingTimer, 23, 1.3f, 0.8f);
        if (mAnmTimer >= 30) {
            setAnm(ANM_NONE_e);
        }
        break;
    }
}

void dHdDialogWindow_c::move() {
    mArrowTimer++;
    updateAnm();
}

void dHdDialogWindow_c::setString(J2DTextBox* i_pane, int i_message) {
    if (i_pane == NULL) {
        return;
    }
    if ((u32)(i_message - TEXT_FIRST_e) < TEXT_NUM_e || i_message == 0x154 || i_message == 0x156) {
        mpString->getString(i_message, i_pane, NULL, NULL, NULL, 0);
        if (i_message == 0x154 && dComIfGp_getLanguage() == 5) {
            // too long for the button
            J2DTextBox::TFontSize size;
            i_pane->getFontSize(size);
            i_pane->setFontSize(size.mSizeX * 0.9f, size.mSizeY * 0.9f);
        }
    } else {
        i_pane->getStringPtr()[0] = '\0';
    }
}

void dHdDialogWindow_c::setText(int i_message) {
    mMessage = i_message;
    setString(mpText, i_message);
    switch (i_message) {
    case 0x601:
    case 0x604:
    case 0x607:
    case 0x609:
    case 0x61F:
    case 0x625:
        mAnmGoal = ANM_SMALL_e;
        break;
    case 0x5F4:
        mAnmGoal = ANM_LARGE_e;
        break;
    case 0x620:
        mAnmGoal = ANM_1_e;
        break;
    default:
        mAnmGoal = ANM_NONE_e;
        break;
    }
}

void dHdDialogWindow_c::setScreen(int i_screen) {
    mScreen = i_screen;
    if (mpOtherText != NULL) {
        mpString->getString(i_screen == SCREEN_PAD_e ? 0x140 : 0xFC9, mpOtherText, NULL, NULL, NULL, 0);
    }
    setString(mpText, mMessage);
}

void dHdDialogWindow_c::setSelect(int i_button) {
    if (mSelect == i_button) {
        return;
    }
    if (mpScreen != NULL) {
        if (mSelect >= 0 && mSelect < mButtonNum) {
            mpButton[mSelect]->scaleAnimeStart(0);
            mpButtonLight[mSelect]->alphaAnimeStart(0);
        }
        if (i_button >= 0 && i_button < mButtonNum) {
            mpButton[i_button]->scaleAnimeStart(0);
            mpButtonLight[i_button]->alphaAnimeStart(0);
        }
    }
    mSelect = i_button;
}

void dHdDialogWindow_c::setButtons(int i_text0, int i_text1, int i_text2, int i_select) {
    mButtonMessage[0] = i_text0;
    mButtonMessage[1] = i_text1;
    mButtonMessage[2] = i_text2;
    mSelect = -1;

    int num = 0;
    while (num < BUTTON_MAX_e && mButtonMessage[num] != TEXT_NONE_e) {
        num++;
    }
    mButtonNum = num;

    f32 x;
    if (num == 1) {
        x = 166.0f;
    } else if (num == 2) {
        x = 94.0f;
    } else {
        x = 0.0f;
    }
    for (int i = 0; i < BUTTON_MAX_e; i++) {
        setString(mpButtonText[i], mButtonMessage[i]);
        if (mpScreen != NULL) {
            mpButton[i]->paneTransX(x);
            mpButtonLight[i]->setAlpha(0);
            if (mButtonNum > i) {
                mpButton[i]->show();
            } else {
                mpButton[i]->hide();
            }
        }
    }
    setSelect(i_select >= 0 ? i_select : 0);
}

void dHdDialogWindow_c::setArrow(bool i_show) {
    if (mIsArrow != i_show) {
        mArrowTimer = 0;
    }
    if (mpArrow != NULL) {
        i_show ? mpArrow->show() : mpArrow->hide();
    }
    mIsArrow = i_show;
}

void dHdDialogWindow_c::createPopups() {
    static const u64 tags[POPUP_MAX_e] = {
        MULTI_CHAR('popup1'), MULTI_CHAR('popup2'), MULTI_CHAR('popup3'), MULTI_CHAR('popup7'), MULTI_CHAR('popup8'),
    };
    for (int i = 0; i < POPUP_MAX_e; i++) {
        mpPopup[i] = new CPaneMgr(mpScreen, tags[i], 0, NULL);
        mpPopup[i]->hide();
    }
    mSwingTimer = 0;
}

// The layout can only be made when its archive has been read.
void dHdDialogWindow_c::createScreens() {
    static const u64 buttonTags[BUTTON_MAX_e] = {
        MULTI_CHAR('N_BTN_00'), MULTI_CHAR('N_BTN_01'), MULTI_CHAR('N_BTN_02'),
    };
    static const u64 lightTags[BUTTON_MAX_e] = {
        MULTI_CHAR('P_BTN_H0'), MULTI_CHAR('P_BTN_H1'), MULTI_CHAR('P_BTN_H2'),
    };
    static const u64 textTags[2][BUTTON_MAX_e] = {
        {MULTI_CHAR('T_BTN_J0'), MULTI_CHAR('T_BTN_J1'), MULTI_CHAR('T_BTN_J2')},
        {MULTI_CHAR('T_BTN_F0'), MULTI_CHAR('T_BTN_F1'), MULTI_CHAR('T_BTN_F2')},
    };

    if (mpScreen != NULL || mpMount == NULL || !mpMount->sync()) {
        return;
    }
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mDoExt_getJ2dHeap());

    mpScreen = new J2DScreen();
    mpScreen->setPriority("zelda_amiibo_progress.blo", 0, mpMount->getArchive());
    mpScreen->search(MULTI_CHAR('N_Direct'))->hide();
    mpText = (J2DTextBox*)mpScreen->search(MULTI_CHAR('msg_text'));
    mpText->setString(0x400, "");
    mpText->setFont(mDoExt_getMesgFont());
    setText(mMessage);
    setScreen(mScreen);

    for (int i = 0; i < BUTTON_MAX_e; i++) {
        mpButton[i] = new CPaneMgr(mpScreen, buttonTags[i], 0, NULL);
        mpButton[i]->scaleAnimeStart(5);
        mpButtonLight[i] = new CPaneMgr(mpScreen, lightTags[i], 0, NULL);
        mpButtonLight[i]->alphaAnimeStart(5);

        J2DTextBox* text = (J2DTextBox*)mpScreen->search(textTags[0][i]);
        text->setFont(mDoExt_getMesgFont());
        text->setString(0x80, "");
        if (dComIfGp_getLanguage() == 0) {
            text->show();
            mpButtonText[i] = text;
        } else {
            text->hide();
        }

        text = (J2DTextBox*)mpScreen->search(textTags[1][i]);
        text->setFont(mDoExt_getMesgFont());
        text->setString(0x80, "");
        if (dComIfGp_getLanguage() != 0) {
            text->show();
            mpButtonText[i] = text;
        } else {
            text->hide();
        }
    }
    mpArrow = mpScreen->search(MULTI_CHAR('N_GLW_GP'));

    mpOtherScreen = new J2DScreen();
    mpOtherScreen->setPriority("zelda_amiibo_progress.blo", 0, mpMount->getArchive());
    mpOtherScreen->search(MULTI_CHAR('N_Popup'))->hide();
    mpOtherScreen->search(MULTI_CHAR('N_BTN_GP'))->hide();
    mpOtherScreen->search(MULTI_CHAR('N_GLW_GP'))->hide();
    mpOtherText = (J2DTextBox*)mpOtherScreen->search(MULTI_CHAR('dir_text'));
    mpOtherText->setString(0x400, "");
    mpOtherText->setFont(mDoExt_getMesgFont());

    setButtons(mButtonMessage[0], mButtonMessage[1], mButtonMessage[2], -1);
    setSelect(mSelect);
    setArrow(mIsArrow);
    setScreen(mScreen);
    createPopups();
    mDoExt_setCurrentHeap(heap);
}

void dHdDialogWindow_c::draw() {
    if (mpScreen == NULL) {
        createScreens();
        if (mpScreen == NULL) {
            return;
        }
    }
    if (!mIsOpen) {
        return;
    }
    if (mScreen != SCREEN_BOTH_e && mScreen != dHd_getDrawScreen() && !func_02BDE9B0() && !func_02BDE9BC()) {
        mpOtherScreen->draw(0.0f, 0.0f, NULL);
        return;
    }

    for (int i = 0; i < BUTTON_MAX_e; i++) {
        if (mSelect == i) {
            mpButton[i]->scaleAnime(5, 1.0f, 1.11f, 0);
            mpButtonLight[i]->alphaAnime(5, 0, 255, 0);
        } else {
            mpButton[i]->scaleAnime(5, 1.11f, 1.0f, 0);
            mpButtonLight[i]->alphaAnime(5, 255, 0, 0);
        }
    }

    if (mpArrow != NULL && mIsArrow) {
        int light = (int)(JMASCos((s16)(mArrowTimer * 0x800)) * 56.0f + 56.0f);
        mpScreen->search(MULTI_CHAR('PICT_002'))->setAlpha(light + 0x40);
        ((J2DPicture*)mpScreen->search(MULTI_CHAR('PICT_001')))
            ->setWhite(JUtility::TColor(light + 0x8E, 255, light + 0x8E, 255));
    }

    mpScreen->draw(0.0f, 0.0f, dComIfGp_getCurrentGrafPort());
    mpString->drawOutFontLocal(mpText, -1.0f);

    if (mpCursor != NULL && mSelect >= 0 && mSelect < mButtonNum) {
        Vec pos = mpButton[mSelect]->getGlobalVtxCenter(mpButton[mSelect]->getPanePtr(), true, 0);
        mpCursor->setPos(pos.x - 1.5f, pos.y - 1.0f, mpButton[mSelect]->getPanePtr(), true);
        mpCursor->setAlphaRate(1.0f);
        mpCursor->setParam(1.05f, 0.88f, 0.06f, 0.5f, 0.5f);
        mpCursor->draw();
    }
}

void dHdDialogWindow_c::setOpen(bool i_open) {
    mIsOpen = i_open;
}

bool dHdDialogWindow_c::isClosed() {
    return mpMount != NULL && mpMount->sync();
}

int dHdDialogWindow_c::getTouchButton(f32 i_x, f32 i_y) {
    for (int i = 0; i < mButtonNum && mIsOpen; i++) {
        Vec min = mpButton[i]->getPanePtr()->getGlbVtx(0);
        Vec max = mpButton[i]->getPanePtr()->getGlbVtx(3);
        if (i_x >= min.x && i_y >= min.y && i_x <= max.x && i_y <= max.y) {
            return i;
        }
    }
    return -1;
}

/* The sign of the figures */

// i_type: 0 to 8, by columns; the point is that corner, edge or the middle of the picture
dHdDialogIcon_c::dHdDialogIcon_c(int i_type, f32 i_x, f32 i_y) {
    mIsShow = false;
    mTimer = 0;
    mAlpha = 0;
    mBrightness = 0;
    mTexture.storeTIMG((const ResTIMG*)dComIfG_getObjectRes("Always", "z_amiibo_logo.bti"), (u8)0);

    // the picture is made for a screen of 1920x1080, places are those of the GameCube's 608x448 with the borders
    f32 width = (f32)mTexture.getWidth() * 808.0f / 1920.0f;
    f32 height = (f32)mTexture.getHeight() * 448.0f / 1080.0f;

    f32 rate;
    if ((u32)i_type <= 2) {
        rate = 0.0f;
    } else if ((u32)i_type >= 6 && (u32)i_type <= 8) {
        rate = 1.0f;
    } else {
        rate = 0.5f;
    }
    mLeft = i_x - rate * width;

    if (i_type == 0 || i_type == 3 || i_type == 6) {
        rate = 0.0f;
    } else if (i_type == 2 || i_type == 5 || i_type == 8) {
        rate = 1.0f;
    } else {
        rate = 0.5f;
    }
    mTop = i_y - rate * height;

    // onto whole pixels
    mLeft = (f32)floor((mLeft + 100.0f) * (1920.0f / 808.0f)) * (808.0f / 1920.0f) - 100.0f;
    mTop = (f32)floor(mTop * (1080.0f / 448.0f)) * (448.0f / 1080.0f);
    mRight = mLeft + width;
    mBottom = mTop + height;
}

dHdDialogIcon_c::~dHdDialogIcon_c() {}

void dHdDialogIcon_c::move() {
    mTimer++;
    int goal = mIsShow ? 255 : 0;
    if (mAlpha < goal) {
        if (mAlpha + 26 < goal) {
            goal = mAlpha + 26;
        }
    } else if (mAlpha - 51 > goal) {
        goal = mAlpha - 51;
    }
    mAlpha = goal;
    mBrightness = (int)(32.0f * JMASCos((s16)(mTimer * 0x8000 / 30)) + 191.0f);
}

void dHdDialogIcon_c::setShow(bool i_show) {
    mIsShow = i_show;
}

void dHdDialogIcon_c::draw() {
    dComIfGp_getCurrentGrafPort()->setPort();
    mTexture.load(GX_TEXMAP0);
    GXSetNumChans(0);
    GXSetNumTexGens(1);
    GXSetNumIndStages(0);
    GXSetNumTevStages(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_COPY);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXColor color = {(u8)mBrightness, (u8)mBrightness, (u8)mBrightness, (u8)mAlpha};
    GXSetTevColor(GX_TEVREG0, color);
    if (mAlpha != 0) {
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(mLeft, mTop, 0.0f);
        GXTexCoord2s8(0, 0);
        GXPosition3f32(mRight, mTop, 0.0f);
        GXTexCoord2s8(1, 0);
        GXPosition3f32(mRight, mBottom, 0.0f);
        GXTexCoord2s8(1, 1);
        GXPosition3f32(mLeft, mBottom, 0.0f);
        GXTexCoord2s8(0, 1);
        GXEnd();
    }
}

/* The sounds */

static int l_seTimer;
static int l_seNo;
static int l_seWait[4] = {-1, -1, -1, -1};

void dHdDialog_c::startSe(int i_no) {
    if (l_seTimer != 0) {
        for (int i = 0; i < 4; i++) {
            if (l_seWait[i] < 0) {
                l_seWait[i] = i_no;
                break;
            }
        }
        return;
    }

    l_seNo = i_no;
    switch (i_no) {
    case 0:
        dHdAud_startSpeakerSe(Z2AudioMgr::mAudioMgrPtr, 0);
        l_seTimer = 20;
        break;
    case 1:
        dHdAud_startSpeakerSe(Z2AudioMgr::mAudioMgrPtr, 1);
        l_seTimer = 20;
        break;
    case 2:
        dHdAud_startSpeakerSe(Z2AudioMgr::mAudioMgrPtr, 2);
        l_seTimer = 50;
        break;
    case 3:
        dHdAud_startSpeakerSe(Z2AudioMgr::mAudioMgrPtr, 4);
        l_seTimer = 80;
        break;
    case 4:
        dHdAud_startSpeakerSe(Z2AudioMgr::mAudioMgrPtr, 5);
        l_seTimer = 90;
        break;
    case 5:
        mDoAud_seStart(Z2SE_SY_EXP_WIN_OPEN, NULL, 0, 0);
        l_seTimer = 10;
        break;
    case 6:
        mDoAud_seStart(0x6D, NULL, 0, 0);
        l_seTimer = 20;
        break;
    case 7:
        mDoAud_seStart(0x6E, NULL, 0, 0);
        l_seTimer = 20;
        break;
    case 9:
        mDoAud_seStart(0xAA, NULL, 0, 0);
        l_seTimer = 20;
        break;
    default:
        l_seTimer = 1;
        break;
    }
}

void dHdDialog_c::moveSe() {
    if (l_seTimer == 0) {
        return;
    }
    if (l_seNo == 8 && l_seWait[0] < 0) {
        // while the figure is written
        mDoAud_seStartLevel(0xA9, NULL, 0, 0);
        return;
    }
    l_seTimer--;
    if (l_seTimer == 0 && l_seWait[0] >= 0) {
        startSe(l_seWait[0]);
        for (int i = 0; i < 4; i++) {
            l_seWait[i] = i + 1 < 4 ? l_seWait[i + 1] : -1;
        }
    }
}

BOOL dHdDialog_c::isSeWait() {
    return l_seTimer != 0;
}

/* What happens after a request, if nobody else wants to decide */

static void setMessageOnly(dHdDialog_c* i_dialog, int i_message) {
    i_dialog->setText(i_message);
    i_dialog->setButtons(dHdDialogWindow_c::TEXT_NONE_e, dHdDialogWindow_c::TEXT_NONE_e,
                         dHdDialogWindow_c::TEXT_NONE_e, -1);
    i_dialog->open(1);
}

static void setQuestion(dHdDialog_c* i_dialog, int i_message, int i_yes) {
    i_dialog->setText(i_message);
    i_dialog->setButtons(0x61A, i_yes, dHdDialogWindow_c::TEXT_NONE_e, -1);
    i_dialog->open(1);
}

static void initSettings(nn::nfp::AmiiboSettingsArgsIn* o_args, int i_mode) {
    dHdNfp_initSettings(o_args);
    o_args->mMode = i_mode;
    memmove(&o_args->mTagInfo, dHdNfp_getTagInfo(), sizeof(o_args->mTagInfo));
}

int l_defaultCallback(dHdDialog_c* i_dialog, void*) {
    typedef nn::nfp::AmiiboSettingsArgsIn Settings;
    nn::Result result = i_dialog->mResult;
    if (result.isSuccess()) {
        return 0;
    }

    if (result.isIn(nn::Result::MODULE_GAME_e, 1, 2)) {
        if (i_dialog->getMessage() == 0x5F6) {
            dHdDialog_c::startSe(6);
            return 0;
        }
        dHdDialog_c::startSe(5);
        setMessageOnly(i_dialog, 0x5F6);
        return 1;
    }

    if (result.isIn(nn::Result::MODULE_GAME_e, 2, 3)) {
        if (i_dialog->getMessage() == 0x5F8) {
            dHdDialog_c::startSe(6);
            return 0;
        }
        dHdDialog_c::startSe(5);
        setMessageOnly(i_dialog, 0x5F8);
        return 1;
    }

    if (result.isIn(nn::Result::MODULE_NFP_e, 0xFF00, 0x10400)) {
        if (i_dialog->getMessage() == 0x5FC) {
            dHdDialog_c::startSe(6);
            return 0;
        }
        dHdDialog_c::startSe(5);
        dHdDialog_c::startSe(1);
        setMessageOnly(i_dialog, 0x5FC);
        return 1;
    }

    // The next three ask whether to go to the system's settings.
    if (result.isIn(nn::Result::MODULE_NFP_e, 0xFA00, 0xFF00)) {
        if (i_dialog->getMessage() != 0x5FF) {
            dHdDialog_c::startSe(5);
            dHdDialog_c::startSe(1);
            setQuestion(i_dialog, 0x5FF, 0x61E);
            return 1;
        }
        if (i_dialog->getSelect() == 1) {
            Settings args;
            dHdDialog_c::startSe(6);
            initSettings(&args, Settings::MODE_RESTORE_e);
            args.mIsRegistered = false;
            i_dialog->openSettings(args);
            return 1;
        }
        dHdDialog_c::startSe(7);
        return 0;
    }

    if (result.isIn(nn::Result::MODULE_NFP_e, 0x10900, 0x10E00)) {
        if (i_dialog->getMessage() != 0x5FD) {
            dHdDialog_c::startSe(5);
            dHdDialog_c::startSe(1);
            setQuestion(i_dialog, 0x5FD, 0x61C);
            return 1;
        }
        if (i_dialog->getSelect() == 1) {
            Settings args;
            dHdDialog_c::startSe(6);
            initSettings(&args, Settings::MODE_REGISTER_e);
            args.mIsRegistered = false;
            args.mCommonInfo = *dHdNfp_getCommonInfo();
            i_dialog->openSettings(args);
            return 1;
        }
        dHdDialog_c::startSe(7);
        return 0;
    }

    if (result.isIn(nn::Result::MODULE_NFP_e, 0x11300, 0x11800)) {
        if (i_dialog->getMessage() != 0x5FE) {
            if (i_dialog->mType != 5) {
                dHdDialog_c::startSe(5);
            }
            dHdDialog_c::startSe(1);
            setQuestion(i_dialog, 0x5FE, 0x61D);
            return 1;
        }
        if (i_dialog->getSelect() == 1) {
            Settings args;
            dHdDialog_c::startSe(6);
            initSettings(&args, Settings::MODE_DELETE_e);
            args.mIsRegistered = dHdNfp_isRegistered();
            if (args.mIsRegistered) {
                args.mRegisterInfo = *dHdNfp_getRegisterInfo();
            }
            args.mCommonInfo = *dHdNfp_getCommonInfo();
            i_dialog->openSettings(args);
            return 1;
        }
        dHdDialog_c::startSe(7);
        return 0;
    }

    if (i_dialog->mType == 5 && result.isIn(nn::Result::MODULE_NFP_e, 0x3E880, 0x3EA80)) {
        dHdDialog_c::startSe(1);
        setMessageOnly(i_dialog, 0x607);
        i_dialog->setContinue();
        return 1;
    }

    if (result.isIn(nn::Result::MODULE_NFP_e, 0x11D00, 0x12200)) {
        dHdDialog_c::startSe(1);
        setMessageOnly(i_dialog, 0x608);
        i_dialog->setContinue();
        return 1;
    }

    if (result.isIn(nn::Result::MODULE_GAME_e, 3, 4)) {
        dHdDialog_c::startSe(7);
        return 0;
    }

    // everything else is told by the system
    dHdError_setResult(result);
    return 0;
}

/* The message box */

void dHdDialog_c::setCallback(callback i_func, void* i_arg) {
    mCallback = i_func != NULL ? i_func : l_defaultCallback;
    mCallbackArg = i_arg;
}

dHdDialog_c::dHdDialog_c(int i_iconType, int i_place, f32 i_x, f32 i_y) {
    mResult.mValue = -1;
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mDoExt_getJ2dHeap());
    l_dialog = this;
    mpWindow = new dHdDialogWindow_c();
    mpIcon = new dHdDialogIcon_c(i_iconType, i_x, i_y);
    mType = 0;
    mPlace = i_place;
    setCallback(NULL, NULL);
    mState = STATE_WAIT_e;
    mDelay = 0;
    mWriteKind = 7;
    mResult.mValue = 0;
    mTimer = 0;
    memset(mWriteData, 0, sizeof(mWriteData));
    memset(&mTag, 0, sizeof(mTag));
    mIsContinue = false;
    mSettingsState = 0;
    mActiveTimer = 0;
    mIsIcon = 0;
    mAction = dInputAction_c("LEGACY_cursor");
    mIsMenuUi = false;
    mDoExt_setCurrentHeap(heap);
}

dHdDialog_c::~dHdDialog_c() {
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mDoExt_getJ2dHeap());
    if (dHdNfp_getState() != 2) {
        dHdNfp_stop();
    }
    delete mpWindow;
    mpWindow = NULL;
    delete mpIcon;
    mpIcon = NULL;
    l_dialog = NULL;
    mDoExt_setCurrentHeap(heap);
    if (mIsMenuUi) {
        dMw_closeMenuUi();
    }
}

void dHdDialog_c::setType(int i_type) {
    memset(&mTag, 0, sizeof(mTag));
    mType = i_type;
    mIsContinue = false;
}

void dHdDialog_c::setWriteData(int i_kind, const void* i_data) {
    mWriteKind = i_kind;
    memset(mWriteData, 0, sizeof(mWriteData));
    if (i_data != NULL && *(const u8*)i_data != 0) {
        memcpy(mWriteData, i_data, sizeof(mWriteData));
    }
}

void dHdDialog_c::setState(int i_state) {
    bool isMenuUi = i_state == STATE_RESULT_e || i_state == STATE_MESSAGE_e || mIsContinue;
    if (isMenuUi) {
        if (!mIsMenuUi) {
            dMw_openMenuUi();
        }
    } else if (mIsMenuUi) {
        dMw_closeMenuUi();
    }
    mIsMenuUi = isMenuUi;
    mpWindow->setArrow(false);

    bool isWrite = mType == 5;
    switch (i_state) {
    case STATE_RUN_e:
        mpWindow->setOpen(isWrite || mIsContinue);
        mTimer = isWrite ? 60 : 0;
        if (isWrite && !dHdNfp_start()) {
            startSe(0);
            startSe(8);
        }
        break;
    case STATE_RESULT_e:
    case STATE_MESSAGE_e:
        mpWindow->setOpen(mDelay == 0);
        mTimer = 10;
        break;
    case STATE_CLOSE_e:
        memset(&mTag, 0, sizeof(mTag));
        mpWindow->setText(dHdDialogWindow_c::TEXT_NONE_e);
        mpWindow->setOpen(false);
        mTimer = 90;
        break;
    default:
        mpWindow->setOpen((isWrite || mIsContinue) && mType != 0);
        if (i_state == STATE_START_e && mIsContinue && !isWrite) {
            mTimer = 10;
        } else {
            mTimer = 0;
        }
        break;
    }
    mState = i_state;
}

void dHdDialog_c::finish() {
    int type = mType;
    mIsContinue = false;
    mDelay = 0;

    if (mCallback(this, mCallbackArg)) {
        // the callback may have started something else
        mIsContinue |= mType != type;
        if (mIsContinue) {
            setState(STATE_WAIT_e);
        } else if (mState == STATE_MESSAGE_e) {
            setState(STATE_MESSAGE_e);
        } else {
            setState(STATE_RESULT_e);
        }
    } else if (mState == STATE_MESSAGE_e) {
        mpWindow->setOpen(false);
        mIsContinue = false;
        setState(STATE_WAIT_e);
    } else {
        setState(STATE_CLOSE_e);
    }
}

void dHdDialog_c::end() {
    if (mType == 5) {
        if (dHdNfp_getResult() == 3) {
            setState(STATE_RUN_e);
            mTimer = 0;
            return;
        }
        mpWindow->setText(0x5F4);
        mpWindow->setButtons(dHdDialogWindow_c::TEXT_NONE_e, dHdDialogWindow_c::TEXT_NONE_e,
                             dHdDialogWindow_c::TEXT_NONE_e, -1);
    }
    setState(STATE_RUN_e);
}

// Moves the choice, and says whether it was made.
bool dHdDialog_c::checkDecide() {
    if (mpWindow->mMessage == 0x605 || mpWindow->mMessage == 0x621) {
        return mTimer == 0 && !dHdNfp_isBusy();
    }

    if (mTimer == 0 && (dMw_A_TRIGGER() || (mpWindow->mButtonNum == 0 && dMw_B_TRIGGER()))) {
        return true;
    }

    if (mpWindow->mButtonNum > 0) {
        if (dHdPad_isMenuLeft() && mpWindow->mSelect > 0) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mpWindow->setSelect(mpWindow->mSelect - 1);
        }
        if (dHdPad_isMenuRight() && mpWindow->mSelect + 1 < mpWindow->mButtonNum) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mpWindow->setSelect(mpWindow->mSelect + 1);
        }
        if ((mAction.get()->mButton & dCsr_mng_c::csr_c::TOUCH_END_e) != 0) {
            dInputStick_c pos = mAction.get()->getStick();
            mDoGph_touchToScreen(&pos.x, &pos.y);
            int button = mpWindow->getTouchButton(pos.x, pos.y);
            if (button >= 0) {
                if (mpWindow->mSelect == button) {
                    return true;
                }
                mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
                mpWindow->setSelect(button);
            }
        }
    } else {
        mpWindow->setArrow(mTimer == 0 && !mDoRst::isReset());
    }

    if (mpWindow->mMessage == 0x156) {
        // "connect a controller" goes away by itself
        return dHdController_c::getInstance()->isConnected(dHdController_c::PRO_e);
    }
    return false;
}

// Leaves for the system's settings as soon as the screen is black.
void dHdDialog_c::openSettings(const nn::nfp::AmiiboSettingsArgsIn& i_args) {
    mSettings = i_args;
    mSettingsState = 1;
    dMw_c::dMw_fade_out();
}

void dHdDialog_c::open(int i_screen) {
    mpWindow->setScreen(i_screen);
}

void dHdDialog_c::move(bool i_isAccept) {
    bool isAccept = i_isAccept;
    bool isSettings = mSettingsState != 0;
    if (mSettingsState == 1) {
        if (mDoGph_gInf_c::getFader()->getStatus() == 0) {
            const char* anchor = dHdNfp_getAnchor();
            memcpy(&mTag, &mSettings.mTagInfo.mTagId, sizeof(mTag));
            dHdNfp_openSettings(mSettings, anchor);
            dMw_c::dMw_fade_in();
            mIsContinue = false;
            setState(STATE_WAIT_e);
            mpWindow->setOpen(false);
            mSettingsState = 2;
        }
    } else if (mSettingsState == 2) {
        int fadeStatus = mDoGph_gInf_c::getFader()->getStatus();
        if ((fadeStatus == 1 || fadeStatus == 2) && dHdNfp_getSettingsResult() != dHdNfp_SETTINGS_NONE_e) {
            if (dHdNfp_getSettingsResult() == 0) {
                if (!mpWindow->mIsOpen) {
                    if (mPlace == 1 || mPlace == 2 || mPlace == 4) {
                        setText(0x61F);
                    } else {
                        setText(0x604);
                    }
                    setButtons(dHdDialogWindow_c::TEXT_NONE_e, dHdDialogWindow_c::TEXT_NONE_e,
                               dHdDialogWindow_c::TEXT_NONE_e, -1);
                    open(1);
                    mpWindow->setOpen(true);
                    mIsContinue = true;
                }
            } else {
                memset(&mTag, 0, sizeof(mTag));
                setText(dHdDialogWindow_c::TEXT_NONE_e);
                setButtons(dHdDialogWindow_c::TEXT_NONE_e, dHdDialogWindow_c::TEXT_NONE_e,
                           dHdDialogWindow_c::TEXT_NONE_e, -1);
                open(1);
            }
            if (mDoGph_gInf_c::getFader()->getStatus() == 1) {
                mSettingsState = 0;
                if (mType == 5 && dHdNfp_getSettingsResult() != 0) {
                    mResult.mValue = dHdNfp_RESULT_CANCEL_e;
                    finish();
                    return;
                }
            }
        }
    }
    if (isSettings) {
        isAccept = mSettingsState == 0;
    }

    switch (mState) {
    case STATE_WAIT_e:
        if (isAccept) {
            if (mType == 3) {
                dHdNfp_search();
                setState(STATE_START_e);
            } else if (mType == 4) {
                dHdNfp_read();
                setState(STATE_START_e);
            } else if (mType == 5) {
                dHdNfp_write(mWriteKind, (const nn::nfp::TagId*)mWriteData);
                setState(STATE_START_e);
            }
        }
        break;
    case STATE_START_e:
        if (mType != 5 && mIsContinue) {
            mpWindow->setArrow(mTimer == 0 && !mDoRst::isReset());
        }
        if (dHdNfp_getState() != mType || !isAccept) {
            if (dHdNfp_getState() != 2) {
                dHdNfp_stop();
            }
            mIsContinue = false;
            setState(STATE_WAIT_e);
        } else if (mType == 5 && dMw_B_TRIGGER()) {
            memset(&mTag, 0, sizeof(mTag));
            dHdNfp_cancel();
            setState(STATE_RUN_e);
            mTimer = 0;
        } else if (mTimer == 0 && mType != 5 && mIsContinue &&
                   (dMw_A_TRIGGER() || (mpWindow->mButtonNum == 0 && dMw_B_TRIGGER())))
        {
            memset(&mTag, 0, sizeof(mTag));
            dHdNfp_cancel();
            setState(STATE_RUN_e);
            mIsContinue = false;
        } else if (dHdNfp_getResult() != 0) {
            end();
        }
        break;
    case STATE_RUN_e:
        if (!isAccept) {
            if (dHdNfp_getState() != 2) {
                dHdNfp_stop();
            }
            mIsContinue = false;
            setState(STATE_WAIT_e);
        } else if ((dHdNfp_getState() != mType || dHdNfp_isDone()) && mTimer == 0) {
            if (dHdNfp_getState() != mType) {
                mResult.mValue = dHdNfp_RESULT_CANCEL_e;
            } else if (mTag.mSize != 0 && !dHdNfp_isSameTag(mTag, dHdNfp_getTagInfo()->mTagId)) {
                mResult.mValue = dHdNfp_RESULT_OTHER_e;
            } else {
                mResult = *dHdNfp_getError();
            }
            finish();
        }
        break;
    case STATE_RESULT_e:
    case STATE_MESSAGE_e:
        mpWindow->setOpen(mDelay == 0);
        if (checkDecide()) {
            finish();
        }
        break;
    default:
        if (mType != 5 && (!isAccept || mTimer == 0)) {
            mIsContinue = false;
            setState(STATE_WAIT_e);
        }
        break;
    }

    if (isOpen() || mDelay != 0) {
        mActiveTimer = 10;
    } else if (mActiveTimer > 0) {
        mActiveTimer--;
    }
}

bool dHdDialog_c::isOpen() {
    return mpWindow->mIsOpen;
}

bool dHdDialog_c::isClosed() {
    return mpWindow != NULL && mpWindow->isClosed() && mpIcon != NULL;
}

bool dHdDialog_c::isActive() {
    return mActiveTimer > 0 || !isClosed();
}

void dHdDialog_c::setMessage(int i_message, int i_text0, int i_text1, int i_text2) {
    if (mState == STATE_WAIT_e) {
        mpWindow->setText(i_message);
        mpWindow->setButtons(i_text0, i_text1, i_text2, -1);
        mpWindow->setOpen(true);
        mType = 0;
        setState(STATE_MESSAGE_e);
    }
}

void dHdDialog_c::updateTimers() {
    if (mDelay == 0) {
        mTimer = mTimer - 1 < 0 ? 0 : mTimer - 1;
    }
    mDelay = mDelay - 1 < 0 ? 0 : mDelay - 1;
}

void dHdDialog_c::draw() {
    bool isTitle = fopAcM_SearchByName(fpcNm_TITLE_e) != NULL;

    if ((isTitle || mpWindow->mIsOpen) && !func_02BDE9B0() && !func_02BDE9BC()) {
        if (dHd_getDrawScreen() == 0) {
            dHdScreen_keepTV();
            func_02BDE9C8(false);
            dHdScreen_setMenuOnly(0);
        } else {
            if (mpWindow->mMessage != 0x156) {
                dHdScreen_keepPad();
            }
            func_02BDE9C8(false);
            dHdScreen_setMenuOnly(0);
        }
    }

    if (dHd_getDrawScreen() == 0) {
        bool isShow = mIsIcon || (mType != 0 && dHdNfp_isRunning(mType));
        mpWindow->move();
        mpIcon->setShow(isShow);
        mpIcon->move();
    }
    if (!isTitle || dHd_getDrawScreen() == 1 || func_02BDE9B0() || func_02BDE9BC()) {
        mpIcon->draw();
    }
    mpWindow->draw();

    // the window lies over the fader of the TV, so it is drawn again for the GamePad
    if ((isTitle || mpWindow->mIsOpen) && dHd_getDrawScreen() == 1 && !func_02BDE9B0() && !func_02BDE9BC() &&
        JFWDisplay::getManager()->getFader() != NULL)
    {
        dHdFader_drawPad(JFWDisplay::getManager()->getFader());
    }
}

// HD: called by the frame of the TV and by that of the GamePad (m_Do_graphic.cpp)
void func_02005EA4() {
    if (l_dialog != NULL) {
        l_dialog->updateTimers();
        l_dialog->draw();
    }
}

void func_02005EDC() {
    if (l_dialog != NULL) {
        l_dialog->draw();
    }
}
