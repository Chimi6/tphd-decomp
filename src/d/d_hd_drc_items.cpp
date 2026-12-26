#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_screen.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "d/actor/d_a_alink.h"
#include "d/d_com_inf_game.h"
#include "d/d_item_data.h"
#include "d/d_menu_item_explain.h"
#include "d/d_meter2.h"
#include "d/d_meter2_draw.h"
#include "d/d_meter2_info.h"
#include "d/d_meter_HIO.h"
#include "d/d_pane_class.h"
#include "m_Do/m_Do_graphic.h"
#include <cmath>

// HD: this file is new. It holds the item page of the GamePad: items are dragged to the buttons by touch.

extern "C" {
float fmaxf(float, float);
}

#define DRAG_SCALE 1.6f
#define FLY_SPEED 70.0f

ZeldaDRCItems::ZeldaDRCItems() : ZeldaItemScreen("zelda_items_DRC.blo") {
    static const u64 slot_tag[TARGET_MAX_e] = {
        MULTI_CHAR('N_Slot01'), MULTI_CHAR('N_Slot02'), MULTI_CHAR('N_Slot03'), MULTI_CHAR('N_SlotCb'), MULTI_CHAR('N_SlotIf'),
    };
    static const u64 light_tag[TARGET_MAX_e] = {
        MULTI_CHAR('BSlot01'), MULTI_CHAR('BSlot02'), MULTI_CHAR('BSlot03'), MULTI_CHAR('BSlotCb'), MULTI_CHAR('BSlotIf'),
    };
    for (int i = 0; i < TARGET_MAX_e; i++) {
        mpSlotPane[i] = mpScreen->search(slot_tag[i]);
        mpLightPane[i] = mpScreen->search(light_tag[i]);
        mpLightPane[i]->hide();
    }
    mpSlotTarget = ((J2DPicture*)mpScreen->search(MULTI_CHAR('FSlotTgt')))->getTexture(0)->getTexInfo();
    mpInfoTarget = ((J2DPicture*)mpScreen->search(MULTI_CHAR('info_Tgt')))->getTexture(0)->getTexInfo();
    mpSlotFrame = ((J2DPicture*)mpFramePane[BUTTON_e])->getTexture(0)->getTexInfo();
    mpInfoFrame = ((J2DPicture*)mpFramePane[INFO_e])->getTexture(0)->getTexInfo();
    mTouchObj.create(mpScreen, 2, 0, 0);
}

ZeldaDRCItems::~ZeldaDRCItems() {
    if (mTouchObj.isLinked()) {
        dCsr_mng_c::releaseObj(&mTouchObj);
    }
}

// While an item is dragged, the places it can go to are lit; i_target is the one below it, or -1.
void ZeldaDRCItems::updateTargets(int i_target) {
    for (int i = 0; i < TARGET_MAX_e; i++) {
        int pane = BUTTON_e + i;
        bool isUsable = true;
        if (pane == COMBO_e) {
            isUsable = mpComboText->isVisible();
        } else if (pane == INFO_e) {
            isUsable = mSlot != 0xff && mMixSlot == 0xff;
        }

        if (mAction == ACTION_TOUCH_e && isUsable) {
            mpLightPane[i]->show();
        } else {
            mpLightPane[i]->hide();
        }
        if (i_target == pane && isUsable) {
            ((J2DPicture*)mpFramePane[pane])->changeTexture(pane == INFO_e ? mpInfoTarget : mpSlotTarget, 0);
        } else {
            ((J2DPicture*)mpFramePane[pane])->changeTexture(pane == INFO_e ? mpInfoFrame : mpSlotFrame, 0);
        }
    }
}

// Items change during the game: the lantern goes out, a bottle is emptied, a bomb bag gets other bombs.
void ZeldaDRCItems::refresh() {
    bool isChange = false;

    for (int i = 0; i < SLOT_MAX_e; i++) {
        u8 slot = mSlotNo[i];
        switch (slot) {
        case SLOT_1: {
            bool hasOil = dComIfGs_getOil() != 0;
            if (mHasOil != hasOil) {
                setItem(i, mItemNo[i]);
                mHasOil = hasOil;
                isChange = true;
            }
            break;
        }
        case SLOT_8:
            if (mCopyRodTop != daPy_getPlayerActorClass()->checkCopyRodTopUse()) {
                setItem(i, mItemNo[i]);
                mCopyRodTop = daPy_getPlayerActorClass()->checkCopyRodTopUse() != 0;
                isChange = true;
            }
            break;
        case SLOT_11:
        case SLOT_12:
        case SLOT_13:
        case SLOT_14:
            if (mItemNo[i] == dItemNo_FAIRY_e) {
                u8 item = dComIfGs_getItem(slot, false);
                if (item != dItemNo_FAIRY_e) {
                    mItemNo[i] = item;
                    setItem(i, item);
                    isChange = true;
                }
            }
            break;
        case SLOT_15:
        case SLOT_16:
        case SLOT_17: {
            u8 item = dComIfGs_getItem(slot, false);
            if (mItemNo[i] != item) {
                mItemNo[i] = item;
                setItem(i, item);
                isChange = true;
            }
            break;
        }
        }
    }

    if (isChange) {
        for (int i = 0; i < BUTTON_MAX_e; i++) {
            setItem(BUTTON_e + i, dComIfGs_getItem(dComIfGs_getSelectItemIndex(i), true));
        }
        updateFrames();
    }
}

// Puts the dragged item back to its place.
void ZeldaDRCItems::endDrag(J2DPane* i_pane) {
    i_pane->show();
    i_pane->translate(mHomeX, mHomeY);
    mAction = ACTION_NONE_e;
    mScale = 1.0f;
    if (mState == STATE_HIDE_e) {
        selectPane(0xff);
    }
}

void ZeldaDRCItems::drop(J2DPane* i_pane, J2DPane* i_target) {
    for (int i = 0; i < TARGET_MAX_e; i++) {
        if (mpItemPane[BUTTON_e + i] != i_target && mpSlotPane[i] != i_target) {
            continue;
        }
        if (i < BUTTON_MAX_e) {
            setButtonItem(i, mSlot, mMixSlot);
            mDoAud_seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0);
        } else if (BUTTON_e + i == COMBO_e) {
            int button;
            switch (checkUse(&button)) {
            case USE_COMBINE_e:
                setButtonItem(button, mSlot, SLOT_4);
                mDoAud_seStart(Z2SE_SY_ITEM_COMBINE_ON, NULL, 0, 0);
                break;
            case USE_SEPARATE_e:
                setButtonItem(button, SLOT_4, 0xff);
                mDoAud_seStart(Z2SE_SY_ITEM_COMBINE_OFF, NULL, 0, 0);
                break;
            case USE_ITEM_e:
                close();
                daAlink_getAlinkActorClass()->mItemChangeType = 0xf;
                break;
            default:
                continue;
            }
        } else if (BUTTON_e + i == INFO_e) {
            if (mSlot == 0xff || mMixSlot != 0xff) {
                continue;
            }
            openExplain(mSlot);
        }
        endDrag(i_pane);
        break;
    }
}

void ZeldaDRCItems::move(dCsr_mng_c::csr_c* i_csr) {
    if (mpOther != NULL) {
        if (mAction >= ACTION_TOUCH_e) {
            selectPane(0xff);
        }
    } else {
        J2DPane* selected = NULL;
        if (mPane < ITEM_MAX_e && !i_csr->m_action.get()->checkTrig()) {
            selected = mpItemPane[mPane];
        }
        J2DPane* pointed = i_csr->m_pointed_obj == &mTouchObj ? mTouchObj.m_pane_handle : NULL;
        J2DPane* touched = (i_csr->m_action.get()->mButton & dCsr_mng_c::csr_c::TOUCH_END_e) ? NULL : i_csr->m_touch_pane;

        if (mAction == ACTION_FLY_e) {
            J2DPane* pane = mpItemPane[mPane];
            f32 distX = mHomeX - pane->getTranslateX();
            f32 distY = mHomeY - pane->getTranslateY();
            f32 dist = distX * distX + distY * distY;
            if (dist > 0.0f) {
                dist = sqrtf(dist);
            }
            if (dist <= FLY_SPEED) {
                endDrag(pane);
            } else {
                mScale = fmaxf(mScale - 0.3f, 1.0f);
                f32 rate = FLY_SPEED / dist;
                pane->translate(pane->getTranslateX() + distX * rate, pane->getTranslateY() + distY * rate);
            }
        } else if (mAction == ACTION_TOUCH_e) {
            if (touched == selected) {
                dInputStick_c pos = i_csr->m_action.get()->getStick();
                mDoGph_touchToScreen(&pos.x, &pos.y);
                pos.x += mpPicture[mPane][0]->getTranslateX() * (mScale - 1.0f) + mTouchX;
                pos.y += mpPicture[mPane][0]->getTranslateY() * (mScale - 1.0f) + mTouchY;
                selected->translate(pos.x, pos.y);

                int target = -1;
                for (int i = 0; i < TARGET_MAX_e; i++) {
                    if (mpItemPane[BUTTON_e + i] == pointed || mpSlotPane[i] == pointed) {
                        target = BUTTON_e + i;
                    }
                }
                updateTargets(target);
            } else {
                mAction = ACTION_FLY_e;
                if (pointed != NULL) {
                    drop(selected, pointed);
                }
                updateTargets(-1);
            }
        } else if (mAction == ACTION_NONE_e) {
            if (i_csr->m_action.get()->checkHold()) {
                if (pointed != selected) {
                    if (pointed != NULL) {
                        if (i_csr->m_action.get()->checkTrig()) {
                            for (int i = 0; i < ITEM_MAX_e; i++) {
                                if (mpItemPane[i] == pointed && mpPicture[i][0]->isVisible()) {
                                    selectPane(i);
                                    dInputStick_c pos = i_csr->m_action.get()->getStick();
                                    mDoGph_touchToScreen(&pos.x, &pos.y);
                                    mScale = 1.0f;
                                    mHomeX = pointed->getTranslateX();
                                    mHomeY = pointed->getTranslateY();
                                    mTouchX = mHomeX - pos.x;
                                    mTouchY = mHomeY - pos.y;
                                    break;
                                }
                            }
                        } else {
                            i_csr->m_touch_pane = NULL;
                        }
                    }
                    // the finger left the item it was put on: the item goes with it
                    if (touched != NULL && touched == selected) {
                        mAction = ACTION_TOUCH_e;
                        dInputStick_c pos = i_csr->m_action.get()->getStick();
                        mDoGph_touchToScreen(&pos.x, &pos.y);
                        mScale = DRAG_SCALE;
                        pos.x += mpPicture[mPane][0]->getTranslateX() * (DRAG_SCALE - 1.0f) + mTouchX;
                        pos.y += mpPicture[mPane][0]->getTranslateY() * (DRAG_SCALE - 1.0f) + mTouchY;
                        selected->translate(pos.x, pos.y);
                        selected->translate(pos.x, pos.y);
                        selected->hide();
                        updateTargets(-1);
                        mDoAud_seStart(Z2SE_ITEM_RING_ROLL, NULL, 1, 0);
                    }
                }
            } else if (mState == STATE_HIDE_e && mPane != 0xff) {
                selectPane(0xff);
            }
        } else if (mAction == ACTION_EXPLAIN_e) {
            i_csr->m_touch_pane = NULL;
        }
    }

    if (mState == STATE_HIDE_e && dComIfGp_getPlayer(0) != NULL) {
        refresh();
    }
    ZeldaItemScreen::move();
    if (mAction == ACTION_NONE_e) {
        mTouchObj.calc();
    }
}

// The chosen item is drawn last and larger, with a green rim.
void ZeldaDRCItems::drawDrag(J2DOrthoGraph* i_graf) {
    J2DPane* pane = NULL;
    if (mPane < ITEM_MAX_e) {
        pane = mpItemPane[mPane];
        if (pane != NULL && mAction < ACTION_TOUCH_e) {
            pane->hide();
        }
    }
    mpScreen->draw(0.0f, 0.0f, i_graf);
    if (pane != NULL && mAction < ACTION_TOUCH_e) {
        pane->show();
    }

    for (int i = 0; i < SLOT_MAX_e; i++) {
        if (mSlotNo[i] != 0xff && i != mPane) {
            drawItemInfo(i_graf, i, mSlotNo[i], 0xff, 1.0f);
        }
    }
    for (int i = 0; i < BUTTON_MAX_e; i++) {
        if (dComIfGs_getSelectItemIndex(i) != 0xff && mPane != BUTTON_e + i) {
            drawItemInfo(i_graf, BUTTON_e + i, dComIfGs_getSelectItemIndex(i), dComIfGs_getMixItemIndex(i), 1.0f);
        }
    }

    if (mState != STATE_HIDE_e && mPane < ITEM_MAX_e && mpFramePane[mPane] != NULL && mAction != ACTION_EXPLAIN_e &&
        mPikari > 0.0f)
    {
        CPaneMgr paneMgr;
        Vec pos = paneMgr.getGlobalVtxCenter(mpComboButton, true, 0);
        dMeter2Info_getMeterClass()->getMeterDrawPtr()->drawPikari(
            pos.x, pos.y, &mPikari, g_ringHIO.mPikariScale, g_ringHIO.mPikariFrontOuter,
            g_ringHIO.mPikariFrontInner, g_ringHIO.mPikariBackOuter, g_ringHIO.mPikariBackInner,
            g_ringHIO.mPikariAnimSpeed, 2, mpOther == NULL);
    }

    if (pane != NULL) {
        // the layer of the picture that has the outline
        int layer = 0;
        if (mSlot >= SLOT_11 && mSlot <= SLOT_14) {
            switch (dComIfGs_getItem(mSlot, false)) {
            case dItemNo_FAIRY_e:
            case dItemNo_BEE_CHILD_e:
            case dItemNo_WORM_e:
            case dItemNo_POU_SPIRIT_e:
                layer = 2;
                break;
            default:
                layer = 1;
                break;
            }
        }

        J2DPicture* rim = mpPicture[mPane][layer];
        if (rim != NULL) {
            f32 x = rim->getTranslateX();
            f32 y = rim->getTranslateY();
            JUtility::TColor black = rim->getBlack();
            JUtility::TColor white = rim->getWhite();
            rim->setBlackWhite(JUtility::TColor(135, 211, 68, 0), JUtility::TColor(135, 211, 68, 255));
            static const f32 offset[8][2] = {{3, 3}, {3, -3}, {-3, 3}, {-3, -3}, {4, 0}, {-4, 0}, {0, 4}, {0, -4}};
            f32 baseX = rim->mGlobalMtx[0][3];
            f32 baseY = rim->mGlobalMtx[1][3];
            for (int i = 0; i < 8; i++) {
                rim->draw(baseX + offset[i][0], baseY + offset[i][1], rim->getWidth() * mScale, rim->getHeight() * mScale,
                          false, false, false);
            }
            rim->setBlackWhite(black, white);
            rim->translate(x, y);
        }
        for (int i = 0; i < LAYER_MAX_e; i++) {
            J2DPicture* picture = mpPicture[mPane][i];
            if (picture != NULL && picture->isVisible()) {
                f32 x = picture->getTranslateX();
                f32 y = picture->getTranslateY();
                picture->draw(picture->mGlobalMtx[0][3], picture->mGlobalMtx[1][3], picture->getWidth() * mScale,
                              picture->getHeight() * mScale, false, false, false);
                picture->translate(x, y);
            }
        }
        drawItemInfo(i_graf, mPane, mSlot, mMixSlot, mScale);
    }
    mpExplain->draw(i_graf);
}

void ZeldaDRCItems::selectPane(int i_pane) {
    if (i_pane != mPane) {
        if (mAction >= ACTION_TOUCH_e) {
            if (mPane < ITEM_MAX_e && mpItemPane[mPane] != NULL) {
                mpItemPane[mPane]->show();
                mpItemPane[mPane]->translate(mHomeX, mHomeY);
                mTouchObj.calc();
            }
            mAction = ACTION_NONE_e;
            updateTargets(-1);
        }
        if (i_pane < ITEM_MAX_e && mpItemPane[i_pane] != NULL) {
            mHomeX = mpItemPane[i_pane]->getTranslateX();
            mHomeY = mpItemPane[i_pane]->getTranslateY();
        }
        mTouchX = 0.0f;
        mTouchY = 0.0f;
        mScale = 1.0f;
    }
    ZeldaItemScreen::selectPane(i_pane);
}
