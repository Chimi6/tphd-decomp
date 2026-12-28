#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_menu_dmap.h"
#include "JSystem/J2DGraph/J2DAnmLoader.h"
#include "JSystem/J2DGraph/J2DGrafContext.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include "JSystem/J2DGraph/J2DAnimation.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "SSystem/SComponent/c_math.h"
#include "d/actor/d_a_player.h"
#include "d/d_item.h"
#include "d/d_menu_item_explain.h"
#include "d/d_msg_object.h"
#include "d/d_msg_scrn_base.h"
#include "d/d_meter_HIO.h"
#include "d/d_meter2_draw.h"
#include "d/d_meter2_info.h"
#include "d/d_input_action.h"
#include "d/d_lib.h"
#include "d/d_menu_dmap_map.h"
#include "d/d_map_gx.h"
#include "d/actor/d_a_npc.h"
#include "d/d_msg_string.h"
#include "d/d_meter_haihai.h"
#include "d/d_menu_window.h"
#include "f_op/f_op_msg_mng.h"
#include "m_Do/m_Do_graphic.h"
#include <cmath>
#include <cstdio>
#include <cstring>

#if PLATFORM_WII
#include "d/d_cursor_mng.h"

dComIfG_inf_c::baseCsr_c* l_anmCsr;
// HD: one for the screen with the items and one for the floors
dCsr_mng_c::csr_c* l_bloCsr[2];
dCsr_mng_c::bloObj_c* l_bloObj[2];
#endif

#if (PLATFORM_WII || PLATFORM_SHIELD)
#define POINTER_OPT dComIfGs_getOptPointer()
#else
#define POINTER_OPT 0
#endif

// HD: the inputs of this menu
static dHdUiHandle_c l_dmapUi;
static dInputAction_c l_dmapCursor;
static dInputAction_c l_dmapScroll;
static dInputAction_c l_dmapUp;
static dInputAction_c l_dmapDown;
static dInputAction_c l_dmapLeft;
static dInputAction_c l_dmapRight;

// HD: 0 while the TV picture is drawn, 1 for the GamePad
int dHd_getDrawScreen();

// HD: length and angle of a stick, 0 if it is not moved
int dInputStick_toPolar(s16* o_angle, f32* o_value, f32 i_x, f32 i_y);

// HD: how many souls of a stage are found
void dHd_getStagePoeCount(const char* i_stage, int* o_found, int* o_all);

// HD: whether two stages are on one map: the same one, or both of one dungeon (the boss has its own)
static bool isSameMap(const char* i_stage0, const char* i_stage1) {
    if (i_stage0[0] == 'D' && i_stage0[1] == '_' && i_stage0[2] == 'M' && i_stage0[3] == 'N') {
        return !strncmp(i_stage0, i_stage1, 6) && (i_stage0[6] == '\0' || i_stage0[6] >= 'A') &&
               (i_stage1[6] == '\0' || i_stage1[6] >= 'A');
    }
    return strcmp(i_stage0, i_stage1) == 0;
}

typedef void (dMenu_Dmap_c::*ProcFunc)();

static ProcFunc init_process[10] = {
    &dMenu_Dmap_c::itemInfo_init_proc,
    &dMenu_Dmap_c::mapMode_init_proc,
    &dMenu_Dmap_c::infoModeChange_init_proc,
    &dMenu_Dmap_c::mapModeChange_init_proc,
    &dMenu_Dmap_c::lv5_talk_init_proc,
    // HD: five more, for a map that is only touched
    &dMenu_Dmap_c::touchWait_init_proc,
    &dMenu_Dmap_c::touchToMap_init_proc,
    &dMenu_Dmap_c::touchFromMap_init_proc,
    &dMenu_Dmap_c::touchItemOpen_init_proc,
    &dMenu_Dmap_c::touchItemClose_init_proc,
};

static ProcFunc move_process[10] = {
    &dMenu_Dmap_c::itemInfo_proc,
    &dMenu_Dmap_c::mapMode_proc,
    &dMenu_Dmap_c::infoModeChange_proc,
    &dMenu_Dmap_c::mapModeChange_proc,
    &dMenu_Dmap_c::lv5_talk_proc,
    // HD: five more, for a map that is only touched
    &dMenu_Dmap_c::touchWait_proc,
    &dMenu_Dmap_c::touchToMap_proc,
    &dMenu_Dmap_c::touchFromMap_proc,
    &dMenu_Dmap_c::touchItemOpen_proc,
    &dMenu_Dmap_c::touchItemClose_proc,
};

static ProcFunc itemInfo_subProcess[5] = {
    &dMenu_Dmap_c::itemSelect,
    &dMenu_Dmap_c::itemSelectAnm,
    &dMenu_Dmap_c::itemInfoOpenAnm,
    &dMenu_Dmap_c::itemInfoWait,
    &dMenu_Dmap_c::itemInfoCloseAnm,
};

static ProcFunc floor_init_process[2] = {
    &dMenu_Dmap_c::floorSelect_init_proc,
    &dMenu_Dmap_c::floorChange_init_proc,
};

static ProcFunc floor_move_process[2] = {
    &dMenu_Dmap_c::floorSelect_proc,
    &dMenu_Dmap_c::floorChange_proc,
};

static ProcFunc map_init_process[3] = {
    &dMenu_Dmap_c::zoomWait_init_proc,
    &dMenu_Dmap_c::zoomIn_init_proc,
    &dMenu_Dmap_c::zoomOut_init_proc,
};

static ProcFunc map_move_process[3] = {
    &dMenu_Dmap_c::zoomWait_proc,
    &dMenu_Dmap_c::zoomIn_proc,
    &dMenu_Dmap_c::zoomOut_proc,
};

// HD: from the coordinates of the screens (808 x 448) to pixels of the TV and of the GamePad
static const f32 TV_SCALE_X = 1920.0f / 808.0f;
static const f32 TV_SCALE_Y = 1080.0f / 448.0f;
static const f32 PAD_SCALE_X = 854.0f / 808.0f;
static const f32 PAD_SCALE_Y = 480.0f / 448.0f;

dMenu_DmapBg_c::dMenu_DmapBg_c(JKRExpHeap* i_heap, STControl* i_stick) {
    mpHeap = i_heap;
    mpStick = i_stick;
    field_0xd94 = 0.0f;
    field_0xd98 = 0.0f;
    field_0xd9c = 0.0f;
    field_0xda8 = 1.0f;
    field_0xdb4 = 0.0f;
    field_0xdb8 = 0.0f;
    field_0xdd3 = 0xFF;
    field_0xdd4 = 0x9D;
    field_0xdd6 = 0x9D;
    field_0xdd5 = 0xFF;
    field_0xdd7 = 0;
    field_0xdd8 = 1;

    mString = new dMsgString_c();
    JUT_ASSERT(621, mString != NULL);

    mpTalkHeap = JKRCreateExpHeap(0xC8000, mpHeap, false);
    JUT_ASSERT(624, mpTalkHeap != NULL);

    mpItemExplain = NULL;

    mpMeterHaihai = new dMeterHaihai_c(2);
    JUT_ASSERT(630, mpMeterHaihai != NULL);

    field_0xdda = 0;

    OS_REPORT("remain ===> %d\n", mpHeap->getTotalFreeSize());

    baseScreenInit();
    mapScreenInit();

    char archive_path[32];
    strcpy(archive_path, "/res/FieldMap/D_MN10.arc");
    char stage_name[8];
    strcpy(stage_name, dComIfGp_getStartStageName());
    archive_path[18] = stage_name[4];
    archive_path[19] = stage_name[5];

    if (dComIfGs_isDungeonItemMap() || dComIfGs_isDungeonItemCompass()) {
        mpArchiveMount = mDoDvdThd_mountArchive_c::create(archive_path, 2, mDoExt_getJ2dHeap());
    } else {
        mpArchiveMount = NULL;
    }

    mpArchive = NULL;
    mpBackTexture = NULL;
    field_0xdbc = 0.0f;

    memset(&field_0xd80, 0, 20);
    buttonIconScreenInit();
    field_0xdd0 = 0;
}

void dMenu_DmapBg_c::mapScreenInit() {
    for (int i = 0; i < 2; i++) {
        mMapScreen[i] = new J2DScreen();
        JUT_ASSERT(689, mMapScreen[i] != NULL);

        bool fg = mMapScreen[i]->setPriority("zelda_dungeon_map_map.blo", 0x20000, dComIfGp_getDmapResArchive());
        JUT_ASSERT(693, fg != false);

        #if !PLATFORM_WII
        dPaneClass_showNullPane(mMapScreen[i]);
        #endif
    }
    
    #if (PLATFORM_WII || PLATFORM_SHIELD)
    mpBlack = new CPaneMgrAlpha(mMapScreen[0], MULTI_CHAR('m_black'), 2, NULL);
    JUT_ASSERT(699, mpBlack != NULL);
    mpBlack->setAlphaRate(0.0f);
    #else
    mpBlack = NULL;
    #endif
    
    mMapScreen[0]->search(MULTI_CHAR('poecnt_n'))->hide();
    mMapScreen[0]->search(MULTI_CHAR('map_icon'))->hide();
    mMapScreen[0]->search(MULTI_CHAR('map_aria'))->hide();
    mMapScreen[0]->search(MULTI_CHAR('n_all'))->hide();
    mMapScreen[1]->search(MULTI_CHAR('n_all'))->hide();
    #if !PLATFORM_WII
    mMapScreen[0]->search(MULTI_CHAR('m_black'))->hide();
    #endif
    mMapScreen[1]->search(MULTI_CHAR('bs_00_0'))->hide();
    mMapScreen[1]->search(MULTI_CHAR('bs_00_1'))->hide();
    mMapScreen[1]->search(MULTI_CHAR('gold00_0'))->hide();
    mMapScreen[1]->search(MULTI_CHAR('gold00_1'))->hide();
    mMapScreen[1]->search(MULTI_CHAR('m_black'))->hide();
    mMapScreen[1]->search(MULTI_CHAR('center_n'))->hide();
    mMapScreen[1]->search(MULTI_CHAR('map_ai_n'))->setBasePosition(J2DBasePosition_0);
    mMapScreen[0]->search(MULTI_CHAR('center_n'))->setBasePosition(J2DBasePosition_4);

    OSInitFastCast();
    {
        Mtx m;
        CPaneMgr pane;
        Vec vtx = pane.getGlobalVtx(mMapScreen[1]->search(MULTI_CHAR('map_icon')), &m, 0, true, 0);
        field_0xdc0 = vtx.x;
        field_0xdc4 = vtx.y;
    }

    for (int i = 0; i < 2; i++) {
        mpMapRoot[i] = new CPaneMgrAlphaMorf(mMapScreen[i], 'ROOT', 2, NULL);
        JUT_ASSERT(751, mpMapRoot[i] != NULL);
    }

    void* btk0 = JKRGetNameResource("zelda_dungeon_map_map.btk", dComIfGp_getDmapResArchive());
    JUT_ASSERT(766, btk0 != NULL);

    field_0xd28[0] = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(btk0);
    field_0xd28[0]->searchUpdateMaterialID(mMapScreen[0]);
    field_0xdc8[0] = 0.0f;
    field_0xd28[0]->setFrame(field_0xdc8[0]);

    mMapScreen[0]->animation();
    setGoldAnimation(true);

    mMapPane = (J2DPicture*)mMapScreen[1]->search(MULTI_CHAR('map_aria'));
    mMapPane->setCornerColor(JUtility::TColor(0xFF, 0xFF, 0xFF, 0xFF));
    mMapPane->setWhite(JUtility::TColor(0xFF, 0xFF, 0xFF, 0xFF));

    // HD: the map is drawn in the real size of the screen, one picture for the TV and one for the GamePad
    mpMapPicture[0] = new J2DPicture();
    mpMapPicture[1] = new J2DPicture();

    CPaneMgr pane;
    Mtx m;
    Vec vtx0 = pane.getGlobalVtx(mMapPane, &m, 0, true, 0);
    Vec vtx3 = pane.getGlobalVtx(mMapPane, &m, 3, true, 0);
    mMapWidth = vtx3.x - vtx0.x;
    mMapHeight = vtx3.y - vtx0.y;
    mMapWidth = (f32)floor(mMapWidth * TV_SCALE_X) * (1.0f / TV_SCALE_X);
    mMapHeight = (f32)floor(mMapHeight * TV_SCALE_Y) * (1.0f / TV_SCALE_Y);

    J2DPicture* map_icon_pic = (J2DPicture*)mMapScreen[1]->search(MULTI_CHAR('map_icon'));
    map_icon_pic->setBasePosition(J2DBasePosition_4);
    map_icon_pic->setCornerColor(JUtility::TColor(0xFF, 0xFF, 0xFF, 0xFF));
    map_icon_pic->setAlpha(0);

    initiate(dComIfGp_getDmapResArchive());

    for (int i = 0; i < 2; i++) {
        mpMapSpace[i] = new CPaneMgr(mMapScreen[i], MULTI_CHAR('mapspace'), 0, NULL);
        JUT_ASSERT(817, mpMapSpace[i] != NULL);

        mpMapSpace[i]->paneTrans(0.0f, -15.0f);
    }

    // HD: how many souls of the dungeon are found, once the counter is known to the player
    J2DPane* poe_count = mMapScreen[1]->search(MULTI_CHAR('poecnt_n'));
    J2DTextBox* poe_text = static_cast<J2DTextBox*>(mMapScreen[1]->search(MULTI_CHAR('poecnt_t')));
    int found = 0;
    int all = 0;
    if (daNpcT_chkEvtBit(0x1c8)) {
        dHd_getStagePoeCount(dComIfGp_getStartStageName(), &found, &all);
    }
    if (poe_count != NULL) {
        if (all > 0 && poe_text != NULL) {
            char buf[8];
            sprintf(buf, "%d/%d", found, all);
            poe_text->setFont(mDoExt_getSubFont());
            poe_text->setString(buf);
            poe_count->show();
        } else {
            poe_count->hide();
        }
    }
}

void dMenu_DmapBg_c::mapScreenAnime() {
    if (0.0f == field_0xd94 && 0.0f == field_0xd98) {
        for (int i = 0; i < 1; i++) {
            field_0xdc8[i] += 0.4f;
            if (field_0xdc8[i] >= field_0xd28[i]->getFrameMax()) {
                field_0xdc8[i] -= field_0xd28[i]->getFrameMax();
            }
            field_0xd28[i]->setFrame(field_0xdc8[i]);
            mMapScreen[i]->animation();
        }
    }
}

void dMenu_DmapBg_c::mapIconScaleSet(u8 param_1) {
    f32 fVar1;
    f32 fVar2;
    if (param_1 != 0) {
        fVar1 = 0.0f;
        fVar2 = 1.0f;
    } else {
        fVar1 = 1.0f;
        fVar2 = 0.0f;
    }

    iconScale(1, fVar1, fVar1, fVar2);
}

void dMenu_DmapBg_c::iconScaleAnmInit(f32 param_0, f32 param_1, u8 param_2) {
    field_0xdac = param_0;
    field_0xdb0 = param_1;
    field_0xdd1 = param_2;
    field_0xdd2 = 0;
}

bool dMenu_DmapBg_c::iconScaleAnm() {
    bool rv = false;
    if (field_0xdd2 > field_0xdd1) {
        return true;
    } 

    f32 dVar7 = fopMsgM_valueIncrease(field_0xdd1, field_0xdd2, 4);
    f32 dVar8;
    f32 dVar1;
    if (field_0xdac > field_0xdb0) {
        dVar8 = 0.05f * dVar7;
        dVar1 = 1.0f - dVar7;
    } else {
        dVar7 = 1.0f - dVar7;
        dVar8 = dVar7;
        dVar1 = 1.0f - dVar7;
    }

    iconScale(1, dVar7, dVar8, dVar1);

    field_0xdd2++;
    if (field_0xdd2 >= field_0xdd1) {
        rv = true;
    }

    return rv;
}

void dMenu_DmapBg_c::buttonIconScreenInit() {
    static u64 const cont_at[5] = {
        MULTI_CHAR('cont_at'), MULTI_CHAR('cont_at1'), MULTI_CHAR('cont_at2'), MULTI_CHAR('cont_at3'), MULTI_CHAR('cont_at4')
    };
    static u64 const cont_bt[5] = {
        MULTI_CHAR('cont_bt'), MULTI_CHAR('cont_bt1'), MULTI_CHAR('cont_bt2'), MULTI_CHAR('cont_bt3'), MULTI_CHAR('cont_bt4')
    };
    static u64 const stick_tag[5] = {
        MULTI_CHAR('c_text2'), MULTI_CHAR('c_text06'), MULTI_CHAR('c_text07'), MULTI_CHAR('c_text08'), MULTI_CHAR('c_text09')
    };

    mButtonScreen = new J2DScreen();
    mButtonScreen->setPriority("zelda_dungeon_map_spot_button_revo.blo", 0x20000, dComIfGp_getDmapResArchive());
    dPaneClass_showNullPane(mButtonScreen);

    mDecorateScreen = new J2DScreen();
    mDecorateScreen->setPriority("zelda_dungeon_map_decoration_revo.blo", 0x20000, dComIfGp_getDmapResArchive());
    dPaneClass_showNullPane(mDecorateScreen);

    mpDecorateRoot = new CPaneMgrAlphaMorf(mDecorateScreen, 'ROOT', 2, NULL);
    mpButtonRoot = new CPaneMgrAlphaMorf(mButtonScreen, 'ROOT', 2, NULL);

    mpButtonAB[0] = new CPaneMgr(mButtonScreen, MULTI_CHAR('g_abtn_n'), 0, NULL);
    mpButtonText[0] = new CPaneMgr(mButtonScreen, MULTI_CHAR('a_text_n'), 0, NULL);
    mpButtonAB[1] = new CPaneMgr(mButtonScreen, MULTI_CHAR('g_bbtn_n'), 0, NULL);
    mpButtonText[1] = new CPaneMgr(mButtonScreen, MULTI_CHAR('b_text_n'), 0, NULL);

    mpButtonAB[0]->paneTrans(-22.3f, 15.6f);
    mpButtonAB[0]->getPanePtr()->scale(1.3f, 1.3f);
    mpButtonAB[1]->paneTrans(-22.3f, 19.1f);
    mpButtonAB[1]->getPanePtr()->scale(1.3f, 1.3f);
    mpButtonText[0]->paneTrans(-24.9f, 12.3f);
    mpButtonText[0]->getPanePtr()->scale(1.1f, 1.1f);
    mpButtonText[1]->paneTrans(-27.5f, 19.1f);
    mpButtonText[1]->getPanePtr()->scale(1.1f, 1.1f);

    mpCButton = new CPaneMgrAlpha(mButtonScreen, MULTI_CHAR('c_btn'), 2, NULL);
    if (!dComIfGs_getOptPointer()) {
        mpJButton = new CPaneMgrAlpha(mButtonScreen, MULTI_CHAR('j_button'), 2, NULL);
    } else {
        mpJButton = new CPaneMgrAlpha(mButtonScreen, MULTI_CHAR('p_btn'), 2, NULL);
    }

    for (int i = 0; i < 5; i++) {
        ((J2DTextBox*)mButtonScreen->search(cont_at[i]))->setFont(mDoExt_getMesgFont());
        ((J2DTextBox*)mButtonScreen->search(cont_bt[i]))->setFont(mDoExt_getMesgFont());
        ((J2DTextBox*)mButtonScreen->search(cont_at[i]))->setString(32, "");
        ((J2DTextBox*)mButtonScreen->search(cont_bt[i]))->setString(32, "");
    }

    field_hd_0xd3c[0] = mButtonScreen->search(MULTI_CHAR('PICT_001'));
    field_hd_0xd3c[1] = mButtonScreen->search(MULTI_CHAR('dpad_t_n'));

    for (int i = 0; i < 5; i++) {
        J2DTextBox* text = (J2DTextBox*)mButtonScreen->search(stick_tag[i]);
        text->setFont(mDoExt_getMesgFont());
        text->setString(16, "");
        dMeter2Info_getStringKanji(0x3f9, text->getStringPtr(), NULL);
    }

    field_0xcf4 = new CPaneMgr(mButtonScreen, 'c_n', 2, NULL);
    field_0xcf8 = new CPaneMgr(mButtonScreen, 'c_n1', 2, NULL);

    if (dComIfGs_getOptPointer()) {
        mButtonScreen->search(MULTI_CHAR('j_button'))->hide();
    } else {
        mButtonScreen->search(MULTI_CHAR('p_btn'))->hide();
    }

    if (field_0xcf4 != NULL) {
        field_0xcf4->show();
    }

    if (field_0xcf8 != NULL) {
        if (mDoGph_gInf_c::isWide()) {
            field_0xcf8->paneTrans(-29.0f, 0.0f);
        } else {
            field_0xcf8->paneTrans(-1.7f, 0.0f);
        }
    }

    field_0xcf4->paneTrans(0.0f, 0.0f);
}

void dMenu_DmapBg_c::setAButtonString(u32 i_msgNo) {
    static u64 const cont_at[5] = {
        MULTI_CHAR('cont_at'), MULTI_CHAR('cont_at1'), MULTI_CHAR('cont_at2'), MULTI_CHAR('cont_at3'), MULTI_CHAR('cont_at4')
    };
    for (int i = 0; i < 5; i++) {
        if (i_msgNo == 0) {
            strcpy(((J2DTextBox*)mButtonScreen->search(cont_at[i]))->getStringPtr(), "");
        } else {
            dMeter2Info_getStringKanji(i_msgNo, ((J2DTextBox*)mButtonScreen->search(cont_at[i]))->getStringPtr(), NULL);
        }
    }
}

void dMenu_DmapBg_c::setBButtonString(u32 i_msgNo) {
    static u64 const cont_bt[5] = {
        MULTI_CHAR('cont_bt'), MULTI_CHAR('cont_bt1'), MULTI_CHAR('cont_bt2'), MULTI_CHAR('cont_bt3'), MULTI_CHAR('cont_bt4')
    };
    for (int i = 0; i < 5; i++) {
        if (i_msgNo == 0) {
            strcpy(((J2DTextBox*)mButtonScreen->search(cont_bt[i]))->getStringPtr(), "");
        } else {
            dMeter2Info_getStringKanji(i_msgNo, ((J2DTextBox*)mButtonScreen->search(cont_bt[i]))->getStringPtr(), NULL);
        }
    }
}

dMenu_Dmap_c* dMenu_Dmap_c::myclass;

void dMenu_DmapBg_c::setCButtonString(u32 i_msgNo) {
    // HD: the Japanese layout has text boxes of its own
    static u64 const c_tag[10] = {
        MULTI_CHAR('c_text1'), MULTI_CHAR('c_text18'), MULTI_CHAR('c_text17'), MULTI_CHAR('c_text16'), MULTI_CHAR('c_text15'),
        MULTI_CHAR('c_text14'), MULTI_CHAR('c_text13'), MULTI_CHAR('c_text12'), MULTI_CHAR('c_text11'), MULTI_CHAR('c_text10')
    };
    static u64 const c_tag_jpn[10] = {
        MULTI_CHAR('c_text'), MULTI_CHAR('c_text_9'), MULTI_CHAR('c_text_8'), MULTI_CHAR('c_text_7'), MULTI_CHAR('c_text_6'),
        MULTI_CHAR('c_text_5'), MULTI_CHAR('c_text_4'), MULTI_CHAR('c_text_3'), MULTI_CHAR('c_text_2'), MULTI_CHAR('c_text_1')
    };

    const u64* tag = c_tag;
    if (dComIfGp_getLanguage() == 0) {
        tag = c_tag_jpn;
    }

    for (int i = 0; i < 10; i++) {
        dMeter2Info_getStringKanji(0x56a, ((J2DTextBox*)mButtonScreen->search(tag[i]))->getStringPtr(), NULL);
    }
    mpCButton->setAlphaRate(1.0f);
}

void dMenu_DmapBg_c::setJButtonString(u32 i_msgNo) {
    dMenu_Dmap_c::myclass->isMapMoveState();
}

void dMenu_DmapBg_c::createExplain() {
    if (mpItemExplain == NULL) {
        JKRHeap* prevHeap = mDoExt_setCurrentHeap(mpTalkHeap);
        mpItemExplain = new dMenu_ItemExplain_c(mpTalkHeap, dComIfGp_getDmapResArchive(), true);
        JUT_ASSERT(1308, mpItemExplain != NULL);

        mDoExt_setCurrentHeap(prevHeap);
    }

    field_hd_0xd3c[0]->hide();
    field_hd_0xd3c[1]->hide();
}

void dMenu_DmapBg_c::deleteExplain() {
    if (mpItemExplain != NULL) {
        JKRHeap* prevHeap = mDoExt_setCurrentHeap(mpTalkHeap);
        delete mpItemExplain;
        mpItemExplain = NULL;
        mDoExt_setCurrentHeap(prevHeap);
    }

    field_hd_0xd3c[0]->show();
    field_hd_0xd3c[1]->show();
}

void dMenu_DmapBg_c::baseScreenInit() {
    mBaseScreen = new J2DScreen();
    JUT_ASSERT(1336, mBaseScreen != NULL);

    bool fg = mBaseScreen->setPriority("zelda_dungeon_map_base_revo.blo", 0x20000, dComIfGp_getDmapResArchive());
    JUT_ASSERT(1347, fg != false);
    dPaneClass_showNullPane(mBaseScreen);

    mFloorScreen = new J2DScreen();
    JUT_ASSERT(1351, mFloorScreen != NULL);

    fg = mFloorScreen->setPriority("zelda_dungeon_map_floor_parts_revo.blo", 0x20000,
                                   dComIfGp_getDmapResArchive());
    JUT_ASSERT(1362, fg != false);
    dPaneClass_showNullPane(mFloorScreen);

    #if PLATFORM_WII
        l_anmCsr = new dComIfG_inf_c::baseCsr_c(0, "LEGACY_cursor");
        l_anmCsr->create();

        l_bloCsr[0] = new dCsr_mng_c::csr_c("LEGACY_cursor");
        l_bloCsr[0]->set(l_anmCsr, 2, 0, 0);
        dCsr_mng_c::entryCsr(l_bloCsr[0]);
        l_bloObj[0] = new dCsr_mng_c::bloObj_c();
        l_bloObj[0]->create(mBaseScreen, 2, 0, 0);
        dCsr_mng_c::entryObj(l_bloObj[0]);

        l_bloCsr[1] = new dCsr_mng_c::csr_c("LEGACY_cursor");
        l_bloCsr[1]->set(l_anmCsr, 2, 0, 0);
        dCsr_mng_c::entryCsr(l_bloCsr[1]);
        l_bloObj[1] = new dCsr_mng_c::bloObj_c();
        l_bloObj[1]->create(mFloorScreen, 2, 0, 0);
        dCsr_mng_c::entryObj(l_bloObj[1]);
    #endif

    mBaseScreen->search(MULTI_CHAR('gc_btn_n'))->hide();

    mpBaseRoot = new CPaneMgrAlphaMorf(mBaseScreen, 'ROOT', 2, NULL);
    JUT_ASSERT(1396, mpBaseRoot != NULL);

    mpFloorRoot = new CPaneMgrAlphaMorf(mFloorScreen, 'ROOT', 2, NULL);
    JUT_ASSERT(1399, mpFloorRoot != NULL);

    mpDrawCursor = new dSelect_cursor_c(3, 1.0f, NULL);
    JUT_ASSERT(1403, mpDrawCursor != NULL);

    mpDrawCursor->setAlphaRate(1.0f);
    mpDrawCursor->setParam(0.95f, 0.9f, 0.1f, 0.6f, 0.5f);

    // HD: one program for all languages
    J2DTextBox* uVar9;
    if (dComIfGp_getLanguage() != 0) {
        uVar9 = (J2DTextBox*)mBaseScreen->search(MULTI_CHAR('f_t_00'));
        mBaseScreen->search(MULTI_CHAR('t_t00'))->hide();
    } else {
        uVar9 = (J2DTextBox*)mBaseScreen->search(MULTI_CHAR('t_t00'));
        mBaseScreen->search(MULTI_CHAR('f_t_00'))->hide();
    }
    uVar9->setFont(mDoExt_getSubFont());
    uVar9->setString(32, "");

    u16 stageTitleNo = (u16)dStage_stagInfo_GetStageTitleNo(dComIfGp_getStage()->getStagInfo());
    if (stageTitleNo != 0) {
        mString->getString(stageTitleNo, uVar9, NULL, NULL, NULL, 0);
    } else {
        JUT_WARN(1426, "stage title message index zero!");
    }
}

void dMenu_DmapBg_c::setFloorMessage() {
    int var_r26 = -5;

    char floor_msg_buf[128];
    J2DTextBox* floor_textbox_1[8];
    J2DTextBox* floor_textbox_2[8];
    J2DTextBox* floor_textbox_3[8];
    s16 floor_msg_no[13] = {
        0,      0,      0x03DB, 0x03DA, 0x036B, 0x036C, 0x036D,
        0x036E, 0x036F, 0x03DC, 0x03DD, 0x03D9, 0x03D8,
    };

    #if VERSION == VERSION_GCN_JPN
    #define FLOOR_TAG(A, B) (MULTI_CHAR('ffoor0_0') | (A<<16) | (B))
    #define FFOOR_TAG(A, B) (MULTI_CHAR('floor0_0') | (A<<16) | (B))
    #else
    #define FLOOR_TAG(A, B) (MULTI_CHAR('floor0_0') | (A<<16) | (B))
    #define FFOOR_TAG(A, B) (MULTI_CHAR('ffoor0_0') | (A<<16) | (B))
    #endif

    floor_textbox_1[0] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(7, 1));
    floor_textbox_2[0] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(7, 2));
    floor_textbox_3[0] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(7, 3));
    mFloorScreen->search(FLOOR_TAG(7, 1))->hide();
    mFloorScreen->search(FLOOR_TAG(7, 2))->hide();
    mFloorScreen->search(FLOOR_TAG(7, 3))->hide();
    floor_textbox_1[0]->setFont(mDoExt_getSubFont());
    floor_textbox_2[0]->setFont(mDoExt_getSubFont());
    floor_textbox_3[0]->setFont(mDoExt_getSubFont());

    floor_textbox_1[1] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(0, 1));
    floor_textbox_2[1] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(0, 2));
    floor_textbox_3[1] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(0, 3));
    mFloorScreen->search(FLOOR_TAG(0, 1))->hide();
    mFloorScreen->search(FLOOR_TAG(0, 2))->hide();
    mFloorScreen->search(FLOOR_TAG(0, 3))->hide();
    floor_textbox_1[1]->setFont(mDoExt_getSubFont());
    floor_textbox_2[1]->setFont(mDoExt_getSubFont());
    floor_textbox_3[1]->setFont(mDoExt_getSubFont());

    floor_textbox_1[2] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(1, 1));
    floor_textbox_2[2] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(1, 2));
    floor_textbox_3[2] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(1, 3));
    mFloorScreen->search(FLOOR_TAG(1, 1))->hide();
    mFloorScreen->search(FLOOR_TAG(1, 2))->hide();
    mFloorScreen->search(FLOOR_TAG(1, 3))->hide();
    floor_textbox_1[2]->setFont(mDoExt_getSubFont());
    floor_textbox_2[2]->setFont(mDoExt_getSubFont());
    floor_textbox_3[2]->setFont(mDoExt_getSubFont());

    floor_textbox_1[3] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(2, 1));
    floor_textbox_2[3] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(2, 2));
    floor_textbox_3[3] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(2, 3));
    mFloorScreen->search(FLOOR_TAG(2, 1))->hide();
    mFloorScreen->search(FLOOR_TAG(2, 2))->hide();
    mFloorScreen->search(FLOOR_TAG(2, 3))->hide();
    floor_textbox_1[3]->setFont(mDoExt_getSubFont());
    floor_textbox_2[3]->setFont(mDoExt_getSubFont());
    floor_textbox_3[3]->setFont(mDoExt_getSubFont());

    floor_textbox_1[4] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(3, 1));
    floor_textbox_2[4] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(3, 2));
    floor_textbox_3[4] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(3, 3));
    mFloorScreen->search(FLOOR_TAG(3, 1))->hide();
    mFloorScreen->search(FLOOR_TAG(3, 2))->hide();
    mFloorScreen->search(FLOOR_TAG(3, 3))->hide();
    floor_textbox_1[4]->setFont(mDoExt_getSubFont());
    floor_textbox_2[4]->setFont(mDoExt_getSubFont());
    floor_textbox_3[4]->setFont(mDoExt_getSubFont());

    floor_textbox_1[5] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(4, 1));
    floor_textbox_2[5] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(4, 2));
    floor_textbox_3[5] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(4, 3));
    mFloorScreen->search(FLOOR_TAG(4, 1))->hide();
    mFloorScreen->search(FLOOR_TAG(4, 2))->hide();
    mFloorScreen->search(FLOOR_TAG(4, 3))->hide();
    floor_textbox_1[5]->setFont(mDoExt_getSubFont());
    floor_textbox_2[5]->setFont(mDoExt_getSubFont());
    floor_textbox_3[5]->setFont(mDoExt_getSubFont());

    floor_textbox_1[6] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(5, 1));
    floor_textbox_2[6] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(5, 2));
    floor_textbox_3[6] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(5, 3));
    mFloorScreen->search(FLOOR_TAG(5, 1))->hide();
    mFloorScreen->search(FLOOR_TAG(5, 2))->hide();
    mFloorScreen->search(FLOOR_TAG(5, 3))->hide();
    floor_textbox_1[6]->setFont(mDoExt_getSubFont());
    floor_textbox_2[6]->setFont(mDoExt_getSubFont());
    floor_textbox_3[6]->setFont(mDoExt_getSubFont());

    floor_textbox_1[7] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(6, 1));
    floor_textbox_2[7] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(6, 2));
    floor_textbox_3[7] = (J2DTextBox*)mFloorScreen->search(FFOOR_TAG(6, 3));
    mFloorScreen->search(FLOOR_TAG(6, 1))->hide();
    mFloorScreen->search(FLOOR_TAG(6, 2))->hide();
    mFloorScreen->search(FLOOR_TAG(6, 3))->hide();
    floor_textbox_1[7]->setFont(mDoExt_getSubFont());
    floor_textbox_2[7]->setFont(mDoExt_getSubFont());
    floor_textbox_3[7]->setFont(mDoExt_getSubFont());

    OS_REPORT("floor ===> %d\n", dMenu_Dmap_c::myclass->getFloorAll());

    for (int i = 0; i < 8; i++) {
        if (i < dMenu_Dmap_c::myclass->getFloorAll()) {
            int floor_msg_index = (dMenu_Dmap_c::myclass->getBottomFloor() - var_r26) + i;
            if (floor_msg_index < 0 || floor_msg_index >= 13) {
                JUT_WARN(1609, "floor message index zero! %d", floor_msg_index);
                floor_textbox_1[i]->setString(16, "");
                floor_textbox_2[i]->setString(16, "");
                floor_textbox_3[i]->setString(16, "");
            } else {
                dMeter2Info_getString(floor_msg_no[floor_msg_index], floor_msg_buf, NULL);
                floor_textbox_1[i]->setString(16, floor_msg_buf);
                floor_textbox_2[i]->setString(16, floor_msg_buf);
                floor_textbox_3[i]->setString(16, floor_msg_buf);
            }
        } else {
            floor_textbox_1[i]->setString(16, "");
            floor_textbox_2[i]->setString(16, "");
            floor_textbox_3[i]->setString(16, "");
        }
    }
}

bool dMenu_DmapBg_c::dpdMove(s8 param_0, s8 param_1, s8 param_2, u8* param_3, u8 param_4) {
    static const u64 floor_tag[8] = {
        MULTI_CHAR('N_floor7'), MULTI_CHAR('N_floor0'), MULTI_CHAR('N_floor1'), MULTI_CHAR('N_floor2'),
        MULTI_CHAR('N_floor3'), MULTI_CHAR('N_floor4'), MULTI_CHAR('N_floor5'), MULTI_CHAR('N_floor6'),
    };

    bool ret = false;
    field_0xdd3 = 0xFF;

    if (!dComIfGs_getOptPointer() || mpItemExplain != NULL) {
        field_0xdd4 = -99;
        field_0xdd5 = 0xFF;
        return false;
    }
    if (l_bloCsr[1]->m_touch_pane == NULL) {
        field_0xdd4 = -99;
        field_0xdd5 = 0xFF;
    }

    dInputStick_c pos = l_bloCsr[1]->m_action.get()->getStick();
    mDoGph_touchToScreen(&pos.x, &pos.y);

    J2DPane* pPane = mMapScreen[0]->search(MULTI_CHAR('center_n'));
    CPaneMgr mgr;
    Mtx mtx;
    Vec min = mgr.getGlobalVtx(pPane, &mtx, 0, true, 0);
    Vec max = mgr.getGlobalVtx(pPane, &mtx, 3, true, 0);

    if ((param_4 == 2 || l_dmapCursor.get()->checkTrig()) && pos.x >= min.x && pos.x <= max.x &&
        pos.y >= min.y && pos.y <= max.y)
    {
        l_anmCsr->offNavi();
        field_0xdb4 = 0.0f;
        field_0xdb8 = 0.0f;
        field_0xdd3 = 1;
        return true;
    }
    if (param_4 == 2) {
        l_anmCsr->offNavi();
        field_0xdd3 = 1;
        return true;
    }
    l_anmCsr->onNavi();

    for (int i = 0; i < 2; i++) {
        l_bloObj[i]->calc();
        if (l_bloCsr[i]->m_pointed_obj == NULL) {
            continue;
        }

        J2DPane* pane = ((dCsr_mng_c::bloObj_c*)l_bloCsr[i]->m_pointed_obj)->m_pane_handle;
        int floor;
        for (floor = 0; floor < 8; floor++) {
            if (pane->mInfoTag == floor_tag[floor]) {
                break;
            }
        }
        if (floor < 8) {
            if (param_0 - param_1 >= floor) {
                field_0xdd4 = param_1 + floor;
                if (floor != 5) {  // the original forgets it for this one
                    field_0xdd5 = 0xFF;
                }
            }
        } else if (pane->mInfoTag == MULTI_CHAR('N_key')) {
            if (param_3[2] != 0) {
                field_0xdd5 = 2;
                field_0xdd4 = -99;
            }
        } else if (pane->mInfoTag == MULTI_CHAR('N_con')) {
            if (param_3[1] != 0) {
                field_0xdd5 = 1;
                field_0xdd4 = -99;
            }
        } else if (pane->mInfoTag == MULTI_CHAR('N_map')) {
            if (param_3[0] != 0) {
                field_0xdd5 = 0;
                field_0xdd4 = -99;
            }
        }
        if (field_0xdd5 != 0xFF || field_0xdd4 != -99) {
            ret = true;
        }
    }

    return ret;
}

dMenu_DmapBg_c::~dMenu_DmapBg_c() {
    dComIfGp_getDmapResArchive()->removeResourceAll();
    delete mString;

    if (mpMeterHaihai != NULL) {
        delete mpMeterHaihai;
        mpMeterHaihai = NULL;
    }

    #if PLATFORM_WII
        for (int i = 0; i < 2; i++) {
            dCsr_mng_c::releaseObj(l_bloObj[i]);
            delete l_bloObj[i];
            l_bloObj[i] = NULL;

            dCsr_mng_c::releaseCsr(l_bloCsr[i]);
            delete l_bloCsr[i];
            l_bloCsr[i] = NULL;
        }

        delete l_anmCsr;
        l_anmCsr = NULL;
    #endif

    delete mBaseScreen;
    mBaseScreen = NULL;

    delete mFloorScreen;
    mFloorScreen = NULL;

    delete mpBaseRoot;
    mpBaseRoot = NULL;

    delete mpFloorRoot;
    mpFloorRoot = NULL;

    delete mpDrawCursor;
    mpDrawCursor = NULL;

    for (int i = 0; i < 2; i++) {
        delete mMapScreen[i];
        mMapScreen[i] = NULL;

        delete mpMapSpace[i];
        mpMapSpace[i] = NULL;

        delete mpMapRoot[i];
        mpMapRoot[i] = NULL;
    }

    if (mpBlack != NULL) {
        delete mpBlack;
        mpBlack = NULL;
    }

    for (int i = 0; i < 1; i++) {
        delete field_0xd28[i];
    }

    for (int i = 0; i < 2; i++) {
        delete mpMapSpace[i];
        mpMapSpace[i] = NULL;
    }

    if (field_0xcf4 != NULL) {
        delete field_0xcf4;
        field_0xcf4 = NULL;
    }

    if (field_0xcf8 != NULL) {
        delete field_0xcf8;
        field_0xcf8 = NULL;
    }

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

    if (mpBackTexture != NULL) {
        delete mpBackTexture;
        mpBackTexture = NULL;
    }

    for (int i = 0; i < 2; i++) {
        delete mpMapPicture[i];
        mpMapPicture[i] = NULL;
    }

    delete mButtonScreen;
    mButtonScreen = NULL;

    if (mDecorateScreen != NULL) {
        delete mDecorateScreen;
        mDecorateScreen = NULL;
    }

    if (mpDecorateRoot != NULL) {
        delete mpDecorateRoot;
        mpDecorateRoot = NULL;
    }

    delete mpButtonRoot;
    mpButtonRoot = NULL;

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

    delete mpCButton;
    mpCButton = NULL;

    if (mpJButton != NULL) {
        delete mpJButton;
        mpJButton = NULL;
    }

    if (mpTalkHeap != NULL) {
        if (dMsgObject_getTalkHeap() == mpTalkHeap) {
            dMsgObject_setTalkHeap(NULL);
        }
        mDoExt_destroyExpHeap(mpTalkHeap);
        mpTalkHeap = NULL;
    }
}

void dMenu_DmapBg_c::setAllAlphaRate(f32 i_rate, bool param_2) {
    field_0xd9c = i_rate;

    if (param_2) {
        mpBaseRoot->setBackupAlpha();
        mpFloorRoot->setBackupAlpha();

        for (int i = 0; i < 2; i++) {
            mpMapRoot[i]->setBackupAlpha();
        }

        mpButtonRoot->setBackupAlpha();

        if (mpDecorateRoot != NULL) {
            mpDecorateRoot->setBackupAlpha();
        }
    }

    mpBaseRoot->setAlphaMorfRate(i_rate);
    mpFloorRoot->setAlphaMorfRate(i_rate);

    for (int i = 0; i < 2; i++) {
        mpMapRoot[i]->setAlphaMorfRate(i_rate);
    }

    mpButtonRoot->setAlphaMorfRate(i_rate);

    if (mpDecorateRoot != NULL) {
        mpDecorateRoot->setAlphaMorfRate(i_rate);
    }
}

void dMenu_DmapBg_c::setGoldAnimation(bool param_1) {
    J2DPane* gold0 = mMapScreen[0]->search(MULTI_CHAR('gold00_0'));
    J2DPane* gold1 = mMapScreen[0]->search(MULTI_CHAR('gold00_1'));

    if (param_1) {
        gold0->setAnimation(field_0xd28[0]);
        gold1->setAnimation(field_0xd28[0]);
    } else {
        gold0->setAnimation((J2DAnmTextureSRTKey*)NULL);
        gold1->setAnimation((J2DAnmTextureSRTKey*)NULL);
    }
}

void dMenu_DmapBg_c::setGoldFrameAlphaRate(f32 i_rate) {
    if (0.0f == i_rate) {
        mMapScreen[0]->search(MULTI_CHAR('gold00_0'))->hide();
        mMapScreen[0]->search(MULTI_CHAR('gold00_1'))->hide();
    } else {
        mMapScreen[0]->search(MULTI_CHAR('gold00_0'))->show();
        mMapScreen[0]->search(MULTI_CHAR('gold00_1'))->show();
        mMapScreen[0]->search(MULTI_CHAR('gold00_0'))->setAlpha(i_rate * 255.0f);
        mMapScreen[0]->search(MULTI_CHAR('gold00_1'))->setAlpha(i_rate * 255.0f);
    }
}

void dMenu_DmapBg_c::addGoldFrameAlphaRate() {
    f32 rate;
    if (field_0xdd7 >= g_fmapHIO.mDisplayFrameNum) {
        rate = 1.0f;
        setGoldAnimation(true);
    } else {
        field_0xdd7++;
        if (field_0xdd7 == g_fmapHIO.mDisplayFrameNum) {
            setGoldAnimation(true);
        }
        rate = (f32)(field_0xdd7 * field_0xdd7) / (f32)(g_fmapHIO.mDisplayFrameNum * g_fmapHIO.mDisplayFrameNum);
    }

    setGoldFrameAlphaRate(rate);
}

void dMenu_DmapBg_c::decGoldFrameAlphaRate() {
    f32 rate;
    setGoldAnimation(false);

    if (field_0xdd7 >= g_fmapHIO.mUndisplayFrameNum) {
        field_0xdd7 = g_fmapHIO.mUndisplayFrameNum / 2;
    } 

    field_0xdd7 = 0;
    if (field_0xdd7 == 0) {
        rate = 0.0f;
    } else {
        field_0xdd7--;
        rate = (f32)(field_0xdd7 * field_0xdd7) / (f32)(g_fmapHIO.mUndisplayFrameNum * g_fmapHIO.mUndisplayFrameNum);
    }
    
    setGoldFrameAlphaRate(rate);
}

void dMenu_DmapBg_c::draw() {
    u32 scissor_left;
    u32 scissor_top;
    u32 scissor_width;
    u32 scissor_height;

    J2DOrthoGraph* grafContext = (J2DOrthoGraph*)dComIfGp_getCurrentGrafPort();
    grafContext->setup2D();

    GXGetScissor(&scissor_left, &scissor_top, &scissor_width, &scissor_height);
    grafContext->scissor(field_0xd94, 0.0f, FB_WIDTH, FB_HEIGHT);
    grafContext->setScissor();

    mBaseScreen->draw(field_0xd94, field_0xd98, grafContext);
    dMenu_Dmap_c::myclass->drawFloorScreenBack(mFloorScreen, field_0xd94, field_0xd98, grafContext);

    f32 dVar21 = mDoGph_gInf_c::getWidthF() / FB_WIDTH;
    f32 dVar16 = mDoGph_gInf_c::getHeightF() / FB_HEIGHT;
    mMapScreen[0]->draw(field_0xd94, field_0xd98, grafContext);

    if (mpBackTexture != NULL) {
        J2DPane* center_pane = mMapScreen[0]->search(MULTI_CHAR('center_n'));
        CPaneMgr pane;
        Mtx mtx;
        Vec local_200 = pane.getGlobalVtx(center_pane, &mtx, 0, true, 0);
        Vec local_20c = pane.getGlobalVtx(center_pane, &mtx, 3, true, 0);
        grafContext->scissor(((local_200.x - mDoGph_gInf_c::getMinXF()) / dVar21), ((local_200.y / dVar16) / dVar16),
                             ((local_20c.x - local_200.x) / dVar21), 2.0f + (local_20c.y - local_200.y));
        grafContext->setScissor();

        f32 dVar17 = field_0xd8c / 255.0f;
        JUtility::TColor color_black;
        JUtility::TColor color_white;
        color_black.set(field_0xd91, field_0xd92, field_0xd93, 0xFF);
        color_white.set(field_0xd8d, field_0xd8e, field_0xd8f, 0xFF);
        mpBackTexture->setAlpha(dVar17 * (field_0xdbc * field_0xd9c));

        f32 local_28c = mpBackTexture->getBounds().i.x;

        bool r4 = false;
        if (!g_mapNotMirrored) {
            r4 = true;

            mMapScreen[0]->search(MULTI_CHAR('center_n'));
            mMapScreen[0]->search(MULTI_CHAR('center_n'));

            CPaneMgr mgr;
            Vec local_94 = mgr.getGlobalVtxCenter(mMapPane, true, 0);
            local_28c = (local_94.x * 2.0f) - (local_28c + 0.5f * mpBackTexture->getWidth()) - 0.5f * mpBackTexture->getWidth();
        }

        mpBackTexture->setBlackWhite(color_black, color_white);
        mpBackTexture->draw(local_28c, field_0xd94 + mpBackTexture->getBounds().i.y, mpBackTexture->getWidth(),
                            mpBackTexture->getHeight(), r4, false, false);

        grafContext->scissor(field_0xd94 + mDoGph_gInf_c::getMinXF(),
                             scissor_top, mDoGph_gInf_c::getWidthF(),
                             scissor_height);
        grafContext->setScissor();
    }

    // HD: the map lies on whole pixels of the screen that is drawn
    if (dHd_getDrawScreen() == 1) {
        if (mpMapPicture[1] != NULL && mMapPane != NULL) {
            CPaneMgr map_pane;
            Mtx mtx;
            Vec pos = map_pane.getGlobalVtx(mMapPane, &mtx, 0, true, 0);
            f32 x = (f32)floor((pos.x + 100.0f) * PAD_SCALE_X) * (1.0f / PAD_SCALE_X) - 100.0f + field_0xd94;
            f32 y = (f32)floor(pos.y * PAD_SCALE_Y) * (1.0f / PAD_SCALE_Y) + field_0xd98;
            f32 width = mpMapPicture[1]->getTexture(0)->getWidth() * (1.0f / PAD_SCALE_X);
            f32 height = mpMapPicture[1]->getTexture(0)->getHeight() * (1.0f / PAD_SCALE_Y);
            mpMapPicture[1]->draw(x, y, width, height, false, false, false);
        }
    } else if (mpMapPicture[0] != NULL && mMapPane != NULL) {
        Vec pos = mMapPane->getGlbVtx(0);
        f32 x = (f32)floor((pos.x + 100.0f) * TV_SCALE_X) * (1.0f / TV_SCALE_X) - 100.0f + field_0xd94;
        f32 y = (f32)floor(pos.y * TV_SCALE_Y) * (1.0f / TV_SCALE_Y) + field_0xd98;
        f32 width = mpMapPicture[0]->getTexture(0)->getWidth() * (1.0f / TV_SCALE_X);
        f32 height = mpMapPicture[0]->getTexture(0)->getHeight() * (1.0f / TV_SCALE_Y);
        mpMapPicture[0]->draw(x, y, width, height, false, false, false);
    }

    mMapScreen[1]->draw(field_0xd94, field_0xd98, grafContext);

    J2DPane* center_pane = mMapScreen[1]->search(MULTI_CHAR('center_n'));
    CPaneMgr pane;
    Mtx local_110;
    Vec local_218 = pane.getGlobalVtx(center_pane, &local_110, 0, true, 0);
    Vec local_224 = pane.getGlobalVtx(center_pane, &local_110, 3, true, 0);
    f32 local_294 = ((local_218.x - mDoGph_gInf_c::getMinXF()) / dVar21);
    f32 local_298 = ((local_218.y / dVar16) / dVar16);
    f32 local_29c = ((local_224.x - local_218.x) / dVar21);
    f32 local_2a0 = 2.0f + (local_224.y - local_218.y);
    grafContext->scissor(local_294, local_298, local_29c, local_2a0);
    grafContext->setScissor();

    Vec local_26c = pane.getGlobalVtx(mMapPane, &local_110, 0, true, 0);
    drawIcon(local_26c.x + field_0xd94, local_26c.y, field_0xda8, 1.0f);
    grafContext->scissor(field_0xd94 + mDoGph_gInf_c::getMinXF(), scissor_top, mDoGph_gInf_c::getWidthF(), scissor_height);
    grafContext->setScissor();
    grafContext->scissor(scissor_left, scissor_top, scissor_width, scissor_height);
    grafContext->setScissor();

    if (field_0xdda != 0 && mpMeterHaihai != NULL) {
        mpMeterHaihai->setScale(0.7f);
        mpMeterHaihai->drawHaihai(field_0xdda,
            -8.0f + (local_224.x + local_218.x) / 2,
            (local_224.y + local_218.y) / 2,
            -125.0f + (local_224.x - local_218.x), 
            -35.0f + (local_224.y - local_218.y));
    }

    dMenu_Dmap_c::myclass->drawFloorScreenTop(mFloorScreen, field_0xd94, field_0xd98, grafContext);

    if (0.0f == field_0xd94 && 0.0f == field_0xd98) {
        drawCursor();
    }

    if (mDecorateScreen != NULL) {
        mDecorateScreen->draw(field_0xd94, field_0xd98, grafContext);
    }

    if (field_0xdd0 != 0 && mpItemExplain != NULL) {
        mpItemExplain->draw(grafContext);
    }

    if (mButtonScreen != NULL) {
        mButtonScreen->draw(field_0xd94, field_0xd98, grafContext);
    }
    grafContext->scissor(scissor_left, scissor_top, scissor_width, scissor_height);
    grafContext->setScissor();
    grafContext->setup2D();
}

void dMenu_DmapBg_c::update() {
    if (mpArchiveMount != NULL) {
        if (mpArchiveMount->sync() && mpArchive == NULL) {
            mpArchive = mpArchiveMount->getArchive();
            mpArchiveMount->destroy();
            mpArchiveMount = NULL;

            ResTIMG* mp_image = (ResTIMG*)mpArchive->getResource("tex/bg.bti");
            JUT_ASSERT(2321, mp_image != NULL);

            mpBackTexture = new J2DPicture(mp_image);
            JUT_ASSERT(2323, mpBackTexture != NULL);

            void* spec = mpArchive->getResource("spec/spec.dat");
            memcpy(&field_0xd80, spec, 20);
        }
    }

    if (mpBackTexture != NULL && field_0xdbc < 255.0f) {
        field_0xdbc += 25.5f;
        if (field_0xdbc > 255.0f) {
            field_0xdbc = 255.0f;
        }
    }
}

void dMenu_DmapBg_c::calcCursor() {}

void dMenu_DmapBg_c::drawCursor() {
    mpDrawCursor->draw();
}

dMenu_Dmap_c::dMenu_Dmap_c(JKRExpHeap* param_1, STControl* param_2, CSTControl* param_3,
                           u8 param_4, u8 param_5) {
    dMeter2Info_setMapDrugFlag(0);
    dMenu_Dmap_c::myclass = this;
    dMw_openMenuUi();
    if (l_dmapUi.mpEntry == NULL) {
        dHdUiHandle_c handle;
        handle.mpName = "Map";
        handle.field_0x08 = 0;
        g_dHdUiMgr->find(&handle, "Map");
        l_dmapUi = handle;
        l_dmapCursor = dInputAction_c("MapCursor");
        l_dmapScroll = dInputAction_c("MapScroll");
        l_dmapUp = dInputAction_c("MapMenuUp");
        l_dmapDown = dInputAction_c("MapMenuDown");
        l_dmapLeft = dInputAction_c("MapMenuLeft");
        l_dmapRight = dInputAction_c("MapMenuRight");
    }
    g_dHdUiMgr->regist(&l_dmapUi);

    field_0xe8 = param_1;
    mpStick = param_2;
    mpCStick = param_3;
    mZoomState = param_4;
    mpDrawBg = NULL;
    mDmapHeap = NULL;
    mItemTexBuf = NULL;
    mSelStick = NULL;
    field_0x94 = NULL;
    m_itemSubProcess = 0;

    for (int i = 0; i < 8; i++) {
        mSelFloor[i] = NULL;
    }

    for (int i = 0; i < 8; i++) {
        mSelFloor[i] = NULL;
        mIconLinkPos[i] = NULL;
        mIconBossPos[i] = NULL;
    }

    for (int i = 0; i < 2; i++) {
        mStayIcon[i] = NULL;
    }

    field_0x10 = NULL;
    for (int i = 0; i < 3; i++) {
        field_0x7c[i] = NULL;
        field_0x88[i]=  NULL;
    }

    field_0x98 = NULL;
    mMapCtrl[0] = NULL;
    mMapCtrl[1] = NULL;
    field_0x144 = 0.0f;
    field_0x148 = 0.0f;
    field_0x181 = 0;

    if (param_5 == 1) {
        field_0x104 = -mDoGph_gInf_c::getWidthF();
        field_0x108 = 0.0f;
    } else if (param_5 == 3) {
        field_0x104 = mDoGph_gInf_c::getWidthF();
        field_0x108 = 0.0f;
    } else if (param_5 == 2) {
        field_0x104 = 0.0f;
        field_0x108 = -mDoGph_gInf_c::getHeightF();
    } else if (param_5 == 0) {
        field_0x104 = 0.0f;
        field_0x108 = mDoGph_gInf_c::getHeightF();
    } else {
        field_0x104 = 0.0f;
        field_0x108 = 0.0f;
    }

    field_0x10c = 0.0f;
    field_0x110 = 0.0f;
    field_0x134 = 0.0f;
    field_0x138 = 0.0f;
    field_0x13c = 0.0f;
    field_0x140 = 0.0f;
    mInOutDir = param_5;
    field_0x164 = 0;
    field_0x185 = 0;
    field_0x180 = 0;
    mMapCtrl[0] = NULL;
    mMapCtrl[1] = NULL;
    mpDresArchiveMount = 0;
    mpDresArchive = 0;
}

void dMenu_Dmap_c::screenInit() {
    static u64 const floor_tag[8] = {MULTI_CHAR('floor7_n'), MULTI_CHAR('floor0_n'), MULTI_CHAR('floor1_n'), MULTI_CHAR('floor2_n'),
                                     MULTI_CHAR('floor3_n'), MULTI_CHAR('floor4_n'), MULTI_CHAR('floor5_n'), MULTI_CHAR('floor6_n')};
    static u64 const Nfloor_tag[] = {MULTI_CHAR('N_floor7'), MULTI_CHAR('N_floor0'), MULTI_CHAR('N_floor1'), MULTI_CHAR('N_floor2'),
                                     MULTI_CHAR('N_floor3'), MULTI_CHAR('N_floor4'), MULTI_CHAR('N_floor5'), MULTI_CHAR('N_floor6')};
    static u64 const icon_tag[8] = {MULTI_CHAR('ico_set7'), MULTI_CHAR('ico_set0'), MULTI_CHAR('ico_set1'), MULTI_CHAR('ico_set2'),
                                    MULTI_CHAR('ico_set3'), MULTI_CHAR('ico_set4'), MULTI_CHAR('ico_set5'), MULTI_CHAR('ico_set6')};
    static u64 const boss_tag[8] = {MULTI_CHAR('ic_st_b7'), MULTI_CHAR('ic_st_b0'), MULTI_CHAR('ic_st_b1'), MULTI_CHAR('ic_st_b2'),
                                    MULTI_CHAR('ic_st_b3'), MULTI_CHAR('ic_st_b4'), MULTI_CHAR('ic_st_b5'), MULTI_CHAR('ic_st_b6')};
    static u64 const stay_tag[2] = {MULTI_CHAR('rink_nul'), MULTI_CHAR('boss_nul')};
    static u64 const waku_tag[3] = {MULTI_CHAR('gray_map'), MULTI_CHAR('gray_con'), MULTI_CHAR('gray_key')};
    static u64 const key_tag[3] = {MULTI_CHAR('key_00'), MULTI_CHAR('key_01'), MULTI_CHAR('key_02')};
    static u64 const item_tag[3] = {MULTI_CHAR('map000'), MULTI_CHAR('con000'), MULTI_CHAR('i_key_n')};

    field_0x10 = new CPaneMgr(mpDrawBg->mBaseScreen, MULTI_CHAR('floo_s_n'), 0, NULL);

    for (int i = 0; i < 8; i++) {
        field_0x114[i] = 0.0f;
        mSelFloor[i] = new CPaneMgr(mpDrawBg->mFloorScreen, floor_tag[i], 3, NULL);
        JUT_ASSERT(2654, mSelFloor[i] != NULL);
        mIconLinkPos[i] = new CPaneMgr(mpDrawBg->mFloorScreen, icon_tag[i], 0, NULL);
        JUT_ASSERT(2657, mIconLinkPos[i] != NULL);
        mIconBossPos[i] = new CPaneMgr(mpDrawBg->mFloorScreen, boss_tag[i], 0, NULL);
        JUT_ASSERT(2660, mIconBossPos[i] != NULL);
    }

    for (int i = 0; i < 2; i++) {
        mStayIcon[i] = new CPaneMgr(mpDrawBg->mFloorScreen, stay_tag[i], 0, NULL);
        JUT_ASSERT(2665, mStayIcon[i] != NULL);
        mStayIcon[i]->hide();

        field_0x14c[i] = mStayIcon[i]->getGlobalVtxCenter(true, 0);

        if (i == 0) {
            mpDrawBg->mFloorScreen->search('wolf')->move((f32)mpDrawBg->mFloorScreen->search('rink')->getBounds().i.x, (f32)mpDrawBg->mFloorScreen->search('rink')->getBounds().i.y);

            if (daPy_py_c::checkNowWolf()) {
                mpDrawBg->mFloorScreen->search('wolf')->show();
                mpDrawBg->mFloorScreen->search('rink')->hide();
            } else {
                mpDrawBg->mFloorScreen->search('wolf')->hide();
                mpDrawBg->mFloorScreen->search('rink')->show();

                if (!g_mapNotMirrored) {
                    ((J2DPicture*)mpDrawBg->mFloorScreen->search('rink'))->setMirror(J2DMirror_X);
                }
            }
        }
    }

    for (int i = 0; i < 8; i++) {
        if (i >= (mFloorAll - mBottomFloor) + 1) {
            mSelFloor[i]->hide();
            mpDrawBg->mFloorScreen->search(Nfloor_tag[i])->hide();
        } else  if (i == getCurFloorPos()) {
            mSelFloor[i]->getPanePtr()->scale(1.0f, 1.0f);
            mSelFloor[i]->setAlpha(0xFF);
        } else {
            mSelFloor[i]->getPanePtr()->scale(0.9f, 0.9f);
            mSelFloor[i]->setAlpha(0x80);
        }
    }

    f32 var_f29;
    f32 var_f28 = 7.0f;

    var_f29 = mpDrawBg->mFloorScreen->search(MULTI_CHAR('s_n_all'))->getHeight();
    f32 var_f30 = mSelFloor[0]->getPanePtr()->getHeight();

    f32 var_f27 = mFloorAll - mBottomFloor + 1;

    f32 var_f26 = (var_f27 * var_f30) + ((var_f27 - 1.0f) * var_f28);

    f32 var_f31 = -(var_f29 * 0.5f - ((var_f29 - var_f26) * 0.5f + (var_f30 * 0.5f)));

    for (int i = mFloorAll - mBottomFloor; i >= 0; i--) {
        mSelFloor[i]->getPanePtr()->translate(mSelFloor[i]->getPanePtr()->getTranslateX(), var_f31);
        var_f31 += var_f30 + var_f28;
    }
    
    field_0x10->getPanePtr()->translate(mSelFloor[getCurFloorPos()]->getPanePtr()->getTranslateX(), mSelFloor[getCurFloorPos()]->getPanePtr()->getTranslateY());
    iconMoveCalc();
    Vec local_b0 = mSelFloor[getDefaultCurFloorPos()]->getGlobalVtxCenter(true, 0);
    mpDrawBg->mpDrawCursor->setPos(local_b0.x + field_0x104, local_b0.y, mSelFloor[getDefaultCurFloorPos()]->getPanePtr(), true);
    field_0x94 = new CPaneMgr(mpDrawBg->mBaseScreen, MULTI_CHAR('item_s_n'), 0, NULL);
    field_0x7c[0] = new CPaneMgr(mpDrawBg->mBaseScreen, MULTI_CHAR('N_map'), 3, NULL);  // HD: other names
    field_0x7c[1] = new CPaneMgr(mpDrawBg->mBaseScreen, MULTI_CHAR('N_con'), 3, NULL);
    field_0x7c[2] = new CPaneMgr(mpDrawBg->mBaseScreen, MULTI_CHAR('N_key'), 3, NULL);
    field_0x88[0] = new CPaneMgr(mpDrawBg->mBaseScreen, MULTI_CHAR('map000'), 3, NULL);
    if (!g_mapNotMirrored) {
        ((J2DPicture*)field_0x88[0]->getPanePtr())->setMirror(J2DMirror_X);
    }
    field_0x88[1] = new CPaneMgr(mpDrawBg->mBaseScreen, MULTI_CHAR('con000'), 3, NULL);

    if (dStage_stagInfo_GetSaveTbl(dComIfGp_getStageStagInfo()) == dStage_SaveTbl_LV2) {
        field_0x88[2] = new CPaneMgr(mpDrawBg->mBaseScreen, MULTI_CHAR('i_key_n'), 3, NULL);
    } else if (dStage_stagInfo_GetSaveTbl(dComIfGp_getStageStagInfo()) == dStage_SaveTbl_LV5) {
        field_0x88[2] = new CPaneMgr(mpDrawBg->mBaseScreen, MULTI_CHAR('lv5_k_n'), 3, NULL);
    } else {
        field_0x88[2] = new CPaneMgr(mpDrawBg->mBaseScreen, MULTI_CHAR('nor_k_n'), 3, NULL);
    }

    for (int i = 0; i < 3; i++) {
        field_0x88[i]->scale(0.9f, 0.9f);
    }

    if (dStage_stagInfo_GetSaveTbl(dComIfGp_getStageStagInfo()) == dStage_SaveTbl_LV2) {
        mpDrawBg->mBaseScreen->search(MULTI_CHAR('lv5_k_n'))->hide();
        mpDrawBg->mBaseScreen->search(MULTI_CHAR('nor_k_n'))->hide();

        u8 key_num = 0;
        if (checkItemGet(dItemNo_L2_KEY_PIECES1_e, 1)) {
            key_num = 1;
        }
        if (checkItemGet(dItemNo_L2_KEY_PIECES2_e, 1)) {
            key_num++;
        }
        if (checkItemGet(dItemNo_L2_KEY_PIECES3_e, 1)) {
            key_num++;
        }

        for (int i = 0; i < 3; i++) {
            if (i == key_num - 1) {
                mpDrawBg->mBaseScreen->search(key_tag[i])->show();
            } else {
                mpDrawBg->mBaseScreen->search(key_tag[i])->hide();
            }
        }

        if (key_num != 0) {
            field_0x174[2] = 0x26;
        } else {
            field_0x174[2] = 0;
        }

        if (key_num == 0 || dMeter2Info_isTempBit(0)) {
            mpDrawBg->mBaseScreen->search(MULTI_CHAR('key_n_n'))->hide();
        } else {
            ResTIMG* tex = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', dMeter2Info_getNumberTextureName(key_num));
            ((J2DPicture*)mpDrawBg->mBaseScreen->search(MULTI_CHAR('c_n_2_s')))->changeTexture(tex, 0);
            ((J2DPicture*)mpDrawBg->mBaseScreen->search(MULTI_CHAR('c_n_2')))->changeTexture(tex, 0);
            tex = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', dMeter2Info_getNumberTextureName(3));
            ((J2DPicture*)mpDrawBg->mBaseScreen->search(MULTI_CHAR('c_n_1_s')))->changeTexture(tex, 0);
            ((J2DPicture*)mpDrawBg->mBaseScreen->search(MULTI_CHAR('c_n_1')))->changeTexture(tex, 0);
        }
    } else if (dStage_stagInfo_GetSaveTbl(dComIfGp_getStageStagInfo()) == dStage_SaveTbl_LV5) {
        mpDrawBg->mBaseScreen->search(MULTI_CHAR('i_key_n'))->hide();
        mpDrawBg->mBaseScreen->search(MULTI_CHAR('nor_k_n'))->hide();
        mpDrawBg->mBaseScreen->search(MULTI_CHAR('key_n_n'))->hide();

        u8 itemNo = dItemNo_NONE_e;
        field_0x174[2] = 0;

        if (g_fmapHIO.mMapIconHIO.mLV5DungeonItemDebug) {
            itemNo = g_fmapHIO.mMapIconHIO.mLV5DungeonItem;
            if (itemNo != dItemNo_NONE_e) {
                field_0x174[2] = itemNo;
            }
        } else {
            if (dComIfGs_isDungeonItemBossKey()) {
                itemNo = dItemNo_LV5_BOSS_KEY_e;
                field_0x174[2] = (u8)dComIfGs_isDungeonItemBossKey() ? dItemNo_LV5_BOSS_KEY_e : 0;
                                                                    /* dSv_event_flag_c::F_0003 - Snowpeak Ruins - Handed over 
                                                                                                  tomato puree and left room */
            } else if (checkItemGet(dItemNo_TOMATO_PUREE_e, 1) && !dComIfGs_isEventBit(2)) {
                itemNo = dItemNo_TOMATO_PUREE_e;
                field_0x174[2] = dItemNo_TOMATO_PUREE_e;
                                                             /* dSv_event_flag_c::F_0004 - Snowpeak Ruins - Handed over secret 
                                                                                           ingredient and left room */
            } else if (checkItemGet(dItemNo_TASTE_e, 1) && !dComIfGs_isEventBit(1)) {
                itemNo = dItemNo_TASTE_e;
                field_0x174[2] = dItemNo_TASTE_e;
            }
        }

        switch (itemNo) {
        case dItemNo_TOMATO_PUREE_e:
        case dItemNo_TASTE_e:
            // HD: the buffer is made only when it is needed
            mItemTexBuf = (u8*)mDmapHeap->alloc(0x10000, 0x20);
            dMeter2Info_readItemTexture(itemNo, false, mItemTexBuf,
                                        (J2DPicture*)mpDrawBg->mBaseScreen->search(MULTI_CHAR('lv5_boss')), NULL, NULL, NULL, NULL,
                                        NULL, NULL, -1);
            break;
        }
    } else {
        mpDrawBg->mBaseScreen->search(MULTI_CHAR('i_key_n'))->hide();
        mpDrawBg->mBaseScreen->search(MULTI_CHAR('lv5_k_n'))->hide();
        mpDrawBg->mBaseScreen->search(MULTI_CHAR('key_n_n'))->hide();
        field_0x174[2] = (u8)dComIfGs_isDungeonItemBossKey() ? dItemNo_BOSS_KEY_e : 0;
    }

    field_0x174[0] = (u8)dComIfGs_isDungeonItemMap() ? dItemNo_MAP_e : 0;
    field_0x174[1] = (u8)dComIfGs_isDungeonItemCompass() ? dItemNo_COMPUS_e : 0;
    field_0x177 = 0;

    int bVar6 = 0;
    for (int i = 0; i < 3; i++) {
        if (field_0x174[i] != 0) {
            if (!bVar6) {
                field_0x177 = i;
                bVar6 = 1;
            }
            field_0x88[i]->getPanePtr()->scale(0.9f, 0.9f);
        } else {
            mpDrawBg->mBaseScreen->search(item_tag[i])->hide();
            mpDrawBg->mBaseScreen->search(waku_tag[i])->hide();

            if (i == 2) {
                mpDrawBg->mBaseScreen->search(MULTI_CHAR('lv5_k_n'))->hide();
                mpDrawBg->mBaseScreen->search(MULTI_CHAR('nor_k_n'))->hide();
                mpDrawBg->mBaseScreen->search(MULTI_CHAR('key_n_n'))->hide();
            }
        }
    }

    if (bVar6 == true) {
        field_0x94->getPanePtr()->translate(field_0x7c[field_0x177]->getPanePtr()->getTranslateX(), field_0x7c[field_0x177]->getPanePtr()->getTranslateY());
    }

    field_0x94->hide();
    field_0x98 = new CPaneMgr(mpDrawBg->mBaseScreen, MULTI_CHAR('so_s_n'), 0, NULL);
    field_0x98->hide();
}

void dMenu_Dmap_c::getPlayerIconPos(s8 i_floorNo, f32 param_2) {
    if (i_floorNo == field_0x172) {
        f32 pos_x;
        f32 pos_y;
        s16 rotation;
        mMapCtrl[0]->getPlayerDrawInfo(&pos_x, &pos_y, &rotation);
        mpDrawBg->setIconInfo(ICON_LINK_e, pos_x, pos_y, param_2, cM_sht2d(rotation), 1.0f, 1);
    }
}

void dMenu_Dmap_c::getIconPos(s8 i_floorNo, f32 param_2) {
    f32 pos_x;
    f32 pos_y;
    f32 map_width = mpDrawBg->getMapWidth();
    f32 map_height = mpDrawBg->getMapHeight();
    s8 cStack_45;

    mMapCtrl[0]->initGetTreasureList(1, i_floorNo);
    while (true) {
        if (!mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, &cStack_45, NULL, NULL)) {
            break;
        }
        mpDrawBg->setIconInfo(ICON_DUNGEON_ENTER_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
    }

    mMapCtrl[0]->initGetTreasureList(8, i_floorNo);
    while (true) {
        if (!mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, &cStack_45, NULL, NULL)) {
            break;
        }
        mpDrawBg->setIconInfo(ICON_LV8_WARP_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
    }

    // HD: grass, the place of the last save and the games
    mMapCtrl[0]->initGetTreasureList(17, i_floorNo);
    while (mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, &cStack_45, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_GRASS_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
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
        mMapCtrl[0]->cnvPosTo2Dpos(pos.x, pos.z, &pos.x, &pos.z);
        mpDrawBg->setIconInfo(ICON_SAVE_e, pos.x, pos.z, param_2, 0.0f, 1.0f, 1);
    }

    mMapCtrl[0]->initGetTreasureList(18, i_floorNo);
    while (mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, &cStack_45, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_GAME_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
    }

    mMapCtrl[0]->initGetTreasureList(3, i_floorNo);
    if (mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL) == 1) {
        mpDrawBg->setIconInfo(ICON_BOSS_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
    }

    mMapCtrl[0]->initGetTreasureList(0, i_floorNo);
    while (true) {
        if (!mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
            break;
        }
        mpDrawBg->setIconInfo(ICON_TREASURE_CHEST_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
    }

    mMapCtrl[0]->initGetTreasureList(5, i_floorNo);
    while (true) {
        if (!mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
            break;
        }
        mpDrawBg->setIconInfo(ICON_DESTINATION_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
    }

    mMapCtrl[0]->initGetTreasureList(19, i_floorNo);
    while (mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, &cStack_45, NULL, NULL)) {
        mpDrawBg->setIconInfo(ICON_DESTINATION_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
    }

    if (dComIfGp_isLightDropMapVisible()) {
        mMapCtrl[0]->initGetTreasureList(4, i_floorNo);
        while (true) {
            if (!mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
                break;
            }
            mpDrawBg->setIconInfo(ICON_LIGHT_DROP_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
        }
    }

    mMapCtrl[0]->initGetTreasureList(12, i_floorNo);
    while (true) {
        if (!mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
            break;
        }
        mpDrawBg->setIconInfo(ICON_LIGHT_BALL_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
    }

    mMapCtrl[0]->initGetTreasureList(11, i_floorNo);
    while (true) {
        if (!mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
            break;
        }
        mpDrawBg->setIconInfo(ICON_CANNON_BALL_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
    }

    mMapCtrl[0]->initGetTreasureList(2, i_floorNo);
    while (true) {
        if (!mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
            break;
        }
        mpDrawBg->setIconInfo(ICON_KEY_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
    }

    mMapCtrl[0]->initGetTreasureList(9, i_floorNo);
    while (true) {
        if (!mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
            break;
        }
        mpDrawBg->setIconInfo(ICON_MONKEY_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
    }

    mMapCtrl[0]->initGetTreasureList(15, i_floorNo);
    while (true) {
        if (!mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, NULL, NULL, NULL)) {
            break;
        }
        mpDrawBg->setIconInfo(ICON_COPY_STATUE_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
    }

    mMapCtrl[0]->initGetTreasureList(16, i_floorNo);
    s16 rotation;
    u8 swbit;
    s8 roomNo;
    while (true) {
        if (!mMapCtrl[0]->getTreasureList(&pos_x, &pos_y, NULL, &swbit, &roomNo)) {
            break;
        }
        if (swbit == 0xFF || (swbit != 0xFF && dComIfGs_isSwitch(swbit, (int)roomNo))) {
            mpDrawBg->setIconInfo(ICON_OOCCOO_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
        } else {
            mpDrawBg->setIconInfo(ICON_OOCCOO_JR_e, pos_x, pos_y, param_2, 0.0f, 1.0f, 1);
        }
    }

    s32 drawInfo = mMapCtrl[0]->getRestartDrawInfo(&pos_x, &pos_y, &rotation);
    if (drawInfo == i_floorNo) {
        mpDrawBg->setIconInfo(ICON_LINK_ENTER_e, pos_x, pos_y, param_2, cM_sht2d(rotation), 1.0f, 1);
    }

    getPlayerIconPos(i_floorNo, param_2);
}

dMenu_Dmap_c::~dMenu_Dmap_c() {
    s32 iVar2 = field_0xe8->getTotalFreeSize();
    field_0xe8->getFreeSize();
    dMw_closeMenuUi();
    g_dHdUiMgr->release(&l_dmapUi);
    s32 iVar4 = field_0xe8->getTotalFreeSize();

    if (mpDrawBg != NULL) {
        delete mpDrawBg;
        mpDrawBg = NULL;
    }

    if (mDmapHeap != NULL && mItemTexBuf != NULL) {
        mDmapHeap->free(mItemTexBuf);
        mItemTexBuf = NULL;
    }

    OS_REPORT("mpDrawBg free ==================> %d bytes use,  %d bytes remain\n",
              field_0xe8->getTotalFreeSize() - iVar4, field_0xe8->getTotalFreeSize());

    if (mSelStick != NULL) {
        delete mSelStick;
    }

    if (field_0x94 != NULL) {
        delete field_0x94;
    }

    for (int i = 0; i < 8; i++) {
        if (mSelFloor[i] != NULL) {
            delete mSelFloor[i];
            mSelFloor[i] = NULL;
        }
        if (mIconLinkPos[i] != NULL) {
            delete mIconLinkPos[i];
            mIconLinkPos[i] = NULL;
        }
        if (mIconBossPos[i] != NULL) {
            delete mIconBossPos[i];
            mIconBossPos[i] = NULL;
        }
    }

    for (int i = 0; i < 2; i++) {
        if (mStayIcon[i] != NULL) {
            delete mStayIcon[i];
            mStayIcon[i] = NULL;
        }
    }

    if (field_0x10 != NULL) {
        delete field_0x10;
    }

    for (int i = 0; i < 3; i++) {
        if (field_0x7c[i] != NULL) {
            delete field_0x7c[i];
            field_0x7c[i] = NULL;
        }
        if (field_0x88[i] != NULL) {
            delete field_0x88[i];
            field_0x88[i] = NULL;
        }
    }

    if (field_0x98 != NULL) {
        delete field_0x98;
    }

    for (int i = 0; i < 2; i++) {
        if (mMapCtrl[i] != NULL) {
            mMapCtrl[i]->_delete();
            delete mMapCtrl[i];
            mMapCtrl[i] = NULL;
        }
    }

    if (mpDresArchiveMount != NULL) {
        JKRUnmountArchive(mpDresArchiveMount->getArchive());
        mpDresArchiveMount->destroy();
        mpDresArchiveMount = NULL;
    }

    if (mpDresArchive != NULL) {
        JKRUnmountArchive(mpDresArchive);
        mpDresArchive = NULL;
    }

    if (mDmapHeap != NULL) {
        mDoExt_destroyExpHeap(mDmapHeap);
        mDmapHeap = NULL;
    }

    dMeter2Info_setMapDrugFlag(false);
    OS_REPORT("MenuDmap free ==================> %d bytes use,  %d bytes remain\n",
              field_0xe8->getTotalFreeSize() - iVar2, field_0xe8->getTotalFreeSize());

    field_0xe8->getFreeSize();
    dMenu_Dmap_c::myclass = NULL;
}

s8 dMenu_Dmap_c::getCurFloorPos() {
    s8 i_floor = field_0x16c - mBottomFloor;
    JUT_ASSERT(3393, i_floor >= 0 && i_floor < (8));
    return i_floor;
}

s8 dMenu_Dmap_c::getDefaultCurFloorPos() {
    return getCurFloorPos();
}

void dMenu_Dmap_c::iconMoveCalc() {
    s32 iVar7 = ((s16)field_0x172 - (s16)mBottomFloor);
    mStayIcon[0]->show();

    Vec local_3c = field_0x14c[0];
    Vec local_6c = mIconLinkPos[iVar7]->getGlobalVtxCenter(true, 0);
    mStayIcon[0]->paneTrans(local_6c.x - local_3c.x, local_6c.y - local_3c.y);

    // !@bug Uses ScaleX for y coordinate
    f32 yscale = mSelFloor[iVar7]->getPanePtr()->getScaleX();
    f32 xscale = mSelFloor[iVar7]->getPanePtr()->getScaleX();
    mStayIcon[0]->scale(xscale, yscale);

    if (field_0x173 != -99) {
        iVar7 = field_0x173 - (s16)mBottomFloor;
        mStayIcon[1]->show();

        Vec local_54 = field_0x14c[1];
        Vec local_78 = mIconBossPos[iVar7]->getGlobalVtxCenter(true, 0);
        mStayIcon[1]->paneTrans(local_78.x - local_54.x, local_78.y - local_54.y);
        // HD: in the size of the floor the boss is on
        f32 boss_scale = mSelFloor[iVar7]->getPanePtr()->getScaleX();
        mStayIcon[1]->scale(boss_scale, boss_scale);
    }
}

void dMenu_Dmap_c::drawFloorScreenBack(J2DScreen* i_screen, f32 i_transX, f32 i_transY,
                                       J2DOrthoGraph* i_ortho) {
    for (int i = 0; i < getFloorAll(); i++) {
        if (i == getCurFloorPos() && 0.0f == field_0x114[i]) {
            mSelFloor[i]->hide();
        } else {
            mSelFloor[i]->show();
        }
    }

    if (field_0x172 - mBottomFloor == getCurFloorPos()) {
        mStayIcon[0]->hide();
    } else {
        mStayIcon[0]->show();
    }

    if (field_0x173 != -99) {
        if (field_0x173 - mBottomFloor == getCurFloorPos()) {
            mStayIcon[1]->hide();
        } else {
            mStayIcon[1]->show();
        }
    }

    i_screen->draw(i_transX, i_transY, i_ortho);
}

void dMenu_Dmap_c::drawFloorScreenTop(J2DScreen* i_screen, f32 i_transX, f32 i_transY,
                                      J2DOrthoGraph* i_ortho) {
    for (int i = 0; i < getFloorAll(); i++) {
        if (i == getCurFloorPos() && 0.0f == field_0x114[i]) {
            mSelFloor[i]->show();
        } else {
            mSelFloor[i]->hide();
        }
    }

    if (field_0x172 - mBottomFloor == getCurFloorPos()) {
        mStayIcon[0]->show();
    } else {
        mStayIcon[0]->hide();
    }

    if (field_0x173 != -99) {
        if (field_0x173 - mBottomFloor == getCurFloorPos()) {
            mStayIcon[1]->show();
        } else {
            mStayIcon[1]->hide();
        }
    }

    i_screen->draw(i_transX, i_transY, i_ortho);
}

bool dMenu_Dmap_c::isMapMoveState() {
    field_0x184 = true;
    if (mMapCtrl[0]->getDisableZoomMoveFlgX() == true && mMapCtrl[0]->getDisableZoomMoveFlgZ() == true) {
        field_0x184 = false;
    }

    #if PLATFORM_WII
    if(m_process == 0) {
        field_0x184 = false;
    }
    #endif

    return field_0x184;
}

void dMenu_Dmap_c::floorChangeMode() {
    if (field_0x16d > field_0x16c) {
        field_0x16e = field_0x16c;
        field_0x179 = mSelStick->getYwaitTimer();
        s8 dVar1 = field_0x16d - field_0x16c;
        field_0x16c = field_0x16d;
        mMapCtrl[0]->setPlusNowStayFloorNo(dVar1, field_0x179);
        mMapCtrl[1]->setPlusNowStayFloorNo(dVar1, field_0x179);
        field_0x17d = 1;
    } else {
        field_0x16e = field_0x16c;
        field_0x179 = mSelStick->getYwaitTimer();
        field_0x17d = 1;
        s8 dVar1 = field_0x16d - field_0x16c;
        field_0x16c = field_0x16d;
        mMapCtrl[0]->setPlusNowStayFloorNo(dVar1, field_0x179);
        mMapCtrl[1]->setPlusNowStayFloorNo(dVar1, field_0x179);
    }

    field_0x185 = 0;

    #if PLATFORM_WII
        if(dComIfGs_getOptPointer()) return;
    #endif

    if (mZoomState != 0) {
        mpDrawBg->setAButtonString(0);
        mpDrawBg->setBButtonString(0x522);
    } else {
        mpDrawBg->setAButtonString(0x527);
        mpDrawBg->setBButtonString(0x3f9);
    }
}

void dMenu_Dmap_c::_create() {
    u32 sp30 = field_0xe8->getTotalFreeSize();
    OS_REPORT("MenuDmap create前 最大===========> %d bytes max\n", field_0xe8->getFreeSize());
    OS_REPORT("MenuDmap create前================> %d bytes remain\n", sp30);

    mDmapHeap = JKRCreateExpHeap(field_0xe8->getFreeSize() - 0x10, field_0xe8, false);
    JUT_ASSERT(3732, mDmapHeap != NULL);
    JKRHeap* heap = mDoExt_setCurrentHeap(mDmapHeap);
    u32 sp28 = mDmapHeap->getTotalFreeSize();
    
    mMapCtrl[0] = new dMenu_DmapMapCtrl_c();
    JUT_ASSERT(3739, mMapCtrl[0] != NULL);
    mMapCtrl[1] = new dMenu_DmapMapCtrl_c();

    mCMessageNum = 0;
    mJMessageNum = 0;

    field_0x184 = true;
    if (mMapCtrl[0]->getDisableZoomMoveFlgX() == true && mMapCtrl[0]->getDisableZoomMoveFlgZ() == true) {
        field_0x184 = false;
    }

    mSelStick = new STControl(5, 2, 1, 1, 0.9f, 0.5f, 0, 0x800);
    JUT_ASSERT(3753, mSelStick != NULL);
    mSelStick->setFirstWaitTime(8);

    u32 sp24 = field_0xe8->getTotalFreeSize();
    mpDrawBg = new dMenu_DmapBg_c(mDmapHeap, mpStick);
    JUT_ASSERT(3763, mpDrawBg != NULL);

    if (mZoomState) {
        if (POINTER_OPT == 0) {
            mpDrawBg->setAButtonString(0);
            mpDrawBg->setBButtonString(0x522);
        }

        mCMessageNum = 0x37B;
        mJMessageNum = 0x569;
    } else {
        if (POINTER_OPT == 0) {
            mpDrawBg->setAButtonString(0x527);
            mpDrawBg->setBButtonString(0x3F9);
        }

        mCMessageNum = 0;
        mJMessageNum = 0;
    }

    OS_REPORT("mpDrawBg create==================> %d bytes use,  %d bytes remain\n", sp24 - field_0xe8->getTotalFreeSize(), field_0xe8->getTotalFreeSize());

    if (dMeter2Info_getMapStatus() == 6) {
        s8 sp8 = 0;
        if (dComIfGs_isSaveSwitch(0x67)) {
            sp8++;
        } else if (dComIfGs_isSaveSwitch(0x66) || dComIfGs_isSaveSwitch(0x65)) {
            
        }

        for (int i = 0; i < 2; i++) {
            mMapCtrl[i]->_create(mpDrawBg->getMapWidth() * (i == 0 ? TV_SCALE_X : PAD_SCALE_X),
                                 mpDrawBg->getMapHeight() * (i == 0 ? TV_SCALE_Y : PAD_SCALE_Y),
                                 mpDrawBg->getMapWidth(), mpDrawBg->getMapHeight(), sp8, mpBinData, false);
        }
        m_process = 4;
    } else {
        for (int i = 0; i < 2; i++) {
            mMapCtrl[i]->_create(mpDrawBg->getMapWidth() * (i == 0 ? TV_SCALE_X : PAD_SCALE_X),
                                 mpDrawBg->getMapHeight() * (i == 0 ? TV_SCALE_Y : PAD_SCALE_Y),
                                 mpDrawBg->getMapWidth(), mpDrawBg->getMapHeight(), mpBinData, false);
        }
        m_process = 1;
    }

    field_0x16c = mMapCtrl[0]->getNowStayFloorNo();
    field_0x172 = mMapCtrl[0]->getPlayerStayFloorNo();
    field_0x16d = field_0x16c;
    field_0x16f = field_0x16c;
    field_0x16a = 0;

    mpDrawBg->setDPDFloorSelCurPos(field_0x172);
    mFloorAll = mMapCtrl[0]->getTopFloorNo();
    mBottomFloor = mMapCtrl[0]->getBottomFloorNo();
    field_0x173 = 0x9D;

    int floorNo;
    if (dTres_c::getBossIconFloorNo(&floorNo)) {
        OS_REPORT("BOSS floorNo<%d>\n", floorNo);
        field_0x173 = floorNo;
    } else {
        OS_REPORT("BOSS floor Nothing!!\n");
    }

    mpDrawBg->setFloorMessage();

    if (mZoomState) {
        for (int i = 0; i < 2; i++) {
            f32 center_x = 0.0f;
            f32 center_z = 0.0f;
            mMapCtrl[i]->calcZoomCenter(&center_x, &center_z);
            mMapCtrl[i]->initZoomWait(center_x, center_z);

            if ((mMapCtrl[i]->getDisableZoomMoveFlgX() != true || mMapCtrl[i]->getDisableZoomMoveFlgZ() != true) && mpDrawBg->field_0xcf4 != NULL) {
                mpDrawBg->field_0xcf4->setAlpha(0xFF);
            }
        }
    }

    field_0x182 = 1;
    field_0x183 = 1;

    mpDrawBg->mapIconScaleSet(mZoomState);

    screenInit();

    // HD: the pane only marks the place, the map is a picture for each screen
    mpDrawBg->getMapPane()->hide();
    for (int i = 0; i < 2; i++) {
        mpDrawBg->mpMapPicture[i]->changeTexture(mMapCtrl[i]->getResTIMGPointer(0), 0);
        if (mpDrawBg->mpMapPicture[i]->append(mMapCtrl[i]->getResTIMGPointer(1), 1.0f)) {
            mpDrawBg->mpMapPicture[i]->setBlendRatio(1.0f, 0.0f);
        }
    }

    mDoExt_setCurrentHeap(heap);

    getIconPos(mMapCtrl[0]->getNowStayFloorNo(), 1.0f);
    
    field_0x17d = 0;
    (this->*init_process[m_process])();

    field_0x17e = 0;
    (this->*map_init_process[field_0x17e])();

    OS_REPORT("MenuDmap create==================> %d bytes use,  %d bytes remain\n", sp30 - field_0xe8->getTotalFreeSize(), field_0xe8->getTotalFreeSize());
    OS_REPORT("MenuDmap create最大===========> %d bytes max\n", field_0xe8->getFreeSize());
    OS_REPORT("MenuDmap Heap Size==================> %d bytes use,  %d bytes remain\n", sp28 - mDmapHeap->getTotalFreeSize(), mDmapHeap->getTotalFreeSize());
}

void dMenu_Dmap_c::_move() {
    u8 prev_process = m_process;
    JKRHeap* prev_heap = mDoExt_setCurrentHeap(mDmapHeap);

    mpDrawBg->update();
    mpDrawBg->clearIconInfo();
    mpDrawBg->field_0xdda = 0;
    mapControl();

    if (field_0x17e == 0) {
        mpDrawBg->dpdMove(mFloorAll, mBottomFloor, field_0x172, field_0x174, field_0x181);

        if (dComIfGs_getOptPointer() && m_process != 4) {
            if (mpDrawBg->mpItemExplain == NULL && m_process == 0 && field_0x174[field_0x177] != 0) {
                mpDrawBg->setAButtonString(0x5D);
                mpDrawBg->setBButtonString(0x3F9);
            } else if (mpDrawBg->mpItemExplain == NULL && m_process == 1 &&
                       (field_0x181 != 0 || mpDrawBg->field_0xdd3 != 0xFF))
            {
                if (mZoomState) {
                    mpDrawBg->setAButtonString(0);
                    mpDrawBg->setBButtonString(0x522);
                } else {
                    mpDrawBg->setAButtonString(0x527);
                    mpDrawBg->setBButtonString(0x3F9);
                }
            } else {
                mpDrawBg->setAButtonString(0);
                mpDrawBg->setBButtonString(0x3F9);
            }
        }

        if (mpDrawBg->mpBlack != NULL) {
            f32 var_f31;
            if (mpDrawBg->field_0xdd3 != 0xFF) {
                var_f31 = 0.0f;
            } else {
                var_f31 = 0.70588237f;
            }

            cLib_addCalc2(&field_0x110, var_f31, 0.4f, 0.5f);
            mpDrawBg->mpBlack->setAlphaRate(field_0x110);
        }

        (this->*move_process[m_process])();
        mpDrawBg->setCButtonString(0);
        mpDrawBg->setJButtonString(0);

        if (m_process != prev_process) {
            (this->*init_process[m_process])();
        }
    }

    setMapTexture();
    mapBgAnime();
    mpDrawBg->addGoldFrameAlphaRate();

    mDoExt_setCurrentHeap(prev_heap);
}

void dMenu_Dmap_c::setMapTexture() {
    f32 mapBlendPer = mMapCtrl[0]->getMapBlendPer();
    mpDrawBg->getMapPane()->setBlendRatio(mapBlendPer, 1.0f - mapBlendPer);
}

void dMenu_Dmap_c::mapBgAnime() {
    mpDrawBg->mapScreenAnime();
}

void dMenu_Dmap_c::mapControl() {
    if (field_0x183 == 0) {
        mMapCtrl[0]->move();
        mMapCtrl[1]->move();
        getIconPos(mMapCtrl[0]->getDispFloorNo(), mMapCtrl[0]->getMapBlendPer());
        getIconPos(mMapCtrl[0]->getDispFloor2No(), 1.0f - mMapCtrl[0]->getMapBlendPer());
        return;
    }

    u8 prev_process = field_0x17e;
    (this->*map_move_process[field_0x17e])();
    if (field_0x17e != prev_process) {
        (this->*map_init_process[field_0x17e])();
    }

    f32 min_stick = g_fmapHIO.mScrollSpeedFastBound - g_fmapHIO.mScrollSpeedSlowBound >= 0.0f ?
                        g_fmapHIO.mScrollSpeedSlowBound :
                        g_fmapHIO.mScrollSpeedFastBound;

    s16 stick_angle = 0;
    f32 stick_value = 0.0f;
    const dInputStick_c& stick = l_dmapScroll.get()->getStick();
    dInputStick_toPolar(&stick_angle, &stick_value, -stick.x, -stick.y);

    // HD: the map can be moved with the finger
    J2DPane* center = mpDrawBg->mMapScreen[0]->search(MULTI_CHAR('center_n'));
    CPaneMgr mgr;
    Mtx mtx;
    Vec min = mgr.getGlobalVtx(center, &mtx, 0, true, 0);
    Vec max = mgr.getGlobalVtx(center, &mtx, 3, true, 0);

    bool is_scroll = false;
    if (dComIfGs_getOptPointer() &&
        (field_0x181 == 2 ? l_dmapCursor.get()->checkHold() : l_dmapCursor.get()->checkTrig()))
    {
        dInputStick_c pos = l_bloCsr[1]->m_action.get()->getStick();
        mDoGph_touchToScreen(&pos.x, &pos.y);
        if (!g_mapNotMirrored) {
            f32 middle = min.x + (max.x - min.x) * 0.5f;
            pos.x = middle + middle - pos.x;
        }

        if (field_0x181 != 0) {
            if (field_0x181 == 1) {
                if (pos.x >= min.x && pos.x <= max.x && pos.y >= min.y && pos.y <= max.y) {
                    field_0x181 = 2;
                    mDoAud_seStart(Z2SE_SY_MAP_DPD_HOLD_ON, NULL, 0, 0);
                    dMeter2Info_set2DVibration();
                    dMeter2Info_setMapDrugFlag(1);
                }
            } else if (field_0x181 == 2) {
                f32 x = (field_0x144 - pos.x) / mMapCtrl[0]->getPixelPerCm();
                f32 z = (field_0x148 - pos.y) / mMapCtrl[0]->getPixelPerCm();
                mMapCtrl[0]->setPlusZoomCenterX(x);
                mMapCtrl[0]->setPlusZoomCenterZ(z);
                mMapCtrl[1]->setPlusZoomCenterX(x);
                mMapCtrl[1]->setPlusZoomCenterZ(z);
                is_scroll = true;
            }
            field_0x144 = pos.x;
            field_0x148 = pos.y;
        } else {
            field_0x144 = 0.0f;
            field_0x148 = 0.0f;
        }
    } else if (field_0x181 != 1) {
        if (field_0x181 == 2) {
            mDoAud_seStart(Z2SE_SY_MAP_DPD_HOLD_OFF, NULL, 0, 0);
            dMeter2Info_setMapDrugFlag(0);
        }
        field_0x144 = 0.0f;
        field_0x148 = 0.0f;
        field_0x181 = 1;
    }

    f32 disp_center_x = mMapCtrl[0]->getDispCenterX();
    f32 disp_center_z = mMapCtrl[0]->getDispCenterZ();

    if (stick_value >= min_stick && field_0x181 != 2) {
        is_scroll = true;

        f32 size = mMapCtrl[0]->getStageMapSizeX();
        if (size < mMapCtrl[0]->getStageMapSizeZ()) {
            size = mMapCtrl[0]->getStageMapSizeZ();
        }

        // HD: the speed follows the stick
        f32 speed = g_fmapHIO.mScrollSpeedDungeonMapFast * stick_value / 100.0f * size;
        f32 speed_x = cM_ssin(stick_angle) * speed;
        f32 speed_z = cM_scos(stick_angle) * speed;
        mMapCtrl[0]->setPlusZoomCenterX(g_mapNotMirrored ? -speed_x : speed_x);
        mMapCtrl[0]->setPlusZoomCenterZ(-speed_z);
        mMapCtrl[1]->setPlusZoomCenterX(g_mapNotMirrored ? -speed_x : speed_x);
        mMapCtrl[1]->setPlusZoomCenterZ(-speed_z);
    }

    mMapCtrl[0]->move();
    mMapCtrl[1]->move();
    getIconPos(mMapCtrl[0]->getDispFloorNo(), mMapCtrl[0]->getMapBlendPer());
    getIconPos(mMapCtrl[0]->getDispFloor2No(), 1.0f - mMapCtrl[0]->getMapBlendPer());

    if (is_scroll && (disp_center_x != mMapCtrl[0]->getDispCenterX() ||
                      disp_center_z != mMapCtrl[0]->getDispCenterZ()))
    {
        mDoAud_seStartLevel(Z2SE_SY_MAP_SCROLL, NULL, 0, 0);
    }

    if (mpDrawBg->mpMeterHaihai != NULL && isMapMoveState() &&
        (getCMessageNum() == 0x37B || getCMessageNum() == 0x569))
    {
        // HD: left and right follow the mirrored map
        bool is_mirror = !g_mapNotMirrored;
        u8 dir = 0;
        if (mMapCtrl[0]->getDispCenterX() > mMapCtrl[0]->getZoomCenterMinX()) {
            dir = is_mirror ? 4 : 1;
        }
        if (mMapCtrl[0]->getDispCenterX() < mMapCtrl[0]->getZoomCenterMaxX()) {
            dir |= is_mirror ? 1 : 4;
        }
        if (mMapCtrl[0]->getDispCenterZ() > mMapCtrl[0]->getZoomCenterMinZ()) {
            dir |= 8;
        }
        if (mMapCtrl[0]->getDispCenterZ() < mMapCtrl[0]->getZoomCenterMaxZ()) {
            dir |= 2;
        }
        mpDrawBg->field_0xdda = dir;
        mpDrawBg->mpMeterHaihai->_execute(0);
    }
}

bool dMenu_Dmap_c::isOpen() {
    bool var_r28 = false;
    bool var_r27 = false;
    const s16 display_frame_num = g_fmapHIO.mDisplayFrameNum;
    const s16 undisplay_frame_num = g_fmapHIO.mUndisplayFrameNum;

    mpBinData = NULL;

    if (mpDresArchive == NULL) {
        if (mpDresArchiveMount == NULL) {
            mpDresArchiveMount = mDoDvdThd_mountArchive_c::create("/res/FieldMap/res-d.arc", 2, mDoExt_getJ2dHeap());
        }

        if (mpDresArchiveMount->sync()) {
            mpDresArchive = mpDresArchiveMount->getArchive();
            mpDresArchiveMount->destroy();
            mpDresArchiveMount = NULL;

            mpBinData = mpDresArchive->getResource("dat/data.dat");
            JUT_ASSERT(4377, mpBinData != NULL);

            _create();
        } else {
            return var_r28;
        }
    }

    if (field_0x164 == 0) {
        var_r27 = true;
    }

    field_0x164++;
    f32 temp_f31 = (f32)field_0x164 / (f32)display_frame_num;
    
    if (mInOutDir == 1) {
        field_0x104 = (1.0f - temp_f31) * -mDoGph_gInf_c::getWidthF();
        field_0x108 = 0.0f;
    } else if (mInOutDir == 3) {
        field_0x104 = (1.0f - temp_f31) * mDoGph_gInf_c::getWidthF();
        field_0x108 = 0.0f;
    } else if (mInOutDir == 2) {
        field_0x104 = 0.0f;
        field_0x108 = (1.0f - temp_f31) * -mDoGph_gInf_c::getHeightF();
    } else if (mInOutDir == 0) {
        field_0x104 = 0.0f;
        field_0x108 = (1.0f - temp_f31) * mDoGph_gInf_c::getHeightF();
    }
    
    field_0x10c = temp_f31;

    if (field_0x164 >= display_frame_num) {
        field_0x164 = undisplay_frame_num;
        field_0x104 = 0.0f;
        field_0x108 = 0.0f;
        field_0x10c = 1.0f;
        var_r28 = true;
    }

    mpDrawBg->setAllAlphaRate(field_0x10c, var_r27);
    mpDrawBg->setGoldFrameAlphaRate(0.0f);
    return var_r28;
}

bool dMenu_Dmap_c::isClose() {
    bool var_r30 = true;
    bool var_r29 = false;
    const s16 undisplay_frame_num = g_fmapHIO.mUndisplayFrameNum;

    if (field_0x164 == undisplay_frame_num) {
        var_r29 = true;
    }

    field_0x164--;

    f32 temp_f31 = (f32)field_0x164 / (f32)undisplay_frame_num;

    if (field_0x164 <= 0) {
        field_0x164 = 0;
    } else {
        var_r30 = false;
    }

    if (mInOutDir == 1) {
        field_0x104 = (1.0f - temp_f31) * mDoGph_gInf_c::getWidthF();
        field_0x108 = 0.0f;
    } else if (mInOutDir == 3) {
        field_0x104 = (1.0f - temp_f31) * -mDoGph_gInf_c::getWidthF();
        field_0x108 = 0.0f;
    } else if (mInOutDir == 2) {
        field_0x104 = 0.0f;
        field_0x108 = (1.0f - temp_f31) * mDoGph_gInf_c::getHeightF();
    } else if (mInOutDir == 0) {
        field_0x104 = 0.0f;
        field_0x108 = (1.0f - temp_f31) * -mDoGph_gInf_c::getHeightF();
    }

    field_0x10c = temp_f31;
    mpDrawBg->setAllAlphaRate(field_0x10c, var_r29);
    mpDrawBg->decGoldFrameAlphaRate();
    return var_r30;
}

void dMenu_Dmap_c::_draw() {
    if (mMapCtrl[0] != NULL) {
        mMapCtrl[0]->draw(false);

        if (mpDrawBg != NULL) {
            // HD: the cursor is placed here, as for the GamePad
            if (m_process == 0) {
                Vec pos = field_0x7c[field_0x177]->getGlobalVtxCenter(true, 0);
                mpDrawBg->mpDrawCursor->setPos(pos.x + field_0x104, pos.y,
                                               field_0x7c[field_0x177]->getPanePtr(), false);
            } else {
                Vec pos = mSelFloor[getDefaultCurFloorPos()]->getGlobalVtxCenter(true, 0);
                mpDrawBg->mpDrawCursor->setPos(pos.x + field_0x104, pos.y,
                                               mSelFloor[getDefaultCurFloorPos()]->getPanePtr(), true);
            }
            mpDrawBg->setAllTrans(field_0x104, field_0x108);

            if (mpDrawBg->mpBackTexture != NULL) {
                f32 var_f31 = 100.0f * mpDrawBg->field_0xd88;
                f32 sp24 = mpDrawBg->field_0xd80 / var_f31;
                f32 sp20 = mpDrawBg->field_0xd84 / var_f31;

                const ResTIMG* back_timg = mpDrawBg->mpBackTexture->getTexture(0)->getTexInfo();
                field_0x13c = mMapCtrl[0]->getPixelStageSizeX();
                field_0x140 = mMapCtrl[0]->getPixelStageSizeZ();
                field_0x134 = mMapCtrl[0]->getPixelCenterX();
                field_0x138 = mMapCtrl[0]->getPixelCenterZ();

                f32 temp_f30;
                f32 var_f29;

                f32 var_f27;
                if (field_0x13c > field_0x140) {
                    temp_f30 = back_timg->width * var_f31;
                    var_f29 = mMapCtrl[0]->getStageMapSizeX();
                    var_f27 = field_0x13c * (temp_f30 / var_f29);
                } else {
                    temp_f30 = back_timg->height * var_f31;
                    var_f29 = mMapCtrl[0]->getStageMapSizeZ();
                    var_f27 = field_0x140 * (temp_f30 / var_f29);
                }

                f32 x = field_0x134 + 100.0f * (sp24 / mMapCtrl[0]->field_0xbc);
                f32 y = field_0x138 + 100.0f * (sp20 / mMapCtrl[0]->field_0xbc);

                mpDrawBg->mMapScreen[0]->search(MULTI_CHAR('center_n'));
                mpDrawBg->mMapScreen[0]->search(MULTI_CHAR('center_n'));
                mpDrawBg->mMapScreen[0]->search(MULTI_CHAR('center_n'));
                mpDrawBg->mMapScreen[0]->search(MULTI_CHAR('center_n'));
                CPaneMgr mgr;
                Vec middle = mgr.getGlobalVtxCenter(mpDrawBg->getMapPane(), true, 0);
                mpDrawBg->mpBackTexture->move(middle.x - var_f27 / 2 - x, middle.y - var_f27 / 2 - y);
                mpDrawBg->mpBackTexture->resize(var_f27, var_f27);
            }

            dComIfGd_set2DOpa(mpDrawBg);
        }
    }
}

// HD: the same map on the GamePad, called by its screen
void dMenu_Dmap_c::drawGamepad() {
    f32 trans_x = field_0x104;
    f32 trans_y = field_0x108;
    if (dHd_getDrawScreen() == 1) {
        field_0x108 = 0.0f;
        field_0x104 = 0.0f;
    }

    if (mMapCtrl[1] != NULL) {
        mMapCtrl[1]->draw(true);
        dComIfGp_getCurrentGrafPort()->setPort();

        if (mpDrawBg != NULL) {
            if (m_process == 0) {
                Vec pos = field_0x7c[field_0x177]->getGlobalVtxCenter(true, 0);
                mpDrawBg->mpDrawCursor->setPos(pos.x + field_0x104, pos.y,
                                               field_0x7c[field_0x177]->getPanePtr(), false);
            } else {
                Vec pos = mSelFloor[getDefaultCurFloorPos()]->getGlobalVtxCenter(true, 0);
                mpDrawBg->mpDrawCursor->setPos(pos.x + field_0x104, pos.y,
                                               mSelFloor[getDefaultCurFloorPos()]->getPanePtr(), true);
            }
            mpDrawBg->setAllTrans(field_0x104, field_0x108);
            mpDrawBg->setIconSizeRate(1.8f);
            mpDrawBg->draw();
            mpDrawBg->setIconSizeRate(1.0f);
        }
    }

    if (dMsgObject_c::getScrnDrawPtr() != NULL) {
        dMsgObject_c::getScrnDrawPtr()->draw();
    }
    field_0x104 = trans_x;
    field_0x108 = trans_y;
}

void dMenu_Dmap_c::itemInfo_init_proc() {
    m_itemSubProcess = 0;
    field_0x185 = 0;
}

void dMenu_Dmap_c::itemInfo_proc() {
    (this->*itemInfo_subProcess[m_itemSubProcess])();
}

void dMenu_Dmap_c::itemSelect() {
    // HD: a floor or an item can be touched
    if (mpDrawBg->field_0xdd4 != -99) {
        m_process = 3;
        field_0x16d = mpDrawBg->field_0xdd4;
        field_0x179 = mSelStick->getXwaitTimer();
        s8 diff = field_0x16d - field_0x16c;
        if (diff != 0) {
            field_0x16c = field_0x16d;
            mMapCtrl[0]->setPlusNowStayFloorNo(diff, field_0x179);
            mMapCtrl[1]->setPlusNowStayFloorNo(diff, field_0x179);
        }
        mDoAud_seStart(Z2SE_SY_CURSOR_FLOOR, NULL, 0, 0);
    } else if (mpDrawBg->field_0xdd5 != 0xFF) {
        if (field_0x177 != mpDrawBg->field_0xdd5) {
            field_0x178 = field_0x177;
            field_0x177 = mpDrawBg->field_0xdd5;
            mDoAud_seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0);
            itemSelectAnmInit();
        }
    } else {
        mSelStick->checkTrigger();
    }

    if (POINTER_OPT == 0) {
        mpDrawBg->setAButtonString(field_0x174[field_0x177] != 0 ? 0x5D : 0);
        mpDrawBg->setBButtonString(0x3F9);
    }

    if (mpDrawBg->field_0xdd5 == 0xFF && mpDrawBg->field_0xdd4 == -99 && l_dmapUp.get()->checkTrig()) {
        int item = getNextItem(-1);
        if (item != -1) {
            mDoAud_seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0);
            field_0x178 = field_0x177;
            field_0x177 = item;
            field_0x179 = mSelStick->getYwaitTimer();
            itemSelectAnmInit();
        }
    } else if (mpDrawBg->field_0xdd5 == 0xFF && mpDrawBg->field_0xdd4 == -99 &&
               l_dmapDown.get()->checkTrig())
    {
        int item = getNextItem(1);
        if (item != -1) {
            mDoAud_seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0);
            field_0x178 = field_0x177;
            field_0x177 = item;
            field_0x179 = mSelStick->getYwaitTimer();
            itemSelectAnmInit();
        }
    } else if (mpDrawBg->field_0xdd5 == 0xFF && mpDrawBg->field_0xdd4 == -99 &&
               l_dmapLeft.get()->checkTrig())
    {
        mDoAud_seStart(Z2SE_SY_CURSOR_FLOOR, NULL, 0, 0);
        m_process = 3;
        field_0x179 = mSelStick->getXwaitTimer();

        if (POINTER_OPT == 0) {
            if (mZoomState) {
                mpDrawBg->setAButtonString(0);
                mpDrawBg->setBButtonString(0x522);
            } else {
                mpDrawBg->setAButtonString(0x527);
                mpDrawBg->setBButtonString(0x3F9);
            }
        }
    } else if (mpDrawBg->field_0xdd4 == -99) {
        if (mpDrawBg->field_0xdd5 != 0xFF && field_0x177 != mpDrawBg->field_0xdd5) {
            mDoAud_seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0);
            field_0x178 = field_0x177;
            field_0x177 = mpDrawBg->field_0xdd5;
            field_0x179 = mSelStick->getYwaitTimer();
            itemSelectAnmInit();
        } else if ((dMw_A_TRIGGER() || l_bloCsr[0]->isTouchEnd(field_0x7c[field_0x177]->getPanePtr())) &&
                   !dMeter2Info_isTouchKeyCheck(0xC))
        {
            if (field_0x174[field_0x177] != 0) {
                field_0x185 = 1;
                field_0x183 = 0;

                mpDrawBg->createExplain();
                if (mpDrawBg->getItemExplainPtr()->openExplainDmap(field_0x174[field_0x177], 0, 0, 0, 0xFF)) {
                    mpDrawBg->field_0xdd0 = 1;
                    m_itemSubProcess = 2;
                    mDoAud_seStart(Z2SE_SY_EXP_WIN_OPEN, NULL, 0, 0);

                    if (POINTER_OPT == 0) {
                        mpDrawBg->setAButtonString(0);
                        mpDrawBg->setBButtonString(0);
                    }

                    mCMessageNum = 0;
                    mJMessageNum = 0;
                }
            } else {
                mDoAud_seStart(Z2SE_SYS_ERROR, NULL, 0, 0);
            }
        }
    }
}

int dMenu_Dmap_c::getNextItem(int param_0) {
    if (!itemCarryCheck()) {
        return -1;
    }

    if ((field_0x177 + param_0) < 0 || (field_0x177 + param_0) > 2) {
        return -1;
    }

    int var_r30 = field_0x177;
    int var_r28 = -1;

    while ((var_r30 + param_0) <= 2 && (var_r30 + param_0) >= 0) {
        if (field_0x174[var_r30 + param_0] != 0) {
            var_r28 = var_r30 + param_0;
            break;
        }

        var_r30 += param_0;
    }

    return var_r28;
}

void dMenu_Dmap_c::itemSelectAnmInit() {
    field_0x94->hide();
    m_itemSubProcess = 1;
    CPaneMgr* prev_item = field_0x88[field_0x178];
    CPaneMgr* item = field_0x88[field_0x177];
    prev_item->scaleAnimeStart(0);
    item->scaleAnimeStart(0);
}

void dMenu_Dmap_c::itemSelectAnm() {
    bool temp_r29 = field_0x88[field_0x178]->scaleAnime(field_0x179, 1.0f, 0.9f, 0);
    bool temp_r28 = field_0x88[field_0x177]->scaleAnime(field_0x179, 0.9f, 1.0f, 0);

    if (temp_r29 == true && temp_r28 == true) {
        field_0x94->getPanePtr()->translate(field_0x88[field_0x177]->getPanePtr()->getTranslateX(),
                                            field_0x88[field_0x177]->getPanePtr()->getTranslateY());
        field_0x94->show();

        Vec sp14 = field_0x7c[field_0x177]->getGlobalVtxCenter(true, 0);
        mpDrawBg->mpDrawCursor->setPos(sp14.x + field_0x104, sp14.y, field_0x7c[field_0x177]->getPanePtr(), false);
        m_itemSubProcess = 0;
    }
}

void dMenu_Dmap_c::itemInfoOpenAnm() {
    m_itemSubProcess = 3;
}

void dMenu_Dmap_c::itemInfoWait() {
    mpDrawBg->getItemExplainPtr()->move();

    if (mpDrawBg->getItemExplainPtr()->getStatus() == 2) {
        if (POINTER_OPT == 0) {
            mpDrawBg->setAButtonString(0);
            mpDrawBg->setBButtonString(0x3F9);
        }
    } else if (mpDrawBg->getItemExplainPtr()->getStatus() == 3) {
        if (POINTER_OPT == 0) {
            if (field_0x174[field_0x177] != 0) {
                mpDrawBg->setAButtonString(0x5D);
            } else {
                mpDrawBg->setAButtonString(0);
            }
        }
    } else if (mpDrawBg->getItemExplainPtr()->getStatus() == 5) {
        if (POINTER_OPT == 0) {
            mpDrawBg->setAButtonString(0);
        }

        Z2GetAudioMgr()->seStart(Z2SE_SY_EXP_WIN_CLOSE, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        mpDrawBg->field_0xdd0 = 1;
        m_itemSubProcess = 4;
    }
}

void dMenu_Dmap_c::itemInfoCloseAnm() {
    bool var_r30 = false;
    mpDrawBg->getItemExplainPtr()->move();

    if (mpDrawBg->getItemExplainPtr()->getStatus() == 0) {
        var_r30 = true;
    }

    if (var_r30 == true) {
        mpDrawBg->deleteExplain();
        mpDrawBg->field_0xdd0 = 0;
        field_0x185 = 0;
        field_0x183 = 1;
        m_itemSubProcess = 0;
        l_bloCsr[0]->m_touch_pane = NULL;

        if (POINTER_OPT == 0) {
            mpDrawBg->setBButtonString(0x3F9);
        }

        if (mZoomState) {
            mCMessageNum = 0x37B;
            mJMessageNum = 0x569;
        } else {
            mCMessageNum = 0;
            mJMessageNum = 0;
        }
    }
}

u8 dMenu_Dmap_c::getNextStatus() {
    if (POINTER_OPT != 0) {
        if (((dMw_B_TRIGGER() && (!getZoomState() || (m_process == 0 && m_itemSubProcess == 0))) || dMw_LEFT_TRIGGER()) && !isKeyCheck()) {
            return 1;
        } else if (dMeter2Info_isTouchKeyCheck(0xE) && dMeter2Info_getMapStatus() != 6 && !isKeyCheck()) {
            return 3;
        }
    } else {
        // HD: the map key does not close the map here
        if ((dMw_B_TRIGGER() && (!getZoomState() || (m_process == 0 && m_itemSubProcess == 0))) && !isKeyCheck()) {
            return 1;
        } else if (dMeter2Info_isTouchKeyCheck(0xE) && dMeter2Info_getMapStatus() != 6 && !isKeyCheck()) {
            return 3;
        }
    }

    return 0;
}

bool dMenu_Dmap_c::isSync() {
    if (mpDrawBg != NULL && (mpDrawBg->mpArchiveMount != NULL) && !mpDrawBg->mpArchiveMount->sync()) {
        return false;
    }

    if (mpDresArchiveMount != NULL && !mpDresArchiveMount->sync()) {
        return false;
    }

    return true;
}

bool dMenu_Dmap_c::isKeyCheck() {
    if (!isSync()) {
        return true;
    }

    return field_0x185;
}

void dMenu_Dmap_c::infoModeChange_init_proc() {
    field_0x10->hide();
    mSelFloor[getCurFloorPos()]->scaleAnimeStart(0);
    mSelFloor[getCurFloorPos()]->alphaAnimeStart(0);
    field_0x88[field_0x177]->scaleAnimeStart(0);
}

void dMenu_Dmap_c::infoModeChange_proc() {
    bool temp_r29 = mSelFloor[getCurFloorPos()]->scaleAnime(field_0x179, 1.0f, 0.9f, 0);
    bool temp_r27 = mSelFloor[getCurFloorPos()]->alphaAnime(field_0x179, 0xFF, 0x80, 0);
    bool temp_r28 = field_0x88[field_0x177]->scaleAnime(field_0x179, 0.9f, 1.0f, 0);

    if (temp_r29 == true && temp_r28 == true && temp_r27 == true) {
        field_0x94->show();

        Vec sp14 = field_0x7c[field_0x177]->getGlobalVtxCenter(true, 0);
        mpDrawBg->mpDrawCursor->setPos(sp14.x + field_0x104, sp14.y, field_0x7c[field_0x177]->getPanePtr(), 0);
        m_process = 0;
        m_itemSubProcess = 0;
    }

    iconMoveCalc();
}

void dMenu_Dmap_c::mapModeChange_init_proc() {
    field_0x94->hide();
    mSelFloor[getCurFloorPos()]->scaleAnimeStart(0);
    mSelFloor[getCurFloorPos()]->alphaAnimeStart(0);
    field_0x88[field_0x177]->scaleAnimeStart(0);
}

void dMenu_Dmap_c::mapModeChange_proc() {
    bool temp_r29 = mSelFloor[getCurFloorPos()]->scaleAnime(field_0x179, 0.9f, 1.0f, 0);
    bool temp_r27 = mSelFloor[getCurFloorPos()]->alphaAnime(field_0x179, 0x80, 0xFF, 0);
    bool temp_r28 = field_0x88[field_0x177]->scaleAnime(field_0x179, 1.0f, 0.9f, 0);

    if (temp_r29 == true && temp_r28 == true && temp_r27 == true) {
        field_0x10->show();

        Vec sp14 = mSelFloor[getDefaultCurFloorPos()]->getGlobalVtxCenter(true, 0);
        mpDrawBg->mpDrawCursor->setPos(sp14.x + field_0x104, sp14.y, mSelFloor[getDefaultCurFloorPos()]->getPanePtr(), 1);
        m_process = 1;
        field_0x17d = 0;

        (this->*map_init_process[field_0x17d])();
    }

    iconMoveCalc();
}

void dMenu_Dmap_c::lv5_talk_init_proc() {
    field_0x185 = true;
    dMsgObject_setTalkHeap(mpDrawBg->mpTalkHeap);
    mpDrawBg->mMsgFlow.init(NULL, 0x202, 0, NULL);
}

void dMenu_Dmap_c::lv5_talk_proc() {
    u16 msg_status = dMsgObject_c::getStatus();
    if (msg_status == 15 || msg_status == 16) {
        mpDrawBg->setAButtonString(0x408);
        mpDrawBg->setBButtonString(0);
    } else {
        mpDrawBg->setAButtonString(0);
        mpDrawBg->setBButtonString(0);
    }

    if (mpDrawBg->mMsgFlow.doFlow(NULL, NULL, 0)) {
        if (POINTER_OPT == 0) {
            if (mZoomState) {
                mpDrawBg->setAButtonString(0);
                mpDrawBg->setBButtonString(0x522);
            } else {
                mpDrawBg->setAButtonString(0x527);
                mpDrawBg->setBButtonString(0x3F9);
            }
        }

        m_process = 1;
    }
}

void dMenu_Dmap_c::touchWait_init_proc() {}

void dMenu_Dmap_c::touchWait_proc() {
    if (mpDrawBg->field_0xdd3 != 0xFF || mpDrawBg->field_0xdd4 != -99) {
        m_process = 6;
    } else if (mpDrawBg->field_0xdd5 != 0xFF) {
        Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        m_process = 8;
        field_0x177 = mpDrawBg->field_0xdd5;
    }
}

void dMenu_Dmap_c::touchToMap_init_proc() {}

void dMenu_Dmap_c::touchToMap_proc() {
    m_process = 1;
}

void dMenu_Dmap_c::touchFromMap_init_proc() {}

void dMenu_Dmap_c::touchFromMap_proc() {
    m_process = 5;
}

void dMenu_Dmap_c::touchItemOpen_init_proc() {
    field_0x179 = mSelStick->getXwaitTimer();
    field_0x88[field_0x177]->scaleAnimeStart(0);
}

void dMenu_Dmap_c::touchItemOpen_proc() {
    if (field_0x88[field_0x177]->scaleAnime(field_0x179, 0.9f, 1.0f, 0)) {
        m_process = 0;
    }
}

void dMenu_Dmap_c::touchItemClose_init_proc() {
    field_0x179 = mSelStick->getXwaitTimer();
    field_0x88[field_0x177]->scaleAnimeStart(0);
}

void dMenu_Dmap_c::touchItemClose_proc() {
    if (field_0x88[field_0x177]->scaleAnime(field_0x179, 1.0f, 0.9f, 0)) {
        m_process = 5;
    }
}

void dMenu_Dmap_c::mapMode_init_proc() {
    field_0x185 = false;
}

void dMenu_Dmap_c::mapMode_proc() {
    u8 temp_r30 = field_0x17d;
    // HD: a floor or an item can be touched
    if (mpDrawBg->field_0xdd4 != -99) {
        if (field_0x16d != mpDrawBg->field_0xdd4) {
            field_0x16d = mpDrawBg->field_0xdd4;
            Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_FLOOR, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
    } else if (mpDrawBg->field_0xdd5 != 0xFF) {
        field_0x177 = mpDrawBg->field_0xdd5;
        field_0x179 = mSelStick->getXwaitTimer();
        m_process = 2;
        Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    } else {
        mSelStick->checkTrigger();
    }

    (this->*floor_move_process[field_0x17d])();

    if (field_0x17d != temp_r30) {
        (this->*floor_init_process[field_0x17d])();
    }
}

void dMenu_Dmap_c::floorSelect_init_proc() {}

void dMenu_Dmap_c::floorSelect_proc() {
    if (m_process != 1) {
        return;
    }
    if (field_0x16d != field_0x16c) {
        floorChangeMode();
        return;
    }
    if (mpDrawBg->field_0xdd5 != 0xFF || mpDrawBg->field_0xdd4 != -99) {
        return;
    }

    if (l_dmapUp.get()->checkTrig()) {
        if (field_0x16c != mFloorAll) {
            mDoAud_seStart(Z2SE_SY_CURSOR_FLOOR, NULL, 0, 0);
            field_0x16e = field_0x16c;
            field_0x16c++;
            field_0x16d = field_0x16c;
            field_0x179 = mSelStick->getYwaitTimer();
            mMapCtrl[0]->setPlusNowStayFloorNo(1, field_0x179);
            mMapCtrl[1]->setPlusNowStayFloorNo(1, field_0x179);
            field_0x17d = 1;
        }
    } else if (l_dmapDown.get()->checkTrig()) {
        if (field_0x16c != mBottomFloor) {
            mDoAud_seStart(Z2SE_SY_CURSOR_FLOOR, NULL, 0, 0);
            field_0x16e = field_0x16c;
            field_0x16c--;
            field_0x16d = field_0x16c;
            field_0x179 = mSelStick->getYwaitTimer();
            field_0x17d = 1;
            mMapCtrl[0]->setPlusNowStayFloorNo(-1, field_0x179);
            mMapCtrl[1]->setPlusNowStayFloorNo(-1, field_0x179);
        }
    } else if (l_dmapRight.get()->checkTrig() && itemCarryCheck()) {
        mDoAud_seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0);
        m_process = 2;
        field_0x179 = mSelStick->getXwaitTimer();
    }
}

int dMenu_Dmap_c::itemCarryCheck() {
    int var_r29 = 0;
    for (int i = 0; i < 3; i++) {
        if (field_0x174[i] != 0) {
            var_r29++;
        }
    }

    return var_r29;
}

void dMenu_Dmap_c::floorChange_init_proc() {
    field_0x10->hide();
    mSelFloor[getCurFloorPos()]->scaleAnimeStart(0);
    mSelFloor[getFloorPos(field_0x16e)]->scaleAnimeStart(0);
    mSelFloor[getCurFloorPos()]->alphaAnimeStart(0);
    mSelFloor[getFloorPos(field_0x16e)]->alphaAnimeStart(0);
}

void dMenu_Dmap_c::floorChange_proc() {
    u8 wait = m_process == 1 ? field_0x179 : 0;
    bool temp_r29 = mSelFloor[getCurFloorPos()]->scaleAnime(wait, 0.9f, 1.0f, 0);
    bool temp_r28 = mSelFloor[getFloorPos(field_0x16e)]->scaleAnime(wait, 1.0f, 0.9f, 0);
    bool temp_r27 = mSelFloor[getCurFloorPos()]->alphaAnime(wait, 0x80, 0xFF, 0);
    bool temp_r26 = mSelFloor[getFloorPos(field_0x16e)]->alphaAnime(wait, 0xFF, 0x80, 0);

    if (temp_r29 == true && temp_r28 == true && temp_r27 == true && temp_r26 == true) {
        field_0x10->show();
        field_0x10->getPanePtr()->translate(mSelFloor[getCurFloorPos()]->getPanePtr()->getTranslateX(),
                                            mSelFloor[getCurFloorPos()]->getPanePtr()->getTranslateY());
        
        Vec sp14 = mSelFloor[getDefaultCurFloorPos()]->getGlobalVtxCenter(true, 0);
        mpDrawBg->mpDrawCursor->setPos(sp14.x + field_0x104, sp14.y, mSelFloor[getDefaultCurFloorPos()]->getPanePtr(), 1);
        field_0x17d = 0;
    }

    iconMoveCalc();
}

void dMenu_Dmap_c::zoomWait_init_proc() {}

void dMenu_Dmap_c::zoomWait_proc() {
    if (m_process == 1) {
        if (dMw_A_TRIGGER() && dMeter2Info_getMeterClass()->getMeterDrawPtr()->getTouchStatus() != 1 && 
            !dMeter2Info_isTouchKeyCheck(0xC)) {
            if (!mZoomState && mMapCtrl[0]->isEnableZoomIn()) {
                field_0x17e = 1;
                field_0x181 = 0;
            }
        } else if (dMw_B_TRIGGER() && (POINTER_OPT == 1 || POINTER_OPT == 0) &&
                   dMeter2Info_getMeterClass()->getMeterDrawPtr()->getTouchStatus() != 1 && 
                   !dMeter2Info_isTouchKeyCheck(0xC))
        {
            if (mZoomState && mMapCtrl[0]->isEnableZoomOut()) {
                field_0x17e = 2;
                return;
            }

            Z2GetAudioMgr()->seStart(Z2SE_SYS_ERROR, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
    }
}

void dMenu_Dmap_c::zoomIn_init_proc() {
    Z2GetAudioMgr()->seStart(Z2SE_SY_MAP_ZOOMIN, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);

    if (mpDrawBg->field_0xdd3 != 0xFF) {
        mMapCtrl[0]->initZoomIn(10, mpDrawBg->field_0xdb4, mpDrawBg->field_0xdb8);
        mMapCtrl[1]->initZoomIn(10, mpDrawBg->field_0xdb4, mpDrawBg->field_0xdb8);

        if (field_0x182 != 0) {
            field_0x182 = 0;
        }
    } else if (field_0x182 != 0) {
        mMapCtrl[0]->initZoomIn(10);
        mMapCtrl[1]->initZoomIn(10);
        field_0x182 = 0;
    } else {
        mMapCtrl[0]->initZoomInCenterHold(10);
        mMapCtrl[1]->initZoomInCenterHold(10);
    }

    mpDrawBg->iconScaleAnmInit(0.0f, 1.0f, 10);

    field_0x184 = 1;
    if (mMapCtrl[0]->getDisableZoomMoveFlgX() == true && mMapCtrl[0]->getDisableZoomMoveFlgZ() == true) {
        field_0x184 = 0;
    }

    mCMessageNum = 0;
    mJMessageNum = 0;
}

void dMenu_Dmap_c::zoomIn_proc() {
    bool temp_r30 = mMapCtrl[0]->isEndZoomIn();
    bool temp_r29 = mpDrawBg->iconScaleAnm();
    bool temp_r28 = true;

    if (temp_r30 == true && temp_r29 == true && temp_r28 == true) {
        mZoomState = 1;
        #if PLATFORM_WII
        if(!dComIfGs_getOptPointer()) {
            mpDrawBg->setAButtonString(0);
            mpDrawBg->setBButtonString(0x522);
        }
        #else
        mpDrawBg->setAButtonString(0);
        mpDrawBg->setBButtonString(0x522);
        #endif
        mCMessageNum = 0x37B;
        mJMessageNum = 0x569;
        field_0x17e = 0;
    }
}

void dMenu_Dmap_c::zoomOut_init_proc() {
    Z2GetAudioMgr()->seStart(Z2SE_SY_MAP_ZOOMOUT, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    mMapCtrl[0]->initZoomOut(10);
    mMapCtrl[1]->initZoomOut(10);
    mpDrawBg->iconScaleAnmInit(1.0f, 0.0f, 10);

    field_0x184 = 1;
    if (mMapCtrl[0]->getDisableZoomMoveFlgX() == true && mMapCtrl[0]->getDisableZoomMoveFlgZ() == true) {
        field_0x184 = 0;
    }

    mCMessageNum = 0;
    mJMessageNum = 0;
}

void dMenu_Dmap_c::zoomOut_proc() {
    bool temp_r30 = mMapCtrl[0]->isEndZoomOut();
    bool temp_r29 = mpDrawBg->iconScaleAnm();
    bool temp_r28 = true;

    if (temp_r30 == true && temp_r29 == true && temp_r28 == true) {
        mZoomState = 0;
        #if PLATFORM_WII
        if(!dComIfGs_getOptPointer()) {
            mpDrawBg->setAButtonString(0x527);
            mpDrawBg->setBButtonString(0x3F9);
        }
        #else
        mpDrawBg->setAButtonString(0x527);
        mpDrawBg->setBButtonString(0x3F9);
        #endif
        mCMessageNum = 0;
        mJMessageNum = 0;
        field_0x17e = 0;
    }
}
