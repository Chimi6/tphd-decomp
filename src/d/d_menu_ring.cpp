/**
 * @file d_menu_ring.cpp
 * @brief dolzel2 Menu - Item Wheel
 * 
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_menu_ring.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "SSystem/SComponent/c_math.h"
#include "d/actor/d_a_alink.h"
#include "d/d_item_data.h"
#include "d/d_kantera_icon_meter.h"
#include "d/d_lib.h"
#include "d/d_select_cursor.h"
#include "d/d_menu_item_explain.h"
#include "d/d_menu_window.h"
#include "d/d_meter2.h"
#include "d/d_meter2_draw.h"
#include "d/d_meter_HIO.h"
#include "d/d_meter2_info.h"
#include "d/d_cursor_mng.h"
#include "d/d_hd_pad.h"
#include "d/d_hd_screen.h"
#include "d/d_input_action.h"
#include "d/d_msg_string.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_graphic.h"
#include <cstring>

#include <cstdio>

static dComIfG_inf_c::baseCsr_c* l_anmCsr;
static dCsr_mng_c::csr_c* l_csr;
static dCsr_mng_c::bloObj_c* l_bloObj;
static dInputSetRef_c l_itemRing;

BOOL dMw_RING_TRIGGER();
BOOL dMw_RING_TO_COLLECT_TRIGGER();
void dMeter2Info_set2DVibrationT();

typedef void (dMenu_Ring_c::*initFunc)();
static initFunc stick_init[] = {
    /* STATUS_WAIT          */ &dMenu_Ring_c::stick_wait_init,
    /* STATUS_MOVE          */ &dMenu_Ring_c::stick_move_init,
    /* STATUS_EXPLAIN       */ &dMenu_Ring_c::stick_explain_init,
    /* STATUS_EXPLAIN_FORCE */ &dMenu_Ring_c::stick_explain_force_init,
};

typedef void (dMenu_Ring_c::*procFunc)();
static procFunc stick_proc[] = {
    /* STATUS_WAIT          */ &dMenu_Ring_c::stick_wait_proc,
    /* STATUS_MOVE          */ &dMenu_Ring_c::stick_move_proc,
    /* STATUS_EXPLAIN       */ &dMenu_Ring_c::stick_explain_proc,
    /* STATUS_EXPLAIN_FORCE */ &dMenu_Ring_c::stick_explain_force_proc,
};

dMenu_Ring_c::dMenu_Ring_c(JKRExpHeap* i_heap, STControl* i_stick, CSTControl* i_cStick,
                           u8 i_ringOrigin) {
    static const u64 juji_text[5] = {
        MULTI_CHAR('juj_text'), MULTI_CHAR('juj_tes1'), MULTI_CHAR('juj_tes2'), MULTI_CHAR('juj_tes3'), MULTI_CHAR('juj_tes4'),
    };
    static const u64 fjuji_text[5] = {
        MULTI_CHAR('fjuj_tex'), MULTI_CHAR('fuj_tes1'), MULTI_CHAR('fuj_tes2'), MULTI_CHAR('fuj_tes3'), MULTI_CHAR('fuj_tes4'),
    };
    static const u64 bbtn_text[5] = {
        MULTI_CHAR('bbtn_tex'), MULTI_CHAR('juj_tes5'), MULTI_CHAR('juj_tes6'), MULTI_CHAR('juj_tes7'), MULTI_CHAR('juj_tes8'),
    };
    static const u64 fbbtn_text[5] = {
        MULTI_CHAR('fbbtn_te'), MULTI_CHAR('fuj_tes5'), MULTI_CHAR('fuj_tes6'), MULTI_CHAR('fuj_tes7'), MULTI_CHAR('fuj_tes8'),
    };
    static const u64 t_on[5] = {
        MULTI_CHAR('g_t_on'), MULTI_CHAR('g_t_ons1'), MULTI_CHAR('g_t_ons2'), MULTI_CHAR('g_t_ons3'), MULTI_CHAR('g_t_ons4'),
    };
    static const u64 ft_on[5] = {
        MULTI_CHAR('fg_t_on'), MULTI_CHAR('f_t_ons1'), MULTI_CHAR('f_t_ons2'), MULTI_CHAR('f_t_ons3'), MULTI_CHAR('f_t_ons4'),
    };
    static const u64 t_off[5] = {
        MULTI_CHAR('g_t_off'), MULTI_CHAR('g_t_ofs1'), MULTI_CHAR('g_t_ofs2'), MULTI_CHAR('g_t_ofs3'), MULTI_CHAR('g_t_ofs4'),
    };
    static const u64 ft_off[5] = {
        MULTI_CHAR('fg_t_off'), MULTI_CHAR('f_t_ofs1'), MULTI_CHAR('f_t_ofs2'), MULTI_CHAR('f_t_ofs3'), MULTI_CHAR('f_t_ofs4'),
    };
    static const u64 ft_use[5] = {
        MULTI_CHAR('fg_t_use'), MULTI_CHAR('f_t_uss1'), MULTI_CHAR('f_t_uss2'), MULTI_CHAR('f_t_uss3'), MULTI_CHAR('f_t_uss4'),
    };
    static const s16 openAngle[3] = {-0x8000, 0x4000, 0};

    // HD: the actions of the ring are a group of their own
    if (l_itemRing.mSet == NULL) {
        l_itemRing = dInputSetRef_c("ItemRing");
    }
    dMw_openMenuUi();
    l_itemRing.get()->enable(true);

    mpHeap = i_heap;
    mpStick = i_stick;
    mpCStick = i_cStick;
    mRingOrigin = i_ringOrigin;
    dMeter2Info_setItemExplainWindowStatus(0);
    mpHeap->getTotalFreeSize(); // in debug, this is used for a size check
    mPikariFlashingSpeed = 0.0f;
    if (mRingOrigin == 3) {
        mCenterPosX = FB_WIDTH_BASE;
        mCenterPosY = 0.0f;
    } else if (mRingOrigin == 1) {
        mCenterPosX = -FB_WIDTH_BASE;
        mCenterPosY = 0.0f;
    } else {
        mCenterPosX = 0.0f;
        mCenterPosY = 0.0f;
    }
    mRingItemNamePosX = 0.0f;
    mRingItemNamePosY = 0.0f;
    mRingItemNameScale = 1.0f;
    for (int i = 0; i < 10; i++) {
        mRingGuidePosX[i] = 0.0f;
        mRingGuidePosY[i] = 0.0f;
        mRingGuideScale[i] = 1.0f;
    }
    mRingCursorScale = 1.0f;
    mRingPosX = 0.0f;
    mRingPosY = 0.0f;
    mRingScaleH = 1.0f;
    mRingScaleV = 1.0f;
    mRingAlpha = 1.0f;
    mPlayerIsWolf = daPy_py_c::checkNowWolf();
    mNameStringID = 0;
    field_0x66a = 0;
    field_0x66c = 0;
    mOpenCloseFrames = 0;
    mStatus = STATUS_WAIT;
    mOldStatus = STATUS_WAIT;
    field_0x6e2 = 0;
    mWaitFrames = 0;
    mDirectSelectCursorPos.set(0.0f, 0.0f, 0.0f);
    mCurrentSlot = SLOT_0;
    field_0x6d9 = 0;
    mButtonSlot[0] = 0xff;
    mButtonSlot[1] = 0xff;
    mButtonSlot[2] = 0xff;
    mButtonSlot[3] = 0xff;
    field_0x6a0 = 0;
    field_0x6ae = 0;
    field_0x6e3 = 0;
    mAlphaRate = 0.0f;
    mDrawFlag = 0;
    mTotalItemTexToAlloc = 0;
    field_0x6ac = 4;
    field_0x6f5 = 0;
    mCursorSpeed = 0;
    field_0x6b4 = 0;
    field_0x6f6 = 0;
    field_0x6f4 = 0xff;
    mDoStatus = 0;
    field_0x6fb = 0xff;
    field_0x6fd = 0xff;
    mDirectSelectActive = false;
    field_0x6be = 0;
    field_0x6ff = 0xff;
    field_0x700 = 0xff;
    field_0x701 = 0xff;
    field_0x702 = 0xff;
    field_0x703 = 0xff;
    int i;
    for (int i = 0; i < 2; i++) {
        field_0x5b4[i] = 0.0f;
        field_0x5ac[i] = 0.0f;
    }
    field_0x6f3 = 0xff;
    field_0x6f2 = 0xff;
    for (int i = 0; i < 3; i++) {
        mpResData[i] = NULL;
    }
    for (int i = 0; i < 4; i++) {
        field_0x6f7[i] = 0xff;
    }
    field_0x6b2 = mRingOrigin < 3 ? openAngle[mRingOrigin] : -0x4000;
    for (int i = 0; i < 4; i++) {
        field_0x6a4[i] = 0;
        field_0x550[i] = 0.0f;
        field_0x560[i] = 0.0f;
        field_0x570[i] = 0.0f;
        field_0x6e4[i] = 0;
        field_0x6e8[i] = 0xff;
        mpSelectItemTex[i][0] = NULL;
        mpSelectItemTex[i][1] = NULL;
        mpSelectItemTex[i][2] = NULL;
        field_0x6b6[i] = 0;
    }
    for (int i = 0; i < MAX_ITEM_SLOTS; i++) {
        mItemSlotPosY[i] = 0.0f;
        mItemSlotPosX[i] = 0.0f;
        for (int j = 0; j < 3; j++) {
            mpItemTex[i][j] = NULL;
            mpItemBuf[i][j] = NULL;
        }
        mItemSlots[i] = 0;
        field_0x66e[i] = 0;
        mItemSlotParam2[i] = 0.0f;
        mItemSlotParam1[i] = 0.0f;
    }
    for (int i = 0; i < MAX_ITEM_SLOTS; i++) {
        if (dComIfGs_getLineUpItem(i) != dItemNo_NONE_e) {
            mTotalItemTexToAlloc++;
        }
    }
    if (mTotalItemTexToAlloc < 1) {
        mItemsTotal = 1;
    } else {
        mItemsTotal = mTotalItemTexToAlloc;
    }
    for (int i = 0; i < MAX_ITEM_SLOTS; i++) {
        mItemSlots[i] = dComIfGs_getLineUpItem(i);
    }
    for (int i = 0; i < mItemsTotal; i++) {
        mItemSlots[i] = dComIfGs_getLineUpItem(i);
        for (int j = 0; j < MAX_SELECT_ITEM; j++) {
            if (dComIfGs_getSelectItemIndex(j) == dComIfGs_getLineUpItem(i)) {
                mButtonSlot[j] = i;
            }
        }
    }
    mRingRadiusH = g_ringHIO.mRingRadiusH;
    mRingRadiusV = g_ringHIO.mRingRadiusV;
    field_0x69e = 0x8000;
    field_0x664 = 0x10000 / mItemsTotal;
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        for (int j = 0; j < 3; j++) {
            for (int k = 0; k < 3; k++) {
                mpSelectItemTexBuf[i][j][k] = (ResTIMG*)mpHeap->alloc(0x10000, 0x20);
            }
        }
        field_0x6ee[i] = 0;
        setSelectItem(i, dItemNo_BOW_e);
        for (int j = 0; j < 3; j++) {
            mpSelectItemTex[i][j] = new J2DPicture(mpSelectItemTexBuf[i][field_0x6ee[i]][0]);
            mpSelectItemTex[i][j]->setBasePosition(J2DBasePosition_4);
        }
        field_0x580[i] = 0.0f;
        field_0x590[i] = 0.0f;
    }
    ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
        'TIMG', dMeter2Info_getNumberTextureName(0));
    for (int i = 0; i < 3; i++) {
        mpItemNumTex[i] = new J2DPicture(timg);
    }
    mpKanteraMeter = new dKantera_icon_c();
    mpScreen = new J2DScreen();
    dPaneClass_setPriority(&mpResData[0], mpHeap, mpScreen,
                           "SCRN/zelda_item_select_icon_message_ver2.blo", 0x20000,
                           dComIfGp_getRingResArchive());
    dPaneClass_showNullPane(mpScreen);
    mpMessageParent = new CPaneMgrAlpha(mpScreen, MULTI_CHAR('n_all'), 2, NULL);
    mpTextParent[0] = new CPaneMgr(mpScreen, MULTI_CHAR('juji_n'), 0, NULL);
    mpTextParent[1] = NULL;
    mpTextParent[2] = new CPaneMgr(mpScreen, MULTI_CHAR('juji_b_n'), 0, NULL);
    mpTextParent[3] = NULL;
    mpTextParent[4] = new CPaneMgr(mpScreen, MULTI_CHAR('gousei_n'), 2, NULL);
    mpTextParent[4]->hide();
    mpTextParent[5] = new CPaneMgr(mpScreen, MULTI_CHAR('set_n'), 0, NULL);
    mpTextParent[6] = new CPaneMgr(mpScreen, MULTI_CHAR('bbtn_n'), 0, NULL);
    mpTextParent[7] = new CPaneMgr(mpScreen, MULTI_CHAR('b_set_n'), 0, NULL);
    mpTextParent[8] = new CPaneMgr(mpScreen, MULTI_CHAR('juji_t_n'), 0, NULL);
    if (field_0x701 == 1 || mTotalItemTexToAlloc == 0 || mPlayerIsWolf) {
        mpTextParent[8]->hide();
    }
    mpTextParent[9] = new CPaneMgr(mpScreen, MULTI_CHAR('b_btn_n'), 0, NULL);
    if (field_0x701 == 0 || mTotalItemTexToAlloc == 0 || mPlayerIsWolf) {
        mpTextParent[9]->hide();
    }
    for (int i = 0; i < mTotalItemTexToAlloc; i++) {
        for (int j = 0; j < 3; j++) {
            mpItemBuf[i][j] = (ResTIMG*)mpHeap->alloc(0x10000, 0x20);
        }
        u8 item = dComIfGs_getItem(mItemSlots[i], false);
        if (item != dItemNo_NONE_e) {
            if (item == dItemNo_LIGHT_ARROW_e) {
                // safety check to prevent attempts setting up a light arrow texture
                item = dItemNo_BOW_e;
            }
            s32 i_textureNum =
                dMeter2Info_readItemTexture(item, mpItemBuf[i][0], NULL, mpItemBuf[i][1], NULL,
                                            mpItemBuf[i][2], NULL, NULL, NULL, -1);
            for (int k = 0; k < i_textureNum; k++) {
                mpItemTex[i][k] = new J2DPicture(mpItemBuf[i][k]);
                mpItemTex[i][k]->setBasePosition(J2DBasePosition_4);
            }
            dMeter2Info_setItemColor(item, mpItemTex[i][0], mpItemTex[i][1], mpItemTex[i][2], NULL);
            u8 texScale = dItem_data::getTexScale(item);
            f32 fVar1 = (texScale / 100.0f);
            f32 fVar2 = (mpItemBuf[i][0]->width / 48.0f);
            fVar1 = fVar2 * fVar1;
            mItemSlotParam1[i] = fVar1;
            mItemSlotParam2[i] = (mpItemBuf[i][0]->height / 48.0f * (texScale / 100.0f));
        }
    }
    mpString = new dMsgString_c();
    for (i = 0; i < 5; i++) {
        J2DTextBox* textBox = (J2DTextBox*)mpScreen->search(fjuji_text[i]);
        mpScreen->search(juji_text[i])->hide();
        textBox->setFont(mDoExt_getMesgFont());
        textBox->setString(0x40, "");
        textBox->setCharSpace(-1.0f);
        field_0x5b4[0] = mpString->getString(0x380, textBox, NULL, NULL, NULL, 0);
    }
    for (i = 0; i < 5; i++) {
        J2DTextBox* textBox = (J2DTextBox*)mpScreen->search(fbbtn_text[i]);
        mpScreen->search(bbtn_text[i])->hide();
        textBox->setFont(mDoExt_getMesgFont());
        textBox->setString(0x40, "");
        textBox->setCharSpace(-1.0f);
        field_0x5b4[1] = mpString->getString(0x380, textBox, NULL, NULL, NULL, 0);
    }
    for (i = 0; i < 5; i++) {
        mpComboOffString[i] = (J2DTextBox*)mpScreen->search(ft_on[i]);
        mpScreen->search(t_on[i])->hide();
        mpComboOffString[i]->setString(0x40, "");
        mpComboOffString[i]->setFont(mDoExt_getMesgFont());
        mpString->getString(0x4D2, mpComboOffString[i], NULL, NULL, NULL, 0);
    }
    for (i = 0; i < 5; i++) {
        mpBowArrowComboString[i] = (J2DTextBox*)mpScreen->search(ft_off[i]);
        mpScreen->search(t_off[i])->hide();
        mpBowArrowComboString[i]->setString(0x40, "");
        mpBowArrowComboString[i]->setFont(mDoExt_getMesgFont());
        mpString->getString(0x4D3, mpBowArrowComboString[i], NULL, NULL, NULL, 0);
    }
    // HD: an item can be used from the ring, "Use"
    mUseItem = -1;
    mpUseParent = new CPaneMgr(mpScreen, MULTI_CHAR('use_n'), 0, NULL);
    mpUseParent->hide();
    J2DTextBox* useText[5];
    for (i = 0; i < 5; i++) {
        useText[i] = (J2DTextBox*)mpScreen->search(ft_use[i]);
        mpScreen->search(ft_use[i])->show();
        useText[i]->setString(0x40, "");
        useText[i]->setFont(mDoExt_getMesgFont());
        mpString->getString(0x40F, useText[i], NULL, NULL, NULL, 0);
    }
    mpHeap->getTotalFreeSize();
    timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti");
    mpBlackTex = new J2DPicture(timg);
    mpBlackTex->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0, 0, 0, 0xff));
    mpBlackTex->setAlpha(0);
    mpSpotScreen = new J2DScreen();
    dPaneClass_setPriority(&mpResData[1], mpHeap, mpSpotScreen,
                           "SCRN/zelda_item_select_icon3_spot.blo", 0x20000,
                           dComIfGp_getRingResArchive());
    dPaneClass_showNullPane(mpSpotScreen);
    mpSpotParent = new CPaneMgrAlpha(mpSpotScreen, MULTI_CHAR('n_all'), 2, NULL);
    mpCenterScreen = new J2DScreen();
    dPaneClass_setPriority(&mpResData[2], mpHeap, mpCenterScreen,
                           "SCRN/zelda_item_select_icon3_center_parts.blo", 0x20000,
                           dComIfGp_getRingResArchive());
    dPaneClass_showNullPane(mpCenterScreen);
    mpCenterParent = new CPaneMgrAlpha(mpCenterScreen, MULTI_CHAR('center_n'), 2, NULL);
    mpNameParent = new CPaneMgr(mpCenterScreen, MULTI_CHAR('label_n'), 1, NULL);
    mpCircle = new CPaneMgr(mpCenterScreen, MULTI_CHAR('circle_n'), 2, NULL);
    J2DTextBox* textBox[4];
    textBox[0] = (J2DTextBox*)mpCenterScreen->search(MULTI_CHAR('fitem_n1'));
    textBox[1] = (J2DTextBox*)mpCenterScreen->search(MULTI_CHAR('fitem_n2'));
    textBox[2] = (J2DTextBox*)mpCenterScreen->search(MULTI_CHAR('fitem_n3'));
    textBox[3] = (J2DTextBox*)mpCenterScreen->search(MULTI_CHAR('fitem_n4'));
    mpCenterScreen->search(MULTI_CHAR('item_n04'));
    mpCenterScreen->search(MULTI_CHAR('item_n05'));
    mpCenterScreen->search(MULTI_CHAR('item_n06'));
    mpCenterScreen->search(MULTI_CHAR('item_n07'));
    for (int i = 0; i < 4; i++) {
        textBox[i]->setFont(mDoExt_getMesgFont());
        textBox[i]->setString(0x40, "");
    }
    textCentering();
    mpPadItems = g_padScreen->mpItems;
    mpPadItems->selectPane(mCurrentSlot);
    mpDrawCursor = new dSelect_cursor_c(2, g_ringHIO.mCursorScale, dComIfGp_getMain2DArchive());
    mpDrawCursor->setAlphaRate(1.0f);
    l_anmCsr = new dComIfG_inf_c::baseCsr_c(0, "LEGACY_cursor");
    l_anmCsr->create();
    l_csr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    l_csr->set(l_anmCsr, 2, 0, 0);
    dCsr_mng_c::entryCsr(l_csr);
    l_bloObj = new dCsr_mng_c::bloObj_c();
    l_bloObj->create(mpScreen, 2, 0xff, 0);
    dCsr_mng_c::entryObj(l_bloObj);
    mpItemExplain = new dMenu_ItemExplain_c(mpHeap, dComIfGp_getRingResArchive(), true);
    setRotate();
    mpDrawCursor->setPos(mItemSlotPosX[0] + mCenterPosX, mItemSlotPosY[0] + mCenterPosY);
    if (dComIfGs_getItem(mItemSlots[0], false) != dItemNo_NONE_e) {
        mpDrawCursor->setParam(mItemSlotParam1[0], mItemSlotParam2[0], 0.1f, 0.6f, 0.5f);
    } else {
        mpDrawCursor->setParam(1.0f, 1.0f, 0.1f, 0.6f, 0.5f);
    }
    mpHeap->getTotalFreeSize();
    mpHeap->getTotalFreeSize();
    mpHeap->getTotalFreeSize();
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        field_0x6e4[i] = dComIfGs_getSelectItemIndex(i);
    }
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        field_0x6e8[i] = dComIfGs_getMixItemIndex(i);
    }
}

dMenu_Ring_c::~dMenu_Ring_c() {
    mpHeap->getTotalFreeSize();
    if (field_0x701 == 1 && field_0x702 == 0xff && !dComIfGs_isEventBit(0x5C01)) {
        dComIfGs_onEventBit(0x5C01);
    }
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 3; j++) {
            for (int k = 0; k < 3; k++) {
                if (mpSelectItemTexBuf[i][j][k] != NULL) {
                    mpHeap->free(mpSelectItemTexBuf[i][j][k]);
                }
                mpSelectItemTexBuf[i][j][k] = NULL;
            }
            if (mpSelectItemTex[i][j] != NULL) {
                delete mpSelectItemTex[i][j];
                mpSelectItemTex[i][j] = NULL;
            }
        }
    }

    for (int i = 0; i < 3; i++) {
        if (mpItemNumTex[i] != NULL) {
            delete mpItemNumTex[i];
            mpItemNumTex[i] = NULL;
        }
    }

    delete mpKanteraMeter;
    mpKanteraMeter = NULL;

    delete mpScreen;
    mpScreen = NULL;

    delete mpMessageParent;
    mpMessageParent = NULL;

    for (int i = 0; i < 10; i++) {
        if (mpTextParent[i] != NULL) {
            delete mpTextParent[i];
            mpTextParent[i] = NULL;
        }
    }

    for (int i = 0; i < MAX_ITEM_SLOTS; i++) {
        for (int j = 0; j < 3; j++) {
            if (mpItemTex[i][j] != NULL) {
                delete mpItemTex[i][j];
                mpItemTex[i][j] = NULL;
            }

            if (mpItemBuf[i][j] != NULL) {
                mpHeap->free(mpItemBuf[i][j]);
                mpItemBuf[i][j] = NULL;
            }
        }
    }

    delete mpString;
    mpString = NULL;

    mpHeap->getTotalFreeSize();

    delete mpBlackTex;
    mpBlackTex = NULL;

    delete mpSpotScreen;
    mpSpotScreen = NULL;

    delete mpSpotParent;
    mpSpotParent = NULL;

    delete mpCenterScreen;
    mpCenterScreen = NULL;

    for (int i = 0; i < 3; i++) {
        if (mpResData[i] != NULL) {
            mpHeap->free(mpResData[i]);
            mpResData[i] = NULL;
        }
    }

    delete mpCenterParent;
    mpCenterParent = NULL;

    delete mpNameParent;
    mpNameParent = NULL;

    delete mpCircle;
    mpCircle = NULL;

    delete mpDrawCursor;
    mpDrawCursor = NULL;

    delete mpItemExplain;
    mpItemExplain = NULL;

    if (l_bloObj != NULL) {
        if (l_bloObj->isLinked()) {
            dCsr_mng_c::releaseObj(l_bloObj);
        }
        delete l_bloObj;
        l_bloObj = NULL;
    }
    dCsr_mng_c::releaseCsr(l_csr);
    delete l_csr;
    l_csr = NULL;
    delete l_anmCsr;
    l_anmCsr = NULL;
    mpHeap->getTotalFreeSize();
    mpHeap->getTotalFreeSize();
    mpHeap->getTotalFreeSize();
}

/** @details
 * Initializes the very first status (which is STATUS_WAIT) after the ctor
 * and plays the item wheel opening sound
*/
void dMenu_Ring_c::_create() {
    (this->*stick_init[mStatus])();
    Z2GetAudioMgr()->seStart(Z2SE_ITEM_RING_IN, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
}

void dMenu_Ring_c::_delete() {
    /* empty function */
}

/** @details
 * This is the update function which runs every frame. 
 * It runs a process based on mStatus every frame or 
 * initializes a new process if mStatus changes
*/
void dMenu_Ring_c::_move() {
    mRingRadiusH = g_ringHIO.mRingRadiusH;
    mRingRadiusV = g_ringHIO.mRingRadiusV;
    mOldStatus = mStatus; // Save current status for check
    mpItemExplain->move();
    (this->*stick_proc[mStatus])(); // run process based on status

    // If a new status has been set in mStatus, initialize the new process
    if (mStatus != mOldStatus) {
        (this->*stick_init[mStatus])();
    }

    setScale();
    if (!mpPadItems->isTouched()) {
        setActiveCursor(BUTTON_NONE);
    }
    setMixMessage();
    setUseMessage();
    if (mRingCursorScale != g_ringHIO.mCursorScale) {
        mRingCursorScale = g_ringHIO.mCursorScale;
        mpDrawCursor->setScale(g_ringHIO.mCursorScale);
    }
}

void dMenu_Ring_c::_draw() {
    J2DGrafContext* grafPort = dComIfGp_getCurrentGrafPort();
    grafPort->setup2D();
    if (mDrawFlag == 0) {
        mpSpotParent->setAlphaRate(mAlphaRate * g_ringHIO.mOverlayAlpha);
        mpSpotScreen->draw(0.0f, 0.0f, grafPort);
        if (mRingItemNameScale != g_ringHIO.mItemNameScale) {
            mRingItemNameScale = g_ringHIO.mItemNameScale;
            mpNameParent->scale(mRingItemNameScale, mRingItemNameScale);
        }
        if (mRingItemNamePosX != g_ringHIO.mItemNamePosX || mRingItemNamePosY != g_ringHIO.mItemNamePosY) {
            mRingItemNamePosX = g_ringHIO.mItemNamePosX;
            mRingItemNamePosY = g_ringHIO.mItemNamePosY;
            mpNameParent->paneTrans(mRingItemNamePosX, mRingItemNamePosY);
        }
        if (mRingPosX != g_ringHIO.mRingPosX || mRingPosY != g_ringHIO.mRingPosY) {
            mRingPosX = g_ringHIO.mRingPosX;
            mRingPosY = g_ringHIO.mRingPosY;
            mpCircle->paneTrans(mRingPosX, mRingPosY);
        }
        if (mRingScaleH != g_ringHIO.mRingScaleH || mRingScaleV != g_ringHIO.mRingScaleV) {
            mRingScaleH = g_ringHIO.mRingScaleH;
            mRingScaleV = g_ringHIO.mRingScaleV;
            mpCircle->scale(mRingScaleH, mRingScaleV);
        }
        f32 ringAlpha = mPlayerIsWolf != 0 ? g_ringHIO.mRingAlpha_Wolf : g_ringHIO.mRingAlpha;
        if (mRingAlpha != ringAlpha) {
            mRingAlpha = ringAlpha;
            mpCircle->setAlphaRate(mRingAlpha);
        }
        mpCenterParent->setAlphaRate(mAlphaRate);
        mpCenterScreen->draw(mCenterPosX, mCenterPosY, grafPort);
        drawItem();
        textScaleHIO();
        mpMessageParent->setAlphaRate(mAlphaRate);
        mpScreen->draw(mCenterPosX, mCenterPosY, grafPort);
        if (mStatus != STATUS_EXPLAIN && mPikariFlashingSpeed > 0.0f) {
            Vec pos;
            CPaneMgr paneMgr;
            pos = paneMgr.getGlobalVtxCenter(mpScreen->search(MULTI_CHAR('g_z_btn')), true, 0);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->drawPikari(
                pos.x, pos.y, &mPikariFlashingSpeed, g_ringHIO.mPikariScale, g_ringHIO.mPikariFrontOuter,
                g_ringHIO.mPikariFrontInner, g_ringHIO.mPikariBackOuter, g_ringHIO.mPikariBackInner,
                g_ringHIO.mPikariAnimSpeed, 2);
        }
        mDrawFlag = 1;
    } else {
        drawSelectItem();
        drawItem2();
        mpDrawCursor->draw();
        mpItemExplain->trans(mCenterPosX, mCenterPosY);
        mpItemExplain->draw((J2DOrthoGraph*)grafPort);
        drawFlag0();
    }
}

void dMenu_Ring_c::setKanteraPos(f32 i_posX, f32 i_posY) {
    // HD: the meter is drawn on the wide screen
    J2DOrthoGraph graf(0.0f, 0.0f, FB_WIDTH, FB_HEIGHT, -1.0f, 1.0f);
    graf.setOrtho(mDoGph_gInf_c::getMinXF(), mDoGph_gInf_c::getMinYF(), mDoGph_gInf_c::getWidthF(), mDoGph_gInf_c::getHeightF(), -1.0f, 1.0f);
    mpKanteraMeter->setPos((i_posX - 304.0f) * FB_WIDTH_BASE / graf.getOrtho()->getWidth() + 304.0f, i_posY);
}

bool dMenu_Ring_c::isOpen() {
    bool opened = false;
    if (mOpenCloseFrames == 0) {
        dMeter2Info_set2DVibrationM();
    }
    mOpenCloseFrames++;
    mAlphaRate = (f32)mOpenCloseFrames / (f32)g_ringHIO.mOpenFrames;
    if (mRingOrigin == 0) {
        mCenterPosX = 0.0f;
        mCenterPosY = (1.0f - mAlphaRate) * FB_HEIGHT_BASE;
    } else if (mRingOrigin == 2) {
        mCenterPosX = 0.0f;
        mCenterPosY = (1.0f - mAlphaRate) * -FB_HEIGHT_BASE;
    } else if (mRingOrigin == 3) {
        mCenterPosX = (1.0f - mAlphaRate) * FB_WIDTH_BASE;
        mCenterPosY = 0.0f;
    } else if (mRingOrigin == 1) {
        mCenterPosX = (1.0f - mAlphaRate) * -FB_WIDTH_BASE;
        mCenterPosY = 0.0f;
    }
    if (mOpenCloseFrames >= g_ringHIO.mOpenFrames) { 
        // Opening is finished, set to g_ringHIO.mCloseFrames as a
        // preparation for when the player closes the item wheel
        mOpenCloseFrames = g_ringHIO.mCloseFrames;
        mAlphaRate = 1.0f;
        mCenterPosX = 0.0f;
        mCenterPosY = 0.0f;
        opened = true;
    }
    setScale();
    mpDrawCursor->setPos(mItemSlotPosX[SLOT_0] + mCenterPosX, mItemSlotPosY[SLOT_0] + mCenterPosY);
    if (dComIfGs_getItem(mItemSlots[SLOT_0], false) != dItemNo_NONE_e) {
        mpDrawCursor->setParam(mItemSlotParam1[0], mItemSlotParam2[0], 0.1f, 0.6f, 0.5f);
    } else {
        mpDrawCursor->setParam(1.0f, 1.0f, 0.1f, 0.6f, 0.5f);
    }

    return opened;
}

bool dMenu_Ring_c::isMoveEnd() {
    static dInputAction_c exitRing("ExitRing");
    bool ret = false;
    if (mStatus == STATUS_WAIT && mOldStatus != STATUS_EXPLAIN_FORCE && mOldStatus != STATUS_EXPLAIN && field_0x700 == 0xff) {
        if (dMw_RING_TRIGGER() || dMw_RING_TO_COLLECT_TRIGGER() || exitRing.get()->checkTrig() || isUseItem() ||
            dMeter2Info_getWarpStatus() == 2 || dMeter2Info_getWarpStatus() == 1 ||
            dMeter2Info_isTouchKeyCheck(0xe))
        {
            if (dMw_UP_TRIGGER()) {
                mRingOrigin = 0;
            } else if (dMw_DOWN_TRIGGER()) {
                mRingOrigin = 2;
            } else {
                mRingOrigin = 0xff;
            }
            Z2GetAudioMgr()->seStart(Z2SE_ITEM_RING_OUT, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            dMeter2Info_set2DVibrationM();
            ret = true;
        }
    }
    return ret;
}

bool dMenu_Ring_c::isClose() {
    bool closed = true;
    if (field_0x6a4[0] != 0 || field_0x6a4[1] != 0 || field_0x6a4[2] != 0 || field_0x6a4[3] != 0) {
        return 0;
    }
    mOpenCloseFrames--;
    mAlphaRate = (f32)mOpenCloseFrames / (f32)g_ringHIO.mCloseFrames;
    if (mOpenCloseFrames <= 0) {
        for (int i = 0; i < 4; i++) {
            setSelectItemForce(i);
        }
        mOpenCloseFrames = 0;
        mAlphaRate = 0.0f;
    } else {
        closed = false;
    }
    if (mRingOrigin == 0) {
        mCenterPosX = 0.0f;
        mCenterPosY = (1.0f - mAlphaRate) * -FB_HEIGHT_BASE;
    } else if (mRingOrigin == 2) {
        mCenterPosX = 0.0f;
        mCenterPosY = (1.0f - mAlphaRate) * FB_HEIGHT_BASE;
    } else if (mRingOrigin == 3) {
        mCenterPosX = (1.0f - mAlphaRate) * -FB_WIDTH_BASE;
        mCenterPosY = 0.0f;
    } else if (mRingOrigin == 1) {
        mCenterPosX = (1.0f - mAlphaRate) * FB_WIDTH_BASE;
        mCenterPosY = 0.0f;
    }
    mpDrawCursor->setPos(mItemSlotPosX[mCurrentSlot] + mCenterPosX,
                         mItemSlotPosY[mCurrentSlot] + mCenterPosY);
    if (dComIfGs_getItem(mItemSlots[mCurrentSlot], false) != dItemNo_NONE_e) {
        mpDrawCursor->setParam(mItemSlotParam1[mCurrentSlot], mItemSlotParam2[mCurrentSlot], 0.1f, 0.6f,
                               0.5f);
    } else {
        mpDrawCursor->setParam(1.0f, 1.0f, 0.1f, 0.6f, 0.5f);
    }

    if (closed) {
        useItem();
    }
    return closed;
}

u8 dMenu_Ring_c::getStickInfo(STControl* i_stick) {
    field_0x6f2 = 0xff;
    f32 value = i_stick->getValueStick();
    // HD: a slot was touched on the GamePad
    if (mpPadItems->getPane() < mTotalItemTexToAlloc && mpPadItems->getPane() != mCurrentSlot) {
        field_0x6d9 = mCurrentSlot;
        field_0x6f3 = field_0x6f2 = mCurrentSlot = mpPadItems->getPane();
        dMeter2Info_set2DVibrationT();
        setCursorToSlot();
        return 0;
    }
    if (!mpPadItems->isTouched() && value >= 0.75f && l_csr->m_touch_pane == NULL) {
        s16 stick_angle = i_stick->getAngleStick();
        s16 abs_stick_angle = stick_angle + 0x8000;
        int something_stick = abs_stick_angle + 0x8000;

        s32 temp;
        u32 uVar3 = mItemsTotal / 2;
        u8 val2 = uVar3;
        int val = mItemsTotal;

        if ((val % 2) != 0) {
            temp = field_0x664;
        } else {
            temp = (s16)(field_0x664 / 2);
        }

        for (s32 i = 0; i < val; i++) {
            if (something_stick < temp) {
                break;
            }
            temp += field_0x664;

            if (val2 <= 0) {
                val2 = val - 1;
            } else {
                val2--;
            }
        }

        if (mCurrentSlot != val2) {
            field_0x6d9 = mCurrentSlot;
            if (mCurrentSlot >= uVar3) {
                if (val2 >= (u8)(mCurrentSlot - uVar3) && val2 < mCurrentSlot) {
                    if (mCurrentSlot == 0) {
                        mCurrentSlot = mItemsTotal - 1;
                    } else {
                        mCurrentSlot--;
                    }
                } else if (mCurrentSlot == (u8)(mItemsTotal - 1)) {
                    mCurrentSlot = 0;
                } else {
                    mCurrentSlot++;
                }
            } else {
                u8 max = mCurrentSlot + uVar3;
                if (val2 > mCurrentSlot && val2 <= max) {
                    if (mCurrentSlot == (u8)(mItemsTotal - 1)) {
                        mCurrentSlot = 0;
                    } else {
                        mCurrentSlot++;
                    }
                } else if (mCurrentSlot == 0) {
                    mCurrentSlot = mItemsTotal - 1;
                } else {
                    mCurrentSlot--;
                }
            }
            field_0x6a0 = field_0x66e[mCurrentSlot];
            if (mItemsTotal == 2 && stick_angle < 0) {
                if (mCurrentSlot == 0) {
                    field_0x703 = 0;
                } else {
                    field_0x703 = 1;
                }
            }
            return 1;
        }
    } else {
        mCursorSpeed = 0;
        dpdMove();
    }
    return 0;
}

// HD: new, nothing calls it (the name is a guess). How far the stick points away from a slot: 0 at
// rest, 6 on the slot, else 1 to 4 by the angle; o_wait is set again only when it gets shorter.
int dMenu_Ring_c::getStickDistance(STControl* i_stick, s16* o_wait, bool* o_negative, u8 i_slot) {
    int distance = 0;

    if (i_stick->getValueStick() >= 0.15f) {
        s16 angle = i_stick->getAngleStick() - field_0x66e[i_slot];
        f32 absAngle;
        if (angle < 0) {
            absAngle = -angle;
        } else {
            absAngle = angle;
        }
        *o_negative = angle < 0;

        if (absAngle < field_0x664 * 0.5f) {
            distance = 6;
            *o_wait = 0;
        } else if (absAngle < 8192.0f) {
            distance = 1;
            if (*o_wait == 0) {
                *o_wait = 4;
            }
        } else if (absAngle < 16384.0f) {
            distance = 2;
            if (*o_wait == 0 || *o_wait > 3) {
                *o_wait = 3;
            }
        } else if (absAngle < 24576.0f) {
            distance = 3;
            if (*o_wait == 0 || *o_wait > 2) {
                *o_wait = 2;
            }
        } else {
            distance = 4;
            if (*o_wait == 0 || *o_wait > 1) {
                *o_wait = 1;
            }
        }
    } else {
        *o_wait = 0;
    }

    return distance;
}

s16 dMenu_Ring_c::calcStickAngle(STControl* i_stick, u8 param_1) {
    s16 directionTrig = i_stick->getAngleStick();
    switch (param_1) {
    case 0:
        directionTrig += 0x8000;
        break;
    case 4:
        directionTrig -= 0x6000;
        break;
    case 2:
        break;
    case 1:
        directionTrig -= 0x4000;
        break;
    case 5:
        directionTrig -= 0x2000;
        break;
    case 6:
        directionTrig += 0x2000;
        break;
    case 3:
        directionTrig += 0x4000;
        break;
    case 7:
        directionTrig += 0x6000;
        break;
    default:
        directionTrig += 0x4000;
        break;
    }
    return directionTrig;
}

void dMenu_Ring_c::setRotate() {
    clacEllipsePlotAverage(mItemsTotal, g_ringHIO.mItemRingPosX + FB_WIDTH_BASE / 2,
                           g_ringHIO.mItemRingPosY + FB_HEIGHT_BASE / 2);
    for (int i = 0; i < mItemsTotal; i++) {
        field_0x66e[i] = cM_atan2s(mItemSlotPosX[i] - (FB_WIDTH_BASE / 2 + g_ringHIO.mItemRingPosX),
                                   mItemSlotPosY[i] - (FB_HEIGHT_BASE / 2 + g_ringHIO.mItemRingPosY));
    }
}

void dMenu_Ring_c::setItemScale(int i_idx, f32 i_scale) {
    for (int i = 0; i < 3; i++) {
        if (mpItemTex[i_idx][i] != NULL) {
            mpItemTex[i_idx][i]->scale(i_scale, i_scale);
        }
    }
}

void dMenu_Ring_c::setButtonScale(int i_idx, f32 i_scale) {
    i_idx += 8; // reach the offset in mpTextParent for the buttons
    if (mpTextParent[i_idx] != NULL) {
        f32 buttonScale = i_scale * mRingGuideScale[i_idx];
        mpTextParent[i_idx]->scale(buttonScale, buttonScale);
    }
}

void dMenu_Ring_c::setItem() {
    u8 selectItem[MAX_SELECT_ITEM];
    u8 mixItem[MAX_SELECT_ITEM];

    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        if (mButtonSlot[i] != dItemNo_NONE_e) {
            selectItem[i] = mItemSlots[mButtonSlot[i]];
        } else {
            selectItem[i] = dItemNo_NONE_e;
        }
    }
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        mixItem[i] = dComIfGs_getMixItemIndex(i);
    }
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        setSelectItemForce(i);
    }

    checkExplainForce();
    // the item was on another button: that one gets what this button had
    const u8 slot = field_0x6e3;
    if (slot < MAX_SELECT_ITEM) {
        for (int i = 0; i < MAX_SELECT_ITEM; i++) {
            if (i == slot) {
                continue;
            }
            u8 item = dComIfGs_getSelectItemIndex(i);
            bool isSelect = mItemSlots[mCurrentSlot] == item;
            if (!isSelect) {
                item = dComIfGs_getMixItemIndex(i);
            }
            if (mItemSlots[mCurrentSlot] == item) {
                selectItem[i] = dComIfGs_getSelectItemIndex(slot);
                mixItem[i] = isSelect ? dComIfGs_getMixItemIndex(slot) : (u8)dItemNo_NONE_e;
                if (selectItem[i] == dItemNo_NONE_e) {
                    mButtonSlot[i] = dItemNo_NONE_e;
                } else {
                    mButtonSlot[i] = mButtonSlot[slot];
                }
                break;
            }
        }
        mButtonSlot[slot] = mCurrentSlot;
        selectItem[slot] = mItemSlots[mCurrentSlot];
        mixItem[slot] = dItemNo_NONE_e;
    }
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        field_0x6e4[i] = selectItem[i];
        field_0x6e8[i] = mixItem[i];
    }
    field_0x6fd = dItemNo_NONE_e;
    setJumpItem(true);
}

void dMenu_Ring_c::setJumpItem(bool i_useVibrationM) {
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        if (field_0x6fd == i) {
            setSelectItem(i, g_dComIfG_gameInfo.info.getPlayer().getItem().getMixItem(field_0x6e4[i], field_0x6fb));
        } else {
            setSelectItem(i, g_dComIfG_gameInfo.info.getPlayer().getItem().getMixItem(field_0x6e4[i], field_0x6e8[i]));
        }
    }
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        if (mButtonSlot[i] != dItemNo_NONE_e) {
            field_0x550[i] = mItemSlotPosX[mButtonSlot[i]];
            field_0x560[i] = mItemSlotPosY[mButtonSlot[i]];
        }
    }
    const u8 slot = field_0x6e3;
    if (slot < MAX_SELECT_ITEM) {
        for (int i = 0; i < MAX_SELECT_ITEM; i++) {
            field_0x570[i] = g_ringHIO.mUnselectItemScale;
        }
        field_0x570[slot] = g_ringHIO.mSelectItemScale;
        if (dComIfGs_getSelectItemIndex(slot) != field_0x6e4[slot] ||
            dComIfGs_getMixItemIndex(slot) != field_0x6e8[slot])
        {
            field_0x6a4[slot] = 1;
        }
    }
    if (field_0x6a4[0] == 1) {
        if (i_useVibrationM) {
            dMeter2Info_set2DVibrationM();
        }
        Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    } else if (field_0x6a4[1] == 1) {
        if (i_useVibrationM) {
            dMeter2Info_set2DVibrationM();
        }
        Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    } else if (field_0x6a4[2] == 1) {
        if (i_useVibrationM) {
            dMeter2Info_set2DVibrationM();
        }
        Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_X, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    } else if (field_0x6a4[3] == 1) {
        if (i_useVibrationM) {
            dMeter2Info_set2DVibrationM();
        }
        Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_SET_B, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    } else {
        Z2GetAudioMgr()->seStart(Z2SE_SYS_ERROR, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    }
}

void dMenu_Ring_c::setScale() {
    u32 itemId;
    for (int i = 0; i < mItemsTotal; i++) {
        if (field_0x6ff != 0xff) {
            itemId = 0;
            switch (field_0x6ff) {
            case 0:
                itemId = 0x4DE;
                break;
            case 1:
                itemId = 0x4E0;
                break;
            }
            setNameString(itemId);
            setItemScale(i, g_ringHIO.mUnselectItemScale);
            for (int j = 0; j < 2; j++) {
                if (j == field_0x6ff) {
                    setButtonScale(j, g_ringHIO.mSelectButtonScale);
                } else {
                    setButtonScale(j, g_ringHIO.mUnselectButtonScale);
                }
            }
        } else {
            if (i == mCurrentSlot && (mStatus == STATUS_WAIT || mStatus == STATUS_EXPLAIN || mStatus == STATUS_EXPLAIN_FORCE)) {
                itemId = dComIfGs_getItem(mItemSlots[i], false) + 0x165;
                if (dMeter2Info_getRentalBombBag() != 0xff &&
                    mItemSlots[i] == dMeter2Info_getRentalBombBag() + 0xf)
                {
                    itemId = 0x16D;
                }
                if (mItemSlots[i] == SLOT_7) {
                    itemId = 0x1B2;
                }
                setNameString(itemId);
                setItemScale(i, g_ringHIO.mSelectItemScale);
            } else {
                setItemScale(i, g_ringHIO.mUnselectItemScale);
            }
            for (int j = 0; j < 2; j++) {
                setButtonScale(j, g_ringHIO.mUnselectButtonScale);
            }
        }
    }
}

void dMenu_Ring_c::setNameString(u32 i_stringID) {
    J2DTextBox* textBox[4];
    textBox[0] = (J2DTextBox*)mpCenterScreen->search(MULTI_CHAR('fitem_n1'));
    textBox[1] = (J2DTextBox*)mpCenterScreen->search(MULTI_CHAR('fitem_n2'));
    textBox[2] = (J2DTextBox*)mpCenterScreen->search(MULTI_CHAR('fitem_n3'));
    textBox[3] = (J2DTextBox*)mpCenterScreen->search(MULTI_CHAR('fitem_n4'));
    if (mNameStringID != i_stringID) {
        for (int i = 0; i < 4; i++) {
            if (i_stringID == 0) {
                strcpy(textBox[i]->getStringPtr(), "");
            } else {
                mpString->getString(i_stringID, textBox[i], NULL, NULL, NULL, 0);
            }
        }
        mNameStringID = i_stringID;
    }
}

// HD: new, items such as the horse call can be used right from the ring
bool dMenu_Ring_c::checkUseItem() {
    if (dComIfGs_getItem(mItemSlots[mCurrentSlot], false) == dItemNo_HORSE_FLUTE_e && !mPlayerIsWolf &&
        !daPy_getLinkPlayerActorClass()->checkHorseRide() && !daPy_getLinkPlayerActorClass()->checkBoarRide() &&
        daPy_getLinkPlayerActorClass()->hd_020D3520())
    {
        return true;
    }
    return false;
}

bool dMenu_Ring_c::setUseItem() {
    if (checkUseItem()) {
        mUseItem = dComIfGs_getItem(mItemSlots[mCurrentSlot], false);
        return true;
    }
    return false;
}

void dMenu_Ring_c::setUseMessage() {
    if (checkUseItem()) {
        mpUseParent->show();
    } else {
        mpUseParent->hide();
    }
}

bool dMenu_Ring_c::isUseItem() {
    return mUseItem >= 0;
}

void dMenu_Ring_c::useItem() {
    if (mUseItem == dItemNo_HORSE_FLUTE_e) {
        daAlink_getAlinkActorClass()->mItemChangeType = 0xf;
    }
}

void dMenu_Ring_c::setItemToButton(int i_button) {
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        setSelectItemForce(i);
    }
    field_0x6e3 = i_button;
    if (field_0x701 == (i_button == BUTTON_B)) {
        field_0x702 = 0xff;
    }
    if (!checkCombineBomb(field_0x6e3)) {
        setItem();
        if (mpItemExplain->getStatus() == 0 && mStatus != STATUS_WAIT) {
            setStatus(STATUS_WAIT);
            (this->*stick_init[mStatus])();
        }
    }
}

// in the canoe of the fishing place the button is needed for the rod
static bool isCanoeFishing() {
    return strcmp(dComIfGp_getStartStageName(), "F_SP127") == 0 && daPy_getPlayerActorClass()->checkCanoeRide();
}

void dMenu_Ring_c::setActiveCursor(int i_button) {
    u8 item = dComIfGs_getItem(mItemSlots[mCurrentSlot], false);
    static dInputAction_c hotkeyLeft("Hotkey left");
    static dInputAction_c hotkeyMid("Hotkey mid");
    static dInputAction_c hotkeyRight("Hotkey right");
    static dInputAction_c useItem("UseItem");
    static dInputAction_c combine("Combine");
    static dInputAction_c triggerItem("TriggerItem");

    if (mStatus == STATUS_WAIT && mOldStatus != STATUS_EXPLAIN_FORCE && mOldStatus != STATUS_EXPLAIN && mpItemExplain->getStatus() == 0) {
        bool canSet = !mPlayerIsWolf && item != dItemNo_NONE_e;
        if (combine.get()->checkTrig() && canSet) {
            for (int i = 0; i < MAX_SELECT_ITEM; i++) {
                setSelectItemForce(i);
            }
            setMixItem();
        } else if ((i_button == 0 || hotkeyRight.get()->checkTrig()) && (field_0x701 == 0xff || field_0x701 == 0) && canSet) {
            setItemToButton(0);
        } else if ((i_button == 1 || hotkeyLeft.get()->checkTrig()) && (field_0x701 == 0xff || field_0x701 == 0) && canSet) {
            setItemToButton(1);
        } else if ((i_button == 2 || hotkeyMid.get()->checkTrig()) && (field_0x701 == 0xff || field_0x701 == 0) && canSet) {
            setItemToButton(2);
        } else if (useItem.get()->checkTrig() && (field_0x701 == 0xff || field_0x701 == 1) && !isCanoeFishing() && canSet) {
            setItemToButton(BUTTON_B);
        } else if (hotkeyRight.get()->checkTrig() || hotkeyLeft.get()->checkTrig() ||
                   hotkeyMid.get()->checkTrig() || useItem.get()->checkTrig())
        {
            // If the player is a wolf or somehow manages to access an item slot with no item, error
            Z2GetAudioMgr()->seStart(Z2SE_SYS_ERROR, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
        if (triggerItem.get()->checkTrig() && (field_0x701 == 0xff || field_0x701 == 1) &&
            !isCanoeFishing() && canSet)
        {
            setUseItem();
        }
    }
}

void dMenu_Ring_c::setMixItem() {
    u8 item = dComIfGs_getItem(mItemSlots[mCurrentSlot], false);
    bool isChange = false;
    u8 selectItem[MAX_SELECT_ITEM];
    u8 cursorPos[MAX_SELECT_ITEM];
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        selectItem[i] = dComIfGs_getSelectItemIndex(i);
        cursorPos[i] = dItemNo_NONE_e;
    }

    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        if (dComIfGs_getMixItemIndex(i) == SLOT_4 && dComIfGs_getSelectItemIndex(i) == mItemSlots[mCurrentSlot]) {
            Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_COMBINE_OFF, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
            field_0x6fb = selectItem[i];
            selectItem[i] = SLOT_4;
            cursorPos[i] = getCursorPos(SLOT_4);
            field_0x6e8[i] = 0xff;
            field_0x6e3 = i;
            field_0x6fd = i;
            isChange = true;
            break;
        }
    }
    if (!isChange) {
        switch (item) {
        case dItemNo_NORMAL_BOMB_e:
        case dItemNo_WATER_BOMB_e:
        case dItemNo_POKE_BOMB_e:
        case dItemNo_HAWK_EYE_e:
            for (int i = 0; i < MAX_SELECT_ITEM; i++) {
                if ((dComIfGs_getSelectItemIndex(i) == SLOT_4 && dComIfGs_getMixItemIndex(i) == dItemNo_NONE_e) ||
                    dComIfGs_getMixItemIndex(i) == SLOT_4)
                {
                    Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_COMBINE_ON, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
                    field_0x6e8[i] = SLOT_4;
                    field_0x6e3 = i;
                    mButtonSlot[i] = mCurrentSlot;
                    field_0x6fd = 0xff;
                    isChange = true;
                    for (int j = 0; j < MAX_SELECT_ITEM; j++) {
                        if (j != i && selectItem[j] == mItemSlots[mCurrentSlot]) {
                            selectItem[j] = 0xff;
                            mButtonSlot[j] = 0xff;
                            break;
                        }
                    }
                    selectItem[i] = mItemSlots[mCurrentSlot];
                    break;
                }
            }
            break;
        }
    }
    if (isChange) {
        for (int i = 0; i < MAX_SELECT_ITEM; i++) {
            field_0x6e4[i] = selectItem[i];
        }
        setJumpItem(false);
        for (int i = 0; i < MAX_SELECT_ITEM; i++) {
            if (cursorPos[i] != dItemNo_NONE_e) {
                mButtonSlot[i] = cursorPos[i];
            }
        }
    }
}

void dMenu_Ring_c::drawItem() {
    field_0x6b4++;
    if (field_0x6b4 >= g_ringHIO.mItemAlphaFlashDuration) {
        field_0x6b4 = 0;
    }
    s32 halfFlashDuration = g_ringHIO.mItemAlphaFlashDuration / 2;
    f32 fVar16;
    if (field_0x6b4 < halfFlashDuration) {
        fVar16 = field_0x6b4 / (f32)halfFlashDuration;
    } else {
        fVar16 = (g_ringHIO.mItemAlphaFlashDuration - field_0x6b4) / (f32)halfFlashDuration;
    }
    f32 ringAlpha =
        (g_ringHIO.mItemAlphaMin + fVar16 * (g_ringHIO.mItemAlphaMax - g_ringHIO.mItemAlphaMin));
    for (int i = 0; i < mItemsTotal; i++) {
        if (i != mCurrentSlot || (mStatus != STATUS_WAIT && mStatus != STATUS_EXPLAIN && mStatus != STATUS_EXPLAIN_FORCE)) {
            J2DDrawFrame(mItemSlotPosX[i] - 24.0f + mCenterPosX, mItemSlotPosY[i] - 24.0f + mCenterPosY,
                         48.0f, 48.0f, g_ringHIO.mItemFrame[g_ringHIO.UNSELECT_FRAME], 6);
            f32 fVar17 = 1.0f;
            if (i != mCurrentSlot) {
                fVar17 = ringAlpha / 255.0f;
            }
            for (int j = 0; j < 3; j++) {
                if (mpItemTex[i][j] != NULL) {
                    if (mPlayerIsWolf) {
                        mpItemTex[i][j]->setAlpha(g_ringHIO.mItemIconAlpha_Wolf * mAlphaRate);
                    } else {
                        mpItemTex[i][j]->setAlpha(g_ringHIO.mItemIconAlpha * mAlphaRate * fVar17);
                    }
                    f32 f0 = mItemSlotParam1[i] * 48.0f;
                    f32 f1 = mItemSlotParam2[i] * 48.0f;
                    f32 x = mItemSlotPosX[i] + mCenterPosX - f0 * 0.5f * mpItemTex[i][j]->getScaleX();
                    f32 y = mItemSlotPosY[i] + mCenterPosY - f1 * 0.5f * mpItemTex[i][j]->getScaleX();
                    x -= mpItemTex[i][j]->getRotOffsetX() * (1.0f - mpItemTex[i][j]->getScaleX());
                    y -= mpItemTex[i][j]->getRotOffsetY() * (1.0f - mpItemTex[i][j]->getScaleX());
                    mpItemTex[i][j]->draw(x, y, f0, f1, 0, 0, 0);
                    u8 item = dComIfGs_getItem(mItemSlots[i], false);
                    if ((j == 0 && item != dItemNo_BEE_CHILD_e) || (j == 2 && item == dItemNo_BEE_CHILD_e)) {
                        u8 itemNum = getItemNum(mItemSlots[i], dItemNo_NONE_e);
                        u8 itemMaxNum = getItemMaxNum(mItemSlots[i], dItemNo_NONE_e);
                        if (itemMaxNum != 0) {
                            // If it's an ammo-based item, display ammo digits
                            drawNumber(itemNum, itemMaxNum, x + 24.0f, y + 48.0f);
                        }
                    }
                    if (j == 0 && item == dItemNo_KANTERA_e /* Lantern */) {
                        setKanteraPos(x + (mDoGph_gInf_c::isWide() ? 26.0f : 31.0f), y + 65.9f);
                        mpKanteraMeter->setScale(0.64f, 0.64f);
                        mpKanteraMeter->setNowGauge(dComIfGs_getMaxOil(), dComIfGs_getOil());
                        u8 alpha = mpItemTex[i][j]->getAlpha();
                        mpKanteraMeter->setAlphaRate(alpha / 255.0f);
                        mpKanteraMeter->drawSelf();
                    }
                }
            }
        }
    }
}

void dMenu_Ring_c::drawItem2() {
    s32 idx = mCurrentSlot;
    if (mStatus == STATUS_WAIT || mStatus == STATUS_EXPLAIN || mStatus == STATUS_EXPLAIN_FORCE) {
        J2DDrawFrame(mItemSlotPosX[idx] - 24.0f + mCenterPosX, mItemSlotPosY[idx] - 24.0f + mCenterPosY,
                     48.0f, 48.0f, g_ringHIO.mItemFrame[g_ringHIO.SELECT_FRAME], 6);

        for (int i = 0; i < 3; i++) {
            if (mpItemTex[idx][i] != NULL) {
                if (mPlayerIsWolf != 0) {
                    mpItemTex[idx][i]->setAlpha(g_ringHIO.mItemIconAlpha_Wolf * mAlphaRate);
                } else {
                    mpItemTex[idx][i]->setAlpha(mAlphaRate * 255.0f);
                }

                f32 f0 = mItemSlotParam1[idx] * 48.0f;
                f32 f1 = mItemSlotParam2[idx] * 48.0f;
                f32 x = mItemSlotPosX[idx] + mCenterPosX - f0 * 0.5f * mpItemTex[idx][i]->getScaleX();
                f32 y = mItemSlotPosY[idx] + mCenterPosY - f1 * 0.5f * mpItemTex[idx][i]->getScaleX();
                x -= mpItemTex[idx][i]->getRotOffsetX() * (1.0f - mpItemTex[idx][i]->getScaleX());
                y -= mpItemTex[idx][i]->getRotOffsetY() * (1.0f - mpItemTex[idx][i]->getScaleX());
                mpItemTex[idx][i]->draw(x, y, f0, f1, 0, 0, 0);
                u8 item = dComIfGs_getItem(mItemSlots[idx], false);
                if ((i == 0 && item != dItemNo_BEE_CHILD_e) || (i == 2 && item == dItemNo_BEE_CHILD_e)) {
                    u8 itemNum = getItemNum(mItemSlots[idx], dItemNo_NONE_e);
                    u8 itemMaxNum = getItemMaxNum(mItemSlots[idx], dItemNo_NONE_e);
                    if (itemMaxNum != 0) {
                        // If it's an ammo-based item, display ammo digits
                        drawNumber(itemNum, itemMaxNum, x + 24.0f, y + 48.0f);
                    }
                }
                if (i == 0 && item == dItemNo_KANTERA_e) {
                    setKanteraPos(x + (mDoGph_gInf_c::isWide() ? 26.0f : 31.0f), y + 65.9f);
                    mpKanteraMeter->setScale(0.64f, 0.64f);
                    mpKanteraMeter->setNowGauge(dComIfGs_getMaxOil(), dComIfGs_getOil());
                    u8 alpha = mpItemTex[idx][i]->getAlpha();
                    mpKanteraMeter->setAlphaRate(alpha / 255.0f);
                    mpKanteraMeter->drawSelf();
                }
            }
        }
    }
}

void dMenu_Ring_c::stick_wait_init() {
    if (dComIfG_getHoldL(PAD_1) != 0) {
        if (mDirectSelectActive) {
            mWaitFrames = g_ringHIO.mDirectSelectWaitFrames;
        } else {
            mWaitFrames = 0;
        }
    } else {
        mWaitFrames = g_ringHIO.mCursorChangeWaitFrames;
    }
    field_0x66a = 0;
    mDirectSelectActive = false;
    if (mCurrentSlot != field_0x6d9) {
        mpPadItems->selectPane(mCurrentSlot);
        field_0x6d9 = mCurrentSlot;
    }
}

void dMenu_Ring_c::stick_wait_proc() {
    static dInputAction_c exitRing("ExitRing");
    if (exitRing.get()->checkTrig() && field_0x6f2 != 0xff) {
        mCurrentSlot = field_0x6f2;
        dMeter2Info_set2DVibration();
        setCursorToSlot();
    }

    u8 item = dComIfGs_getItem(mItemSlots[mCurrentSlot], false);
    if (item != dItemNo_NONE_e) {
        if (field_0x6f2 != 0xff || field_0x6ff != 0xff) {
            l_anmCsr->offNavi();
        } else {
            l_anmCsr->onNavi();
        }
        setDoStatus(0x24);
    } else {
        l_anmCsr->onNavi();
        setDoStatus(0);
        dComIfGp_setZStatusForce(0x27, 0);
    }
    if (field_0x700 != 0xff) {
        if (openExplain(item)) {
            dMeter2Info_setItemExplainWindowStatus(1);
            setStatus(STATUS_EXPLAIN);
            field_0x6f4 = mCurrentSlot;
            setDoStatus(0);
            field_0x700 = 0xff;
        }
        return;
    }
    static dInputAction_c info("Info");
    if (info.get()->checkTrig() && !dMeter2Info_isTouchKeyCheck(0xe) && openExplain(item)) {
        dMeter2Info_setItemExplainWindowStatus(1);
        field_0x6f4 = mCurrentSlot;
        setStatus(STATUS_EXPLAIN);
        dMeter2Info_set2DVibration();
        setDoStatus(0);
        return;
    }
    if (info.get()->checkTrig() && !dMeter2Info_isTouchKeyCheck(0xe)) {
        Z2GetAudioMgr()->seStart(Z2SE_SYS_ERROR, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    }
    if (mWaitFrames > 0) {
        mWaitFrames--;
    } else if (getStickInfo(mpStick) != 0) {
        setStatus(STATUS_MOVE);
        field_0x6e2 = 0;
    }
}

void dMenu_Ring_c::stick_move_init() {
    if (mCursorSpeed == 0) {
        mCursorSpeed = g_ringHIO.mCursorInitSpeed;
    } else if (mCursorSpeed < g_ringHIO.mCursorMax) {
        mCursorSpeed += g_ringHIO.mCursorAccel;
        if (mCursorSpeed > g_ringHIO.mCursorMax) {
            mCursorSpeed = g_ringHIO.mCursorMax;
        }
    }
    field_0x66a = 0;
    Z2GetAudioMgr()->seStart(Z2SE_ITEM_RING_ROLL, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
}

void dMenu_Ring_c::stick_move_proc() {
    setDoStatus(0x24);
    if (mDirectSelectActive) {
        cXyz target;
        target.set(mItemSlotPosX[mCurrentSlot], 0.0f, mItemSlotPosY[mCurrentSlot]);
        cLib_addCalcPosXZ(&mDirectSelectCursorPos, target, 1.0f, 70.0f, 1.0f);
        cXyz sub = mDirectSelectCursorPos - target;
        if (sub.abs() < 0.5f) {
            mDirectSelectCursorPos.set(target);
            field_0x69e = field_0x6a0;
            mpDrawCursor->setPos(mItemSlotPosX[mCurrentSlot], mItemSlotPosY[mCurrentSlot]);
            u8 item = dComIfGs_getItem(mItemSlots[mCurrentSlot], false);
            if (item != dItemNo_NONE_e) {
                mpDrawCursor->setParam(mItemSlotParam1[mCurrentSlot], mItemSlotParam2[mCurrentSlot], 0.1f,
                                       0.6f, 0.5f);
            } else {
                mpDrawCursor->setParam(1.0f, 1.0f, 0.1f, 0.6f, 0.5f);
            }
            setStatus(field_0x6e2);
        } else {
            mpDrawCursor->setParam(1.0f, 1.0f, 0.1f, 0.6f, 0.5f);
            mpDrawCursor->setPos(mDirectSelectCursorPos.x, mDirectSelectCursorPos.z);
        }
    } else {
        if (field_0x703 == 0xff) {
            cLib_addCalcAngleS(&field_0x69e, field_0x6a0, 4, 0x7FFF, mCursorSpeed);
        } else {
            if (field_0x703 == 0) {
                field_0x69e = -0x2007;
            } else {
                field_0x69e = -0x6003;
            }
            field_0x703 = 0xff;
        }
        s16 subtract = field_0x6a0 - field_0x69e;
        if (abs(subtract) < 0x80) {
            field_0x69e = field_0x6a0;
            mpDrawCursor->setPos(mItemSlotPosX[mCurrentSlot], mItemSlotPosY[mCurrentSlot]);
            u8 item = dComIfGs_getItem(mItemSlots[mCurrentSlot], false);
            if (item != dItemNo_NONE_e) {
                mpDrawCursor->setParam(mItemSlotParam1[mCurrentSlot], mItemSlotParam2[mCurrentSlot], 0.1f,
                                       0.6f, 0.5f);
            } else {
                mpDrawCursor->setParam(1.0f, 1.0f, 0.1f, 0.6f, 0.5f);
            }
            setStatus(field_0x6e2);
        } else {
            f32 itemRingPosX =
                g_ringHIO.mItemRingPosX + FB_WIDTH_BASE / 2 + mRingRadiusH * cM_ssin(field_0x69e);
            f32 itemRingPosY =
                g_ringHIO.mItemRingPosY + FB_HEIGHT_BASE / 2 + mRingRadiusV * cM_scos(field_0x69e);
            mpDrawCursor->setPos(itemRingPosX, itemRingPosY);
        }
    }
}

void dMenu_Ring_c::stick_explain_init() {
    /* empty function */
}

void dMenu_Ring_c::stick_explain_force_init() {
    /* empty function */
}

void dMenu_Ring_c::stick_explain_proc() {
    dComIfGp_setDoStatus(0x12, 0);
    mpItemExplain->move();
    if (mpItemExplain->getStatus() == 0) {
        if (dMeter2Info_getWarpStatus() == 1) {
            dMeter2Info_warpInProc();
        } else if (dMeter2Info_getWarpStatus() == 2) {
            dMeter2Info_warpInProc();
        }
        dMeter2Info_setItemExplainWindowStatus(0);
        setStatus(STATUS_WAIT);
    }
    f32 alphaRatio = mpItemExplain->getAlphaRatio();
    mpBlackTex->setAlpha((1.0f - alphaRatio) * 150.0f);
}

void dMenu_Ring_c::stick_explain_force_proc() {
    mpItemExplain->move();
    u8 endButton = mpItemExplain->checkEndButton();
    if (endButton == 1) {
        setCombineBomb(field_0x6e3);
    } else if (endButton == 2) {
        u8 itemNum = getItemNum(mItemSlots[mCurrentSlot], dItemNo_NONE_e);
        u8 itemMaxNum = getItemMaxNum(mItemSlots[mCurrentSlot], dItemNo_NONE_e);
        mpItemExplain->openExplain(mItemSlots[mCurrentSlot], itemNum, itemMaxNum, true);
        setStatus(STATUS_WAIT);
    }
    f32 alphaRatio = mpItemExplain->getAlphaRatio();
    mpBlackTex->setAlpha((1.0f - alphaRatio) * 150.0f);
}

void dMenu_Ring_c::setSelectItem(int i_idx, u8 i_itemNo) {
    f32 texScale = 1.0f;

    if (i_itemNo != dItemNo_NONE_e) {
        if (field_0x6ee[i_idx] == 0) {
            field_0x6ee[i_idx] = 1;
        } else {
            field_0x6ee[i_idx] = 0;
        }
        // !@bug Out-of-bounds access into mpSelectItemTexBuf
        //       (innermost dimension is 2, we take index 2 which is invalid)
        field_0x6b6[i_idx] = dMeter2Info_readItemTexture(
            i_itemNo, mpSelectItemTexBuf[i_idx][field_0x6ee[i_idx]][0], mpSelectItemTex[i_idx][0],
            mpSelectItemTexBuf[i_idx][field_0x6ee[i_idx]][1], mpSelectItemTex[i_idx][1],
            mpSelectItemTexBuf[i_idx][field_0x6ee[i_idx]][2], mpSelectItemTex[i_idx][2], NULL, NULL,
            -1);
        texScale = dItem_data::getTexScale(i_itemNo) / 100.0f;
    }
    field_0x580[i_idx] = mpSelectItemTexBuf[i_idx][field_0x6ee[i_idx]][0]->width / 48.0f * texScale;
    // HD: the second picture only belongs to combined items
    if (field_0x6e8[i_idx] != dItemNo_NONE_e || i_idx == field_0x6fd) {
        mpSelectItemTex[i_idx][1]->hide();
    }
    field_0x590[i_idx] =
        mpSelectItemTexBuf[i_idx][field_0x6ee[i_idx]][0]->height / 48.0f * texScale;
}

void dMenu_Ring_c::drawSelectItem() {
    for (int i = 0; i < 4; i++) {
        if (field_0x6a4[i] != 0) {
            if (field_0x6a4[i] < 10) {
                f32 initSizeX = dMeter2Info_getMeterItemPanePtr(i)->getInitSizeX() * 1.7f;
                f32 initSizeY = dMeter2Info_getMeterItemPanePtr(i)->getInitSizeY() * 1.7f;
                f32 initScaleX = dMeter2Info_getMeterItemPanePtr(i)->getInitScaleX();
                f32 initScaleY = dMeter2Info_getMeterItemPanePtr(i)->getInitScaleY();
                Vec pos = dMeter2Info_getMeterItemPanePtr(i)->getGlobalVtxCenter(
                    dMeter2Info_getMeterItemPanePtr(i)->mPane, true, 0);

                f32 fVar14 = field_0x6a4[i] / 10.0f;
                if (field_0x6fd != 0xff) {
                    fVar14 = 1.0f - fVar14;
                }
                initSizeX = (initSizeX - 48.0f) * fVar14 + 48.0f;
                initSizeY = (initSizeY - 48.0f) * fVar14 + 48.0f;
                f32 fVar3 = field_0x570[i] + fVar14 * (initScaleX - field_0x570[i]);
                f32 fVar4 = field_0x570[i] + fVar14 * (initScaleY - field_0x570[i]);
                f32 fVar5 = field_0x550[i] + fVar14 * (pos.x - field_0x550[i]);
                f32 fVar6 = field_0x560[i] + fVar14 * (pos.y - field_0x560[i]);

                for (int j = 0; j < field_0x6b6[i]; j++) {
                    if (mpSelectItemTex[i][j] != NULL) {
                        mpSelectItemTex[i][j]->setAlpha(mAlphaRate * 255.0f);
                        f32 f3 = field_0x580[i] * initSizeX * fVar3;
                        f32 f4 = field_0x590[i] * initSizeY * fVar4;
                        mpSelectItemTex[i][j]->draw(fVar5 + (initSizeX - f3) * 0.5f,
                                                    fVar6 + (initSizeY - f4) * 0.5f, f3, f4, 0, 0,
                                                    0);
                    }
                }
                field_0x6a4[i]++;
            } else {
                setSelectItemForce(i);
            }
        }
    }
}

void dMenu_Ring_c::setSelectItemForce(int i_idx) {
    if (field_0x6a4[i_idx] != 0) {
        for (int i = 0; i < MAX_SELECT_ITEM; i++) {
            dComIfGs_setMixItemIndex(i, field_0x6e8[i]);
            dComIfGs_setSelectItemIndex(i, field_0x6e4[i]);
            mpPadItems->setItem(ZeldaItemScreen::BUTTON_e + i, dComIfGs_getItem(dComIfGs_getSelectItemIndex(i), true));
        }
        mpPadItems->updateFrames();
        field_0x6a4[i_idx] = 0;
    }
}

u8 dMenu_Ring_c::getCursorPos(u8 i_slotNo) {
    for (s32 i = 0; i < mItemsTotal; i++) {
        if (i_slotNo == dComIfGs_getLineUpItem(i)) {
            return i;
        }
    }
    return 0xff;
}

/** @details
 * Returns current ammo depending on the current item slot the cursor is on
 * This can be:
 *  - Ammo of any bomb type
 *  - Number of bee larvae in a bottle
 *  - Bow ammo
 *  - Slingshot ammo
*/
u8 dMenu_Ring_c::getItemNum(u8 i_slotNo, u8 i_mixSlotNo) {
    u8 item = g_dComIfG_gameInfo.info.getPlayer().getItem().getMixItem(i_slotNo, i_mixSlotNo);
    u8 ret = 0;

    switch (item) {
    case dItemNo_BOMB_BAG_LV1_e:
        ret = 0;
        break;
    case dItemNo_NORMAL_BOMB_e:
    case dItemNo_WATER_BOMB_e:
    case dItemNo_POKE_BOMB_e:
        ret = dComIfGs_getBombNum(i_slotNo - 0xF);
        break;

    case dItemNo_BEE_CHILD_e:
        ret = dComIfGs_getBottleNum(i_slotNo - 0xB);
        break;
    case dItemNo_BOW_e:
    case dItemNo_LIGHT_ARROW_e:
    case dItemNo_HAWK_ARROW_e:
    case dItemNo_ARROW_LV1_e:
    case dItemNo_ARROW_LV2_e:
    case dItemNo_ARROW_LV3_e:
        ret = dComIfGs_getArrowNum();
        break;
    case dItemNo_BOMB_ARROW_e:
        // HD: as many as there are both of
        ret = dComIfGs_getBombNum(i_slotNo - 0xF);
        if (dComIfGs_getArrowNum() < ret) {
            ret = dComIfGs_getArrowNum();
        }
        break;
    case dItemNo_PACHINKO_e:
        ret = dComIfGs_getPachinkoNum();
        break;
    }
    return ret;
}

/** @details
 * Returns maximum capacity obtained depending on the currently selected item slot
 * This can be:
 *  - Capacity of any bomb type
 *  - Capacity of bee larvae in a bottle
 *  - Bow capacity
 *  - Slingshot capacity
*/
u8 dMenu_Ring_c::getItemMaxNum(u8 i_slotNo, u8 i_mixSlotNo) {
    u8 item = g_dComIfG_gameInfo.info.getPlayer().getItem().getMixItem(i_slotNo, i_mixSlotNo);
    u8 ret = 0;

    switch (item) {
    case dItemNo_BOMB_BAG_LV1_e:
        ret = 1;
        break;
    case dItemNo_NORMAL_BOMB_e:
    case dItemNo_WATER_BOMB_e:
    case dItemNo_POKE_BOMB_e:
        ret = dComIfGs_getBombMax(item);
        break;

    case dItemNo_BEE_CHILD_e:
        ret = dComIfGs_getBottleMax();
        break;
    case dItemNo_BOW_e:
    case dItemNo_LIGHT_ARROW_e:
    case dItemNo_HAWK_ARROW_e:
    case dItemNo_ARROW_LV1_e:
    case dItemNo_ARROW_LV2_e:
    case dItemNo_ARROW_LV3_e:
        ret = dComIfGs_getArrowMax();
        break;
    case dItemNo_BOMB_ARROW_e:
        ret = dComIfGs_getBombMax(g_dComIfG_gameInfo.info.getPlayer().getItem().getMixItem(i_slotNo, dItemNo_NONE_e));
        if (dComIfGs_getArrowMax() > ret) {
            ret = dComIfGs_getArrowMax();
        }
        break;
    case dItemNo_PACHINKO_e:
        ret = dComIfGs_getPachinkoMax();
        break;
    }
    return ret;
}

// the first button with i_partner gets i_mixed
static bool setMixItemWith(u8* o_mixItem, const u8* i_selectItem, u8 i_partner, u8 i_mixed) {
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        if (i_selectItem[i] == i_partner) {
            o_mixItem[i] = i_mixed;
            return true;
        }
    }
    return false;
}

bool dMenu_Ring_c::checkExplainForce() {
    u8 selectItem[MAX_SELECT_ITEM];
    u8 mixItem[MAX_SELECT_ITEM];

    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        selectItem[i] = dComIfGs_getItem(dComIfGs_getSelectItemIndex(i), false);
        mixItem[i] = dItemNo_NONE_e;
    }
    u8 item = dComIfGs_getItem(mItemSlots[mCurrentSlot], true);

    switch (item) {
    case dItemNo_BOW_e:
        for (int i = 0; i < MAX_SELECT_ITEM; i++) {
            switch (selectItem[i]) {
            case dItemNo_NORMAL_BOMB_e:
            case dItemNo_WATER_BOMB_e:
            case dItemNo_POKE_BOMB_e:
                mixItem[i] = dItemNo_BOMB_ARROW_e;
                break;
            case dItemNo_HAWK_EYE_e:
                mixItem[i] = dItemNo_HAWK_ARROW_e;
                break;
            }
        }
        break;
    case dItemNo_NORMAL_BOMB_e:
    case dItemNo_WATER_BOMB_e:
    case dItemNo_POKE_BOMB_e:
        setMixItemWith(mixItem, selectItem, dItemNo_BOW_e, dItemNo_BOMB_ARROW_e);
        break;
    case dItemNo_HAWK_EYE_e:
        setMixItemWith(mixItem, selectItem, dItemNo_BOW_e, dItemNo_HAWK_ARROW_e);
        break;
    case dItemNo_BEE_CHILD_e:
        setMixItemWith(mixItem, selectItem, dItemNo_FISHING_ROD_1_e, dItemNo_BEE_ROD_e);
        break;
    case dItemNo_WORM_e:
        setMixItemWith(mixItem, selectItem, dItemNo_FISHING_ROD_1_e, dItemNo_WORM_ROD_e);
        break;
    case dItemNo_ZORAS_JEWEL_e:
        setMixItemWith(mixItem, selectItem, dItemNo_FISHING_ROD_1_e, dItemNo_JEWEL_ROD_e);
        break;
    case dItemNo_FISHING_ROD_1_e:
        if (!setMixItemWith(mixItem, selectItem, dItemNo_BEE_CHILD_e, dItemNo_BEE_ROD_e) &&
            !setMixItemWith(mixItem, selectItem, dItemNo_ZORAS_JEWEL_e, dItemNo_JEWEL_ROD_e))
        {
            setMixItemWith(mixItem, selectItem, dItemNo_WORM_e, dItemNo_WORM_ROD_e);
        }
        break;
    }

    // only if exactly one button fits
    int button = -1;
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        if (mixItem[i] != dItemNo_NONE_e) {
            if (button >= 0) {
                button = -1;
                break;
            }
            button = i;
        }
    }
    if (button >= 0 && dComIfGs_getMixItemIndex(button) != dItemNo_NONE_e) {
        button = -1;
    }
    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        field_0x6f7[i] = i == button ? mixItem[i] : (u8)dItemNo_NONE_e;
    }
    return 0;
}

bool dMenu_Ring_c::checkCombineBomb(int param_0) {
    return false;
}

void dMenu_Ring_c::setCombineBomb(int param_0) {
    /* empty function */
}

void dMenu_Ring_c::drawNumber(int i_itemNum, int i_itemMaxNum, f32 i_posX, f32 i_posY) {
    if (i_itemNum > 100) {
        i_itemNum = 100;
    }

    JUtility::TColor colorBlack;
    JUtility::TColor colorWhite;

    if (i_itemNum == i_itemMaxNum) {
        // Full ammo: Golden digits
        colorBlack.set(30, 30, 30, 0);
        colorWhite.set(255, 200, 50, 255);
    } else if (i_itemNum == 0) {
        // Empty ammo: Gray digits
        colorBlack.set(30, 30, 30, 0);
        colorWhite.set(180, 180, 180, 255);
    } else {
        // White digits
        colorBlack.set(0, 0, 0, 0);
        colorWhite.set(255, 255, 255, 255);
    }
    for (int i = 0; i < 3; i++) {
        mpItemNumTex[i]->setBlackWhite(colorBlack, colorWhite);
    }
    if (i_itemNum < 100) {
        // If player has less than 100 arrows, only display 
        // the first two digits and hide the last one
        ResTIMG* texture = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
            'TIMG', dMeter2Info_getNumberTextureName(i_itemNum / 10));
        mpItemNumTex[0]->changeTexture(texture, 0);
        texture = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
            'TIMG', dMeter2Info_getNumberTextureName(i_itemNum % 10));
        mpItemNumTex[1]->changeTexture(texture, 0);
        mpItemNumTex[2]->hide(); // This function hides the last digit
    } else {
        // Player has 100 arrows, display all three digits
        ResTIMG* texture = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
            'TIMG', dMeter2Info_getNumberTextureName(i_itemNum / 100));
        mpItemNumTex[0]->changeTexture(texture, 0);
        i_itemNum = (u8)(i_itemNum % 100);
        texture = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
            'TIMG', dMeter2Info_getNumberTextureName(i_itemNum / 10));
        mpItemNumTex[1]->changeTexture(texture, 0);
        texture = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
            'TIMG', dMeter2Info_getNumberTextureName(i_itemNum % 10));
        mpItemNumTex[2]->changeTexture(texture, 0);
        mpItemNumTex[2]->show(); // This function shows the last digit
    }

    // Gray out the item digits in the item wheel if player is wolf
    u8 itemIconAlpha =
        mPlayerIsWolf != 0 ? g_ringHIO.mItemIconAlpha_Wolf : g_ringHIO.mItemIconAlpha;

    for (int i = 0; i < 3; i++) {
        mpItemNumTex[i]->setAlpha(itemIconAlpha * mAlphaRate);

        // Even though the statement iterates through all digits, 
        // the last digit wouldn't be visible to the player with  
        // less than 100 arrows because the hide() function was used 
        mpItemNumTex[i]->draw(i_posX + i * 16.0f, i_posY - 16.0f, 16.0f, 16.0f, 0, 0, 0);
    }
}


void dMenu_Ring_c::setDoStatus(u8 i_doStatus) {
    if (i_doStatus == 0 && mDoStatus == 0x24) {
        if (field_0x6be > 0) {
            field_0x6be--;
            if (field_0x6be == 0) {
                mDoStatus = 0;
            }
        } else {
            field_0x6be = 10;
        }
    } else {
        mDoStatus = i_doStatus;
        field_0x6be = 0;
    }
    dComIfGp_setDoStatusForce(mDoStatus, 0);
}

bool dMenu_Ring_c::isMixItemOn() {
    if (!mPlayerIsWolf && dComIfGs_getItem(mItemSlots[mCurrentSlot], false) != dItemNo_NONE_e) {
        u8 item = dComIfGs_getItem(mItemSlots[mCurrentSlot], false);
        switch (item) {
        case dItemNo_HAWK_EYE_e:
        case dItemNo_NORMAL_BOMB_e:
        case dItemNo_WATER_BOMB_e:
        case dItemNo_POKE_BOMB_e:
            for (int i = 0; i < MAX_SELECT_ITEM; i++) {
                if ((dComIfGs_getSelectItemIndex(i) == SLOT_4 && dComIfGs_getMixItemIndex(i) == dItemNo_NONE_e) ||
                    dComIfGs_getMixItemIndex(i) == SLOT_4)
                {
                    return true;
                }
            }
            break;
        }
    }
    return false;
}

bool dMenu_Ring_c::isMixItemOff() {
    if (!mPlayerIsWolf && dComIfGs_getItem(mItemSlots[mCurrentSlot], false) != dItemNo_NONE_e) {
        for (int i = 0; i < MAX_SELECT_ITEM; i++) {
            if (dComIfGs_getMixItemIndex(i) == SLOT_4 && dComIfGs_getSelectItemIndex(i) == mItemSlots[mCurrentSlot]) {
                return true;
            }
        }
    }
    return false;
}

void dMenu_Ring_c::setMixMessage() {
    if (mpTextParent[4] != NULL) {
        if (isMixItemOff()) {
            for (int i = 0; i < 5; i++) {
                mpComboOffString[i]->hide();
                mpBowArrowComboString[i]->show();
            }
            if (!mpTextParent[4]->isVisible()) {
                mPikariFlashingSpeed = 18.0f - g_ringHIO.mPikariAnimSpeed;
                Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_COMBINE_ICON, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
            }
            mpTextParent[4]->show();
        } else if (isMixItemOn()) {
            for (int i = 0; i < 5; i++) {
                mpComboOffString[i]->show();
                mpBowArrowComboString[i]->hide();
            }
            if (!mpTextParent[4]->isVisible()) {
                mPikariFlashingSpeed = 18.0f - g_ringHIO.mPikariAnimSpeed;
                Z2GetAudioMgr()->seStart(Z2SE_SY_ITEM_COMBINE_ICON, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
            }
            mpTextParent[4]->show();
        } else {
            mpTextParent[4]->hide();
            mPikariFlashingSpeed = 0.0f;
        }
    }
}

void dMenu_Ring_c::textScaleHIO() {
    for (int i = 0; i < 10; i++) {
        if (mpTextParent[i] != NULL && i != 2) {
            if (mRingGuidePosX[i] != g_ringHIO.mGuidePosX[i] ||
                mRingGuidePosY[i] != g_ringHIO.mGuidePosY[i])
            {
                mRingGuidePosX[i] = g_ringHIO.mGuidePosX[i];
                mRingGuidePosY[i] = g_ringHIO.mGuidePosY[i];
                if (i == 8) {
                    mpTextParent[i]->paneTrans(mRingGuidePosX[i] + field_0x5ac[0], mRingGuidePosY[i]);
                } else if (i == 9) {
                    mpTextParent[i]->paneTrans(mRingGuidePosX[i] + field_0x5ac[1], mRingGuidePosY[i]);
                } else {
                    mpTextParent[i]->paneTrans(mRingGuidePosX[i], mRingGuidePosY[i]);
                }
                if (mpTextParent[2] != NULL && i == 1) {
                    mpTextParent[2]->paneTrans(mRingGuidePosX[i], mRingGuidePosY[i]);
                }
            }
            if (mRingGuideScale[i] != g_ringHIO.mGuideScale[i]) {
                mRingGuideScale[i] = g_ringHIO.mGuideScale[i];
                if (i == 8 || i == 9) {
                    if (field_0x6ff == i - 8) {
                        setButtonScale(i - 8, g_ringHIO.mSelectButtonScale);
                    } else {
                        setButtonScale(i - 8, g_ringHIO.mUnselectButtonScale);
                    }
                } else if (i == 5 || i == 7) {
                    mpTextParent[i]->scale(mRingGuideScale[i], mRingGuideScale[i]);
                }
                if (mpTextParent[2] != NULL && i == 1) {
                    mpTextParent[2]->scale(mRingGuideScale[i], mRingGuideScale[i]);
                }
            }
        }
    }
}

void dMenu_Ring_c::textCentering() {
    textScaleHIO();
    f32 centerX = g_ringHIO.mItemRingPosX + 304.0f;
    CPaneMgr paneMgr;
    Mtx mtx;

    Vec left = mpTextParent[0]->getGlobalVtx(mpTextParent[0]->getPanePtr(), &mtx, 0, true, 0);
    Vec right = mpTextParent[0]->getGlobalVtx(mpTextParent[0]->getPanePtr(), &mtx, 3, true, 0);
    Vec text = paneMgr.getGlobalVtx(mpScreen->search(MULTI_CHAR('juj_text')), &mtx, 0, true, 0);
    f32 textRight = text.x + field_0x5b4[0] * mpTextParent[5]->getPanePtr()->getScaleX() * mpTextParent[8]->getPanePtr()->getScaleX();
    f32 minX = left.x >= text.x ? text.x : left.x;
    f32 maxX = right.x >= textRight ? right.x : textRight;
    field_0x5ac[0] = (centerX - (minX + maxX) * 0.5f) * mDoGph_gInf_c::getInvScale();
    mpTextParent[8]->paneTrans(mRingGuidePosX[8] + field_0x5ac[0], mRingGuidePosY[8]);

    left = mpTextParent[6]->getGlobalVtx(mpTextParent[6]->getPanePtr(), &mtx, 0, true, 0);
    right = mpTextParent[6]->getGlobalVtx(mpTextParent[6]->getPanePtr(), &mtx, 3, true, 0);
    text = mpTextParent[7]->getGlobalVtx(mpTextParent[7]->getPanePtr(), &mtx, 0, true, 0);
    textRight = text.x + field_0x5b4[1] * mpTextParent[7]->getPanePtr()->getScaleX() * mpTextParent[9]->getPanePtr()->getScaleX();
    minX = left.x >= text.x ? text.x : left.x;
    maxX = right.x >= textRight ? right.x : textRight;
    field_0x5ac[1] = (centerX - (minX + maxX) * 0.5f) * mDoGph_gInf_c::getInvScale();
    mpTextParent[9]->paneTrans(mRingGuidePosX[9] + field_0x5ac[1], mRingGuidePosY[9]);
}

f32 dMenu_Ring_c::clacEllipseFunction(f32 param_0, f32 param_1, f32 param_2) {
    return -JMAFastSqrt(param_2 * param_2 * (1.0f - (param_0 * param_0) / (param_1 * param_1)));
}

f32 dMenu_Ring_c::calcDistance(f32 param_0, f32 param_1, f32 param_2, f32 param_3) {
    return JMAFastSqrt((param_2 - param_0) * (param_2 - param_0) +
                       (param_3 - param_1) * (param_3 - param_1));
}

void dMenu_Ring_c::clacEllipsePlotAverage(int param_0, f32 param_1, f32 param_2) {
    f32 ring_radius_h = mRingRadiusH;
    f32 ring_radius_v = mRingRadiusV;
    f32 fVar8 = 0.0f;
    f32 temp2;
    f32 fVar3;

    // HD: on the stack
    f32 ptr[4000];
    f32 ptr_00[4000];
    f32 ptr_01[4000];

    f32 fVar9 = 0.0f;
    for (int i = 0; i <= 1000; i++) {
        ptr[i] = fVar8;
        ptr_00[i] = clacEllipseFunction(fVar8, ring_radius_h, ring_radius_v);
        fVar8 += ring_radius_h / 1000.0f;
        ptr[i + 2000] = -ptr[i];
        ptr_00[i + 2000] = -ptr_00[i];
        if (i > 0) {
            ptr_01[i - 1] = calcDistance(ptr[i - 1], ptr_00[i - 1], ptr[i], ptr_00[i]);
            ptr_01[2000 - i] = ptr_01[i - 1];
            ptr_01[i + 1999] = ptr_01[i - 1];
            ptr_01[4000 - i] = ptr_01[i - 1];
            fVar9 = fVar9 + ptr_01[2000 - i] + ptr_01[i + 1999] + ptr_01[4000 - i] + ptr_01[i - 1];

            if (i < 1000) {
                ptr[2000 - i] = ptr[i];
                ptr_00[2000 - i] = -ptr_00[i];
                ptr[4000 - i] = -ptr[i];
                ptr_00[4000 - i] = ptr_00[i];
            }
        }
    }

    fVar8 = fVar9 / param_0;
    fVar3 = 0.0f;
    temp2 = 0.0f;
    s32 j = 0;
    mItemSlotPosX[0] = ptr[0] + param_1;
    mItemSlotPosY[0] = ptr_00[0] + param_2;

    for (int i = 0; i < 4000; i++) {
        ring_radius_v = ptr_01[i];
        fVar3 += ring_radius_v;
        if (fVar8 >= temp2 && fVar8 < fVar3) {
            j++;
            if (fVar8 - temp2 <= fVar3 - fVar8) {
                fVar3 = ptr_01[i];
                mItemSlotPosX[j] = param_1 + ptr[i - 1];
                mItemSlotPosY[j] = param_2 + ptr_00[i - 1];
            } else {
                fVar3 = 0.0f;
                mItemSlotPosX[j] = param_1 + ptr[i];
                mItemSlotPosY[j] = param_2 + ptr_00[i];
            }
        }
        ring_radius_h = fVar8;
        temp2 = fVar3;
        if (j >= param_0 - 1)
            break;
    }
}

void dMenu_Ring_c::setCursorToSlot() {
    mpDrawCursor->setPos(mItemSlotPosX[mCurrentSlot], mItemSlotPosY[mCurrentSlot]);
    u8 item = dComIfGs_getItem(mItemSlots[mCurrentSlot], false);
    if (item != dItemNo_NONE_e) {
        mpDrawCursor->setParam(mItemSlotParam1[mCurrentSlot], mItemSlotParam2[mCurrentSlot], 0.1f, 0.6f, 0.5f);
    } else {
        mpDrawCursor->setParam(1.0f, 1.0f, 0.1f, 0.6f, 0.5f);
    }
    field_0x69e = field_0x66e[mCurrentSlot];
    Z2GetAudioMgr()->seStart(Z2SE_ITEM_RING_ROLL, NULL, 1, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
}

// HD: touching the ring itself
bool dMenu_Ring_c::dpdMove() {
    if (!dComIfGs_getOptPointer()) {
        return false;
    }
    if (func_02BDE9B0() && l_csr->m_action.get()->checkHold()) {
        if (!l_bloObj->isLinked()) {
            dCsr_mng_c::entryObj(l_bloObj);
        }
        const dInputStick_c& stick = l_csr->m_action.get()->getStick();
        f32 x = stick.x;
        f32 y = stick.y;
        mDoGph_touchToScreen(&x, &y);
        u8 nearest = 0;
        f32 minDist = 1000000.0f;
        for (int i = 0; i < mItemsTotal; i++) {
            f32 dx = x - mItemSlotPosX[i];
            f32 dy = y - mItemSlotPosY[i];
            f32 dist = dx * dx + dy * dy;
            if (dist < minDist) {
                nearest = i;
                minDist = dist;
            }
        }
        if (minDist < 3600.0f) {
            field_0x6f2 = nearest;
            if (field_0x6f3 != nearest && mCurrentSlot != nearest) {
                field_0x6d9 = mCurrentSlot;
                field_0x6f3 = nearest;
                mCurrentSlot = nearest;
                dMeter2Info_set2DVibrationT();
                setCursorToSlot();
                mpPadItems->selectPane(mCurrentSlot);
            }
        } else {
            field_0x6f3 = 0xff;
        }
        l_bloObj->calc();
    }
    return field_0x6f3 != 0xff;
}

u8 dMenu_Ring_c::openExplain(u8 param_0) {
    if (field_0x6ff == 0xff && field_0x700 == 0xff && param_0 != 0xff) {
        u8 itemNum = getItemNum(mItemSlots[mCurrentSlot], dItemNo_NONE_e);
        u8 itemMaxNum = getItemMaxNum(mItemSlots[mCurrentSlot], dItemNo_NONE_e);
        return mpItemExplain->openExplain(mItemSlots[mCurrentSlot], itemNum, itemMaxNum, false);
    }
    return 0;
}
