/**
 * d_s_load.cpp
 * HD: the scene between the file select (or the title) and the game. It takes over a save and opens
 * the first stage. The name dScnLoad is the one of the camera class in HD, the others are ours.
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "JSystem/JKernel/JKRHeap.h"
#include "SSystem/SComponent/c_math.h"
#include "d/d_com_inf_game.h"
#include "d/d_hd_los.h"
#include "d/d_kankyo.h"
#include "d/d_map_gx.h"
#include "d/d_meter2_info.h"
#include "d/d_name.h"
#include "d/d_s_load.h"
#include "f_op/f_op_overlap_mng.h"
#include "f_op/f_op_scene_mng.h"
#include "m_Do/m_Do_MemCard.h"
#include "m_Do/m_Do_MemCardRWmng.h"
#include "m_Do/m_Do_Reset.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_graphic.h"
#include "m_Do/m_Do_machine.h"
#include "m_Do/m_Do_main.h"
#include "m_Do/m_Do_mtx.h"
#include <cstring>

void dComIfGp_setHeartColorChange(bool i_change);
s32 mDoMemCdRWm_convertGameData(void* io_data, u32 i_size);  // old saves are smaller

// where the game starts, when it is not the place of the save
struct dScnLoad_start_c {
    /* 0x00 */ char mStage[0x20];
    /* 0x20 */ char mDebugSave[0x20];
    /* 0x40 */ s16 mPoint;
    /* 0x42 */ s8 mRoomNo;
    /* 0x43 */ s8 mLayer;
    /* 0x44 */ u32 mRoomParam;
    /* 0x48 */ u8 mLife;     // whole hearts, 0: as in the save
    /* 0x49 */ u8 mMaxLife;  // whole hearts, 0: as in the save
};

enum dScnLoad_MODE {
    dScnLoad_MODE_NEW = 1,
    dScnLoad_MODE_SAVED = 2,
    dScnLoad_MODE_DEBUG = 3,
};

dScnLoad_start_c g_scnLoadStart;
int g_scnLoadMode;
int g_scnLoadDataNo;
int g_scnLoadParam;  // for the next scene, always 0

static int dScnLoad_Draw(dScnLoad_c* i_this) {
    return i_this->draw();
}

s32 dScnLoad_c::draw() {
    dComIfGp_getVibration().Run();
    dComIfGp_particle_calc3D();
    dComIfGp_particle_calc2D();
    return 1;
}

void dScnLoad_c::resetPlay() {
    dComIfGp_onPauseFlag();
    dStage_roomControl_c::resetArchiveBank(0);
    mDoAud_resetRecover();
}

int dScnLoad_c::loadDebugSave() {
    void* data = JKRHeap::getSystemHeap()->alloc(SAVE_SIZE, 0);
    if (data == NULL) {
        return 2;
    }

    char path[128];
    sprintf(path, "DebugSaves/%s.dat", g_scnLoadStart.mDebugSave);
    memset(data, 0, SAVE_SIZE);

    DVDFileInfo file;
    if (DVDOpen(path, &file)) {
        s32 size = DVDReadPrio(&file, data, SAVE_SIZE, 0, 2);
        if (size > 0 && size != SAVE_SIZE) {
            mDoMemCdRWm_convertGameData(data, size);
        }
        DVDClose(&file);
    }

    if (!mDoMemCdRWm_TestCheckSumGameData(data)) {
        JKRHeap::free(data, NULL);
        return 2;
    }

    g_dComIfG_gameInfo.info.card_to_memory((char*)data, 0);
    JKRHeap::free(data, NULL);
    return 1;
}

void dScnLoad_c::startGame() {
    char horseName[24];
    char playerName[20];

    if (g_scnLoadMode == dScnLoad_MODE_NEW) {
        copyString(playerName, dComIfGs_getPlayerName(), 17);
        copyString(horseName, dComIfGs_getHorseName(), 17);
    } else if (g_scnLoadMode == dScnLoad_MODE_DEBUG) {
        dName_getUserName(playerName);
        dName_getHorseName(horseName);
    }

    dComIfGs_init();
    dComIfGp_itemDataInit();
    dComIfGs_setDataNum(g_scnLoadDataNo);
    dComIfGs_setNewFile(0);

    if (g_scnLoadMode == dScnLoad_MODE_DEBUG) {
        loadDebugSave();
    } else {
        g_mDoMemCd_control.LoadSyncToGame(g_scnLoadMode == dScnLoad_MODE_NEW);
    }

    dComIfGs_setSaveTotalTime(dComIfGs_getTotalTime());
    dComIfGs_setSaveStartTime(OSGetTime());
    dComIfGs_gameStart();
    fopScnM_ChangeReq(this, fpcNm_PLAY_SCENE_e, g_scnLoadParam, 5);
    dComIfGp_offEnableNextStage();
    dComIfGs_setRestartRoomParam(0);

    if (g_scnLoadMode != dScnLoad_MODE_SAVED) {
        dComIfGs_setPlayerName(playerName);
        dComIfGs_setHorseName(horseName);

        if (g_scnLoadStart.mStage[0] != 0) {
            dComIfGp_setNextStage(g_scnLoadStart.mStage, g_scnLoadStart.mPoint,
                                  g_scnLoadStart.mRoomNo, g_scnLoadStart.mLayer);
            dComIfGs_setRestartRoomParam(g_scnLoadStart.mRoomParam);

            if (g_scnLoadStart.mMaxLife != 0) {
                // not cut to a byte, as dComIfGs_setMaxLife() does
                g_dComIfG_gameInfo.info.getPlayer().getPlayerStatusA().setMaxLife(
                    g_scnLoadStart.mMaxLife * 5);
            }
            if (g_scnLoadStart.mLife != 0) {
                dComIfGs_setLife(g_scnLoadStart.mLife * 4);
            }
        }
    }

    dKy_clear_game_init();
    dComIfGs_resetDan();
    dComIfGp_onPauseFlag();
    g_mapNotMirrored = dComIfGs_getHeroMode() == 0;
    dComIfGp_setHeartColorChange(false);
}

s32 dScnLoad_c::execute() {
    if (!fopOvlpM_IsPeek()) {
        dComIfG_resetToOpening(this);
    }

    if (mDoRst::isReset()) {
        return 1;
    }

    switch (mStep) {
    case 0:
        resetPlay();
        mStep++;
        // fallthrough
    case 1:
        mWaitTimer--;
        if (mWaitTimer == 0) {
            mStep++;
            startGame();
        }
        break;
    case 2:
        fopScnM_ChangeReq(this, fpcNm_PLAY_SCENE_e, g_scnLoadParam, 5);
        break;
    }

    return 1;
}

static int dScnLoad_Execute(dScnLoad_c* i_this) {
    return i_this->execute();
}

static int dScnLoad_IsDelete(dScnLoad_c*) {
    dComIfGp_particle_cleanup();
    return 1;
}

dScnLoad_c::~dScnLoad_c() {
    dComIfG_inf_c::getBaseCsr()->onNavi();

    // Reset Hotspring Water bottles to normal water
    for (int i = 0; i < 4; i++) {
        dMeter2Info_changeWater(i + SLOT_11);
    }

    dComIfGp_offPauseFlag();
    dComIfGp_setWindowNum(0);
    dComIfGd_setView(NULL);
}

static int dScnLoad_Delete(dScnLoad_c* i_this) {
    i_this->~dScnLoad_c();
    dComIfGp_particle_removeScene(true);
    return 1;
}

void dScnLoad_c::setView() {
    camera_class* camera = &mCamera;

    C_MTXPerspective(camera->view.projMtx, camera->view.fovy, camera->view.aspect, camera->view.near,
                     camera->view.far);
    mDoMtx_lookAt(camera->view.viewMtx, &camera->view.lookat.eye, &camera->view.lookat.center,
                  camera->view.bank);
    cMtx_inverse(camera->view.viewMtx, camera->view.invViewMtx);
    MTXCopy(camera->view.viewMtx, camera->view.viewMtxNoTrans);
    camera->view.viewMtxNoTrans[0][3] = 0.0f;
    camera->view.viewMtxNoTrans[1][3] = 0.0f;
    camera->view.viewMtxNoTrans[2][3] = 0.0f;
    j3dSys.setViewMtx(camera->view.viewMtx);
    cMtx_concatProjView(camera->view.projMtx, camera->view.viewMtx, camera->view.projViewMtx);
}

s32 dScnLoad_c::create() {
    dComIfGs_setRestartRoomParam(0);
    dComIfGp_onPauseFlag();
    dComIfGp_offEnableNextStage();

    dComIfGp_setWindowNum(1);
    dComIfGp_setWindow(0, 0.0f, 0.0f, mDoMch_render_c::getFbWidth(),
                       mDoMch_render_c::getEfbHeight(), 0.0f, 1.0f, 0, 2);
    dComIfGp_setCamera(0, &mCamera);

    dDlst_window_c* window = dComIfGp_getWindow(0);
    view_port_class* viewport = window->getViewPort();

    fopCamM_SetNear(&mCamera, 1.0f);
    fopCamM_SetFar(&mCamera, 100000.0f);
    fopCamM_SetFovy(&mCamera, 45.0f);
    fopCamM_SetAspect(&mCamera, mDoGph_gInf_c::getWidthF() / mDoGph_gInf_c::getHeightF());
    fopCamM_SetEye(&mCamera, 0.0f, 0.0f, -1000.0f);
    fopCamM_SetCenter(&mCamera, 0.0f, 0.0f, 0.0f);
    fopCamM_SetBank(&mCamera, 0);

    dComIfGp_setPlayer(0, NULL);
    dComIfGd_setWindow(window);
    dComIfGd_setViewport(viewport);
    dComIfGd_setView(&mCamera.view);
    mDoGph_gInf_c::offAutoForcus();
    setView();

    dKy_setLight_init();
    mWaitTimer = 4;
    mStep = 0;
    mDoGph_gInf_c::setTickRate(OS_TIMER_CLOCK / 30);
    dComIfGp_getVibration().Init();
    dComIfGp_particle_createScene(NULL, NULL);
    dComIfG_inf_c::getBaseCsr()->offNavi();
    return cPhs_COMPLEATE_e;
}

static int dScnLoad_Create(scene_class* i_this) {
    new (i_this) dScnLoad_c();
    return static_cast<dScnLoad_c*>(i_this)->create();
}

static void dScnLoad_changeScene() {
    scene_class* scene = fopScnM_SearchByID(dStage_roomControl_c::getProcID());
    if (mDoGph_gInf_c::getFader()->getStatus() == 1) {
        mDoGph_gInf_c::setFadeColor(*(JUtility::TColor*)&g_blackColor);
    }
    fopScnM_ChangeReq(scene, fpcNm_HD_SCENE_00F_e, 0, 5);
}

// goes to the game with one of the three files
void dScnName_openGame(u8 i_dataNo, bool i_isSaved) {
    if (i_isSaved) {
        g_scnLoadMode = dScnLoad_MODE_SAVED;
        g_scnLoadDataNo = i_dataNo;
    } else {
        g_scnLoadMode = dScnLoad_MODE_NEW;
        g_scnLoadDataNo = i_dataNo;
        strcpy(g_scnLoadStart.mStage, "F_SP108");
        g_scnLoadStart.mPoint = 21;
        g_scnLoadStart.mRoomNo = 1;
        g_scnLoadStart.mLayer = 13;
        g_scnLoadStart.mRoomParam = 0;
    }
    dScnLoad_changeScene();
}

// goes to a stage with a save from the folder DebugSaves
void dScnLoad_openDebugSave(const char* i_save, const char* i_stage, s16 i_point, s8 i_roomNo,
                                s8 i_layer, u32 i_roomParam, u8 i_life, u8 i_maxLife) {
    dScnName_openGame(dComIfGs_getDataNum(), true);
    g_scnLoadMode = dScnLoad_MODE_DEBUG;
    strncpy(g_scnLoadStart.mDebugSave, i_save, sizeof(g_scnLoadStart.mDebugSave));
    strncpy(g_scnLoadStart.mStage, i_stage != NULL ? i_stage : "", sizeof(g_scnLoadStart.mStage));
    g_scnLoadStart.mPoint = i_point;
    g_scnLoadStart.mRoomNo = i_roomNo;
    g_scnLoadStart.mLayer = i_layer;
    g_scnLoadStart.mRoomParam = i_roomParam;
    g_scnLoadStart.mLife = i_life;
    g_scnLoadStart.mMaxLife = i_maxLife;
}

static scene_method_class l_dScnLoad_Method = {
    (process_method_func)dScnLoad_Create, (process_method_func)dScnLoad_Delete,
    (process_method_func)dScnLoad_Execute, (process_method_func)dScnLoad_IsDelete,
    (process_method_func)dScnLoad_Draw,
};

scene_process_profile_definition g_profile_LOAD_SCENE = {
    /* Layer ID     */ fpcLy_ROOT_e,
    /* List ID      */ 1,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_HD_SCENE_00F_e,
    /* Proc SubMtd  */ &g_fpcNd_Method.base,
    /* Size         */ sizeof(dScnLoad_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopScn_Method.base,
    /* Scene SubMtd */ &l_dScnLoad_Method,
                       0,
};
