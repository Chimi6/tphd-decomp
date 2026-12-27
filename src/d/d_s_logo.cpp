/**
 * d_s_logo.cpp
 * Game Boot Logo's Display
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_s_logo.h"
#include "DebugAutoTest.h"
#include "JSystem/JKernel/JKRAram.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "JSystem/JUtility/JUTConsole.h"
#include "c/c_dylink.h"
#include "d/d_com_inf_game.h"
#include "d/d_hd_boot_logo.h"
#include "d/d_hd_screen.h"
#include "d/d_item.h"
#include "d/d_map_path_dmap.h"
#include "d/d_msg_object.h"
#include "d/d_rvl_fb_copy.h"
#include "m_Do/m_Do_MemCard.h"
#include "m_Do/m_Do_Reset.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_graphic.h"
#include "m_Do/m_Do_machine.h"
#include "m_Do/m_Do_main.h"
#include "m_Re/m_Re_controller_pad.h"
#include <cstdio>
#include <cstring>
#include <revolution/os.h>
#include <revolution/sc.h>

extern "C" {
extern void* (*MEMAllocFromDefaultHeapEx)(u32 size, int alignment);
extern void (*MEMFreeToDefaultHeap)(void* ptr);
void GX2SetTVGamma(f32 i_gamma);
void GX2SetDRCGamma(f32 i_gamma);
}

void func_02BDE9C8(bool);
void func_0200BDDC();

#define LOGO_ARC "LogoUs"

class dLog_HIO_c : public JORReflexible {
public:
    dLog_HIO_c();
    virtual ~dLog_HIO_c() {}

    void genMessage(JORMContext*);

    u8 field_0x4[0x8 - 0x4];
};  // Size: 0x8

static dLog_HIO_c g_LogHIO;

dLog_HIO_c::dLog_HIO_c() {}

dHdBootLogo_c* g_bootLogo;

void dScnLogo_c::preLoad_dyl_create() {
    m_preLoad_dylPhase = new request_of_phase_process_class[14];
    JUT_ASSERT(194, m_preLoad_dylPhase != NULL);

    memset(m_preLoad_dylPhase, 0, sizeof(request_of_phase_process_class) * 14);
}

void dScnLogo_c::preLoad_dyl_remove() {
    delete[] m_preLoad_dylPhase;
}

typedef void (dScnLogo_c::*execFunc)();
static execFunc l_execFunc[] = {
    &dScnLogo_c::warningInDraw,   &dScnLogo_c::warningDispDraw, &dScnLogo_c::warningOutDraw,
    &dScnLogo_c::nintendoInDraw,  &dScnLogo_c::nintendoOutDraw, &dScnLogo_c::dolbyInDraw,
    &dScnLogo_c::dolbyOutDraw,    &dScnLogo_c::dolbyOutDraw2,   &dScnLogo_c::progInDraw,
    &dScnLogo_c::progSelDraw,     &dScnLogo_c::progOutDraw,     &dScnLogo_c::progSetDraw,
    &dScnLogo_c::progSet2Draw,    &dScnLogo_c::progChangeDraw,  &dScnLogo_c::dvdWaitDraw,
    &dScnLogo_c::nextSceneChange,

};

static s16 const l_preLoad_dylKeyTbl[14] = {
    fpcNm_BG_e,
    fpcNm_DEMO00_e,
    fpcNm_NBOMB_e,
    fpcNm_SPINNER_e,
    fpcNm_Obj_LifeContainer_e,
    fpcNm_CROD_e,
    fpcNm_DISAPPEAR_e,
    fpcNm_Tag_Attp_e,
    fpcNm_MG_ROD_e,
    fpcNm_BOOMERANG_e,
    fpcNm_ARROW_e,
    fpcNm_SUSPEND_e,
    fpcNm_MIDNA_e,
    fpcNm_Obj_Yousei_e,
};

bool dScnLogo_c::preLoad_dyl() {
    bool ret = true;
    int var_r28 = 14;

    for (int i = 0; i < var_r28; i++) {
        int phase_state = cDylPhs::Link(&m_preLoad_dylPhase[i], l_preLoad_dylKeyTbl[i]);

        if (phase_state != cPhs_COMPLEATE_e) {
            ret = false;
        }
    }

    return ret;
}

int dScnLogo_c::draw() {
    cLib_calcTimer<u16>(&mTimer);
    (this->*l_execFunc[mExecCommand])();
    return 1;
}

void dScnLogo_c::progInDraw() {
    dComIfGd_set2DOpa(mProgressiveChoice);
    dComIfGd_set2DOpa(mProgressiveYes);
    dComIfGd_set2DOpa(mProgressiveNo);

    if (mTimer == 0) {
        mExecCommand = EXEC_PROG_SEL;
        mTimer = 600;
        field_0x20e = 30;
        field_0x210 = field_0x20e;
        field_0x212 = 0;
        field_0x20b = 0;
    }
}

void dScnLogo_c::progSelDraw() {
    dComIfGd_set2DOpa(mProgressiveChoice);
    dComIfGd_set2DOpa(mProgressiveYes);
    dComIfGd_set2DOpa(mProgressiveNo);

    if (field_0x20b == 0) {
        if (field_0x209 == 0) {
            if (mReCPd::getTrigRight(PAD_1) || mReCPd::getStickX(PAD_1) > 0.5f)
            {
                mDoAud_seStart(Z2SE_SY_CURSOR_OPTION, NULL, 0, 0);
                field_0x209 = 1;
                field_0x20e = 30;
                field_0x210 = field_0x20e;
                field_0x212 = 0;
            }
        } else {
            if (mReCPd::getTrigLeft(PAD_1) || mReCPd::getStickX(PAD_1) < -0.5f)
            {
                mDoAud_seStart(Z2SE_SY_CURSOR_OPTION, NULL, 0, 0);
                field_0x209 = 0;
                field_0x20e = 30;
                field_0x210 = field_0x20e;
                field_0x212 = 0;
            }
        }

        if (cAPICPad_A_TRIGGER(PAD_1) || mTimer == 0)
        {
            if (field_0x209 == 0) {
                J2DPicture* pic = mProgressiveSel->getPicture();
                pic->changeTexture(mProgressivePro, 0);

                setProgressiveMode(OS_PROGRESSIVE_MODE_ON);

                mDoRst::setProgChgFlag(1);

                mDoAud_seStart(Z2SE_SY_TALK_WIN_CLOSE, NULL, 0, 0);
            } else {
                J2DPicture* pic = mProgressiveSel->getPicture();
                pic->changeTexture(mProgressiveInter, 0);

                setProgressiveMode(OS_PROGRESSIVE_MODE_OFF);

                mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);
            }

            if (mTimer > 540) {
                field_0x20b = 1;
                field_0x214 = mTimer - 540;
            } else {
                mExecCommand = EXEC_PROG_OUT;
                mTimer = 30;
                mDoGph_gInf_c::startFadeOut(mTimer);
                field_0x20e = 30;
                field_0x210 = field_0x20e;
                field_0x212 = 0;
            }

            mDoRst::setProgSeqFlag(0);
        }
    } else {
        if (field_0x214 == 0) {
            mExecCommand = EXEC_PROG_OUT;
            mTimer = 30;
            mDoGph_gInf_c::startFadeOut(30);
            field_0x20e = 30;
            field_0x210 = field_0x20e;
            field_0x212 = 0;
        } else {
            field_0x214--;
        }
    }

    f32 alpha = (f32)field_0x210 / (f32)field_0x20e;
    if (field_0x212 != 0) {
        alpha = 1.0f - alpha;
    }
    u8 r = alpha * 255.0f;
    u8 g = alpha * 200.0f;

    if (field_0x209 != 0) {
        mProgressiveYes->getPicture()->setWhite(JUtility::TColor(160, 160, 160, 255));
        mProgressiveYes->getPicture()->setBlack(JUtility::TColor(0, 0, 0, 0));

        mProgressiveNo->getPicture()->setWhite(JUtility::TColor(255, 200, 0, 255));
        mProgressiveNo->getPicture()->setBlack(JUtility::TColor(r, g, 0, 0));
    } else {
        mProgressiveYes->getPicture()->setWhite(JUtility::TColor(255, 200, 0, 255));
        mProgressiveYes->getPicture()->setBlack(JUtility::TColor(r, g, 0, 0));

        mProgressiveNo->getPicture()->setWhite(JUtility::TColor(160, 160, 160, 255));
        mProgressiveNo->getPicture()->setBlack(JUtility::TColor(0, 0, 0, 0));
    }

    if (field_0x210 == 0) {
        field_0x210 = field_0x20e;
        field_0x212 ^= 1;
    } else {
        field_0x210--;
    }
}

void dScnLogo_c::progOutDraw() {
    dComIfGd_set2DOpa(mProgressiveChoice);
    dComIfGd_set2DOpa(mProgressiveYes);
    dComIfGd_set2DOpa(mProgressiveNo);

    if (mTimer == 0) {
        if (field_0x218 != 0 && field_0x209 == 0)
        {
            mExecCommand = EXEC_PROG_CHANGE;
            mTimer = 150;
        } else if (field_0x218 == 0 && field_0x209 != 0) {
            mTimer = 90;
            mExecCommand = EXEC_NINTENDO_IN;

            mDoGph_gInf_c::startFadeIn(30);
        } else {
            mExecCommand = EXEC_PROG_SET;
            mTimer = 150;
            mDoGph_gInf_c::startFadeIn(30);
        }
    }
}

void dScnLogo_c::progSetDraw() {
    dComIfGd_set2DOpa(mProgressiveSel);

    if (mTimer == 0) {
        mExecCommand = EXEC_PROG_SET2;
        mTimer = 30;
        mDoGph_gInf_c::startFadeOut(30);
    }
}

void dScnLogo_c::progSet2Draw() {
    dComIfGd_set2DOpa(mProgressiveSel);

    if (mTimer == 0) {
        if (getProgressiveMode() != 0) {
            mTimer = 150;
        } else {
            mTimer = 30;
        }

        mExecCommand = EXEC_PROG_CHANGE;
    }
}

void dScnLogo_c::progChangeDraw() {
    if (getProgressiveMode() != 0 && mTimer == 90 && field_0x209 == 0) {
        setRenderMode();
    }

    if (mTimer == 0) {
        mDoGph_gInf_c::startFadeIn(30);
    }
}

void dScnLogo_c::warningInDraw() {
    dComIfGd_set2DOpa(mWarning);

    if (mTimer == 0) {
        mExecCommand = EXEC_WARNING_DISP;
        mTimer = 3510;
        field_0x20e = 30;
        field_0x210 = field_0x20e;
        field_0x212 = 1;
    }
}

void dScnLogo_c::warningDispDraw() {
    dComIfGd_set2DOpa(mWarning);
    dComIfGd_set2DOpa(mWarningStart);

    f32 alphaf = (f32)field_0x210 / (f32)field_0x20e;
    if (field_0x212 != 0) {
        alphaf = 1.0f - alphaf;
    }

    u8 alpha = 255.0f * alphaf;
    mWarningStart->setAlpha(alpha);

    if (field_0x210 == 0) {
        field_0x210 = field_0x20e;
        field_0x212 ^= 1;
    } else {
        field_0x210--;
    }

    if (mTimer == 0 || mDoCPd_c::getTrig(PAD_1) &
                           (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y | PAD_BUTTON_START |
                            PAD_TRIGGER_Z | PAD_TRIGGER_L | PAD_TRIGGER_R | PAD_BUTTON_LEFT |
                            PAD_BUTTON_RIGHT | PAD_BUTTON_DOWN | PAD_BUTTON_UP))
    {
        mExecCommand = EXEC_WARNING_OUT;
        mTimer = 30;
        mDoGph_gInf_c::startFadeOut(30);
        mDoRst::setWarningDispFlag(1);
    }
}

void dScnLogo_c::warningOutDraw() {
    dComIfGd_set2DOpa(mWarning);

    if (mTimer == 0) {
        mTimer = 90;
        mExecCommand = EXEC_NINTENDO_IN;
        mDoGph_gInf_c::startFadeIn(30);
    }
}

void dScnLogo_c::nintendoInDraw() {
    // HD: the boot logo shows it
    if (mTimer == 0) {
        mExecCommand = EXEC_NINTENDO_OUT;
        mTimer = 30;
        mDoGph_gInf_c::startFadeOut(30);
    }
}

void dScnLogo_c::nintendoOutDraw() {
    if (mTimer == 0) {
        mExecCommand = EXEC_DOLBY_IN;
        mTimer = 90;
        mDoGph_gInf_c::startFadeIn(30);
    }
}

void dScnLogo_c::dolbyInDraw() {
    dComIfGd_set2DOpa(mDolbyLogo);

    if (mTimer == 0) {
        mExecCommand = EXEC_DOLBY_OUT;
        mTimer = 30;
        mDoGph_gInf_c::startFadeOut(30);
    }
}

void dScnLogo_c::dolbyOutDraw() {
    dComIfGd_set2DOpa(mDolbyLogo);

    if (mTimer == 0) {
        mExecCommand = EXEC_DOLBY_OUT2;
        mTimer = 30;
        mDoGph_gInf_c::startFadeIn(30);
    }
}

void dScnLogo_c::dolbyOutDraw2() {
    if (mTimer == 0) {
        mExecCommand = EXEC_DVD_WAIT;
    }
}

void dScnLogo_c::dvdWaitDraw() {
    if (!dComIfG_syncAllObjectRes()) {
        if (
            mpField0Command->sync()
            && mpAlAnmCommand->sync()
            && mpFmapResCommand->sync()
            && mpDmapResCommand->sync()
            && mpPadFmapResCommand->sync()
            && mpPadDmapResCommand->sync()
            && mpCollectResCommand->sync()
            && mpItemIconCommand->sync()
            && mpRingResCommand->sync()
            && mpPlayerNameCommand->sync()
            && mpItemInfResCommand->sync()
            && mpButtonCommand->sync()
            && mpBmgResCommand->sync()
            && mpMsgComCommand->sync()
            && mpMsgResCommand[0]->sync()
            && mpMsgResCommand[1]->sync()
            && mpMsgResCommand[2]->sync()
            && mpMsgResCommand[3]->sync()
            && mpMsgResCommand[4]->sync()
            && mpMsgResCommand[5]->sync()
            && mpMsgResCommand[6]->sync()
            && mpFontResCommand->sync()
            && mpMain2DCommand->sync()
            && mpRubyResCommand->sync()
            && mParticleCommand->sync()
            && mItemTableCommand->sync()
            && mEnemyItemCommand->sync()
            && preLoad_dyl()
            && mDoAud_zelAudio_c::isInitFlag()
            && g_mDoMemCd_control.LoadSyncCommon(g_dComIfG_gameInfo.field_hd_0x1e44c))
        {
            mDoRst::setLogoScnFlag(0);
            mDoRst::setProgSeqFlag(0);
            mDoRst::setProgChgFlag(0);
            func_0200BDDC();
            mExecCommand = EXEC_SCENE_CHANGE;
        }
    }
}

void dScnLogo_c::nextSceneChange() {
    if (!mDoRst::isReset()) {
        if (!isOpeningCut())
        {
            dComIfG_changeOpeningScene(this, fpcNm_OPENING_SCENE_e, 30);
        } else {
        }
    }
}

dScnLogo_c::~dScnLogo_c() {
    if (mDoRst::isReset()) {
        Z2AudioMgr::getInterface()->resetProcess(5, true);

        mDoRst_reset(0, 0x80000000, 0);
    }

    preLoad_dyl_remove();

    dComIfGp_particle_createCommon(mParticleCommand->getMemAddress(), mParticleCommand->getGtxData());
    dComIfGp_setFieldMapArchive2(mpField0Command->getArchive());
    dComIfGp_setAnmArchive(mpAlAnmCommand->getArchive());
    dComIfGp_setFmapResArchive(mpFmapResCommand->getArchive());
    dComIfGp_setDmapResArchive(mpDmapResCommand->getArchive());
    dComIfGp_setPadFmapResArchive(mpPadFmapResCommand->getArchive());
    dComIfGp_setPadDmapResArchive(mpPadDmapResCommand->getArchive());
    dComIfGp_setCollectResArchive(mpCollectResCommand->getArchive());
    dComIfGp_setItemIconArchive(mpItemIconCommand->getArchive());
    dComIfGp_setAllMapArchive(NULL);
    dComIfGp_setRingResArchive(mpRingResCommand->getArchive());
    dComIfGp_setNameResArchive(mpPlayerNameCommand->getArchive());
    dComIfGp_setDemoMsgArchive(mpItemInfResCommand->getArchive());

    dComIfGp_setMeterButtonArchive(mpButtonCommand->getArchive());

    dComIfGp_setErrorResArchive(NULL);
    dComIfGp_setMsgDtArchive(0, mpBmgResCommand->getArchive());
    dComIfGp_setMsgCommonArchive(mpMsgComCommand->getArchive());
    for (int i = 0; i < 7; i++) {
        dComIfGp_setMsgArchive(i, mpMsgResCommand[i]->getArchive());
    }
    dComIfGp_setFontArchive(mpFontResCommand->getArchive());
    dComIfGp_setRubyArchive(mpRubyResCommand->getArchive());
    dComIfGp_setMain2DArchive(mpMain2DCommand->getArchive());

    dHdPadScreen_c::create();

    delete mpField0Command;
    delete mpAlAnmCommand;
    delete mpFmapResCommand;
    delete mpDmapResCommand;
    delete mpPadFmapResCommand;
    delete mpPadDmapResCommand;
    delete mpCollectResCommand;
    delete mpItemIconCommand;
    delete mpRingResCommand;
    delete mpPlayerNameCommand;
    delete mpItemInfResCommand;
    delete mpButtonCommand;
    delete mpBmgResCommand;
    delete mpMsgComCommand;
    for (int i = 0; i < 7; i++) {
        delete mpMsgResCommand[i];
    }
    delete mpFontResCommand;
    delete mpMain2DCommand;
    delete mpRubyResCommand;

    delete mParticleCommand;

    JKRAramHeap* aram_heap = JKRAram::getAramHeap();
    u32 free_size = aram_heap->getTotalFreeSize();
    mDoExt_getMesgFont();
    mDoExt_getSubFont();
    mDoExt_getRubyFont();
    mDoExt_setAraCacheSize(free_size - aram_heap->getTotalFreeSize());

    dComIfGp_setItemTable(mItemTableCommand->getMemAddress());
    delete mItemTableCommand;

    dEnemyItem_c::setItemData((u8*)mEnemyItemCommand->getMemAddress());
    delete mEnemyItemCommand;

    dDlst_shadowControl_c::setSimpleTex((ResTIMG*)dComIfG_getObjectRes("Always", 0x4A));

    dComIfG_inf_c::createBaseCsr();
    dTres_c::createWork();
    dMpath_c::createWork();

    OS_REPORT("\x1b[31m%d gameHeap->getFreeSize %08x(%d)\n\x1b[m", 1479, mDoExt_getGameHeap()->getFreeSize(), mDoExt_getGameHeap()->getFreeSize());

    g_rvlEnableExtraFramebufferCopy = false;
}

static int phase_0(dScnLogo_c* i_this) {
    mDoGph_gInf_c::setFadeColor(*(JUtility::TColor*)&g_blackColor);
    dComIfGp_particle_create();

    OS_REPORT("\x1b[31m%d gameHeap->getFreeSize %08x(%d)\n\x1b[m", 1695, mDoExt_getGameHeap()->getFreeSize(), mDoExt_getGameHeap()->getFreeSize());

    return cPhs_NEXT_e;
}

static int phase_1(dScnLogo_c* i_this) {
    if (!cDyl_InitAsyncIsDone()) {
        return cPhs_INIT_e;
    }

    mDoRst::setLogoScnFlag(1);

    OS_REPORT("\x1b[32m%d archiveHeap->getTotalFreeSize %08x\n\x1b[m", 1862, archiveHeap->getTotalFreeSize());
    archiveHeap->dump_sort();
    return cPhs_NEXT_e;
}

static int phase_2(dScnLogo_c* i_this) {
    if (dComIfG_syncAllObjectRes()) {
        return cPhs_INIT_e;
    } else {
        return cPhs_COMPLEATE_e;
    }
}

static int resLoad(request_of_phase_process_class* i_phase, dScnLogo_c* i_this) {
    static int (*l_method[3])(void*) = {(int (*)(void*))phase_0, (int (*)(void*))phase_1,
                                        (int (*)(void*))phase_2};

    return dComLbG_PhaseHandler(i_phase, l_method, i_this);
}

void dHdBootLogo_c::createPicture() {
    JKRHeap* heap = mDoExt_setCurrentHeap(mpHeap);

    mpPicture[0] = new dDlst_2D_c((ResTIMG*)dComIfG_getObjectRes(LOGO_ARC, 1), -100, 0, 404, 224, 255);
    mpPicture[1] = new dDlst_2D_c((ResTIMG*)dComIfG_getObjectRes(LOGO_ARC, 2), 304, 0, 404, 224, 255);
    mpPicture[2] = new dDlst_2D_c((ResTIMG*)dComIfG_getObjectRes(LOGO_ARC, 3), -100, 224, 404, 224, 255);
    mpPicture[3] = new dDlst_2D_c((ResTIMG*)dComIfG_getObjectRes(LOGO_ARC, 4), 304, 224, 404, 224, 255);

    OS_REPORT("\x1b[32m%d archiveHeap->getTotalFreeSize %08x\n\x1b[m", 207, archiveHeap->getTotalFreeSize());
    mDoExt_setCurrentHeap(heap);
}

void dScnLogo_c::logoInitHd() {
    g_bootLogo->createPicture();

    mProgressivePro = NULL;
    mProgressiveNo = NULL;
    mProgressiveChoice = NULL;
    mProgressiveYes = NULL;
    mProgressiveSel = NULL;
    mProgressiveInter = NULL;
    mWarning = NULL;
    mWarningStart = NULL;
    mDolbyLogo = NULL;

    JFWDisplay::getManager()->getFader()->setStatus((JUTFader::EStatus)2, 0);
    func_02BDE9C8(true);

    OS_REPORT("\x1b[32m%d archiveHeap->getTotalFreeSize %08x\n\x1b[m", 2160, archiveHeap->getTotalFreeSize());
}

void dScnLogo_c::dvdDataLoad() {
    g_mDoMemCd_control.loadCommon();

    int rt;

    rt = dComIfG_setObjectRes("Always", (u8)0, NULL);
    JUT_ASSERT(2420, rt == 1);

    OS_REPORT("\x1b[32m%d archiveHeap->getTotalFreeSize %08x\n\x1b[m", 2421, archiveHeap->getTotalFreeSize());
    archiveHeap->dump_sort();

    rt = dComIfG_setObjectRes("Alink", (u8)0, NULL);
    JUT_ASSERT(2429, rt == 1);

    rt = dComIfG_setObjectRes("NNGC", (u8)0, NULL);
    JUT_ASSERT(2433, rt == 1);

    OS_REPORT("\x1b[32m%d archiveHeap->getTotalFreeSize %08x\n\x1b[m", 2436, archiveHeap->getTotalFreeSize());

    mpField0Command = aramMount("/res/FieldMap/Field0.arc", mDoExt_getJ2dHeap());
    mpAlAnmCommand = aramMount("/res/Object/AlAnm.arc", NULL);
    mpFmapResCommand = aramMount("/res/LayoutRevo/fmapresR.arc", mDoExt_getJ2dHeap());
    mpDmapResCommand = aramMount("/res/LayoutRevo/dmapresR.arc", mDoExt_getJ2dHeap());
    mpPadFmapResCommand = aramMount("/res/LayoutRevo/gamepad_fmapresR.arc", mDoExt_getJ2dHeap());
    mpPadDmapResCommand = aramMount("/res/LayoutRevo/gamepad_dmapresR.arc", mDoExt_getJ2dHeap());
    mpCollectResCommand = aramMount("/res/LayoutRevo/clctresR.arc", mDoExt_getJ2dHeap());
    mpItemIconCommand = aramMount("/res/Layout/itemicon.arc", mDoExt_getJ2dHeap());
    mpRingResCommand = aramMount("/res/LayoutRevo/ringresR.arc", mDoExt_getJ2dHeap());
    mpPlayerNameCommand = aramMount("/res/Layout/playerName.arc", mDoExt_getJ2dHeap());
    mpItemInfResCommand = aramMount("/res/LayoutRevo/itmInfResR.arc", mDoExt_getJ2dHeap());
    mpButtonCommand = aramMount("/res/LayoutRevo/buttonR.arc", mDoExt_getJ2dHeap());

    static char l_msgPath[0x20];
    sprintf(l_msgPath, "/res/Msg%s/bmgres.arc", dMsgObject_c::getLanguageName());
    mpBmgResCommand = onMemMount(l_msgPath);

    mpMsgComCommand = aramMount("/res/LayoutRevo/msgcomR.arc", mDoExt_getJ2dHeap());
    mpMsgResCommand[0] = aramMount("/res/LayoutRevo/msgres00R.arc", mDoExt_getJ2dHeap());
    mpMsgResCommand[1] = aramMount("/res/LayoutRevo/msgres01R.arc", mDoExt_getJ2dHeap());
    mpMsgResCommand[2] = aramMount("/res/LayoutRevo/msgres02R.arc", mDoExt_getJ2dHeap());
    mpMsgResCommand[3] = aramMount("/res/LayoutRevo/msgres03R.arc", mDoExt_getJ2dHeap());
    mpMsgResCommand[4] = aramMount(dComIfGp_getLanguage() != 0 ? "/res/Layout/msgres04F.arc" : "/res/Layout/msgres04.arc", mDoExt_getJ2dHeap());
    mpMsgResCommand[5] = aramMount("/res/Layout/msgres05.arc", mDoExt_getJ2dHeap());
    mpMsgResCommand[6] = aramMount("/res/Layout/msgres06.arc", mDoExt_getJ2dHeap());

    mpMain2DCommand = onMemMount("/res/LayoutRevo/main2DR.arc");

    if (dComIfGp_getRegion() == 1) {
        mpFontResCommand = onMemMount("/res/Fontjp/fontres.arc");
        mpRubyResCommand = onMemMount("/res/Fontjp/rubyres.arc");
    } else if (dComIfGp_getRegion() == 4) {
        mpFontResCommand = onMemMount("/res/Fonteu/fontres.arc");
        mpRubyResCommand = onMemMount("/res/Fonteu/rubyres.arc");
    } else {
        mpFontResCommand = onMemMount("/res/Fontus/fontres.arc");
        mpRubyResCommand = onMemMount("/res/Fontus/rubyres.arc");
    }

    mParticleCommand = mDoDvdThd_toMainRam_c::create("/res/Particle/common-r.jpc", 0, dComIfGp_particle_getResHeap(), "/tex/Particle/common-r.jpc.gtx");
    mItemTableCommand = mDoDvdThd_toMainRam_c::create("/res/ItemTable/item_table.bin", 0, NULL);
    mEnemyItemCommand = mDoDvdThd_toMainRam_c::create("/res/ItemTable/enemy_table.bin", 0, NULL);

    preLoad_dyl_create();
    preLoad_dyl();
}

int dScnLogo_c::create() {
    int phase_state = resLoad(&field_0x1c4, this);
    if (phase_state != cPhs_COMPLEATE_e) {
        return phase_state;
    }

    g_rvlEnableExtraFramebufferCopy = true;

    logoInitHd();

    OS_REPORT("\x1b[31m%d gameHeap->getFreeSize %08x(%d)\n\x1b[m", 1732, mDoExt_getGameHeap()->getFreeSize(), mDoExt_getGameHeap()->getFreeSize());

    dvdDataLoad();

    OS_REPORT("\x1b[31m%d gameHeap->getFreeSize %08x(%d)\n\x1b[m", 1738, mDoExt_getGameHeap()->getFreeSize(), mDoExt_getGameHeap()->getFreeSize());

    mDoGph_gInf_c::setTickRate(OS_TIMER_CLOCK / 60);
    mDoGph_gInf_c::waitBlanking(0);
    
    field_0x20a = 0;

    mExecCommand = EXEC_DVD_WAIT;
    mTimer = 0;
    mDoGph_gInf_c::startFadeIn(0);

    mDoRst::offReset();

    return phase_state;
}

static int dScnLogo_Create(scene_class* i_this) {
    return (new (i_this) dScnLogo_c())->create();
}

static int dScnLogo_Execute(dScnLogo_c* i_this) {
    fpc_ProcID id = fpcM_GetID(i_this);

    if (mDoRst::isReset()) {
        fopScnM_ChangeReq(i_this, fpcNm_LOGO_SCENE_e, 0, 5);
    }

    return 1;
}

static int dScnLogo_Draw(dScnLogo_c* i_this) {
    i_this->draw();
    return 1;
}

static int dScnLogo_Delete(dScnLogo_c* i_this) {
    i_this->~dScnLogo_c();
    return 1;
}

static int dScnLogo_IsDelete(dScnLogo_c* i_this) {
    return 1;
}

dHdBootLogo_c::dHdBootLogo_c(void* i_buffer, JKRHeap* i_heap) {
    mpBuffer = i_buffer;
    mpHeap = i_heap;
    mIsEnd = false;
    dComIfG_setObjectRes(LOGO_ARC, (u8)0, i_heap);

    mpPicture[0] = NULL;
    mpPicture[1] = NULL;
    mpPicture[2] = NULL;
    mpPicture[3] = NULL;
}

void dHdBootLogo_c::create() {
    if (g_bootLogo == NULL) {
        void* buffer = MEMAllocFromDefaultHeapEx(0x340000, 0x10);
        JKRExpHeap* heap = JKRExpHeap::create(buffer, 0x340000, mDoExt_getGameHeap(), false);
        JKRHeap* prevHeap = mDoExt_setCurrentHeap(heap);
        g_bootLogo = new dHdBootLogo_c(buffer, heap);
        mDoExt_setCurrentHeap(prevHeap);
    }
}

dHdBootLogo_c::~dHdBootLogo_c() {
    delete mpPicture[0];
    delete mpPicture[1];
    delete mpPicture[2];
    delete mpPicture[3];
    dComIfG_deleteObjectResMain(LOGO_ARC);
}

void dHdBootLogo_c::remove() {
    if (g_bootLogo != NULL) {
        void* buffer = g_bootLogo->mpBuffer;
        JKRHeap* heap = g_bootLogo->mpHeap;
        JKRHeap* prevHeap = mDoExt_setCurrentHeap(heap);
        delete g_bootLogo;
        g_bootLogo = NULL;
        mDoExt_setCurrentHeap(prevHeap);
        heap->destroy();
        MEMFreeToDefaultHeap(buffer);
    }
}

static inline void dLogo_setBrightness(u8 i_brightness) {
    // the TV and the GamePad, as in the options
    f32 tvGamma[6] = {0.8f, 0.9f, 1.0f, 1.1f, 1.2f, 1.3f};
    f32 drcGamma[6] = {0.91f, 1.112f, 1.333f, 1.4f, 1.466f, 1.533f};

    g_dComIfG_gameInfo.info.getPlayer().getConfig().setBrightness(i_brightness);
    GX2SetTVGamma(tvGamma[i_brightness - 1]);
    GX2SetDRCGamma(drcGamma[i_brightness - 1]);
}

void dHdBootLogo_c::draw() {
    if (mIsEnd && JFWDisplay::getManager()->getFader()->getStatus() != 3) {
        remove();
        dLogo_setBrightness(3);
        return;
    }

    dHdScreen_setMenuOnly(1);
    if (mpPicture[0] != NULL) {
        dComIfGd_set2DOpa(mpPicture[0]);
        dComIfGd_set2DOpa(mpPicture[1]);
        dComIfGd_set2DOpa(mpPicture[2]);
        dComIfGd_set2DOpa(mpPicture[3]);
    }
}

void dHdBootLogo_c::end() {
    mIsEnd = true;
    JUTFader* fader = JFWDisplay::getManager()->getFader();
    fader->setStatus((JUTFader::EStatus)1, 0);
    fader->setStatus((JUTFader::EStatus)1, -1);
    fader->startFadeOut(30);
}

void dScnLogo_c::setProgressiveMode(u8 mode) {
    SCSetProgressiveMode(mode);
}

u8 dScnLogo_c::getProgressiveMode() {
    return SCGetProgressiveMode();
}

void dScnLogo_c::setRenderMode() {
    mDoMch_render_c::setProgressiveMode();
}

static scene_method_class l_dScnLogo_Method = {
    (process_method_func)dScnLogo_Create,
    (process_method_func)dScnLogo_Delete,
    (process_method_func)dScnLogo_Execute,
    (process_method_func)dScnLogo_IsDelete,
    (process_method_func)dScnLogo_Draw,
};

scene_process_profile_definition g_profile_LOGO_SCENE = {
    /* Layer ID     */ fpcLy_ROOT_e,
    /* List ID      */ 1,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_LOGO_SCENE_e,
    /* Proc SubMtd  */ &g_fpcNd_Method.base,
    /* Size         */ sizeof(dScnLogo_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopScn_Method.base,
    /* Scene SubMtd */ &l_dScnLogo_Method,
                       0,
};
