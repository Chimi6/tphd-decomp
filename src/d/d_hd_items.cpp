#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_screen.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "d/actor/d_a_alink.h"
#include "d/d_com_inf_game.h"
#include "d/d_hd_pad.h"
#include "d/d_input_action.h"
#include "d/d_item_data.h"
#include "d/d_kantera_icon_meter.h"
#include "d/d_menu_item_explain.h"
#include "d/d_menu_ring.h"
#include "d/d_menu_window.h"
#include "d/d_meter2.h"
#include "d/d_meter_HIO.h"
#include "d/d_meter2_draw.h"
#include "d/d_meter2_info.h"
#include "d/d_msg_scrn_base.h"
#include "d/d_msg_string.h"
#include "d/d_pane_class.h"
#include "d/d_select_cursor.h"
#include "m_Do/m_Do_ext.h"
#include <cmath>
#include <cstring>

// HD: this file is new. It holds the item grid of the GamePad: the whole item page (in d_hd_drc_items.cpp)
// and the one beside the item ring are built on it.

#define ITEM_TEXTURE_SIZE 0x10000

// the bow, which a bomb bag or the hawkeye is combined with
#define COMBINE_SLOT SLOT_4

// What the button "Combine" would do with the chosen item, and on which button of the pad.
int ZeldaItemScreen::checkUse(int* o_button) {
    *o_button = -1;

    switch (dComIfGs_getItem(mSlot, false)) {
    case dItemNo_HAWK_EYE_e:
    case dItemNo_NORMAL_BOMB_e:
    case dItemNo_WATER_BOMB_e:
    case dItemNo_POKE_BOMB_e:
        for (int i = 0; i < BUTTON_MAX_e; i++) {
            if (dComIfGs_getSelectItemIndex(i) == mSlot && dComIfGs_getMixItemIndex(i) == COMBINE_SLOT) {
                *o_button = i;
                return USE_SEPARATE_e;
            }
            if (dComIfGs_getSelectItemIndex(i) == COMBINE_SLOT || dComIfGs_getMixItemIndex(i) == COMBINE_SLOT) {
                *o_button = i;
                return USE_COMBINE_e;
            }
        }
        break;
    case dItemNo_HORSE_FLUTE_e: {
        daPy_py_c* link = daPy_getLinkPlayerActorClass();
        if (link->checkNoResetFlg1(daPy_py_c::FLG1_IS_WOLF) || dComIfGp_checkPlayerStatus0(0, 0x100000) ||
            daPy_getPlayerActorClass()->checkNoResetFlg0(daPy_py_c::FLG0_WATER_IN_MOVE) ||
            link->checkHorseRide() || link->checkHorseRide() || link->checkBoarRide() || !link->hd_020D3520())
        {
            break;
        }
        if (strcmp(dComIfGp_getStartStageName(), "F_SP127") == 0 && daPy_getPlayerActorClass()->checkCanoeRide()) {
            break;
        }
        if (daPy_getLinkPlayerActorClass()->checkHawkWait()) {
            break;
        }
        if (daAlink_getAlinkActorClass()->checkFishingCastMode()) {
            break;
        }
        return USE_ITEM_e;
    }
    }

    return USE_NONE_e;
}

void ZeldaItemScreen::setButtonColor(J2DPane* i_button, J2DTextBox* i_text, bool i_enable) {
    JUtility::TColor black = ((J2DPicture*)mpInvalidButton)->getBlack();
    JUtility::TColor white = ((J2DPicture*)mpInvalidButton)->getWhite();

    if (i_enable) {
        i_text->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(255, 255, 255, 255));
        if (mState == STATE_HIDE_e) {
            ((J2DPicture*)i_button)->setBlackWhite(black, white);
        } else {
            ((J2DPicture*)i_button)->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(255, 255, 255, 255));
        }
    } else {
        i_text->setBlackWhite(black, white);
        ((J2DPicture*)i_button)->setBlackWhite(black, white);
    }
}

void ZeldaItemScreen::updateUseText() {
    bool isInfo = mSlot != 0xff && mMixSlot == 0xff;
    bool isUse = false;
    int button;

    switch (checkUse(&button)) {
    case USE_COMBINE_e:
        mpString->getString(0x4D2, mpComboText, NULL, NULL, NULL, 0);
        isUse = true;
        break;
    case USE_SEPARATE_e:
        mpString->getString(0x4D3, mpComboText, NULL, NULL, NULL, 0);
        isUse = true;
        break;
    case USE_ITEM_e:
        mpString->getString(0x40F, mpComboText, NULL, NULL, NULL, 0);
        isUse = true;
        break;
    }

    if (isUse) {
        mpComboText->show();
        if (mPikari <= 0.0f) {
            mPikari = 18.0f - g_ringHIO.mPikariAnimSpeed;
        }
    } else {
        mpComboText->hide();
        mPikari = 0.0f;
    }

    setButtonColor(mpInfoButton, mpInfoText, isInfo);
    setButtonColor(mpComboButton, mpComboText, isUse);
}

ZeldaItemScreen::ZeldaItemScreen(const char* i_layout) {
    mpOther = NULL;
    mMixSlot = 0xff;
    mSlot = 0xff;
    mPrevPane = 0xff;
    mState = STATE_HIDE_e;
    mAction = ACTION_NONE_e;
    mPane = 0xff;
    mpScreen = NULL;
    mPikari = 0.0f;
    mpHeap = (JKRExpHeap*)mDoExt_getCurrentHeap();
    memset(mSlotNo, 0xff, sizeof(mSlotNo));
    memset(mItemNo, 0xff, sizeof(mItemNo));

    ResTIMG* number = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', dMeter2Info_getNumberTextureName(0));
    for (int i = 0; i < 3; i++) {
        mpNumber[i] = new J2DPicture(number);
    }
    mpKantera = new dKantera_icon_c();

    mpScreen = new J2DScreen();
    mpScreen->setPriority(i_layout, 0x20000, dComIfGp_getRingResArchive());

    static const u32 number_tag[SLOT_MAX_e] = {
        '01', '02', '03', '04', '05', '06', '07', '08', '09', '10', '11',
        '12', '13', '14', '15', '16', '17', '18', '19', '20', '21',
    };
    for (int i = 0; i < SLOT_MAX_e; i++) {
        mpItemPane[i] = mpScreen->search(((u64)'N_it' << 32) | ('em' << 16) | number_tag[i]);
        mpFramePane[i] = mpScreen->search(((u64)'Fra' << 32) | ('me' << 16) | number_tag[i]);
    }
    mpItemPane[BUTTON_e] = mpScreen->search(MULTI_CHAR('N_VSlt01'));
    mpFramePane[BUTTON_e] = mpScreen->search(MULTI_CHAR('FSlot01'));
    mpItemPane[BUTTON_e + 1] = mpScreen->search(MULTI_CHAR('N_VSlt02'));
    mpFramePane[BUTTON_e + 1] = mpScreen->search(MULTI_CHAR('FSlot02'));
    mpItemPane[BUTTON_e + 2] = mpScreen->search(MULTI_CHAR('N_VSlt03'));
    mpFramePane[BUTTON_e + 2] = mpScreen->search(MULTI_CHAR('FSlot03'));
    mpItemPane[COMBO_e] = mpScreen->search(MULTI_CHAR('N_SlotCb'));
    mpFramePane[COMBO_e] = mpScreen->search(MULTI_CHAR('FSlotCb'));
    mpItemPane[INFO_e] = mpScreen->search(MULTI_CHAR('N_SlotIf'));
    mpFramePane[INFO_e] = mpScreen->search(MULTI_CHAR('FSlotIf'));

    mpFrameSelect = ((J2DPicture*)mpScreen->search(MULTI_CHAR('FrameSel')))->getTexture(0)->getTexInfo();
    mpFrameSelectLast = ((J2DPicture*)mpScreen->search(MULTI_CHAR('FrameSeC')))->getTexture(0)->getTexInfo();
    mpInvalidButton = mpScreen->search(MULTI_CHAR('invldBtn'));
    mpFrame = ((J2DPicture*)mpFramePane[0])->getTexture(0)->getTexInfo();
    mpFrameLast = ((J2DPicture*)mpFramePane[SLOT_MAX_e - 1])->getTexture(0)->getTexInfo();

    for (int i = 0; i < ITEM_MAX_e; i++) {
        for (int j = 0; j < LAYER_MAX_e; j++) {
            if (mpItemPane[i] != NULL) {
                mpTexBuf[i][j] = mpHeap->alloc(ITEM_TEXTURE_SIZE, 0x20);
            } else {
                mpTexBuf[i][j] = NULL;
            }
        }
    }
    for (int i = 0; i < ITEM_MAX_e; i++) {
        for (int j = 0; j < LAYER_MAX_e; j++) {
            if (mpItemPane[i] != NULL) {
                mpPicture[i][j] = new J2DPicture();
                mpPicture[i][j]->setBasePosition(J2DBasePosition_4);
                mpItemPane[i]->appendChild(mpPicture[i][j]);
                mpPicture[i][j]->hide();
            } else {
                mpPicture[i][j] = NULL;
            }
        }
    }

    mpString = new dMsgString_c();
    mpNameTop = (J2DTextBox*)mpScreen->search(MULTI_CHAR('txtNameT'));
    mpNameBottom = (J2DTextBox*)mpScreen->search(MULTI_CHAR('txtNameB'));
    mpInfoButton = mpScreen->search(MULTI_CHAR('infoBtn'));
    mpInfoText = (J2DTextBox*)mpScreen->search(MULTI_CHAR('infoTxt'));
    J2DTextBox* setText = (J2DTextBox*)mpScreen->search(MULTI_CHAR('Set_item'));

    mpInfoText->setString(0x20, "");
    mpInfoText->setFont(mDoExt_getMesgFont());
    mpString->getString(0x5D, mpInfoText, NULL, NULL, NULL, 0);
    if (setText != NULL) {
        setText->setString(0x20, "");
        setText->setFont(mDoExt_getMesgFont());
        mpString->getString(0x380, setText, NULL, NULL, NULL, 0);
    }

    mpCursor = new dSelect_cursor_c(0, 1.0f, NULL);
    mpCursor->setParam(0.7f, 0.72f, 0.03f, 0.8f, 0.8f);
    mpCursor->setAlphaRate(1.0f);

    if (mpNameTop != NULL) {
        mpNameTop->setFont(mDoExt_getSubFont());
        mpNameBottom->setFont(mDoExt_getSubFont());
        mpNameTop->hide();
        mpNameBottom->hide();
    }

    mpComboButton = mpScreen->search(MULTI_CHAR('comboBtn'));
    mpComboText = (J2DTextBox*)mpScreen->search(MULTI_CHAR('comboTxt'));
    mpComboText->setFont(mDoExt_getMesgFont());
    mpComboText->hide();

    mpExplain = new dMenu_ItemExplain_c(mpHeap, dComIfGp_getRingResArchive(), true);
    mpItemPane[INFO_e]->hide();
    updateUseText();
}

void ZeldaItemScreen::setState(u8 i_state) {
    if (i_state == mState) {
        return;
    }

    static dHdUiHandle_c l_ui("ItemRing");

    if (i_state == STATE_HIDE_e) {
        selectPane(0xff);
        mpItemPane[INFO_e]->hide();
        mDoAud_seStart(Z2SE_ITEM_RING_OUT, NULL, 0, 0);
        g_dHdUiMgr->release(&l_ui);
        dMw_closeMenuUi();
        if (mAction == ACTION_EXPLAIN_e) {
            mpExplain->setStatus(5);
            mAction = ACTION_NONE_e;
        }
    }
    if (mState == STATE_HIDE_e) {
        dMw_openMenuUi();
        g_dHdUiMgr->regist(&l_ui);
        mDoAud_seStart(Z2SE_ITEM_RING_IN, NULL, 0, 0);
        mpItemPane[INFO_e]->show();
    }
    mState = i_state;
}

void ZeldaItemScreen::close() {
    setState(STATE_HIDE_e);
    if (mpOther != NULL) {
        ZeldaItemScreen* other = mpOther;
        mpOther = NULL;
        other->mpItemPane[INFO_e]->hide();
        other->mState = STATE_HIDE_e;
    }
}

ZeldaItemScreen::~ZeldaItemScreen() {
    close();
    delete mpExplain;
    delete mpString;
    delete mpCursor;

    if (mpScreen != NULL) {
        for (int i = 0; i < ITEM_MAX_e; i++) {
            for (int j = 0; j < LAYER_MAX_e; j++) {
                if (mpPicture[i][j] != NULL) {
                    mpItemPane[i]->removeChild(mpPicture[i][j]);
                    delete mpPicture[i][j];
                }
            }
        }
        delete mpScreen;
    }
    for (int i = 0; i < ITEM_MAX_e; i++) {
        for (int j = 0; j < LAYER_MAX_e; j++) {
            if (mpTexBuf[i][j] != NULL) {
                mpHeap->free(mpTexBuf[i][j]);
            }
        }
    }
    for (int i = 0; i < 3; i++) {
        delete mpNumber[i];
    }
    delete mpKantera;
}

// Puts the items the player has of a group of slots into the panes of that group. Returns whether something changed.
bool ZeldaItemScreen::setSlots(const u8* i_slots, int i_slotNum, const u8* i_panes, int i_paneNum) {
    bool isChange = false;
    int pane = 0;

    for (int i = 0; i < i_slotNum; i++) {
        u8 item = dComIfGs_getItem(i_slots[i], false);
        if (item != dItemNo_NONE_e) {
            if (pane >= i_paneNum) {
                return isChange;
            }
            if (mSlotNo[i_panes[pane]] != i_slots[i] || mItemNo[i_panes[pane]] != item) {
                mSlotNo[i_panes[pane]] = i_slots[i];
                mItemNo[i_panes[pane]] = item;
                isChange = true;
            }
            pane++;
        }
    }
    for (; pane < i_paneNum; pane++) {
        if (mSlotNo[i_panes[pane]] != 0xff || mItemNo[i_panes[pane]] != dItemNo_NONE_e) {
            mSlotNo[i_panes[pane]] = 0xff;
            mItemNo[i_panes[pane]] = dItemNo_NONE_e;
            isChange = true;
        }
    }
    return isChange;
}

void ZeldaItemScreen::setItem(u8 i_pane, u8 i_item) {
    if (mpScreen == NULL || i_pane >= ITEM_MAX_e || mpItemPane[i_pane] == NULL) {
        return;
    }
    if (i_item == dItemNo_NONE_e) {
        for (int i = 0; i < LAYER_MAX_e; i++) {
            mpPicture[i_pane][i]->hide();
        }
        return;
    }
    if (i_item == dItemNo_LIGHT_ARROW_e) {
        i_item = dItemNo_BOW_e;
    }

    int layerNum = dMeter2Info_readItemTexture(i_item, mpTexBuf[i_pane][0], NULL, mpTexBuf[i_pane][1], NULL,
                                               mpTexBuf[i_pane][2], NULL, NULL, NULL, -1);
    f32 scale = dItem_data::getTexScale(i_item) / 100.0f * 0.01375f;
    J2DPane* pane = mpItemPane[i_pane];
    f32 scaleX = scale * pane->getWidth();
    f32 scaleY = scale * pane->getHeight();

    JKRHeap* heap = mDoExt_setCurrentHeap(mpHeap);
    for (int i = 0; i < LAYER_MAX_e; i++) {
        ResTIMG* timg = (ResTIMG*)mpTexBuf[i_pane][i];
        J2DPicture* picture = mpPicture[i_pane][i];
        if (timg != NULL && i < layerNum) {
            picture->changeTexture(timg, 0);
            picture->place(JGeometry::TBox2<f32>(0.0f, 0.0f, (f32)timg->width, (f32)timg->height));
            picture->scale(scaleX, scaleY);
            picture->translate(scaleX * -0.5f * timg->width, scaleY * -0.5f * timg->height);
            picture->show();
        } else {
            picture->hide();
        }
    }
    dMeter2Info_setItemColor(i_item, mpPicture[i_pane][0], mpPicture[i_pane][1], mpPicture[i_pane][2], NULL);
    mDoExt_setCurrentHeap(heap);
}

// The items that are on a button have another frame.
void ZeldaItemScreen::updateFrames() {
    u8 slot0 = dComIfGs_getSelectItemIndex(0);
    u8 slot1 = dComIfGs_getSelectItemIndex(1);
    u8 slot2 = dComIfGs_getSelectItemIndex(2);
    u8 mixSlot0 = dComIfGs_getMixItemIndex(0);
    u8 mixSlot1 = dComIfGs_getMixItemIndex(1);
    u8 mixSlot2 = dComIfGs_getMixItemIndex(2);

    JKRHeap* heap = mDoExt_setCurrentHeap(mpHeap);
    for (int i = 0; i < SLOT_MAX_e; i++) {
        u8 slot = mSlotNo[i];
        J2DPicture* frame = (J2DPicture*)mpFramePane[i];
        if (slot != 0xff && (slot == slot0 || slot == slot1 || slot == slot2 || slot == mixSlot0 || slot == mixSlot1 ||
                             slot == mixSlot2))
        {
            frame->changeTexture(i == SLOT_MAX_e - 1 ? mpFrameSelectLast : mpFrameSelect, 0);
        } else {
            frame->changeTexture(i == SLOT_MAX_e - 1 ? mpFrameLast : mpFrame, 0);
        }
    }
    mDoExt_setCurrentHeap(heap);
}

bool ZeldaItemScreen::update() {
    static const u8 l_itemPane[] = {0, 1, 2, 3, 7, 8, 9, 10, 14, 15};
    static const u8 l_itemSlot[] = {SLOT_20, SLOT_23, SLOT_1, SLOT_0, SLOT_3, SLOT_4, SLOT_9, SLOT_10, SLOT_2, SLOT_6, SLOT_8};
    static const u8 l_slot7Pane[] = {16};
    static const u8 l_slot7Slot[] = {SLOT_7};
    static const u8 l_slot5Pane[] = {17};
    static const u8 l_slot5Slot[] = {SLOT_5};
    static const u8 l_bombPane[] = {4, 11, 18};
    static const u8 l_bombSlot[] = {SLOT_15, SLOT_16, SLOT_17};
    static const u8 l_bottlePane[] = {5, 6, 12, 13};
    static const u8 l_bottleSlot[] = {SLOT_11, SLOT_12, SLOT_13, SLOT_14};
    static const u8 l_slot21Pane[] = {19};
    static const u8 l_slot21Slot[] = {SLOT_21};
    static const u8 l_lastPane[] = {20};
    static const u8 l_lastSlot[] = {SLOT_19, SLOT_18, SLOT_22};

    bool isChange = setSlots(l_itemSlot, ARRAY_SIZEU(l_itemSlot), l_itemPane, ARRAY_SIZEU(l_itemPane));
    isChange |= setSlots(l_slot7Slot, ARRAY_SIZEU(l_slot7Slot), l_slot7Pane, ARRAY_SIZEU(l_slot7Pane));
    isChange |= setSlots(l_slot5Slot, ARRAY_SIZEU(l_slot5Slot), l_slot5Pane, ARRAY_SIZEU(l_slot5Pane));
    isChange |= setSlots(l_bombSlot, ARRAY_SIZEU(l_bombSlot), l_bombPane, ARRAY_SIZEU(l_bombPane));
    isChange |= setSlots(l_bottleSlot, ARRAY_SIZEU(l_bottleSlot), l_bottlePane, ARRAY_SIZEU(l_bottlePane));
    isChange |= setSlots(l_slot21Slot, ARRAY_SIZEU(l_slot21Slot), l_slot21Pane, ARRAY_SIZEU(l_slot21Pane));
    isChange |= setSlots(l_lastSlot, ARRAY_SIZEU(l_lastSlot), l_lastPane, ARRAY_SIZEU(l_lastPane));

    if (isChange) {
        for (int i = 0; i < SLOT_MAX_e; i++) {
            setItem(i, mItemNo[i]);
        }
        mHasOil = dComIfGs_getOil() != 0;
        mCopyRodTop = daPy_getPlayerActorClass()->checkCopyRodTopUse() != 0;
    }
    for (int i = 0; i < BUTTON_MAX_e; i++) {
        setItem(BUTTON_e + i, dComIfGs_getItem(dComIfGs_getSelectItemIndex(i), true));
    }
    updateFrames();
    return isChange;
}

void ZeldaItemScreen::openExplain(u8 i_slot) {
    if (mAction == ACTION_EXPLAIN_e) {
        return;
    }
    // selecting it again ends what was touched
    int pane = mPane;
    selectPane(0xff);
    selectPane(pane);
    mAction = ACTION_EXPLAIN_e;
    mpExplain->openExplain(i_slot, dMenu_Ring_c::getItemNum(i_slot, dItemNo_NONE_e),
                           dMenu_Ring_c::getItemMaxNum(i_slot, dItemNo_NONE_e), false);
    if (mpOther != NULL) {
        mpOther->openExplain(i_slot);
    }
}

void ZeldaItemScreen::move() {
    static dInputAction_c l_left("Hotkey left");
    static dInputAction_c l_middle("Hotkey mid");
    static dInputAction_c l_right("Hotkey right");
    static dInputAction_c l_use("UseItem");
    static dInputAction_c l_combine("Combine");
    static dInputAction_c l_trigger("TriggerItem");
    static dInputAction_c l_info("Info");

    mpExplain->move();
    if (mAction == ACTION_EXPLAIN_e) {
        if (mpExplain->getStatus() == 0) {
            mAction = ACTION_NONE_e;
        } else {
            dComIfGp_setDoStatus(0x12, 0);
        }
        return;
    }

    if (dMw_B_TRIGGER()) {
        close();
    }

    if (mState != STATE_SHOW_ALONE_e && (mState != STATE_SHOW_e || mpOther != NULL)) {
        return;
    }

    if (mSlot != 0xff) {
        if (l_combine.get()->checkTrig()) {
            int button;
            switch (checkUse(&button)) {
            case USE_COMBINE_e:
                setButtonItem(button, mSlot, COMBINE_SLOT);
                mDoAud_seStart(Z2SE_SY_ITEM_COMBINE_ON, NULL, 0, 0);
                return;
            case USE_SEPARATE_e:
                setButtonItem(button, COMBINE_SLOT, 0xff);
                mDoAud_seStart(Z2SE_SY_ITEM_COMBINE_OFF, NULL, 0, 0);
                return;
            case USE_ITEM_e:
                close();
                daAlink_getAlinkActorClass()->mItemChangeType = 0xf;
                return;
            }
        } else if (l_info.get()->checkTrig() && mSlot != 0xff && mMixSlot == 0xff) {
            openExplain(mSlot);
            return;
        } else if (l_right.get()->checkTrig()) {
            setButtonItem(0, mSlot, mMixSlot);
            mDoAud_seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0);
        } else if (l_left.get()->checkTrig()) {
            setButtonItem(1, mSlot, mMixSlot);
            mDoAud_seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0);
        } else if (l_middle.get()->checkTrig()) {
            setButtonItem(2, mSlot, mMixSlot);
            mDoAud_seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0);
        }
    }

    if (mState != STATE_SHOW_ALONE_e) {
        return;
    }

    bool isUp = dHdPad_isMenuUp();
    bool isDown = dHdPad_isMenuDown();
    bool isLeft = dHdPad_isMenuLeft();
    bool isRight = dHdPad_isMenuRight();
    if (isUp && isDown) {
        isUp = isDown = false;
    }
    if (isLeft && isRight) {
        isLeft = isRight = false;
    }

    if (mPane >= SLOT_MAX_e) {
        if ((isUp || isDown || isLeft || isRight) && mpPicture[0][0]->isVisible()) {
            selectPane(0);
            mDoAud_seStart(Z2SE_ITEM_RING_ROLL, NULL, 1, 0);
        }
    } else {
        if (isUp && mPane >= 7) {
            selectPane(mPane - 7);
            mDoAud_seStart(Z2SE_ITEM_RING_ROLL, NULL, 1, 0);
        } else if (isDown && mPane < 14) {
            selectPane(mPane + 7);
            mDoAud_seStart(Z2SE_ITEM_RING_ROLL, NULL, 1, 0);
        }
        if (isLeft && mPane % 7 > 0) {
            selectPane(mPane - 1);
            mDoAud_seStart(Z2SE_ITEM_RING_ROLL, NULL, 1, 0);
        } else if (isRight && (mPane + 1) % 7 != 0) {
            selectPane(mPane + 1);
            mDoAud_seStart(Z2SE_ITEM_RING_ROLL, NULL, 1, 0);
        }
    }

    if (mSlot != 0xff && mMixSlot == 0xff) {
        dComIfGp_setDoStatus(0x24, 0);
    } else {
        dComIfGp_setDoStatus(0, 0);
    }
}

void ZeldaItemScreen::drawNumber(int i_num, int i_max, f32 i_x, f32 i_y, f32 i_size) {
    if (i_num > 100) {
        i_num = 100;
    }

    JUtility::TColor black;
    JUtility::TColor white;
    if (i_num == i_max) {
        black.set(30, 30, 30, 0);
        white.set(255, 200, 50, 255);
    } else if (i_num == 0) {
        black.set(30, 30, 30, 0);
        white.set(180, 180, 180, 255);
    } else {
        black.set(0, 0, 0, 0);
        white.set(255, 255, 255, 255);
    }
    for (int i = 0; i < 3; i++) {
        mpNumber[i]->setBlackWhite(black, white);
    }

    if (i_num < 100) {
        ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', dMeter2Info_getNumberTextureName(i_num / 10));
        mpNumber[0]->changeTexture(timg, 0);
        timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', dMeter2Info_getNumberTextureName(i_num % 10));
        mpNumber[1]->changeTexture(timg, 0);
        mpNumber[2]->hide();
    } else {
        ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', dMeter2Info_getNumberTextureName(i_num / 100));
        mpNumber[0]->changeTexture(timg, 0);
        i_num = (u8)(i_num % 100);
        timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', dMeter2Info_getNumberTextureName(i_num / 10));
        mpNumber[1]->changeTexture(timg, 0);
        timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', dMeter2Info_getNumberTextureName(i_num % 10));
        mpNumber[2]->changeTexture(timg, 0);
        mpNumber[2]->show();
    }

    for (int i = 0; i < 3; i++) {
        mpNumber[i]->setAlpha(255);
        mpNumber[i]->draw(i_x + i * i_size, i_y - i_size, i_size, i_size, false, false, false);
    }
}

// The oil of the lantern or the number of an item, below its picture.
void ZeldaItemScreen::drawItemInfo(J2DOrthoGraph* i_graf, u8 i_pane, u8 i_slot, u8 i_mixSlot, f32 i_scale) {
    u8 item = g_dComIfG_gameInfo.info.getPlayer().getItem().getMixItem(i_slot, i_mixSlot);
    f32 x = mpItemPane[i_pane]->getGlbVtx(0).x;
    f32 y = mpItemPane[i_pane]->getGlbVtx(0).y;
    f32 width = i_scale * (mpItemPane[i_pane]->getGlbVtx(3).x - x);
    f32 height = i_scale * (mpItemPane[i_pane]->getGlbVtx(3).y - y);

    if (item == dItemNo_KANTERA_e) {
        // the meter is placed in the units of its own layout
        J2DScreen* screen = mpKantera->getScreen();
        const JGeometry::TBox2<f32>* ortho = i_graf->getOrtho();
        f32 posX = (width * 0.5f + x - ortho->i.x) * screen->getWidth() / ortho->getWidth();
        f32 posY = (height * 0.8f + y - ortho->i.y) * screen->getHeight() / ortho->getHeight();
        mpKantera->setScale(width / 85.0f, width / 85.0f);
        mpKantera->setPos(posX, posY);
        mpKantera->setAlphaRate(1.0f);
        mpKantera->setNowGauge(dComIfGs_getMaxOil(), dComIfGs_getOil());
        mpKantera->drawSelf();
    } else {
        u8 max = dMenu_Ring_c::getItemMaxNum(i_slot, i_mixSlot);
        if (max != 0) {
            drawNumber(dMenu_Ring_c::getItemNum(i_slot, i_mixSlot), max, width * 0.47f + x, height * 0.82f + y, height * 0.2f);
        }
    }
}

void ZeldaItemScreen::drawSelf(J2DOrthoGraph* i_graf) {
    mpScreen->draw(0.0f, 0.0f, i_graf);

    for (int i = 0; i < SLOT_MAX_e; i++) {
        if (mSlotNo[i] != 0xff) {
            drawItemInfo(i_graf, i, mSlotNo[i], 0xff, 1.0f);
        }
    }
    for (int i = 0; i < BUTTON_MAX_e; i++) {
        if (mpFramePane[BUTTON_e + i] != NULL && dComIfGs_getSelectItemIndex(i) != 0xff) {
            drawItemInfo(i_graf, BUTTON_e + i, dComIfGs_getSelectItemIndex(i), dComIfGs_getMixItemIndex(i), 1.0f);
        }
    }

    if (mState != STATE_HIDE_e && mPane < ITEM_MAX_e && mpFramePane[mPane] != NULL) {
        if (mAction != ACTION_EXPLAIN_e && mPikari > 0.0f) {
            CPaneMgr paneMgr;
            Vec pos = paneMgr.getGlobalVtxCenter(mpComboButton, true, 0);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->drawPikari(
                pos.x, pos.y, &mPikari, g_ringHIO.mPikariScale, g_ringHIO.mPikariFrontOuter,
                g_ringHIO.mPikariFrontInner, g_ringHIO.mPikariBackOuter, g_ringHIO.mPikariBackInner,
                g_ringHIO.mPikariAnimSpeed, 2);
        }
        Vec start = mpFramePane[mPane]->getGlbVtx(0);
        Vec end = mpFramePane[mPane]->getGlbVtx(3);
        mpCursor->setPos((start.x + end.x) * 0.5f, (start.y + end.y) * 0.5f, mpFramePane[mPane], true);
        mpCursor->draw();
    }
    mpExplain->draw(i_graf);
}

void ZeldaItemScreen::draw() {
    J2DOrthoGraph* graf = (J2DOrthoGraph*)dComIfGp_getCurrentGrafPort();
    graf->setup2D();
    drawSelf(graf);
}

void ZeldaItemScreen::updateName() {
    if (mpNameTop != NULL) {
        if (mPane < SLOT_MAX_e && mItemNo[mPane] < dItemNo_NONE_e) {
            u32 msg = mItemNo[mPane] + 0x165;
            if (dMeter2Info_getRentalBombBag() != 0xff && mSlot == dMeter2Info_getRentalBombBag() + SLOT_15) {
                msg = 0x16D;
            }
            if (mSlot == SLOT_7) {
                msg = 0x1B2;
            }
            mpString->getString(msg, mpNameTop, NULL, NULL, NULL, 0);
            mpString->getString(msg, mpNameBottom, NULL, NULL, NULL, 0);
            mpNameTop->show();
            mpNameBottom->show();
        } else {
            mpNameTop->hide();
            mpNameBottom->hide();
        }
    }
    updateUseText();
}

void ZeldaItemScreen::selectPane(int i_pane) {
    if (i_pane == mPane) {
        return;
    }
    mPrevPane = mPane;
    mPane = i_pane;

    if (i_pane < SLOT_MAX_e) {
        mMixSlot = 0xff;
        mSlot = mSlotNo[i_pane];
    } else if (i_pane < ITEM_MAX_e) {
        mSlot = dComIfGs_getSelectItemIndex(i_pane - BUTTON_e);
        mMixSlot = dComIfGs_getMixItemIndex(i_pane - BUTTON_e);
    } else {
        mMixSlot = 0xff;
        mSlot = 0xff;
    }
    updateName();
    if (mpOther != NULL) {
        mpOther->selectPane(i_pane);
    }
}

bool ZeldaItemScreen::select(int i_pane) {
    if (i_pane != mPane && i_pane < ITEM_MAX_e && mpPicture[i_pane][0]->isVisible()) {
        selectPane(i_pane);
        return true;
    }
    return false;
}

void ZeldaItemScreen::show(int i_state, ZeldaItemScreen* i_other) {
    if (i_other != NULL && mpOther == NULL) {
        i_other->mState = STATE_SHOW_e;
        i_other->mpItemPane[INFO_e]->show();
        mpOther = i_other;
        i_other->mpOther = this;
    }
    setState(i_state != 0 ? STATE_SHOW_ALONE_e : STATE_SHOW_e);
}

// An item is only on one button: the button that had it gets what the new one had.
void ZeldaItemScreen::setButtonItem(u8 i_button, u8 i_slot, u8 i_mixSlot) {
    u8 oldSlot = dComIfGs_getSelectItemIndex(i_button);
    u8 oldMixSlot = dComIfGs_getMixItemIndex(i_button);

    if (i_slot == oldSlot && i_mixSlot == oldMixSlot) {
        return;
    }
    if (i_slot == oldSlot || i_mixSlot == oldSlot ||
        (i_mixSlot != 0xff && (oldMixSlot == i_slot || oldMixSlot == i_mixSlot)))
    {
        oldSlot = 0xff;
        oldMixSlot = 0xff;
    }

    for (int i = 0; i < BUTTON_MAX_e; i++) {
        if (i == i_button) {
            continue;
        }
        u8 slot = dComIfGs_getSelectItemIndex(i);
        u8 mixSlot = dComIfGs_getMixItemIndex(i);
        if ((slot != 0xff && (slot == i_slot || slot == i_mixSlot)) ||
            (mixSlot != 0xff && (mixSlot == i_slot || mixSlot == i_mixSlot)))
        {
            dComIfGs_setMixItemIndex(i, oldMixSlot);
            dComIfGs_setSelectItemIndex(i, oldSlot);
            setItem(BUTTON_e + i, dComIfGs_getItem(oldSlot, true));
            if (mpOther != NULL) {
                mpOther->setItem(BUTTON_e + i, dComIfGs_getItem(oldSlot, true));
            }
        }
    }

    dComIfGs_setMixItemIndex(i_button, i_mixSlot);
    dComIfGs_setSelectItemIndex(i_button, i_slot);
    setItem(BUTTON_e + i_button, dComIfGs_getItem(i_slot, true));
    if (mpOther != NULL) {
        mpOther->setItem(BUTTON_e + i_button, dComIfGs_getItem(i_slot, true));
    }

    if (mPane >= BUTTON_e && mPane < ITEM_MAX_e) {
        mSlot = dComIfGs_getSelectItemIndex(mPane - BUTTON_e);
        mMixSlot = dComIfGs_getMixItemIndex(mPane - BUTTON_e);
    }
    updateFrames();
    updateUseText();
    if (mpOther != NULL) {
        mpOther->updateFrames();
        mpOther->updateUseText();
    }
    if (mPane >= BUTTON_e && mPane < ITEM_MAX_e) {
        selectPane(BUTTON_e + i_button);
    }
}

void ZeldaProItems::endFly() {
    if (mFlyPane != 0xff) {
        ZeldaItemScreen::setButtonItem((u8)(mFlyPane - BUTTON_e), mFlySlot, mFlyMixSlot);
    }
    mFlyPane = 0xff;
    mFlySlot = 0xff;
    mFlyMixSlot = 0xff;
}

ZeldaProItems::ZeldaProItems() : ZeldaItemScreen("zelda_items_procon.blo") {
    mFlyPane = 0xff;
    for (int i = 0; i < BUTTON_MAX_e; i++) {
        if (mpItemPane[BUTTON_e + i] != NULL) {
            mpItemPane[BUTTON_e + i]->hide();
        }
    }
    endFly();
}

ZeldaProItems::~ZeldaProItems() {
    endFly();
}

void ZeldaProItems::move() {
    ZeldaItemScreen::move();

    if (mFlyPane != 0xff) {
        f32 targetX = mpItemPane[mFlyPane]->mGlobalMtx[0][3];
        f32 targetY = mpItemPane[mFlyPane]->mGlobalMtx[1][3];
        f32 distX = targetX - mFlyX;
        f32 distY = targetY - mFlyY;
        f32 dist = distX * distX + distY * distY;
        if (dist > 0.0f) {
            dist = sqrtf(dist);
        }
        if (dist <= 40.0f) {
            endFly();
            return;
        }
        f32 rate = 40.0f / dist;
        mFlyX += (targetX - mFlyX) * rate;
        mFlyY += (targetY - mFlyY) * rate;
        mFlyScaleX += (1.0f - mFlyScaleX) * rate;
        mFlyScaleY += (1.0f - mFlyScaleY) * rate;
    }
}

void ZeldaProItems::drawFly(J2DOrthoGraph* i_graf) {
    ZeldaItemScreen::drawSelf(i_graf);

    if (mAction != ACTION_EXPLAIN_e && mFlyPane != 0xff) {
        for (int i = 0; i < LAYER_MAX_e; i++) {
            J2DPicture* picture = mpPicture[mFlyPane][i];
            if (picture != NULL && picture->isVisible()) {
                f32 x = picture->getTranslateX();
                f32 y = picture->getTranslateY();
                picture->draw(mFlyX + x, mFlyY + y, picture->getWidth() * mFlyScaleX, picture->getHeight() * mFlyScaleY,
                              false, false, false);
                picture->translate(x, y);
            }
        }
    }
}

void ZeldaProItems::draw() {
    J2DOrthoGraph* graf = (J2DOrthoGraph*)dComIfGp_getCurrentGrafPort();
    graf->setup2D();
    drawFly(graf);
}

void ZeldaProItems::startFly(u8 i_button, u8 i_slot, u8 i_mixSlot, u8 i_fromPane) {
    endFly();
    if (mpItemPane[BUTTON_e + i_button] == NULL) {
        return;
    }
    mFlySlot = i_slot;
    mFlyPane = BUTTON_e + i_button;
    mFlyMixSlot = i_mixSlot;
    setItem(mFlyPane, dComIfGs_getItem(i_slot, false));

    J2DPane* from = mpItemPane[i_fromPane];
    J2DPane* to = mpItemPane[mFlyPane];
    mFlyX = from->mGlobalMtx[0][3] - from->getWidth() * 0.25f;
    mFlyY = from->mGlobalMtx[1][3] - from->getHeight() * 0.25f;
    mFlyScaleX = from->getWidth() / to->getWidth();
    mFlyScaleY = from->getHeight() / to->getHeight();
}

void ZeldaProItems::setButtonItem(u8 i_button, u8 i_slot, u8 i_mixSlot) {
    u8 oldSlot = dComIfGs_getSelectItemIndex(i_button);
    u8 oldMixSlot = dComIfGs_getMixItemIndex(i_button);
    if (i_slot == oldSlot && i_mixSlot == oldMixSlot) {
        return;
    }
    if (i_slot != 0xff && mPane < SLOT_MAX_e && mSlotNo[mPane] == i_slot) {
        startFly(i_button, i_slot, i_mixSlot, mPane);
    } else {
        ZeldaItemScreen::setButtonItem(i_button, i_slot, i_mixSlot);
    }
}
