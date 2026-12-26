/**
 * d_menu_fishing.cpp
 * Menu - Fishing Journal
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_menu_fishing.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "d/d_menu_dmap.h"
#include "d/d_cursor_mng.h"
#include "d/d_hd_pad.h"
#include "d/d_meter2_info.h"
#include "d/d_select_cursor.h"
#include "d/d_meter_HIO.h"
#include "d/d_msg_string.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_graphic.h"
#include <cstdio>
#include <cstring>

typedef void (dMenu_Fishing_c::*initFunc)();
initFunc map_init_process[] = {
    &dMenu_Fishing_c::wait_init,
};

typedef void (dMenu_Fishing_c::*moveFunc)();
moveFunc map_move_process[] = {
    &dMenu_Fishing_c::wait_move,
};

dMenu_Fishing_c::dMenu_Fishing_c(JKRExpHeap* i_heap, STControl* i_stick, CSTControl* i_cStick) {
    dMw_openMenuUi();
    mpHeap = i_heap;
    mpArchive = NULL;
    mpMount = NULL;
    mStatus = READY_OPEN;
    mProcess = 0;
}

dMenu_Fishing_c::~dMenu_Fishing_c() {
    dMw_closeMenuUi();

    delete mpAnmCsr;
    mpAnmCsr = NULL;

    dCsr_mng_c::releaseCsr(mpCsr);
    delete mpCsr;
    mpCsr = NULL;

    dCsr_mng_c::releaseObj(mpBloObj);
    delete mpBloObj;
    mpBloObj = NULL;

    delete mpDrawCursor;
    mpDrawCursor = NULL;

    delete mpString;
    mpString = NULL;

    delete mpBlackTex;
    mpBlackTex = NULL;

    delete mpScreen;
    mpScreen = NULL;

    delete mpParent;
    mpParent = NULL;

    for (int i = 0; i < MAX_FINDABLE_FISHES; i++) {
        delete mpFishParent[i];
        mpFishParent[i] = NULL;
        delete mpFishFrame[i];
        mpFishFrame[i] = NULL;
        delete mpFishPicture[i];
        mpFishPicture[i] = NULL;
    }

    delete mpIconScreen;
    mpIconScreen = NULL;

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

    if (mpMount) {
        mpMount->getArchive()->unmount();
        delete mpMount;
        mpMount = NULL;
    }

    if (mpArchive) {
        mpArchive->unmount();
        mpArchive = NULL;
    }
}

void dMenu_Fishing_c::_create() {
    mpString = new dMsgString_c();
    screenSetBase();
    screenSetDoIcon();
    init();

    // the first fish of the list that was caught
    if (mpFishParent[5]->isVisible()) {
        select(5);
    } else if (mpFishParent[3]->isVisible()) {
        select(3);
    } else if (mpFishParent[2]->isVisible()) {
        select(2);
    } else if (mpFishParent[0]->isVisible()) {
        select(0);
    } else if (mpFishParent[4]->isVisible()) {
        select(4);
    } else if (mpFishParent[1]->isVisible()) {
        select(1);
    } else {
        select(5);
    }
}

void dMenu_Fishing_c::_move() {
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mpHeap);
    u8 old_process = mProcess;
    (this->*map_move_process[mProcess])();
    if (old_process != mProcess) {
        (this->*map_init_process[mProcess])();
    }
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Fishing_c::_draw() {
    if (mpArchive) {
        J2DGrafContext* grafPort = dComIfGp_getCurrentGrafPort();
        mpBlackTex->setAlpha(0xff);
        mpBlackTex->draw(0.0f, 0.0f, 608.0f, 448.0f, 0, 0, 0);
        mpScreen->draw(0.0f, 0.0f, grafPort);
        mpIconScreen->draw(0.0f, 0.0f, grafPort);
        mpDrawCursor->draw();
    }
}

bool dMenu_Fishing_c::isSync() {
    if (mpMount != NULL && !mpMount->sync()) {
        return false;
    }
    return true;
}

void dMenu_Fishing_c::init() {
    for (int i = 0; i < MAX_FINDABLE_FISHES; i++) {
        u8 fishNum = dComIfGs_getFishNum(i);  // HD: only the low byte counts here
        if (fishNum != 0) {
            mpFishParent[i]->show();
        } else {
            mpFishParent[i]->hide();
        }
    }
    (this->*map_init_process[mProcess])();
}

int dMenu_Fishing_c::_open() {
    if (mpMount == NULL) {
        mpMount = mDoDvdThd_mountArchive_c::create("/res/LayoutRevo/fishresR.arc", 0, NULL);
    }
    if (mpArchive == NULL) {
        if (!mpMount->sync()) {
            return 0;
        }
        mpArchive = (JKRArchive*)mpMount->getArchive();
        delete mpMount;
        mpMount = NULL;
        _create();
    }
    mStatus = READY_MOVE;
    mpParent->scale(1.0f, 1.0f);
    mpParent->setAlphaRate(1.0f);
    return 1;
}

int dMenu_Fishing_c::_close() {
    mStatus = CLOSED;
    mpParent->scale(0.0f, 0.0f);
    mpParent->setAlphaRate(0.0f);
    return 1;
}

void dMenu_Fishing_c::wait_init() {
    setAButtonString(0);
    setBButtonString(0x3F9); // "Back"
}

// HD: true while the pointer is on a fish or the touch is held
bool dMenu_Fishing_c::checkTouch() {
    if (mpBloObj != NULL) {
        mpBloObj->calc();
    }
    if (mpCsr->m_pointed_obj == mpBloObj && mpBloObj->m_pane_handle != NULL) {
        for (int i = 0; i < MAX_FINDABLE_FISHES; i++) {
            if (mpFishParent[i] != NULL && mpFishParent[i]->getPanePtr() == mpBloObj->m_pane_handle)
            {
                if (mIndex != i) {
                    Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                             -1.0f, 0);
                    select(i);
                }
                return true;
            }
        }
        return false;
    }
    return mpCsr->m_touch_pane != NULL;
}

// HD: the fish next to the selected one, by the place on the page
u32 dMenu_Fishing_c::getLeftIndex() {
    switch (mIndex) {
    case 0:
        if (mpFishParent[5]->isVisible()) {
            return 5;
        }
        if (mpFishParent[3]->isVisible()) {
            return 3;
        }
        if (mpFishParent[2]->isVisible()) {
            return 2;
        }
        break;
    case 4:
        if (mpFishParent[3]->isVisible()) {
            return 3;
        }
        if (mpFishParent[5]->isVisible()) {
            return 5;
        }
        if (mpFishParent[2]->isVisible()) {
            return 2;
        }
        break;
    case 1:
        if (mpFishParent[2]->isVisible()) {
            return 2;
        }
        if (mpFishParent[3]->isVisible()) {
            return 3;
        }
        if (mpFishParent[5]->isVisible()) {
            return 5;
        }
        break;
    }
    return mIndex;
}

u32 dMenu_Fishing_c::getRightIndex() {
    switch (mIndex) {
    case 5:
        if (mpFishParent[0]->isVisible()) {
            return 0;
        }
        if (mpFishParent[4]->isVisible()) {
            return 4;
        }
        if (mpFishParent[1]->isVisible()) {
            return 1;
        }
        break;
    case 3:
        if (mpFishParent[4]->isVisible()) {
            return 4;
        }
        if (mpFishParent[0]->isVisible()) {
            return 0;
        }
        if (mpFishParent[1]->isVisible()) {
            return 1;
        }
        break;
    case 2:
        if (mpFishParent[1]->isVisible()) {
            return 1;
        }
        if (mpFishParent[4]->isVisible()) {
            return 4;
        }
        if (mpFishParent[0]->isVisible()) {
            return 0;
        }
        break;
    }
    return mIndex;
}

u32 dMenu_Fishing_c::getUpIndex() {
    switch (mIndex) {
    case 2:
        if (mpFishParent[3]->isVisible()) {
            return 3;
        }
        if (mpFishParent[5]->isVisible()) {
            return 5;
        }
        break;
    case 3:
        if (mpFishParent[5]->isVisible()) {
            return 5;
        }
        break;
    case 1:
        if (mpFishParent[4]->isVisible()) {
            return 4;
        }
        if (mpFishParent[0]->isVisible()) {
            return 0;
        }
        break;
    case 4:
        if (mpFishParent[0]->isVisible()) {
            return 0;
        }
        break;
    }
    return mIndex;
}

u32 dMenu_Fishing_c::getDownIndex() {
    switch (mIndex) {
    case 5:
        if (mpFishParent[3]->isVisible()) {
            return 3;
        }
        if (mpFishParent[2]->isVisible()) {
            return 2;
        }
        break;
    case 3:
        if (mpFishParent[2]->isVisible()) {
            return 2;
        }
        break;
    case 0:
        if (mpFishParent[4]->isVisible()) {
            return 4;
        }
        if (mpFishParent[1]->isVisible()) {
            return 1;
        }
        break;
    case 4:
        if (mpFishParent[1]->isVisible()) {
            return 1;
        }
        break;
    }
    return mIndex;
}

void dMenu_Fishing_c::wait_move() {
    if (mDoGph_gInf_c::getFader()->mStatus != 1) {
        return;
    }
    if (dMw_B_TRIGGER()) {
        mStatus = READY_CLOSE;
        return;
    }
    if (checkTouch()) {
        return;
    }

    u32 index = 255;
    if (dHdPad_isMenuLeft()) {
        index = getLeftIndex();
    } else if (dHdPad_isMenuRight()) {
        index = getRightIndex();
    } else if (dHdPad_isMenuUp()) {
        index = getUpIndex();
    } else if (dHdPad_isMenuDown()) {
        index = getDownIndex();
    }
    if (index != mIndex && index < MAX_FINDABLE_FISHES) {
        mIndex = index;
        Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        select(mIndex);
    }
}

static const u32 name_id[6] = {
    0x59E, 0x59D, 0x59B, 0x599, 0x59A, 0x59C,
};

void dMenu_Fishing_c::screenSetBase() {
    static const u64 fish_n[6] = {
        MULTI_CHAR('N_fish_6'), MULTI_CHAR('N_fish_5'), MULTI_CHAR('N_fish_3'), MULTI_CHAR('N_fish_1'), MULTI_CHAR('N_fish_2'), MULTI_CHAR('N_fish_4'),
    };
    static const u64 fish_frame[6] = {
        MULTI_CHAR('PICT_008'), MULTI_CHAR('PICT_001'), MULTI_CHAR('PICT_009'), MULTI_CHAR('PICT_006'), MULTI_CHAR('PICT_010'), MULTI_CHAR('PICT_007'),
    };
    static const u64 fish_picture[6] = {
        MULTI_CHAR('PICT_014'), MULTI_CHAR('PICT_011'), MULTI_CHAR('PICT_015'), MULTI_CHAR('PICT_012'), MULTI_CHAR('PICT_002'), MULTI_CHAR('PICT_013'),
    };
    static const u64 name_0[6] = {
        MULTI_CHAR('name_6'), MULTI_CHAR('name_5'), MULTI_CHAR('name_3'), MULTI_CHAR('name_1'), MULTI_CHAR('name_2'), MULTI_CHAR('name_4'),
    };
    static const u64 fname_0[6] = {
        MULTI_CHAR('f_name_6'), MULTI_CHAR('f_name_5'), MULTI_CHAR('f_name_3'), MULTI_CHAR('f_name_1'), MULTI_CHAR('f_name_2'), MULTI_CHAR('f_name_4'),
    };

    ResTIMG* TIMG = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti");
    mpBlackTex = new J2DPicture(TIMG);
    mpBlackTex->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0, 0, 0, 0xFF));
    mpScreen = new J2DScreen();
    mpScreen->setPriority("zelda_fish_window.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mpScreen);
    mpParent = new CPaneMgr(mpScreen, MULTI_CHAR('n_all'), 2, NULL);
    mpParent->setAlphaRate(0.0f);

    J2DTextBox* textBox = (J2DTextBox*)mpScreen->search(MULTI_CHAR('f_t00'));
    mpScreen->search(MULTI_CHAR('t_t00'))->hide();
    textBox->setFont(mDoExt_getSubFont());
    textBox->setString(0x200, "");
    mpString->getString(0x5a1, textBox, NULL, NULL, NULL, 0);

    for (int i = 0; i < MAX_FINDABLE_FISHES; i++) {
        mpFishParent[i] = new CPaneMgr(mpScreen, fish_n[i], 0, NULL);
        mpFishFrame[i] = new CPaneMgr(mpScreen, fish_frame[i], 0, NULL);
        J2DTextBox* nameString = (J2DTextBox*)mpScreen->search(fname_0[i]);
        mpScreen->search(name_0[i])->hide();
        nameString->setFont(mDoExt_getSubFont());
        nameString->setString(0x20, "");
        dMeter2Info_getStringKanji(name_id[i], nameString->getStringPtr(), NULL);
        mpFishPicture[i] = new CPaneMgr(mpScreen, fish_picture[i], 0, NULL);
    }

    mpNameString = (J2DTextBox*)mpScreen->search(MULTI_CHAR('f_name_7'));
    mpNameString->setFont(mDoExt_getMesgFont());
    mpNameString->setString(0x40, "");
    mpInfoTitleString = (J2DTextBox*)mpScreen->search(MULTI_CHAR('f_name_8'));
    mpInfoTitleString->setFont(mDoExt_getMesgFont());
    mpInfoTitleString->setString(0x20, "");
    dMeter2Info_getStringKanji(0x5ca, mpInfoTitleString->getStringPtr(), NULL);
    mpInfoString = (J2DTextBox*)mpScreen->search(MULTI_CHAR('f_name10'));
    mpInfoString->setFont(mDoExt_getMesgFont());
    mpInfoString->setString(0x200, "");
    mpRecordTitleString = (J2DTextBox*)mpScreen->search(MULTI_CHAR('f_name_9'));
    mpRecordTitleString->setFont(mDoExt_getMesgFont());
    mpRecordTitleString->setString(0x20, "");
    dMeter2Info_getStringKanji(0x5cb, mpRecordTitleString->getStringPtr(), NULL);
    mpSizeTitleString = (J2DTextBox*)mpScreen->search(MULTI_CHAR('size_inf'));
    mpSizeTitleString->setFont(mDoExt_getMesgFont());
    mpSizeTitleString->setString(0x20, "");
    dMeter2Info_getStringKanji(0x59f, mpSizeTitleString->getStringPtr(), NULL);
    mpSizeString = (J2DTextBox*)mpScreen->search(MULTI_CHAR('size_cou'));
    mpSizeString->setFont(mDoExt_getMesgFont());
    mpSizeString->setString(0x20, "");
    mpSizeUnitString = (J2DTextBox*)mpScreen->search(MULTI_CHAR('size_suf'));
    mpSizeUnitString->setFont(mDoExt_getMesgFont());
    mpSizeUnitString->setString(0x20, "");
    dMeter2Info_getStringKanji(0x5a5, mpSizeUnitString->getStringPtr(), NULL);
    mpNumTitleString = (J2DTextBox*)mpScreen->search(MULTI_CHAR('numb_inf'));
    mpNumTitleString->setFont(mDoExt_getMesgFont());
    mpNumTitleString->setString(0x20, "");
    dMeter2Info_getStringKanji(0x5a0, mpNumTitleString->getStringPtr(), NULL);
    mpNumString = (J2DTextBox*)mpScreen->search(MULTI_CHAR('numb_cou'));
    mpNumString->setFont(mDoExt_getMesgFont());
    mpNumString->setString(0x20, "");
    mpNumUnitString = (J2DTextBox*)mpScreen->search(MULTI_CHAR('numb_suf'));
    mpNumUnitString->setFont(mDoExt_getMesgFont());
    mpNumUnitString->setString(0x20, "");
    dMeter2Info_getStringKanji(0x5a4, mpNumUnitString->getStringPtr(), NULL);

    mpDrawCursor = new dSelect_cursor_c(2, 1.0f, NULL);
    mpDrawCursor->setAlphaRate(1.0f);
    dComIfG_inf_c::baseCsr_c* anmCsr = new dComIfG_inf_c::baseCsr_c(0, "LEGACY_cursor");
    mpAnmCsr = anmCsr;
    anmCsr->create();
    mpCsr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    mpCsr->set(mpAnmCsr, 2, 0, 0);
    dCsr_mng_c::entryCsr(mpCsr);
    mpBloObj = new dCsr_mng_c::bloObj_c();
    mpBloObj->create(mpScreen, 2, 0, 0);
    dCsr_mng_c::entryObj(mpBloObj);
}

void dMenu_Fishing_c::screenSetDoIcon() {
    static const u64 text_a_tag[2] = {MULTI_CHAR('cont_at1'), MULTI_CHAR('cont_at')};
    static const u64 text_b_tag[2] = {MULTI_CHAR('cont_bt1'), MULTI_CHAR('cont_bt')};

    mpIconScreen = new J2DScreen();
    mpIconScreen->setPriority("zelda_collect_soubi_do_icon_parts_revo.blo", 0x20000, mpArchive);
    mpButtonAB[A_BUTTON] = new CPaneMgr(mpIconScreen, MULTI_CHAR('g_abtn_n'), 0, NULL);
    mpButtonAB[A_BUTTON]->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX,
        g_drawHIO.mCollectScreen.mButtonAPosY);
    mpButtonAB[A_BUTTON]->scale(g_drawHIO.mCollectScreen.mButtonAScale,
        g_drawHIO.mCollectScreen.mButtonAScale);
    mpButtonText[A_BUTTON] = new CPaneMgr(mpIconScreen, MULTI_CHAR('a_text_n'), 0, NULL);
    mpButtonText[A_BUTTON]->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX,
        g_drawHIO.mCollectScreen.mButtonATextPosY);
    mpButtonText[A_BUTTON]->scale(g_drawHIO.mCollectScreen.mButtonATextScale,
        g_drawHIO.mCollectScreen.mButtonATextScale);
    mpButtonAB[B_BUTTON] = new CPaneMgr(mpIconScreen, MULTI_CHAR('g_bbtn_n'), 0, NULL);
    mpButtonAB[B_BUTTON]->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX,
        g_drawHIO.mCollectScreen.mButtonAPosY);
    mpButtonAB[B_BUTTON]->scale(g_drawHIO.mCollectScreen.mButtonAScale,
        g_drawHIO.mCollectScreen.mButtonAScale);
    mpButtonText[B_BUTTON] = new CPaneMgr(mpIconScreen, MULTI_CHAR('b_text_n'), 0, NULL);
    mpButtonText[B_BUTTON]->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX,
        g_drawHIO.mCollectScreen.mButtonATextPosY);
    mpButtonText[B_BUTTON]->scale(g_drawHIO.mCollectScreen.mButtonATextScale,
        g_drawHIO.mCollectScreen.mButtonATextScale);
    dPaneClass_showNullPane(mpIconScreen);
    for (int i = 0; i < 2; i++) {
        mpAButtonString[i] = (J2DTextBox*)mpIconScreen->search(text_a_tag[i]);
        mpBButtonString[i] = (J2DTextBox*)mpIconScreen->search(text_b_tag[i]);
        mpAButtonString[i]->setFont(mDoExt_getMesgFont());
        mpBButtonString[i]->setFont(mDoExt_getMesgFont());
        mpAButtonString[i]->setString(0x20, "");
        mpBButtonString[i]->setString(0x20, "");
    }
    mpAButtonPicture = (J2DPicture*)mpIconScreen->search(MULTI_CHAR('a_btn_cp'));
    mpBButtonPicture = (J2DPicture*)mpIconScreen->search(MULTI_CHAR('b_btn_cp'));
}

void dMenu_Fishing_c::setAButtonString(u16 i_stringID) {
    if (i_stringID == 0) {
        for (int i = 0; i < 2; i++) {
            strcpy(mpAButtonString[i]->getStringPtr(), "");
        }
        mpAButtonPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(128, 128, 128, 255));
    } else {
        for (int i = 0; i < 2; i++) {
            dMeter2Info_getStringKanji(i_stringID, mpAButtonString[i]->getStringPtr(), NULL);
        }
        mpAButtonPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(255, 255, 255, 255));
    }
}

void dMenu_Fishing_c::setBButtonString(u16 i_stringID) {
    if (i_stringID == 0) {
        for (int i = 0; i < 2; i++) {
            strcpy(mpBButtonString[i]->getStringPtr(), "");
        }
        mpBButtonPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(128, 128, 128, 255));
    } else {
        for (int i = 0; i < 2; i++) {
            dMeter2Info_getStringKanji(i_stringID, mpBButtonString[i]->getStringPtr(), NULL);
        }
        mpBButtonPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(255, 255, 255, 255));
    }
}

void dMenu_Fishing_c::setCursorPos(u32 i_index) {
    if (mpFishParent[i_index] != NULL) {
        Vec pos =
            mpFishParent[i_index]->getGlobalVtxCenter(mpFishParent[i_index]->mPane, true, 0);
        if (mpDrawCursor != NULL) {
            mpDrawCursor->setPos(pos.x, pos.y, mpFishParent[i_index]->getPanePtr(), false);
            mpDrawCursor->setParam(1.0f, 1.0f, 0.1f, 0.7f, 0.7f);
        }
    }
}

// HD: shows the picture, the text and the record of one fish
void dMenu_Fishing_c::select(u32 i_index) {
    static const u32 info_id[6] = {
        0x5C9, 0x5C8, 0x5C6, 0x5C4, 0x5C5, 0x5C7,
    };

    mIndex = i_index;
    dMeter2Info_getStringKanji(name_id[i_index], mpNameString->getStringPtr(), NULL);
    for (int i = 0; i < MAX_FINDABLE_FISHES; i++) {
        mpFishPicture[i]->hide();
        mpFishFrame[i]->hide();
    }
    mpFishPicture[i_index]->show();
    mpFishFrame[i_index]->show();
    dMeter2Info_getStringKanji(info_id[i_index], mpInfoString->getStringPtr(), NULL);

    f32 size = dComIfGs_getFishSize(i_index);
    if (dComIfGp_getLanguage() == 1) {
        size /= 2.54f;  // inches
    }
    char buffer[256];
    sprintf(buffer, "%d", (u8)size);
    strcpy(mpSizeString->getStringPtr(), buffer);
    sprintf(buffer, "%d", dComIfGs_getFishNum(i_index));
    strcpy(mpNumString->getStringPtr(), buffer);
    setCursorPos(i_index);
}
