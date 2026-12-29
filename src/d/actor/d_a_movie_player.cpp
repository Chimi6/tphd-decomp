/**
 * d_a_movie_player.cpp
 * Movie Player
 *
 * HD: the game has no movies any more. What is left counts 30 frames and then ends the event.
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep

#include "d/actor/d_a_movie_player.h"
#include "Z2AudioLib/Z2Instances.h"
#include "d/d_com_inf_game.h"
#include "f_op/f_op_overlap_mng.h"

static const u32 MOVIE_FRAMES = 30;

static u32 daMP_frame;

static u32 daMP_Get_MovieRestFrame() {
    if (daMP_frame >= MOVIE_FRAMES) {
        return 0;
    }
    return MOVIE_FRAMES - daMP_frame++;
}

static void daMP_Set_PercentMovieVolume(f32 volume) {}

static u32 daMP_THPPlayerGetTotalFrame() {
    return MOVIE_FRAMES;
}

static int daMP_THPPlayerPlay() {
    daMP_frame = 0;
    return 1;
}

static void daMP_THPPlayerStop() {
    daMP_frame = MOVIE_FRAMES;
}

static int daMP_THPPlayerPause() {
    return 0;
}

static void daMP_ActivePlayer_Draw() {
    if (!fopOvlpM_IsPeek() && (cAPICPad_ANY_BUTTON(0) || !daMP_c::daMP_c_Get_MovieRestFrame())) {
        dComIfGp_event_reset();
    }
}

int daMP_c::daMP_c_Init() {
    mpGetMovieRestFrame = daMP_Get_MovieRestFrame;
    mpSetPercentMovieVol = daMP_Set_PercentMovieVolume;
    mpTHPGetTotalFrame = daMP_THPPlayerGetTotalFrame;
    mpTHPPlay = daMP_THPPlayerPlay;
    mpTHPStop = daMP_THPPlayerStop;
    mpTHPPause = daMP_THPPlayerPause;

    m_myObj = this;
    return cPhs_COMPLEATE_e;
}

int daMP_c::daMP_c_Finish() {
    m_myObj = NULL;
    return 1;
}

int daMP_c::daMP_c_Main() {
    return 1;
}

void daMP_Dlst_base_c::draw() {
    daMP_ActivePlayer_Draw();
}

static daMP_Dlst_base_c daMP_c_Dlst_base;

int daMP_c::daMP_c_Draw() {
    dComIfGd_set2DOpa(&daMP_c_Dlst_base);
    return 1;
}

int daMP_c::daMP_c_Callback_Init(fopAc_ac_c* i_this) {
    fopAcM_ct(i_this, daMP_c);
    return ((daMP_c*)i_this)->daMP_c_Init();
}

int daMP_c::daMP_c_Callback_Finish(daMP_c* i_this) {
    return i_this->daMP_c_Finish();
}

int daMP_c::daMP_c_Callback_Main(daMP_c* i_this) {
    mDoGph_gInf_c::resetDimming();
    return i_this->daMP_c_Main();
}

int daMP_c::daMP_c_Callback_Draw(daMP_c* i_this) {
    return i_this->daMP_c_Draw();
}

static int daMP_Callback_Dummy(daMP_c* i_this) {
    return 1;
}

static actor_method_class daMP_METHODS = {
    (process_method_func)daMP_c::daMP_c_Callback_Init,
    (process_method_func)daMP_c::daMP_c_Callback_Finish,
    (process_method_func)daMP_c::daMP_c_Callback_Main,
    (process_method_func)daMP_Callback_Dummy,
    (process_method_func)daMP_c::daMP_c_Callback_Draw,
};

actor_process_profile_definition g_profile_MOVIE_PLAYER = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 7,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_MOVIE_PLAYER_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daMP_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_MOVIE_PLAYER_e,
    /* Actor SubMtd */ &daMP_METHODS,
    /* Status       */ fopAcStts_UNK_0x40000_e | fopAcStts_NOPAUSE_e | fopAcStts_STAFF_PRIMARY_e | fopAcStts_UNK_0x4000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};

AUDIO_INSTANCES;
