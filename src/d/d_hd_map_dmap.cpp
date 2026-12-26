#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_map.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "d/actor/d_a_npc.h"
#include "d/actor/d_a_player.h"
#include "d/d_com_inf_game.h"
#include "d/d_item.h"
#include "d/d_input_action.h"
#include "d/d_lib.h"
#include "d/d_menu_dmap_map.h"
#include "d/d_menu_item_explain.h"
#include "d/d_meter2_info.h"
#include "d/d_msg_object.h"
#include "d/d_msg_string.h"
#include "d/d_pane_class.h"
#include "d/d_pane_class_alpha.h"
#include "f_op/f_op_msg_mng.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_dvd_thread.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_graphic.h"
#include <cmath>
#include <cstdio>
#include <cstring>

// HD: this file is new. It is the map of a dungeon on the GamePad while the game is played.

// from the coordinates of the screens (808 x 448) to pixels of the GamePad
static const f32 PAD_SCALE_X = 854.0f / 808.0f;
static const f32 PAD_SCALE_Y = 480.0f / 448.0f;

static dCsr_mng_c::bloObj_c* l_touchObj[2];  // the floors, the items and buttons

dGamepad_Dmap_c* dGamepad_Dmap_c::myclass;

static const s8 FLOOR_NONE = -99;

// HD: how many souls of a stage are found
void dHd_getStagePoeCount(const char* i_stage, int* o_found, int* o_all);

static u8 getKeyPieceNum() {
    u8 num = 0;
    if (checkItemGet(dItemNo_L2_KEY_PIECES1_e, 1)) {
        num = 1;
    }
    if (checkItemGet(dItemNo_L2_KEY_PIECES2_e, 1)) {
        num++;
    }
    if (checkItemGet(dItemNo_L2_KEY_PIECES3_e, 1)) {
        num++;
    }
    return num;
}

static ResTIMG* getNumberTexture(int i_num) {
    return (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', dMeter2Info_getNumberTextureName(i_num));
}

static void setVisible(J2DPane* i_pane, bool i_isVisible) {
    if (i_pane != NULL) {
        if (i_isVisible) {
            i_pane->show();
        } else {
            i_pane->hide();
        }
    }
}

// whether two stages are on one map: the same one, or both of one dungeon (the boss has its own)
static bool isSameMap(const char* i_stage0, const char* i_stage1) {
    if (i_stage0[0] == 'D' && i_stage0[1] == '_' && i_stage0[2] == 'M' && i_stage0[3] == 'N') {
        return !strncmp(i_stage0, i_stage1, 6) && (i_stage0[6] == '\0' || i_stage0[6] >= 'A') &&
               (i_stage1[6] == '\0' || i_stage1[6] >= 'A');
    }
    return strcmp(i_stage0, i_stage1) == 0;
}

// where the player is on the map
static Vec getPlayerPos() {
    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    int room_no = player != NULL ? player->current.roomNo : dComIfGp_getStartStageRoomNo();
    Vec pos = player != NULL ? player->current.pos : cXyz::Zero;
    if ((u32)room_no < 0x40) {
        dMapInfo_n::correctionOriginPos(room_no, &pos);
    }
    return pos;
}

dGamepad_DmapBg_c::dGamepad_DmapBg_c(JKRExpHeap* i_heap, STControl* i_stick, dCsr_mng_c::csr_c* i_csr) {
    setIconSizeRate(1920.0f / 854.0f);
    mpHeap = i_heap;
    mpStick = i_stick;
    mpCsr = i_csr;
    mTransX = 0.0f;
    mTransY = 0.0f;
    mIconScale = 1.0f;
    mTouchX = 0.0f;
    mTouchY = 0.0f;
    mTouchMap = 0xff;
    mTouchFloor = FLOOR_NONE;
    mPlayerFloor = FLOOR_NONE;
    mTouchItem = 0xff;
    mTouchZoom = 0xff;
    field_0xd89 = 1;
    mpString = new dMsgString_c();
    mpTalkHeap = JKRCreateExpHeap(0xc8000, mpHeap, false);
    mpItemExplain = NULL;
    OS_REPORT("remain ===> %d\n", mpHeap->getTotalFreeSize());
    baseScreenInit();
    mapScreenInit();
    mpArchiveMount = NULL;
    mpArchive = NULL;
    mpBackPicture = NULL;
    mBackAlpha = 0.0f;
    memset(&mSpec, 0, sizeof(mSpec));
    mIsExplain = false;
}

void dGamepad_DmapBg_c::baseScreenInit() {
    mpBaseScreen = new J2DScreen();
    mpBaseScreen->setPriority("zelda_dungeon_map_base_revo.blo", 0x20000, dComIfGp_getPadDmapResArchive());
    dPaneClass_showNullPane(mpBaseScreen);
    mpFloorScreen = new J2DScreen();
    mpFloorScreen->setPriority("zelda_dungeon_map_floor_parts_revo.blo", 0x20000,
                               dComIfGp_getPadDmapResArchive());
    dPaneClass_showNullPane(mpFloorScreen);

    l_touchObj[0] = new dCsr_mng_c::bloObj_c();
    l_touchObj[0]->create(mpBaseScreen, 2, 0, 0);
    dCsr_mng_c::entryObj(l_touchObj[0]);
    l_touchObj[1] = new dCsr_mng_c::bloObj_c();
    l_touchObj[1]->create(mpFloorScreen, 2, 0, 0);
    dCsr_mng_c::entryObj(l_touchObj[1]);

    J2DTextBox* title;
    if (dComIfGp_getLanguage() != 0) {
        title = static_cast<J2DTextBox*>(mpBaseScreen->search(MULTI_CHAR('f_t_00')));
        mpBaseScreen->search(MULTI_CHAR('t_t00'))->hide();
    } else {
        title = static_cast<J2DTextBox*>(mpBaseScreen->search(MULTI_CHAR('t_t00')));
        mpBaseScreen->search(MULTI_CHAR('f_t_00'))->hide();
    }
    title->setFont(mDoExt_getSubFont());
    title->setString(0x20, "");
    u16 title_no = dStage_stagInfo_GetStageTitleNo(dComIfGp_getStage()->getStagInfo());
    if (title_no != 0) {
        mpString->getString(title_no, title, NULL, NULL, NULL, 0);
    }
}

void dGamepad_DmapBg_c::mapScreenInit() {
    mpMapScreen = new J2DScreen();
    mpMapScreen->setPriority("zelda_dungeon_map_map.blo", 0x20000, dComIfGp_getPadDmapResArchive());
    mpMapScreen->search(MULTI_CHAR('center_n'))->hide();
    mpMapScreen->search(MULTI_CHAR('map_ai_n'))->setBasePosition(J2DBasePosition_0);
    mpMapScreen->search(MULTI_CHAR('center_n'))->setBasePosition(J2DBasePosition_4);

    OSInitFastCast();
    {
        CPaneMgr mgr;
        Mtx mtx;
        Vec pos = mgr.getGlobalVtx(mpMapScreen->search(MULTI_CHAR('map_icon')), &mtx, 0, true, 0);
        mIconPosX = pos.x;
        mIconPosY = pos.y;
    }

    mpMapPane = static_cast<J2DPicture*>(mpMapScreen->search(MULTI_CHAR('map_aria')));
    mpMapPane->setCornerColor(JUtility::TColor(0xff, 0xff, 0xff, 0xff));
    mpMapPane->setWhite(JUtility::TColor(0xff, 0xff, 0xff, 0xff));
    mpMapPicture = new J2DPicture();

    // the map is drawn in the real size of the screen
    CPaneMgr mgr;
    Mtx mtx;
    Vec min = mgr.getGlobalVtx(mpMapPane, &mtx, 0, true, 0);
    Vec max = mgr.getGlobalVtx(mpMapPane, &mtx, 3, true, 0);
    mMapWidth = max.x - min.x;
    mMapHeight = max.y - min.y;
    mMapWidth = (f32)floor(mMapWidth * PAD_SCALE_X) * (1.0f / PAD_SCALE_X);
    mMapHeight = (f32)floor(mMapHeight * PAD_SCALE_Y) * (1.0f / PAD_SCALE_Y);

    J2DPicture* icon = static_cast<J2DPicture*>(mpMapScreen->search(MULTI_CHAR('map_icon')));
    icon->setBasePosition(J2DBasePosition_4);
    icon->setCornerColor(JUtility::TColor(0xff, 0xff, 0xff, 0xff));
    icon->setAlpha(0);

    initiate(dComIfGp_getPadDmapResArchive());

    mpMapScreen->search(MULTI_CHAR('poecnt_n'))->hide();
    static_cast<J2DTextBox*>(mpMapScreen->search(MULTI_CHAR('poecnt_t')))->setFont(mDoExt_getSubFont());

    mpMapSpace = new CPaneMgr(mpMapScreen, MULTI_CHAR('mapspace'), 0, NULL);
    mpMapSpace->paneTrans(0.0f, 0.0f);
}

void dGamepad_DmapBg_c::setFloorMessage() {
    J2DTextBox* text_1[8];
    J2DTextBox* text_2[8];
    J2DTextBox* text_3[8];
    s16 msg_no[13] = {
        0,      0,      0x03DB, 0x03DA, 0x036B, 0x036C, 0x036D,
        0x036E, 0x036F, 0x03DC, 0x03DD, 0x03D9, 0x03D8,
    };

#define FLOOR_TEXT_INIT(I, TEXT_1, TEXT_2, TEXT_3, HIDE_1, HIDE_2, HIDE_3)                                   \
    text_1[I] = static_cast<J2DTextBox*>(mpFloorScreen->search(MULTI_CHAR(TEXT_1)));                         \
    text_2[I] = static_cast<J2DTextBox*>(mpFloorScreen->search(MULTI_CHAR(TEXT_2)));                         \
    text_3[I] = static_cast<J2DTextBox*>(mpFloorScreen->search(MULTI_CHAR(TEXT_3)));                         \
    mpFloorScreen->search(MULTI_CHAR(HIDE_1))->hide();                                                       \
    mpFloorScreen->search(MULTI_CHAR(HIDE_2))->hide();                                                       \
    mpFloorScreen->search(MULTI_CHAR(HIDE_3))->hide();                                                       \
    text_1[I]->setFont(mDoExt_getSubFont());                                                                 \
    text_2[I]->setFont(mDoExt_getSubFont());                                                                 \
    text_3[I]->setFont(mDoExt_getSubFont());

    // the lowest floor is number 7
    FLOOR_TEXT_INIT(0, 'ffoor7_1', 'ffoor7_2', 'ffoor7_3', 'floor7_1', 'floor7_2', 'floor7_3')
    FLOOR_TEXT_INIT(1, 'ffoor0_1', 'ffoor0_2', 'ffoor0_3', 'floor0_1', 'floor0_2', 'floor0_3')
    FLOOR_TEXT_INIT(2, 'ffoor1_1', 'ffoor1_2', 'ffoor1_3', 'floor1_1', 'floor1_2', 'floor1_3')
    FLOOR_TEXT_INIT(3, 'ffoor2_1', 'ffoor2_2', 'ffoor2_3', 'floor2_1', 'floor2_2', 'floor2_3')
    FLOOR_TEXT_INIT(4, 'ffoor3_1', 'ffoor3_2', 'ffoor3_3', 'floor3_1', 'floor3_2', 'floor3_3')
    FLOOR_TEXT_INIT(5, 'ffoor4_1', 'ffoor4_2', 'ffoor4_3', 'floor4_1', 'floor4_2', 'floor4_3')
    FLOOR_TEXT_INIT(6, 'ffoor5_1', 'ffoor5_2', 'ffoor5_3', 'floor5_1', 'floor5_2', 'floor5_3')
    FLOOR_TEXT_INIT(7, 'ffoor6_1', 'ffoor6_2', 'ffoor6_3', 'floor6_1', 'floor6_2', 'floor6_3')
#undef FLOOR_TEXT_INIT

    OS_REPORT("floor ===> %d, %d\n", dGamepad_Dmap_c::myclass->getFloorAll(), dGamepad_Dmap_c::myclass->mBottomFloor);

    char buf[0x80];
    for (int i = 0; i < 8; i++) {
        u32 msg_index = dGamepad_Dmap_c::myclass->mBottomFloor + 5 + i;
        if (i < dGamepad_Dmap_c::myclass->getFloorAll() && msg_index < 13) {
            dMeter2Info_getString(msg_no[msg_index], buf, NULL);
            text_1[i]->setString(16, buf);
            text_2[i]->setString(16, buf);
            text_3[i]->setString(16, buf);
        } else {
            text_1[i]->setString(16, "");
            text_2[i]->setString(16, "");
            text_3[i]->setString(16, "");
        }
    }
}

bool dGamepad_DmapBg_c::dpdMove(s8 i_floorAll, s8 i_bottomFloor, s8 i_playerFloor, const u8* i_items,
                                u8 i_state) {
    static const u64 floor_tag[8] = {
        MULTI_CHAR('N_floor7'), MULTI_CHAR('N_floor0'), MULTI_CHAR('N_floor1'), MULTI_CHAR('N_floor2'),
        MULTI_CHAR('N_floor3'), MULTI_CHAR('N_floor4'), MULTI_CHAR('N_floor5'), MULTI_CHAR('N_floor6'),
    };

    bool ret = false;
    mTouchMap = 0xff;
    mTouchFloor = FLOOR_NONE;
    mTouchItem = 0xff;
    mTouchZoom = 0xff;

    if (!dComIfGs_getOptPointer() || mpItemExplain != NULL) {
        return false;
    }
    if (mIsTouchLock) {
        if (mpCsr->m_action.get()->checkHold()) {
            return false;
        }
        mIsTouchLock = false;
    }

    dInputStick_c pos = mpCsr->m_action.get()->getStick();
    mDoGph_touchToScreen(&pos.x, &pos.y);

    J2DPane* center = mpMapScreen->search(MULTI_CHAR('center_n'));
    CPaneMgr mgr;
    Mtx mtx;
    Vec min = mgr.getGlobalVtx(center, &mtx, 0, true, 0);
    Vec max = mgr.getGlobalVtx(center, &mtx, 3, true, 0);
    if (mpCsr->m_action.get()->checkHold() && pos.x >= min.x && pos.x <= max.x && pos.y >= min.y &&
        pos.y <= max.y)
    {
        mTouchX = -((min.x + max.x) * 0.5f - pos.x);
        mTouchY = -((min.y + max.y) * 0.5f - pos.y);
        if (!g_mapNotMirrored) {
            mTouchX = -mTouchX;
        }
        mTouchMap = 1;
        return true;
    }
    if (i_state == 2) {
        mTouchMap = 1;
        return true;
    }

    for (int i = 0; i < 2; i++) {
        l_touchObj[i]->m_is_calc = false;
        l_touchObj[i]->calc();
        if (mpCsr->m_pointed_obj == NULL) {
            continue;
        }

        J2DPane* pane = ((dCsr_mng_c::bloObj_c*)mpCsr->m_pointed_obj)->m_pane_handle;
        if (mpCsr->m_action.get()->checkHold()) {
            for (int j = 0; j < 8; j++) {
                if (pane->mInfoTag == floor_tag[j]) {
                    if (i_floorAll - i_bottomFloor >= j) {
                        mTouchFloor = i_bottomFloor + j;
                    }
                    break;
                }
            }
        }
        if (mpCsr->m_action.get()->checkTrig()) {
            if (pane->mInfoTag == MULTI_CHAR('N_key')) {
                if (i_items[2] != 0) {
                    mTouchItem = 2;
                }
            } else if (pane->mInfoTag == MULTI_CHAR('N_con')) {
                if (i_items[1] != 0) {
                    mTouchItem = 1;
                }
            } else if (pane->mInfoTag == MULTI_CHAR('N_map')) {
                if (i_items[0] != 0) {
                    mTouchItem = 0;
                }
            } else if (pane->mInfoTag == MULTI_CHAR('N_zoom_I')) {
                mTouchZoom = 1;
            } else if (pane->mInfoTag == MULTI_CHAR('N_zoom_O')) {
                mTouchZoom = 0;
            }
        }
        if (mTouchItem != 0xff || mTouchFloor != FLOOR_NONE) {
            ret = true;
        }
    }
    return ret;
}

void dGamepad_DmapBg_c::createExplain() {
    if (mpItemExplain == NULL) {
        JKRHeap* heap = mDoExt_setCurrentHeap(mpTalkHeap);
        mpItemExplain = new dMenu_ItemExplain_c(mpTalkHeap, dComIfGp_getPadDmapResArchive(), true);
        mDoExt_setCurrentHeap(heap);
    }
}

void dGamepad_DmapBg_c::mapIconScaleSet(u8 i_isZoom) {
    if (i_isZoom) {
        iconScale(1, 0.0f, 0.0f, 1.0f);
    } else {
        iconScale(1, 1.0f, 1.0f, 0.0f);
    }
}

void dGamepad_DmapBg_c::iconScaleAnmInit(f32 i_start, f32 i_end, u8 i_frame) {
    mScaleAnmStart = i_start;
    mScaleAnmEnd = i_end;
    mScaleAnmFrame = i_frame;
    mScaleAnmTimer = 0;
}

bool dGamepad_DmapBg_c::iconScaleAnm() {
    if (mScaleAnmTimer > mScaleAnmFrame) {
        return true;
    }

    f32 rate = fopMsgM_valueIncrease(mScaleAnmFrame, mScaleAnmTimer, 4);
    if (mScaleAnmStart > mScaleAnmEnd) {
        iconScale(1, rate, 0.05f * rate, 1.0f - rate);
    } else {
        rate = 1.0f - rate;
        iconScale(1, rate, rate, 1.0f - rate);
    }
    mScaleAnmTimer++;
    return mScaleAnmTimer >= mScaleAnmFrame;
}

void dGamepad_DmapBg_c::deleteExplain() {
    if (mpItemExplain != NULL) {
        JKRHeap* heap = mDoExt_setCurrentHeap(mpTalkHeap);
        delete mpItemExplain;
        mpItemExplain = NULL;
        mDoExt_setCurrentHeap(heap);
    }
}

dGamepad_DmapBg_c::~dGamepad_DmapBg_c() {
    dComIfGp_getPadDmapResArchive()->removeResourceAll();
    delete mpString;

    for (int i = 0; i < 2; i++) {
        dCsr_mng_c::releaseObj(l_touchObj[i]);
        delete l_touchObj[i];
        l_touchObj[i] = NULL;
    }

    delete mpBaseScreen;
    mpBaseScreen = NULL;
    delete mpFloorScreen;
    mpFloorScreen = NULL;
    delete mpMapScreen;
    mpMapScreen = NULL;
    delete mpMapSpace;
    mpMapSpace = NULL;
    deleteExplain();

    if (mpArchive != NULL) {
        JKRUnmountArchive(mpArchive);
        mpArchive = NULL;
    }
    if (mpArchiveMount != NULL) {
        JKRUnmountArchive(mpArchiveMount->getArchive());
        mpArchiveMount->destroy();
        mpArchiveMount = NULL;
    }
    if (mpBackPicture != NULL) {
        delete mpBackPicture;
        mpBackPicture = NULL;
    }
    delete mpMapPicture;
    mpMapPicture = NULL;

    if (mpTalkHeap != NULL) {
        if (dMsgObject_getTalkHeap() == mpTalkHeap) {
            dMsgObject_setTalkHeap(NULL);
        }
        mDoExt_destroyExpHeap(mpTalkHeap);
        mpTalkHeap = NULL;
    }
}

s8 dGamepad_Dmap_c::getCurFloorPos() {
    return mCurFloor - mBottomFloor;
}

void dGamepad_Dmap_c::drawFloorScreenBack(J2DScreen* i_screen, f32 i_transX, f32 i_transY,
                                          J2DOrthoGraph* i_graf) {
    for (int i = 0; i < getFloorAll(); i++) {
        if (i == getCurFloorPos() && mFloorTimer[i] == 0.0f) {
            mpSelFloor[i]->hide();
        } else {
            mpSelFloor[i]->show();
        }
    }

    if (mPlayerFloor - mBottomFloor == getCurFloorPos()) {
        mpStayIcon[0]->hide();
    } else {
        mpStayIcon[0]->show();
    }
    if (mBossFloor != -99) {
        if (mBossFloor - mBottomFloor == getCurFloorPos()) {
            mpStayIcon[1]->hide();
        } else {
            mpStayIcon[1]->show();
        }
    }

    i_screen->draw(i_transX, i_transY, i_graf);
}

void dGamepad_Dmap_c::drawFloorScreenTop(J2DScreen* i_screen, f32 i_transX, f32 i_transY,
                                          J2DOrthoGraph* i_graf) {
    for (int i = 0; i < getFloorAll(); i++) {
        if (i == getCurFloorPos() && mFloorTimer[i] == 0.0f) {
            mpSelFloor[i]->show();
        } else {
            mpSelFloor[i]->hide();
        }
    }

    if (mPlayerFloor - mBottomFloor == getCurFloorPos()) {
        mpStayIcon[0]->show();
    } else {
        mpStayIcon[0]->hide();
    }
    if (mBossFloor != -99) {
        if (mBossFloor - mBottomFloor == getCurFloorPos()) {
            mpStayIcon[1]->show();
        } else {
            mpStayIcon[1]->hide();
        }
    }

    i_screen->draw(i_transX, i_transY, i_graf);
}

void dGamepad_DmapBg_c::draw() {
    u32 left, top, width, height;
    J2DOrthoGraph* graf = (J2DOrthoGraph*)dComIfGp_getCurrentGrafPort();
    graf->setup2D();
    GXGetScissor(&left, &top, &width, &height);
    graf->scissor(mTransX, 0.0f, FB_WIDTH, FB_HEIGHT);
    graf->setScissor();

    mpBaseScreen->draw(mTransX, mTransY, graf);
    dGamepad_Dmap_c::myclass->drawFloorScreenBack(mpFloorScreen, mTransX, mTransY, graf);

    f32 scale_x = mDoGph_gInf_c::getWidthF() / FB_WIDTH;
    f32 scale_y = mDoGph_gInf_c::getHeightF() / FB_HEIGHT;
    if (mpBackPicture != NULL) {
        J2DPane* center = mpMapScreen->search(MULTI_CHAR('center_n'));
        CPaneMgr mgr;
        Mtx mtx;
        Vec min = mgr.getGlobalVtx(center, &mtx, 0, true, 0);
        Vec max = mgr.getGlobalVtx(center, &mtx, 3, true, 0);
        graf->scissor((min.x - mDoGph_gInf_c::getMinXF()) / scale_x, min.y / scale_y / scale_y,
                      (max.x - min.x) / scale_x, 2.0f + (max.y - min.y));
        graf->setScissor();

        JUtility::TColor black;
        JUtility::TColor white;
        black.set(mSpec.mBlack[0], mSpec.mBlack[1], mSpec.mBlack[2], 0xff);
        white.set(mSpec.mWhite[0], mSpec.mWhite[1], mSpec.mWhite[2], 0xff);
        mpBackPicture->setAlpha(mBackAlpha * (mSpec.mAlpha / 255.0f));

        f32 x = mpBackPicture->getBounds().i.x;
        bool is_mirror = false;
        if (!g_mapNotMirrored) {
            is_mirror = true;
            mpMapScreen->search(MULTI_CHAR('center_n'));
            mpMapScreen->search(MULTI_CHAR('center_n'));
            CPaneMgr map_mgr;
            Vec middle = map_mgr.getGlobalVtxCenter(mpMapPane, true, 0);
            x = middle.x * 2.0f - (x + 0.5f * mpBackPicture->getWidth()) -
                0.5f * mpBackPicture->getWidth();
        }
        mpBackPicture->setBlackWhite(black, white);
        mpBackPicture->draw(x, mTransX + mpBackPicture->getBounds().i.y, mpBackPicture->getWidth(),
                            mpBackPicture->getHeight(), is_mirror, false, false);
        graf->scissor(mTransX + mDoGph_gInf_c::getMinXF(), top, mDoGph_gInf_c::getWidthF(), height);
        graf->setScissor();
    }

    if (mpMapPicture != NULL && mpMapPane != NULL) {
        // the map lies on whole pixels of the GamePad
        Vec pos = mpMapPane->getGlbVtx(0);
        f32 x = (f32)floor((pos.x + 100.0f) * PAD_SCALE_X) * (1.0f / PAD_SCALE_X) - 100.0f + mTransX;
        f32 y = (f32)floor(pos.y * PAD_SCALE_Y) * (1.0f / PAD_SCALE_Y) + mTransY;
        f32 map_width = mpMapPicture->getTexture(0)->getWidth() * (1.0f / PAD_SCALE_X);
        f32 map_height = mpMapPicture->getTexture(0)->getHeight() * (1.0f / PAD_SCALE_Y);
        mpMapPicture->draw(x, y, map_width, map_height, false, false, false);
    }
    mpMapScreen->draw(mTransX, mTransY, graf);

    J2DPane* center = mpMapScreen->search(MULTI_CHAR('center_n'));
    CPaneMgr mgr;
    Mtx mtx;
    Vec min = mgr.getGlobalVtx(center, &mtx, 0, true, 0);
    Vec max = mgr.getGlobalVtx(center, &mtx, 3, true, 0);
    graf->scissor((min.x - mDoGph_gInf_c::getMinXF()) / scale_x, min.y / scale_y / scale_y,
                  (max.x - min.x) / scale_x, 2.0f + (max.y - min.y));
    graf->setScissor();
    Vec pos = mgr.getGlobalVtx(mpMapPane, &mtx, 0, true, 0);
    drawIcon(pos.x + mTransX, pos.y, mIconScale, 1.0f);
    graf->scissor(mTransX + mDoGph_gInf_c::getMinXF(), top, mDoGph_gInf_c::getWidthF(), height);
    graf->setScissor();
    graf->scissor(left, top, width, height);
    graf->setScissor();

    dGamepad_Dmap_c::myclass->drawFloorScreenTop(mpFloorScreen, mTransX, mTransY, graf);
    if (mIsExplain && mpItemExplain != NULL) {
        mpItemExplain->draw(graf);
    }
    graf->scissor(left, top, width, height);
    graf->setScissor();
    graf->setup2D();
}

void dGamepad_DmapBg_c::update() {
    if (mpArchiveMount != NULL) {
        if (mpArchiveMount->sync() && mpArchive == NULL) {
            mpArchive = mpArchiveMount->getArchive();
            mpArchiveMount->destroy();
            mpArchiveMount = NULL;
            mpBackPicture = new J2DPicture((ResTIMG*)mpArchive->getResource("tex/bg.bti"));
            memcpy(&mSpec, mpArchive->getResource("spec/spec.dat"), sizeof(mSpec));
        }
    } else if (mpBackPicture == NULL && (dComIfGs_isDungeonItemMap() || dComIfGs_isDungeonItemCompass())) {
        // the map or the compass was found just now
        char path[] = "/res/FieldMap/D_MN10.arc";
        char stage[8];
        strcpy(stage, dComIfGp_getStartStageName());
        path[18] = stage[4];
        path[19] = stage[5];
        mpArchiveMount = mDoDvdThd_mountArchive_c::create(path, 2, mDoExt_getJ2dHeap());
    }

    if (mpBackPicture != NULL && mBackAlpha < 255.0f) {
        mBackAlpha += 25.5f;
        if (mBackAlpha > 255.0f) {
            mBackAlpha = 255.0f;
        }
    }
}

void dGamepad_Dmap_c::changeFloor(bool i_isZoomOut) {
    s8 diff = mpDrawBg->mTouchFloor - mCurFloor;
    mPrevFloor = mCurFloor;
    mCurFloor = mpDrawBg->mTouchFloor;
    mFloorAnmFrame = mpSelStick->getYwaitTimer();
    if (mCurFloor > mPrevFloor) {
        mpMapCtrl->setPlusNowStayFloorNo(diff, mFloorAnmFrame);
        mIsZoomOut = i_isZoomOut;
        mProcess = 1;
    } else {
        mIsZoomOut = i_isZoomOut;
        mProcess = 1;
        mpMapCtrl->setPlusNowStayFloorNo(diff, mFloorAnmFrame);
    }
}

// the map stays where it is until the player walks on
void dGamepad_Dmap_c::keepCenter() {
    if (!mIsCenterMoved) {
        mPlayerPos = getPlayerPos();
        mIsCenterMoved = true;
    }
}

void dGamepad_Dmap_c::process0_init() {}

void dGamepad_Dmap_c::process0_move() {
    if (mpDrawBg->mTouchFloor != FLOOR_NONE) {
        if (mpDrawBg->mTouchFloor != mCurFloor) {
            mDoAud_seStart(Z2SE_SY_CURSOR_FLOOR, NULL, 0, 0);
            changeFloor(true);
            if (mpDrawBg->mTouchFloor != mPlayerFloor) {
                keepCenter();
            }
        }
    } else if (mpDrawBg->mTouchItem != 0xff && !dMeter2Info_isTouchKeyCheck(0xC)) {
        if (mItem[mpDrawBg->mTouchItem] != 0) {
            mItemNo = mpDrawBg->mTouchItem;
            mIsMapTouch = false;
            mpDrawBg->createExplain();
            mExplainStatus = 0;
            if (mpDrawBg->mpItemExplain->openExplainDmap(mItem[mItemNo], 0, 0, false, 0xff)) {
                mpDrawBg->mIsExplain = true;
                mProcess = 4;
                mDoAud_seStart(Z2SE_SY_EXP_WIN_OPEN, NULL, 0, 0);
            }
        }
    } else {
        if (mpDrawBg->mTouchZoom == 1 && !mIsZoom && mpMapCtrl->isEnableZoomIn()) {
            mProcess = 2;
        } else if (mpDrawBg->mTouchZoom == 0 && mIsZoom && mpMapCtrl->isEnableZoomOut()) {
            mProcess = 3;
        }
        mpSelStick->checkTrigger();
    }
}

// another floor
void dGamepad_Dmap_c::process1_init() {
    mpFloorSelect->hide();
    CPaneMgr* floor = mpSelFloor[getCurFloorPos()];
    CPaneMgr* prev_floor = mpSelFloor[getFloorPos(mPrevFloor)];
    floor->scaleAnimeStart(0);
    prev_floor->scaleAnimeStart(0);
    mpSelFloor[getCurFloorPos()]->alphaAnimeStart(0);
    prev_floor->alphaAnimeStart(0);
}

void dGamepad_Dmap_c::process1_move() {
    bool is_scale = mpSelFloor[getCurFloorPos()]->scaleAnime(mFloorAnmFrame, 0.9f, 1.0f, 0);
    bool is_prev_scale = mpSelFloor[getFloorPos(mPrevFloor)]->scaleAnime(mFloorAnmFrame, 1.0f, 0.9f, 0);
    bool is_alpha = mpSelFloor[getCurFloorPos()]->alphaAnime(mFloorAnmFrame, 0x80, 0xff, 0);
    bool is_prev_alpha = mpSelFloor[getFloorPos(mPrevFloor)]->alphaAnime(mFloorAnmFrame, 0xff, 0x80, 0);

    if (is_scale && is_prev_scale && is_alpha && is_prev_alpha) {
        mpFloorSelect->show();
        J2DPane* pane = mpSelFloor[getCurFloorPos()]->getPanePtr();
        mpFloorSelect->getPanePtr()->translate(pane->getTranslateX(), pane->getTranslateY());
        mProcess = mIsZoom == 1 && mIsZoomOut ? 3 : 0;
    }
    iconMoveCalc();
}

// a larger map
void dGamepad_Dmap_c::process2_init() {
    mDoAud_seStart(Z2SE_SY_MAP_ZOOMIN, NULL, 0, 0);
    if (mpDrawBg->mTouchMap != 0xff) {
        mpMapCtrl->initZoomIn(10, mpDrawBg->mTouchX, mpDrawBg->mTouchY);
        if (mIsFirstZoom) {
            mIsFirstZoom = false;
        }
    } else if (mIsFirstZoom) {
        mpMapCtrl->initZoomIn(10);
        mIsFirstZoom = false;
    } else {
        mpMapCtrl->initZoomInCenterHold(10);
    }
    mpDrawBg->iconScaleAnmInit(0.0f, 1.0f, 10);

    mIsZoomMove = true;
    if (mpMapCtrl->getDisableZoomMoveFlgX() && mpMapCtrl->getDisableZoomMoveFlgZ()) {
        mIsZoomMove = false;
    }
}

void dGamepad_Dmap_c::process2_move() {
    bool is_end = mpMapCtrl->isEndZoomIn();
    bool is_icon_end = mpDrawBg->iconScaleAnm();
    if (is_end && is_icon_end) {
        mIsZoom = true;
        mProcess = 0;
    }
}

// the whole map
void dGamepad_Dmap_c::process3_init() {
    mDoAud_seStart(Z2SE_SY_MAP_ZOOMOUT, NULL, 0, 0);
    mpMapCtrl->initZoomOut(10);
    mpDrawBg->iconScaleAnmInit(1.0f, 0.0f, 10);

    mIsZoomMove = true;
    if (mpMapCtrl->getDisableZoomMoveFlgX() && mpMapCtrl->getDisableZoomMoveFlgZ()) {
        mIsZoomMove = false;
    }
}

void dGamepad_Dmap_c::process3_move() {
    bool is_end = mpMapCtrl->isEndZoomOut();
    bool is_icon_end = mpDrawBg->iconScaleAnm();
    if (is_end && is_icon_end) {
        mProcess = 0;
        mIsZoom = false;
    }
}

// the text of an item
void dGamepad_Dmap_c::process4_init() {
    mpFloorSelect->hide();
}

void dGamepad_Dmap_c::process4_move() {
    if (mpDrawBg->mpItemExplain == NULL) {
        return;
    }

    mpDrawBg->mpItemExplain->move();
    u8 status = mpDrawBg->mpItemExplain->getStatus();
    if (status == 5) {
        if (mExplainStatus != 5) {
            mDoAud_seStart(Z2SE_SY_EXP_WIN_CLOSE, NULL, 0, 0);
        }
    } else if (status == 0) {
        mpDrawBg->deleteExplain();
        mpCsr->m_touch_pane = NULL;
        mpDrawBg->mIsTouchLock = true;
        mpDrawBg->mIsExplain = false;
        mIsMapTouch = true;
        mpFloorSelect->show();
        mProcess = 0;
    }
    mExplainStatus = status;
}

// the message in the ruins on the snowy mountain
void dGamepad_Dmap_c::process5_init() {
    dMsgObject_setTalkHeap(mpDrawBg->mpTalkHeap);
    mpDrawBg->mMsgFlow.init(NULL, 0x202, 0, NULL);
}

void dGamepad_Dmap_c::process5_move() {
    if (mpDrawBg->mMsgFlow.doFlow(NULL, NULL, 0)) {
        mProcess = 0;
    }
}

typedef void (dGamepad_Dmap_c::*processFn)();

static processFn init_process[6] = {
    &dGamepad_Dmap_c::process0_init, &dGamepad_Dmap_c::process1_init,
    &dGamepad_Dmap_c::process2_init, &dGamepad_Dmap_c::process3_init,
    &dGamepad_Dmap_c::process4_init, &dGamepad_Dmap_c::process5_init,
};

static processFn move_process[6] = {
    &dGamepad_Dmap_c::process0_move, &dGamepad_Dmap_c::process1_move,
    &dGamepad_Dmap_c::process2_move, &dGamepad_Dmap_c::process3_move,
    &dGamepad_Dmap_c::process4_move, &dGamepad_Dmap_c::process5_move,
};

void dGamepad_Dmap_c::screenInit() {
    static const u64 floor_tag[8] = {
        MULTI_CHAR('floor7_n'), MULTI_CHAR('floor0_n'), MULTI_CHAR('floor1_n'), MULTI_CHAR('floor2_n'),
        MULTI_CHAR('floor3_n'), MULTI_CHAR('floor4_n'), MULTI_CHAR('floor5_n'), MULTI_CHAR('floor6_n'),
    };
    static const u64 Nfloor_tag[8] = {
        MULTI_CHAR('N_floor7'), MULTI_CHAR('N_floor0'), MULTI_CHAR('N_floor1'), MULTI_CHAR('N_floor2'),
        MULTI_CHAR('N_floor3'), MULTI_CHAR('N_floor4'), MULTI_CHAR('N_floor5'), MULTI_CHAR('N_floor6'),
    };
    static const u64 icon_tag[8] = {
        MULTI_CHAR('ico_set7'), MULTI_CHAR('ico_set0'), MULTI_CHAR('ico_set1'), MULTI_CHAR('ico_set2'),
        MULTI_CHAR('ico_set3'), MULTI_CHAR('ico_set4'), MULTI_CHAR('ico_set5'), MULTI_CHAR('ico_set6'),
    };
    static const u64 boss_tag[8] = {
        MULTI_CHAR('ic_st_b7'), MULTI_CHAR('ic_st_b0'), MULTI_CHAR('ic_st_b1'), MULTI_CHAR('ic_st_b2'),
        MULTI_CHAR('ic_st_b3'), MULTI_CHAR('ic_st_b4'), MULTI_CHAR('ic_st_b5'), MULTI_CHAR('ic_st_b6'),
    };
    static const u64 stay_tag[2] = {MULTI_CHAR('rink_nul'), MULTI_CHAR('boss_nul')};
    static const u64 item_tag[3] = {MULTI_CHAR('map000'), MULTI_CHAR('con000'), MULTI_CHAR('i_key_n')};

    mpFloorSelect = new CPaneMgr(mpDrawBg->mpBaseScreen, MULTI_CHAR('floo_s_n'), 0, NULL);
    for (int i = 0; i < 8; i++) {
        mFloorTimer[i] = 0.0f;
        mpSelFloor[i] = new CPaneMgr(mpDrawBg->mpFloorScreen, floor_tag[i], 3, NULL);
        mpIconLinkPos[i] = new CPaneMgr(mpDrawBg->mpFloorScreen, icon_tag[i], 0, NULL);
        mpIconBossPos[i] = new CPaneMgr(mpDrawBg->mpFloorScreen, boss_tag[i], 0, NULL);
    }

    for (int i = 0; i < 2; i++) {
        mpStayIcon[i] = new CPaneMgr(mpDrawBg->mpFloorScreen, stay_tag[i], 0, NULL);
        mpStayIcon[i]->hide();
        mStayIconPos[i] = mpStayIcon[i]->getGlobalVtxCenter(true, 0);

        if (i == 0) {
            J2DScreen* screen = mpDrawBg->mpFloorScreen;
            J2DPane* wolf = screen->search('wolf');
            f32 x = screen->search('rink')->getBounds().i.x;
            f32 y = screen->search('rink')->getBounds().i.y;
            wolf->move(x, y);
            if (daPy_py_c::checkNowWolf()) {
                screen->search('wolf')->show();
                screen->search('rink')->hide();
            } else {
                screen->search('wolf')->hide();
                screen->search('rink')->show();
                if (!g_mapNotMirrored) {
                    static_cast<J2DPicture*>(screen->search('rink'))->setMirror(J2DMirror_X);
                }
            }
        }
    }

    for (int i = 0; i < 8; i++) {
        if (i >= mFloorAll - mBottomFloor + 1) {
            mpSelFloor[i]->hide();
            mpDrawBg->mpFloorScreen->search(Nfloor_tag[i])->hide();
        } else if (i == getCurFloorPos()) {
            mpSelFloor[i]->getPanePtr()->scale(1.0f, 1.0f);
            mpSelFloor[i]->setAlpha(0xff);
        } else {
            mpSelFloor[i]->getPanePtr()->scale(0.9f, 0.9f);
            mpSelFloor[i]->setAlpha(0x80);
        }
    }

    // the floors stand in the middle of their frame
    f32 all_height = mpDrawBg->mpFloorScreen->search(MULTI_CHAR('s_n_all'))->getHeight();
    f32 height = mpSelFloor[0]->getPanePtr()->getHeight();
    f32 num = mFloorAll - mBottomFloor + 1;
    f32 use_height = num * height + (num - 1.0f) * 7.0f;
    f32 y = (all_height - use_height) * 0.5f + height * 0.5f;
    y = y - all_height * 0.5f;
    for (int i = mFloorAll - mBottomFloor; i >= 0; i--) {
        J2DPane* pane = mpSelFloor[i]->getPanePtr();
        pane->translate(pane->getTranslateX(), y);
        y += height + 7.0f;
    }

    J2DPane* cur_pane = mpSelFloor[getCurFloorPos()]->getPanePtr();
    mpFloorSelect->getPanePtr()->translate(cur_pane->getTranslateX(), cur_pane->getTranslateY());
    iconMoveCalc();

    mpItemPane[0] = new CPaneMgr(mpDrawBg->mpBaseScreen, MULTI_CHAR('N_map'), 3, NULL);
    mpItemPane[1] = new CPaneMgr(mpDrawBg->mpBaseScreen, MULTI_CHAR('N_con'), 3, NULL);
    mpItemPane[2] = new CPaneMgr(mpDrawBg->mpBaseScreen, MULTI_CHAR('N_key'), 3, NULL);
    mpItemIcon[0] = new CPaneMgr(mpDrawBg->mpBaseScreen, MULTI_CHAR('map000'), 3, NULL);
    if (!g_mapNotMirrored) {
        static_cast<J2DPicture*>(mpItemIcon[0]->getPanePtr())->setMirror(J2DMirror_X);
    }
    mpItemIcon[1] = new CPaneMgr(mpDrawBg->mpBaseScreen, MULTI_CHAR('con000'), 3, NULL);
    if (dStage_stagInfo_GetSaveTbl(dComIfGp_getStageStagInfo()) == dStage_SaveTbl_LV2) {
        mpItemIcon[2] = new CPaneMgr(mpDrawBg->mpBaseScreen, MULTI_CHAR('i_key_n'), 3, NULL);
    } else if (dStage_stagInfo_GetSaveTbl(dComIfGp_getStageStagInfo()) == dStage_SaveTbl_LV5) {
        mpItemIcon[2] = new CPaneMgr(mpDrawBg->mpBaseScreen, MULTI_CHAR('lv5_k_n'), 3, NULL);
    } else {
        mpItemIcon[2] = new CPaneMgr(mpDrawBg->mpBaseScreen, MULTI_CHAR('nor_k_n'), 3, NULL);
    }

    mKeyNum = 0;
    mItem[0] = (u8)dComIfGs_isDungeonItemMap() ? dItemNo_MAP_e : 0;
    mItem[1] = (u8)dComIfGs_isDungeonItemCompass() ? dItemNo_COMPUS_e : 0;
    mItem[2] = 0;
    mItemNo = 0;

    bool is_found = false;
    for (int i = 0; i < 3; i++) {
        if (mItem[i] != 0) {
            if (!is_found) {
                mItemNo = i;
                is_found = true;
            }
        } else {
            mpDrawBg->mpBaseScreen->search(item_tag[i])->hide();
            if (i == 2) {
                mpDrawBg->mpBaseScreen->search(MULTI_CHAR('lv5_k_n'))->hide();
                mpDrawBg->mpBaseScreen->search(MULTI_CHAR('nor_k_n'))->hide();
                mpDrawBg->mpBaseScreen->search(MULTI_CHAR('key_n_n'))->hide();
            }
        }
    }

    mPoeFound = 0;
    mPoeAll = 0;
    mpDrawBg->mpMapScreen->search(MULTI_CHAR('poecnt_n'))->hide();
}

void dGamepad_Dmap_c::iconMoveCalc() {
    int floor = mPlayerFloor - mBottomFloor;
    mpStayIcon[0]->show();
    Vec link_pos = mpIconLinkPos[floor]->getGlobalVtxCenter(true, 0);
    mpStayIcon[0]->paneTrans(link_pos.x - mStayIconPos[0].x, link_pos.y - mStayIconPos[0].y);
    f32 link_scale = mpSelFloor[floor]->getPanePtr()->getScaleX();
    mpStayIcon[0]->getPanePtr()->scale(link_scale, link_scale);

    if (mBossFloor != FLOOR_NONE) {
        floor = mBossFloor - mBottomFloor;
        mpStayIcon[1]->show();
        Vec boss_pos = mpIconBossPos[floor]->getGlobalVtxCenter(true, 0);
        mpStayIcon[1]->paneTrans(boss_pos.x - mStayIconPos[1].x, boss_pos.y - mStayIconPos[1].y);
        f32 boss_scale = mpSelFloor[floor]->getPanePtr()->getScaleX();
        mpStayIcon[1]->getPanePtr()->scale(boss_scale, boss_scale);
    }
}

void dGamepad_Dmap_c::getPlayerIconPos(s8 i_floorNo, f32 i_scale) {
    if (i_floorNo == mPlayerFloor) {
        f32 pos_x;
        f32 pos_y;
        s16 rotation;
        mpMapCtrl->getPlayerDrawInfo(&pos_x, &pos_y, &rotation);
        mpDrawBg->setIconInfo(ICON_LINK_e, pos_x, pos_y, i_scale, cM_sht2d(rotation), 1.0f, 1);
    }
}

void dGamepad_Dmap_c::getIconPos(s8 i_floorNo, f32 i_scale) {
    f32 pos_x;
    f32 pos_y;
    s8 floor_no;

    mpMapCtrl->initGetTreasureList(1, i_floorNo);
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, &floor_no, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_DUNGEON_ENTER_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    mpMapCtrl->initGetTreasureList(8, i_floorNo);
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, &floor_no, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_LV8_WARP_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    // grass, the place of the last save and the games
    mpMapCtrl->initGetTreasureList(17, i_floorNo);
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, &floor_no, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_GRASS_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    dSv_savePoint_c& save_point = dComIfGs_getSaveData()->getSavePoint();
    const char* save_stage = save_point.mStageName;
    if ((save_stage[0] == 'F' || save_stage[0] == 'D' || save_stage[0] == 'R') && save_stage[1] == '_' &&
        isSameMap(dComIfGp_getStartStageName(), save_stage) && i_floorNo == save_point.mFloorNo)
    {
        Vec pos = {save_point.mPosX, 0.0f, save_point.mPosZ};
        const dStage_FileList2_dt_c* file_list = dStage_roomControl_c::getFileList2(0);
        dMapInfo_n::rotAngle(file_list, &pos);
        dMapInfo_n::offsetPlus(file_list, &pos);
        mpMapCtrl->cnvPosTo2Dpos(pos.x, pos.z, &pos.x, &pos.z);
        mpDrawBg->setIconInfo(ICON_SAVE_e, pos.x, pos.z, i_scale, 0.0f, 1.0f, 1);
    }

    mpMapCtrl->initGetTreasureList(18, i_floorNo);
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, &floor_no, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_GAME_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    mpMapCtrl->initGetTreasureList(3, i_floorNo);
    if (mpMapCtrl->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL) == 1) {
        mpDrawBg->setIconInfo(ICON_BOSS_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    mpMapCtrl->initGetTreasureList(0, i_floorNo);
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_TREASURE_CHEST_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    mpMapCtrl->initGetTreasureList(5, i_floorNo);
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_DESTINATION_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    mpMapCtrl->initGetTreasureList(19, i_floorNo);
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, &floor_no, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_DESTINATION_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    if (dComIfGp_isLightDropMapVisible()) {
        mpMapCtrl->initGetTreasureList(4, i_floorNo);
        while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
            mpDrawBg->setIconInfo(ICON_LIGHT_DROP_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
        }
    }

    mpMapCtrl->initGetTreasureList(12, i_floorNo);
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_LIGHT_BALL_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    mpMapCtrl->initGetTreasureList(11, i_floorNo);
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_CANNON_BALL_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    mpMapCtrl->initGetTreasureList(2, i_floorNo);
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_KEY_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    mpMapCtrl->initGetTreasureList(9, i_floorNo);
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_MONKEY_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    mpMapCtrl->initGetTreasureList(15, i_floorNo);
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_COPY_STATUE_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
    }

    mpMapCtrl->initGetTreasureList(16, i_floorNo);
    s16 rotation;
    u8 swbit;
    s8 roomNo;
    while (mpMapCtrl->getTreasureList(&pos_x, &pos_y, NULL, &swbit, &roomNo)) {
        if (swbit == 0xFF || (swbit != 0xFF && dComIfGs_isSwitch(swbit, (int)roomNo))) {
            mpDrawBg->setIconInfo(ICON_OOCCOO_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
        } else {
            mpDrawBg->setIconInfo(ICON_OOCCOO_JR_e, pos_x, pos_y, i_scale, 0.0f, 1.0f, 1);
        }
    }

    s32 drawInfo = mpMapCtrl->getRestartDrawInfo(&pos_x, &pos_y, &rotation);
    if (drawInfo == i_floorNo) {
        mpDrawBg->setIconInfo(ICON_LINK_ENTER_e, pos_x, pos_y, i_scale, cM_sht2d(rotation), 1.0f, 1);
    }

    getPlayerIconPos(i_floorNo, i_scale);
}

void dGamepad_Dmap_c::create() {
    u32 free_size = mpHeap->getTotalFreeSize();
    OS_REPORT("%d bytes max\n", mpHeap->getFreeSize());
    OS_REPORT("%d bytes remain\n", free_size);

    mpMapHeap = JKRCreateExpHeap(mpHeap->getFreeSize() - 0x10, mpHeap, false);
    JKRHeap* heap = mDoExt_setCurrentHeap(mpMapHeap);
    u32 map_free_size = mpMapHeap->getTotalFreeSize();

    mpMapCtrl = new dMenu_DmapMapCtrl_c();
    mIsZoomMove = true;
    if (mpMapCtrl->getDisableZoomMoveFlgX() && mpMapCtrl->getDisableZoomMoveFlgZ()) {
        mIsZoomMove = false;
    }

    mpSelStick = new STControl(5, 2, 1, 1, 0.9f, 0.5f, 0, 0x800);
    mpSelStick->setFirstWaitTime(8);

    u32 bg_free_size = mpHeap->getTotalFreeSize();
    mpDrawBg = new dGamepad_DmapBg_c(mpMapHeap, mpStick, mpCsr);
    OS_REPORT("mpDrawBg create==================> %d bytes use,  %d bytes remain\n",
              bg_free_size - mpHeap->getTotalFreeSize(), mpHeap->getTotalFreeSize());

    if (dMeter2Info_getMapStatus() == 6) {
        s8 floor = 0;
        if (dComIfGs_isSaveSwitch(0x67)) {
            floor = 1;
        }
        mpMapCtrl->_create(mpDrawBg->mMapWidth * PAD_SCALE_X, mpDrawBg->mMapHeight * PAD_SCALE_Y,
                           mpDrawBg->mMapWidth, mpDrawBg->mMapHeight, floor, mpBinData, true);
        mProcess = 5;
    } else {
        mpMapCtrl->_create(mpDrawBg->mMapWidth * PAD_SCALE_X, mpDrawBg->mMapHeight * PAD_SCALE_Y,
                           mpDrawBg->mMapWidth, mpDrawBg->mMapHeight, mpBinData, true);
        mProcess = 0;
    }

    mCurFloor = mpMapCtrl->getNowStayFloorNo();
    mPlayerFloor = mpMapCtrl->getPlayerStayFloorNo();
    mpDrawBg->mPlayerFloor = mPlayerFloor;
    mFloorAll = mpMapCtrl->getTopFloorNo();
    mBottomFloor = mpMapCtrl->getBottomFloorNo();
    mBossFloor = FLOOR_NONE;
    int boss_floor;
    if (dTres_c::getBossIconFloorNo(&boss_floor)) {
        OS_REPORT("BOSS floorNo<%d>\n", boss_floor);
        mBossFloor = boss_floor;
    } else {
        OS_REPORT("BOSS floor Nothing!!\n");
    }
    mpDrawBg->setFloorMessage();

    if (mIsZoom) {
        f32 x = 0.0f;
        f32 z = 0.0f;
        mpMapCtrl->calcZoomCenter(&x, &z);
        mpMapCtrl->initZoomWait(x, z);
    }

    mIsFirstZoom = true;
    mIsMapTouch = true;
    mpDrawBg->mapIconScaleSet(mIsZoom);
    screenInit();

    mpDrawBg->mpMapPane->hide();
    mpDrawBg->mpMapPicture->changeTexture(mpMapCtrl->getResTIMGPointer(0), 0);
    if (mpDrawBg->mpMapPicture->append(mpMapCtrl->getResTIMGPointer(1), 1.0f)) {
        mpDrawBg->mpMapPicture->setBlendRatio(1.0f, 0.0f);
    }
    mDoExt_setCurrentHeap(heap);

    getIconPos(mpMapCtrl->getNowStayFloorNo(), 1.0f);
    (this->*init_process[mProcess])();

    OS_REPORT("MenuDmap create==================> %d bytes use,  %d bytes remain\n",
              free_size - mpHeap->getTotalFreeSize(), mpHeap->getTotalFreeSize());
    OS_REPORT("%d bytes max\n", mpHeap->getFreeSize());
    OS_REPORT("MenuDmap Heap Size==================> %d bytes use,  %d bytes remain\n",
              map_free_size - mpMapHeap->getTotalFreeSize(), mpMapHeap->getTotalFreeSize());
}

// the items and texts follow the game
void dGamepad_Dmap_c::moveItems() {
    if (mItem[0] == 0 && dComIfGs_isDungeonItemMap()) {
        mpDrawBg->mpBaseScreen->search(MULTI_CHAR('map000'))->show();
        mItem[0] = dItemNo_MAP_e;
    }
    if (mItem[1] == 0 && dComIfGs_isDungeonItemCompass()) {
        mpDrawBg->mpBaseScreen->search(MULTI_CHAR('con000'))->show();
        mItem[1] = dItemNo_COMPUS_e;
    }

    if (dStage_stagInfo_GetSaveTbl(dComIfGp_getStageStagInfo()) == dStage_SaveTbl_LV2) {
        u8 key_num = getKeyPieceNum();
        if (key_num != mKeyNum) {
            setVisible(mpDrawBg->mpBaseScreen->search(MULTI_CHAR('key_00')), key_num == 1);
            setVisible(mpDrawBg->mpBaseScreen->search(MULTI_CHAR('key_01')), key_num == 2);
            setVisible(mpDrawBg->mpBaseScreen->search(MULTI_CHAR('key_02')), key_num == 3);
            mpDrawBg->mpBaseScreen->search(MULTI_CHAR('i_key_n'))->show();
            if (key_num != 0) {
                mpDrawBg->mpBaseScreen->search(MULTI_CHAR('key_n_n'))->show();
                static_cast<J2DPicture*>(mpDrawBg->mpBaseScreen->search(MULTI_CHAR('c_n_2')))
                    ->changeTexture(getNumberTexture(key_num), 0);
                static_cast<J2DPicture*>(mpDrawBg->mpBaseScreen->search(MULTI_CHAR('c_n_1')))
                    ->changeTexture(getNumberTexture(3), 0);
                mItem[2] = dItemNo_BOSS_KEY_e;
            } else {
                mpDrawBg->mpBaseScreen->search(MULTI_CHAR('key_n_n'))->hide();
                mItem[2] = 0;
            }
            mKeyNum = key_num;
        }
    } else if (dStage_stagInfo_GetSaveTbl(dComIfGp_getStageStagInfo()) == dStage_SaveTbl_LV5) {
        u8 item = 0;
        if (dComIfGs_isDungeonItemBossKey()) {
            item = dItemNo_LV5_BOSS_KEY_e;
        } else if (checkItemGet(dItemNo_TOMATO_PUREE_e, 1) && !dComIfGs_isEventBit(2)) {
            item = dItemNo_TOMATO_PUREE_e;
        } else if (checkItemGet(dItemNo_TASTE_e, 1) && !dComIfGs_isEventBit(1)) {
            item = dItemNo_TASTE_e;
        }
        if (item != mItem[2]) {
            setVisible(mpDrawBg->mpBaseScreen->search(MULTI_CHAR('lv5_k01')), item == dItemNo_TOMATO_PUREE_e);
            setVisible(mpDrawBg->mpBaseScreen->search(MULTI_CHAR('lv5_k02')), item == dItemNo_TASTE_e);
            setVisible(mpDrawBg->mpBaseScreen->search(MULTI_CHAR('lv5_boss')), item == dItemNo_LV5_BOSS_KEY_e);
            mpDrawBg->mpBaseScreen->search(MULTI_CHAR('lv5_k_n'))->show();
            mItem[2] = item;
        }
    } else {
        u8 item = dComIfGs_isDungeonItemBossKey() ? dItemNo_BOSS_KEY_e : 0;
        if (item != mItem[2]) {
            setVisible(mpDrawBg->mpBaseScreen->search(MULTI_CHAR('nor_k_n')), item == dItemNo_BOSS_KEY_e);
            mItem[2] = item;
        }
    }

    int found = 0;
    int all = 0;
    if (daNpcT_chkEvtBit(0x1c8)) {
        dHd_getStagePoeCount(dComIfGp_getStartStageName(), &found, &all);
    }
    if (mPoeFound != found || mPoeAll != all) {
        J2DPane* poe_count = mpDrawBg->mpMapScreen->search(MULTI_CHAR('poecnt_n'));
        J2DTextBox* poe_text =
            static_cast<J2DTextBox*>(mpDrawBg->mpMapScreen->search(MULTI_CHAR('poecnt_t')));
        if (poe_count != NULL) {
            if (all > 0 && poe_text != NULL) {
                char buf[8];
                sprintf(buf, "%d/%d", found, all);
                poe_text->setString(buf);
                poe_count->show();
            } else {
                poe_count->hide();
            }
        }
        mPoeAll = all;
        mPoeFound = found;
    }

    J2DPane* link = mpDrawBg->mpFloorScreen->search('rink');
    J2DPane* wolf = mpDrawBg->mpFloorScreen->search('wolf');
    bool is_wolf = daPy_py_c::checkNowWolf();
    if (wolf->isVisible() != is_wolf) {
        setVisible(link, !is_wolf);
        setVisible(wolf, is_wolf);
        if (!is_wolf && !g_mapNotMirrored) {
            static_cast<J2DPicture*>(link)->setMirror(J2DMirror_X);
        }
    }

    J2DPane* zoom_out = mpDrawBg->mpBaseScreen->search(MULTI_CHAR('zoom_out'));
    zoom_out->setAlpha(mProcess == 0 && mIsZoom == 1 ? 0xff : 0x5c);
    J2DPane* zoom_in = mpDrawBg->mpBaseScreen->search(MULTI_CHAR('zoom_in'));
    zoom_in->setAlpha(mProcess == 0 && mIsZoom == 0 ? 0xff : 0x5c);
}

void dGamepad_Dmap_c::mapControl() {
    Vec player_pos = getPlayerPos();
    mpMapCtrl->field_0xac = player_pos.x + (mCenter.x - player_pos.x) * mCenterRate;
    mpMapCtrl->field_0xb0 = player_pos.z + (mCenter.z - player_pos.z) * mCenterRate;

    s8 prev_floor = mPlayerFloor;
    mPlayerFloor = mpMapCtrl->getPlayerStayFloorNo();
    if (mIsCenterMoved) {
        // until the player walks on
        mIsCenterMoved = PSVECSquareDistance(&mPlayerPos, &player_pos) < 25.0f;
    } else if (mCurFloor != mPlayerFloor) {
        mpDrawBg->mTouchFloor = mPlayerFloor;
        changeFloor(mCurFloor != prev_floor);
        mCenterRate = 0.0f;
    } else {
        f32 rate = mCenterRate - 0.1f;
        mCenterRate = rate >= 0.0f ? rate : 0.0f;
    }

    if (!mIsMapTouch) {
        mpMapCtrl->move();
        getIconPos(mpMapCtrl->getDispFloorNo(), mpMapCtrl->getMapBlendPer());
        getIconPos(mpMapCtrl->getDispFloor2No(), 1.0f - mpMapCtrl->getMapBlendPer());
        return;
    }

    J2DPane* center = mpDrawBg->mpMapScreen->search(MULTI_CHAR('center_n'));
    CPaneMgr mgr;
    Mtx mtx;
    Vec min = mgr.getGlobalVtx(center, &mtx, 0, true, 0);
    Vec max = mgr.getGlobalVtx(center, &mtx, 3, true, 0);

    if (dComIfGs_getOptPointer() && mpCsr->isLinked() && mpCsr->m_action.get()->checkHold()) {
        dInputStick_c pos = mpCsr->m_action.get()->getStick();
        mDoGph_touchToScreen(&pos.x, &pos.y);
        if (!g_mapNotMirrored) {
            f32 middle = min.x + (max.x - min.x) * 0.5f;
            pos.x = middle + middle - pos.x;
        }

        if (mDragState == 1) {
            if (pos.x >= min.x && pos.x <= max.x && pos.y >= min.y && pos.y <= max.y && mIsZoom == 1) {
                mDragState = 2;
                keepCenter();
                mCenter.x = player_pos.x + (mCenter.x - player_pos.x) * mCenterRate;
                mCenter.z = player_pos.z + (mCenter.z - player_pos.z) * mCenterRate;
                mCenterRate = 1.0f;
                dMeter2Info_set2DVibration();
                mDoAud_seStart(Z2SE_SY_MAP_DPD_HOLD_ON, NULL, 0, 0);
            }
        } else if (mDragState == 2) {
            f32 x = mCenter.x + (mDragX - pos.x) / mpMapCtrl->getPixelPerCm();
            f32 z = mCenter.z + (mDragY - pos.y) / mpMapCtrl->getPixelPerCm();
            x = dMpath_c::getMinX() - x >= 0.0f ? dMpath_c::getMinX() : x;
            mCenter.x = x - dMpath_c::getMaxX() >= 0.0f ? dMpath_c::getMaxX() : x;
            z = dMpath_c::getMinZ() - z >= 0.0f ? dMpath_c::getMinZ() : z;
            mCenter.z = z - dMpath_c::getMaxZ() >= 0.0f ? dMpath_c::getMaxZ() : z;
            mIsCenterMoved = true;
            mCenterRate = 1.0f;
            mDoAud_seStartLevel(Z2SE_SY_MAP_SCROLL, NULL, 0, 0);
        }
        mDragX = pos.x;
        mDragY = pos.y;
    } else {
        if (mDragState == 2) {
            mDoAud_seStart(Z2SE_SY_MAP_DPD_HOLD_OFF, NULL, 0, 0);
        }
        if (mDragState != 1) {
            mDragX = 0.0f;
            mDragY = 0.0f;
            mDragState = 1;
        }
    }
    mpMapCtrl->move();
    getIconPos(mpMapCtrl->getDispFloorNo(), mpMapCtrl->getMapBlendPer());
    getIconPos(mpMapCtrl->getDispFloor2No(), 1.0f - mpMapCtrl->getMapBlendPer());
}

dGamepad_Dmap_c::dGamepad_Dmap_c(dCsr_mng_c::csr_c* i_csr) {
    myclass = this;
    mpCsr = i_csr;
    dMeter2Info_setMapDrugFlag(0);
    mpHeap = JKRCreateExpHeap(0x200000, mDoExt_getZeldaHeap(), false);
    mpStick = new STControl(5, 2, 1, 1, 0.9f, 0.5f, 0, 0x800);
    mpStick->setFirstWaitTime(8);
    mpScrollStick = new CSTControl(5, 2, 3, 2, 0.9f, 0.5f, 0, 0x2000);
    mpScrollStick->setWaitParm(5, 2, 3, 2, 0.9f, 0.5f, 0, 0x2000);
    mpMapHeap = NULL;
    mpDrawBg = NULL;
    for (int i = 0; i < 8; i++) {
        mpSelFloor[i] = NULL;
        mpIconLinkPos[i] = NULL;
        mpIconBossPos[i] = NULL;
    }
    for (int i = 0; i < 2; i++) {
        mpStayIcon[i] = NULL;
    }
    mpFloorSelect = NULL;
    for (int i = 0; i < 3; i++) {
        mpItemPane[i] = NULL;
        mpItemIcon[i] = NULL;
    }
    mpSelStick = NULL;
    mIsZoom = 0;
    mExplainStatus = 0;
    mDragState = 1;
    mDragX = 0.0f;
    mDragY = 0.0f;
    mCenter = cXyz::Zero;
    mCenterRate = 0.0f;
    mIsCenterMoved = false;
    mPlayerPos = cXyz::Zero;
    mpMapCtrl = NULL;
    mIsZoomOut = 0;
    mCenterX = 0.0f;
    mCenterZ = 0.0f;
    mSizeX = 0.0f;
    mSizeZ = 0.0f;
    mTransX = 0.0f;
    mTransY = 0.0f;
    field_0x13d = 0;
    mpResArchiveMount = NULL;
    mpResArchive = NULL;
}

void dGamepad_Dmap_c::close() {
    if (mpDrawBg != NULL) {
        delete mpDrawBg;
        mpDrawBg = NULL;
    }
    if (mpSelStick != NULL) {
        delete mpSelStick;
        mpSelStick = NULL;
    }
    for (int i = 0; i < 8; i++) {
        if (mpSelFloor[i] != NULL) {
            delete mpSelFloor[i];
            mpSelFloor[i] = NULL;
        }
        if (mpIconLinkPos[i] != NULL) {
            delete mpIconLinkPos[i];
            mpIconLinkPos[i] = NULL;
        }
        if (mpIconBossPos[i] != NULL) {
            delete mpIconBossPos[i];
            mpIconBossPos[i] = NULL;
        }
    }
    for (int i = 0; i < 2; i++) {
        if (mpStayIcon[i] != NULL) {
            delete mpStayIcon[i];
            mpStayIcon[i] = NULL;
        }
    }
    if (mpFloorSelect != NULL) {
        delete mpFloorSelect;
        mpFloorSelect = NULL;
    }
    for (int i = 0; i < 3; i++) {
        if (mpItemPane[i] != NULL) {
            delete mpItemPane[i];
            mpItemPane[i] = NULL;
        }
        if (mpItemIcon[i] != NULL) {
            delete mpItemIcon[i];
            mpItemIcon[i] = NULL;
        }
    }
    if (mpMapCtrl != NULL) {
        mpMapCtrl->_delete();
        delete mpMapCtrl;
        mpMapCtrl = NULL;
    }
    if (mpResArchiveMount != NULL) {
        JKRUnmountArchive(mpResArchiveMount->getArchive());
        mpResArchiveMount->destroy();
        mpResArchiveMount = NULL;
    }
    if (mpResArchive != NULL) {
        JKRUnmountArchive(mpResArchive);
        mpResArchive = NULL;
    }
    if (mpMapHeap != NULL) {
        mDoExt_destroyExpHeap(mpMapHeap);
        mpMapHeap = NULL;
    }
}

dGamepad_Dmap_c::~dGamepad_Dmap_c() {
    close();
    delete mpScrollStick;
    mpScrollStick = NULL;
    delete mpStick;
    mpStick = NULL;
    dMeter2Info_setMapDrugFlag(0);
    mpHeap->destroy();
    mpHeap = NULL;
    myclass = NULL;
}

void dGamepad_Dmap_c::setMapTexture() {
    f32 blend = mpMapCtrl->getMapBlendPer();
    mpDrawBg->mpMapPane->setBlendRatio(blend, 1.0f - blend);
}

void dGamepad_Dmap_c::move(bool i_isShown) {
    if (mpResArchiveMount != NULL) {
        if (!mpResArchiveMount->sync()) {
            return;
        }
        mpResArchive = mpResArchiveMount->getArchive();
        mpResArchiveMount->destroy();
        mpResArchiveMount = NULL;
        mpBinData = mpResArchive->getResource("dat/data.dat");
        create();
    }

    if (mpMapCtrl == NULL || !i_isShown) {
        return;
    }

    JKRHeap* heap = mDoExt_setCurrentHeap(mpMapHeap);
    mpDrawBg->update();
    moveItems();
    mpDrawBg->clearIconInfo();
    mapControl();
    if (mProcess == 0) {
        mpDrawBg->dpdMove(mFloorAll, mBottomFloor, mPlayerFloor, mItem, mDragState);
    }

    u8 process = mProcess;
    (this->*move_process[mProcess])();
    if (mProcess != process) {
        (this->*init_process[mProcess])();
    }
    setMapTexture();
    mDoExt_setCurrentHeap(heap);
}

void dGamepad_Dmap_c::draw() {
    if (mpMapCtrl == NULL) {
        return;
    }
    mpMapCtrl->draw(true);
    dComIfGp_getCurrentGrafPort()->setPort();
    if (mpDrawBg == NULL) {
        return;
    }

    mpDrawBg->setAllTrans(mTransX, mTransY);
    if (mpDrawBg->mpBackPicture != NULL) {
        f32 scale = 100.0f * mpDrawBg->mSpec.mScale;
        f32 pos_x = mpDrawBg->mSpec.mPosX / scale;
        f32 pos_z = mpDrawBg->mSpec.mPosZ / scale;
        const ResTIMG* timg = mpDrawBg->mpBackPicture->getTexture(0)->getTexInfo();
        mSizeX = mpMapCtrl->getPixelStageSizeX();
        mSizeZ = mpMapCtrl->getPixelStageSizeZ();
        mCenterX = mpMapCtrl->getPixelCenterX();
        mCenterZ = mpMapCtrl->getPixelCenterZ();

        f32 size;
        if (mSizeX > mSizeZ) {
            size = mSizeX * (timg->width * scale / mpMapCtrl->getStageMapSizeX());
        } else {
            size = mSizeZ * (timg->height * scale / mpMapCtrl->getStageMapSizeZ());
        }
        f32 x = mCenterX + 100.0f * (pos_x / mpMapCtrl->field_0xbc);
        f32 y = mCenterZ + 100.0f * (pos_z / mpMapCtrl->field_0xbc);

        mpDrawBg->mpMapScreen->search(MULTI_CHAR('center_n'));
        mpDrawBg->mpMapScreen->search(MULTI_CHAR('center_n'));
        mpDrawBg->mpMapScreen->search(MULTI_CHAR('center_n'));
        mpDrawBg->mpMapScreen->search(MULTI_CHAR('center_n'));
        CPaneMgr mgr;
        Vec middle = mgr.getGlobalVtxCenter(mpDrawBg->mpMapPane, true, 0);
        mpDrawBg->mpBackPicture->move(middle.x - size / 2 - x, middle.y - size / 2 - y);
        mpDrawBg->mpBackPicture->resize(size, size);
    }
    mpDrawBg->draw();
}

void dGamepad_Dmap_c::open() {
    close();
    mpBinData = NULL;
    mpResArchiveMount = mDoDvdThd_mountArchive_c::create("/res/FieldMap/res-d.arc", 2, mDoExt_getJ2dHeap());
}

dCsr_mng_c::obj_c* dGamepad_Dmap_c::getFloorObj() {
    return l_touchObj[0];
}

dCsr_mng_c::obj_c* dGamepad_Dmap_c::getMapObj() {
    return l_touchObj[1];
}
