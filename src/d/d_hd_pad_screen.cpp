#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_screen.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "SSystem/SComponent/c_math.h"
#include "d/actor/d_a_alink.h"
#include "d/d_com_inf_game.h"
#include "d/d_hd_map.h"
#include "d/d_hd_trial.h"
#include "d/d_input_action.h"
#include "d/d_menu_dmap.h"
#include "d/d_menu_fmap.h"
#include "d/d_meter2_info.h"
#include "d/d_msg_object.h"
#include "d/d_msg_scrn_base.h"
#include "d/d_msg_string.h"
#include "f_op/f_op_overlap_mng.h"
#include "f_op/f_op_scene_mng.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_graphic.h"
#include <cmath>
#include <cstring>

// HD: this file is new. It is the GamePad's screen while the game is on the TV: the items or a map,
// the buttons to change between them, and the logo before the game starts.

// a button that can not be used now
#define SE_BUTTON_INVALID 0xA0016

#define TEXT_SIZE 0x200

int func_02BDE9F8();
int func_02BDEA28();

// the pages of the map menus that belong on the GamePad
void dHdScreen_drawFmap(dMenu_Fmap_c* i_fmap);
void dHdScreen_drawDmap(dMenu_Dmap_c* i_dmap);

dHdPadScreen_c* g_padScreen;

static dCsr_mng_c::csr_c* l_csr;
static dCsr_mng_c::bloObj_c* l_touchObj;

dHdPadScreen_c::dHdPadScreen_c() {
    mMode = MODE_MAP_e;
    mpLogoScreen = NULL;
    mIsActive = false;
    mIsDraw = false;
    mLogoTextAngle = 0;
    mDarkness = 0xff;
    mItemsLock = 0;
    mBlackLock = 0;
    mFadeWait = 0;
    mIsTransformTouch = false;
    mIsSaveDemo = 0;
    mpDmap = NULL;
    mpFmap = NULL;

    if (dComIfGp_getMain2DArchive() != NULL) {
        mpLogoScreen = new J2DScreen();
        mpLogoScreen->setPriority("zelda_game_Logo.blo", 0x20000, dComIfGp_getMain2DArchive());
        mpScreen = new J2DScreen();
        mpScreen->setPriority("zelda_gamepad_header.blo", 0x20000, dComIfGp_getMain2DArchive());
        mpString = new dMsgString_c();

        mpItemButton = mpScreen->search(MULTI_CHAR('N_items'));
        mpItemButtonText = mpScreen->search(MULTI_CHAR('n_item_t'));
        mItemTextY = mpItemButtonText->getTranslateY();
        mpItemText = (J2DTextBox*)mpScreen->search(MULTI_CHAR('t_items1'));
        mpItemText->setFont(mDoExt_getSubFont());
        mpItemText->setString(0x100, "");
        mpString->getString(0x61, mpItemText, NULL, NULL, NULL, 0);

        mpMapButton = mpScreen->search(MULTI_CHAR('N_mapBut'));
        mpMapButtonText = mpScreen->search(MULTI_CHAR('n_map__t'));
        mMapTextY = mpMapButtonText->getTranslateY();
        mpMapText = (J2DTextBox*)mpScreen->search(MULTI_CHAR('t_map1'));
        mpMapText->setFont(mDoExt_getSubFont());
        mpMapText->setString(0x100, "");
        mpString->getString(0x62, mpMapText, NULL, NULL, NULL, 0);

        mpTransformButton = mpScreen->search(MULTI_CHAR('N_xform'));
        mpTransformButton->hide();
        mLinkScale = 1.0f;
        mpLinkPicture = (J2DPicture*)mpScreen->search(MULTI_CHAR('pictLink'));
        mpLinkPicture->scale(mLinkScale, mLinkScale);
        mWolfScale = 0.7f;
        mpWolfPicture = (J2DPicture*)mpScreen->search(MULTI_CHAR('pictWolf'));
        mpWolfPicture->scale(mWolfScale, mWolfScale);
        mArrowAngle = 0.0f;
        mpArrow = mpScreen->search(MULTI_CHAR('pictArrw'));
        mpArrow->rotate(mArrowAngle);

        mpLogoText = (J2DTextBox*)mpLogoScreen->search(MULTI_CHAR('txtMsg'));
        mpLogoText->setFont(mDoExt_getMesgFont());
        mpLogoText->setString(TEXT_SIZE, "");

        mpItems = new ZeldaDRCItems();
        l_csr = new dCsr_mng_c::csr_c("LEGACY_cursor");
        l_csr->set(NULL, 2, 0, 0);
        l_touchObj = new dCsr_mng_c::bloObj_c();
        l_touchObj->create(mpScreen, 2, 0, 0);
        dCsr_mng_c::entryObj(l_touchObj);
    }

    mpDmap = new dGamepad_Dmap_c(l_csr);
    mpFmap = new dGamepad_Fmap_c(l_csr);
}

void dHdPadScreen_c::create() {
    if (g_padScreen == NULL) {
        g_padScreen = new dHdPadScreen_c();
    }
}

dHdPadScreen_c::~dHdPadScreen_c() {
    delete mpString;
    mpString = NULL;
    delete mpDmap;
    mpDmap = NULL;
    delete mpFmap;
    mpFmap = NULL;
    delete mpLogoScreen;
    mpLogoScreen = NULL;
    delete mpScreen;
    mpScreen = NULL;
    delete mpItems;
    dComIfGp_getRingResArchive()->removeResourceAll();

    if (l_touchObj != NULL) {
        if (l_touchObj->isLinked()) {
            dCsr_mng_c::releaseObj(l_touchObj);
        }
        delete l_touchObj;
    }
    l_touchObj = NULL;

    if (l_csr != NULL) {
        if (l_csr->isLinked()) {
            dCsr_mng_c::releaseCsr(l_csr);
        }
        delete l_csr;
    }
    l_csr = NULL;
}

void dHdPadScreen_c::remove() {
    delete g_padScreen;
    g_padScreen = NULL;
}

void dHdPadScreen_c::setMode(int i_mode, bool i_se) {
    if (mMode == i_mode) {
        return;
    }

    if (i_se && (mMode != MODE_RING_e || i_mode != MODE_ITEMS_e)) {
        mDoAud_seStart(Z2SE_SY_MENU_NEXT, NULL, 0, 0);
    }

    switch (i_mode) {
    case MODE_ITEMS_e:
    case MODE_RING_e:
        updateItems();
        dCsr_mng_c::entryObj(&mpItems->mTouchObj);
        if (mpDmap != NULL) {
            dCsr_mng_c::releaseObj(mpDmap->getFloorObj());
            dCsr_mng_c::releaseObj(mpDmap->getMapObj());
        }
        if (mpFmap != NULL) {
            dCsr_mng_c::releaseObj(mpFmap->mpTouchObj);
        }
        break;
    case MODE_MAP_e:
        if (mpItems->mTouchObj.isLinked()) {
            dCsr_mng_c::releaseObj(&mpItems->mTouchObj);
            if (mpDmap->isOpen()) {
                dCsr_mng_c::entryObj(mpDmap->getFloorObj());
                dCsr_mng_c::entryObj(mpDmap->getMapObj());
            } else if (mpFmap->isOpen()) {
                dCsr_mng_c::entryObj(mpFmap->mpTouchObj);
            }
        }
        break;
    }

    mMode = i_mode;
}

void dHdPadScreen_c::setMapType(int i_type) {
    mpDmap->close();
    mpFmap->close();

    switch (i_type) {
    case MAP_DUNGEON_e:
        mpDmap->open();
        break;
    case MAP_FIELD_e:
        mpFmap->open();
        break;
    }
}

void dHdPadScreen_c::updateItems() {
    if (!mpItems->update()) {
        mpItems->refresh();
    }
}

void dHdPadScreen_c::setMirror() {
    if (!g_mapNotMirrored) {
        mpLinkPicture->setMirror(J2DMirror_X);
        mpWolfPicture->setMirror(J2DMirror_X);
    } else {
        mpLinkPicture->setMirror((J2DMirror)0);
        mpWolfPicture->setMirror((J2DMirror)0);
    }
}

void dHdPadScreen_c::openRing() {
    l_csr->m_touch_pane = NULL;
    if (mMode == MODE_MAP_e) {
        setMode(MODE_RING_e, false);
    }
    mpItems->show(ZeldaItemScreen::STATE_HIDE_e, NULL);
}

void dHdPadScreen_c::closeRing() {
    l_csr->m_touch_pane = NULL;
    if (mMode == MODE_RING_e) {
        setMode(MODE_MAP_e, false);
    }
    mpItems->close();
}

static void chase(f32* io_value, f32 i_target, f32 i_step) {
    if (*io_value < i_target) {
        *io_value = *io_value + i_step > i_target ? i_target : *io_value + i_step;
    } else {
        *io_value = *io_value - i_step < i_target ? i_target : *io_value - i_step;
    }
}

static void moveButtonText(J2DPane* i_pane, f32 i_y) {
    f32 y = i_pane->getTranslateY();
    chase(&y, i_y, 4.0f);
    i_pane->translate(i_pane->getTranslateX(), y);
}

void dHdPadScreen_c::moveButtons() {
    daPy_py_c* player = (daPy_py_c*)dComIfGp_getPlayer(0);
    daPy_py_c* link = daPy_getLinkPlayerActorClass();

    bool isMeter = dMeter2Info_getMeterClass() == NULL || dMeter2Info_getMeterMapClass() != NULL;
    bool isPuzzle = player != NULL && (player->mMode == 0x27 || player->mMode == 0x28);
    // the bombs of the river ride can not be changed
    bool isRental = link != NULL && link->checkCanoeRide() && dMeter2Info_getRentalBombBag() != 0xff;
    bool isMap = dMeter2Info_getMeterClass() == NULL || mpDmap->isOpen() || mpFmap->isOpen();
    bool isMapEnable = isMeter && !isPuzzle && isMap;
    bool isMenu = !func_02BDE9B0() && !func_02BDE9F8() && mIsDraw;

    l_touchObj->m_is_calc = false;
    l_touchObj->calc();

    if (mItemsLock <= 0 && l_csr->isTouchEnd()) {
        if (l_csr->isTouchEnd(mpItemButton)) {
            if (!isRental) {
                setMode(MODE_ITEMS_e, true);
            } else {
                mDoAud_seStart(SE_BUTTON_INVALID, NULL, 0, 0);
            }
        } else if (l_csr->isTouchEnd(mpMapButton)) {
            if (isMapEnable) {
                setMode(MODE_MAP_e, true);
            } else {
                mDoAud_seStart(SE_BUTTON_INVALID, NULL, 0, 0);
            }
        } else if (!mIsTransformTouch && l_csr->isTouchEnd(mpTransformButton)) {
            mDoAud_seStart(SE_BUTTON_INVALID, NULL, 0, 0);
        }
    }
    mIsTransformTouch = false;

    if (mMode == MODE_MAP_e) {
        if (!isMapEnable && isMenu) {
            setMode(MODE_ITEMS_e, false);
        }
    } else if (mMode == MODE_ITEMS_e && isRental) {
        setMode(MODE_MAP_e, false);
    }

    if (dComIfGs_isEventBit(dSv_event_flag_c::M_077) && dComIfG_getHdTrial() == NULL) {
        mpTransformButton->show();
    } else {
        mpTransformButton->hide();
    }

    // the text of the page that is shown stands higher
    moveButtonText(mpItemButtonText, mMode == MODE_MAP_e ? mItemTextY - 11.0f : mItemTextY);
    moveButtonText(mpMapButtonText, mMode == MODE_MAP_e ? mMapTextY : mMapTextY - 11.0f);
    mpMapText->setAlpha(isMapEnable ? 0xff : 0x5c);

    bool isWolf = link != NULL && link->checkNoResetFlg1(daPy_py_c::FLG1_IS_WOLF);
    chase(&mWolfScale, isWolf ? 1.0f : 0.7f, 0.1f);
    mpWolfPicture->scale(mWolfScale, mWolfScale);
    chase(&mLinkScale, isWolf ? 0.7f : 1.0f, 0.1f);
    mpLinkPicture->scale(mLinkScale, mLinkScale);

    f32 angle;
    if (isWolf) {
        angle = 180.0f;
    } else {
        angle = mArrowAngle >= 180.0f ? 360.0f : 0.0f;
    }
    f32 now = mArrowAngle;
    chase(&now, angle, 18.0f);
    mArrowAngle = fmod(now, 360.0);
    mpArrow->rotate(mArrowAngle);
}


void dHdPadScreen_c::move() {
    static dHdUiHandle_c inGame("InGame");
    static dInputSetRef_c itemButton("Virtual Items Button");
    static dInputSetRef_c mapButton("Virtual Map Button");
    static dInputSetRef_c collectButton("Virtual Collection Button");
    static dInputSetRef_c saveButton("Virtual Save Button");

    bool wasActive = mIsActive;
    mIsActive = !dComIfGp_event_runCheck() || g_meter2_info.isMenuInForce(2);
    mIsActive &= dComIfGp_getMsgObjectClass() == NULL || dMsgObject_c::getStatus() == 1;
    mIsActive &= fopScnM_SearchByID(dStage_roomControl_c::getProcID()) != NULL;
    mIsActive &= !fopOvlpM_IsPeek();
    mIsActive &= dMeter2Info_getWindowStatus() == 0 || dMeter2Info_getWindowStatus() == 2;
    mIsActive &= func_02BDEA28() || (!func_02BDE9B0() && !func_02BDE9F8());
    bool isActive = mIsActive;

    mpDmap->move(mMode == MODE_MAP_e);
    mpFmap->move(mMode == MODE_MAP_e);

    if (func_02BDE9B0()) {
        mpLogoText->setAlpha(107.0f * cM_scos(mLogoTextAngle) + 148.0f);
        mLogoTextAngle += 0x120;
    } else {
        mpLogoText->setAlpha(0xff);
        mLogoTextAngle = 0;
    }

    if (l_csr->isLinked() != isActive) {
        if (isActive) {
            dCsr_mng_c::entryCsr(l_csr);
            if (mMode == MODE_ITEMS_e || mMode == MODE_RING_e) {
                dCsr_mng_c::entryObj(&mpItems->mTouchObj);
            }
            if (mpDmap->isOpen()) {
                dCsr_mng_c::entryObj(mpDmap->getFloorObj());
                dCsr_mng_c::entryObj(mpDmap->getMapObj());
            } else if (mpFmap->isOpen()) {
                dCsr_mng_c::entryObj(mpFmap->mpTouchObj);
            }
        } else {
            dCsr_mng_c::releaseCsr(l_csr);
            dCsr_mng_c::releaseObj(&mpItems->mTouchObj);
            if (mpDmap != NULL) {
                dCsr_mng_c::releaseObj(mpDmap->getFloorObj());
                dCsr_mng_c::releaseObj(mpDmap->getMapObj());
            }
            if (mpFmap != NULL) {
                dCsr_mng_c::releaseObj(mpFmap->mpTouchObj);
            }
        }
    }

    if (mMode == MODE_ITEMS_e || mMode == MODE_RING_e) {
        mpItems->mTouchObj.m_is_calc = false;
        mpItems->mTouchObj.calc();
        if (mIsActive && !wasActive) {
            updateItems();
        }
        mpItems->move(l_csr);
    }

    JUTFader* fader = mDoGph_gInf_c::getFader();
    if (fader->getStatus() != 1 && fader->getStatus() != 2) {
        mFadeWait = 2;
    } else if (mFadeWait > 0) {
        mFadeWait--;
    }

    int darkness;
    if (mBlackLock > 0 || mFadeWait > 0) {
        darkness = 0xff;
    } else if (mItemsLock > 0 && !g_meter2_info.isMenuInForce(2) && !func_02BDE9F8() &&
               !(dMeter2Info_getWindowStatus() == 4 && dMenu_Fmap_c::MyClass != NULL) &&
               !(dMeter2Info_getWindowStatus() == 5 && dMenu_Dmap_c::myclass != NULL))
    {
        darkness = 0x96;
    } else {
        darkness = 0;
    }
    if (darkness < mDarkness) {
        mDarkness = mDarkness - 0x14 < darkness ? darkness : mDarkness - 0x14;
    } else if (darkness > mDarkness) {
        mDarkness = mDarkness + 0x14 > darkness ? darkness : mDarkness + 0x14;
    }

    moveButtons();
}

void dHdPadScreen_c::draw() {
    J2DOrthoGraph* graf = (J2DOrthoGraph*)dComIfGp_getCurrentGrafPort();
    graf->setPort();

    if ((!func_02BDE9B0() || func_02BDEA28()) && !func_02BDE9F8()) {
        if (dMeter2Info_getWindowStatus() == 4 && dMenu_Fmap_c::MyClass != NULL) {
            dHdScreen_drawFmap(dMenu_Fmap_c::MyClass);
        } else if (dMeter2Info_getWindowStatus() == 5 && dMenu_Dmap_c::myclass != NULL) {
            dHdScreen_drawDmap(dMenu_Dmap_c::myclass);
        } else if (mIsDraw && strcmp(dComIfGp_getStartStageName(), "S_MV000") != 0) {
            switch (mMode) {
            case MODE_MAP_e:
                if (mpDmap->isOpen()) {
                    mpDmap->draw();
                } else if (mpFmap->isOpen()) {
                    mpFmap->draw(true);
                }
                mpScreen->draw(0.0f, 0.0f, NULL);
                break;
            case MODE_ITEMS_e:
            case MODE_RING_e:
                mpItems->drawDrag(graf);
                // fallthrough
            default:
                mpScreen->draw(0.0f, 0.0f, NULL);
                break;
            }
        }
    }

    if (!func_02BDE9B0() && mDarkness != 0) {
        graf->setColor(JUtility::TColor(0, 0, 0, mDarkness));
        graf->fillBox(*graf->getBounds());
    }
    mIsDraw = false;
}

void dHdPadScreen_c::drawLogo() {
    J2DOrthoGraph* graf = (J2DOrthoGraph*)dComIfGp_getCurrentGrafPort();
    graf->setPort();
    mpLogoScreen->draw(0.0f, 0.0f, graf);
    mpString->getString(0x65, mpLogoText, NULL, NULL, NULL, 0);
    mpString->drawOutFontLocal(mpLogoText, -1.0f);
}

bool dHdPadScreen_c::checkMetamorphoseTouch() {
    l_touchObj->calc();
    if (!dComIfGp_isPauseFlag() && l_csr->isTouchEnd(mpTransformButton) && daPy_getLinkPlayerActorClass() != NULL) {
        mIsTransformTouch = true;
        return true;
    }
    return false;
}

void dHdPadScreen_c::setDemoName(const char* i_name) {
    if (i_name != NULL && (strcmp(i_name, "SAVEREQ") == 0 || strcmp(i_name, "SAVEGID") == 0)) {
        if (!mIsSaveDemo) {
            mIsSaveDemo = true;
            mBlackLock++;
        }
    } else if (mIsSaveDemo) {
        mIsSaveDemo = false;
        mBlackLock--;
    }
}
