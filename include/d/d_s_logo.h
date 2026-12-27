#ifndef D_S_D_S_LOGO_H
#define D_S_D_S_LOGO_H


#include "f_op/f_op_scene.h"
#include "m_Do/m_Do_dvd_thread.h"

class JKRExpHeap;
class JKRHeap;
struct ResTIMG;
class dDlst_2D_c;
class mDoDvdThd_mountXArchive_c;
class mDoDvdThd_mountArchive_c;
class mDoDvdThd_toMainRam_c;

class dScnLogo_c : public scene_class {
public:
    enum {
        /*  0 */ EXEC_WARNING_IN,
        /*  1 */ EXEC_WARNING_DISP,
        /*  2 */ EXEC_WARNING_OUT,
        /*  3 */ EXEC_NINTENDO_IN,
        /*  4 */ EXEC_NINTENDO_OUT,
        /*  5 */ EXEC_DOLBY_IN,
        /*  6 */ EXEC_DOLBY_OUT,
        /*  7 */ EXEC_DOLBY_OUT2,
        /*  8 */ EXEC_PROG_IN,
        /*  9 */ EXEC_PROG_SEL,
        /* 10 */ EXEC_PROG_OUT,
        /* 11 */ EXEC_PROG_SET,
        /* 12 */ EXEC_PROG_SET2,
        /* 13 */ EXEC_PROG_CHANGE,
        /* 14 */ EXEC_DVD_WAIT,
        /* 15 */ EXEC_SCENE_CHANGE,


    };

    dScnLogo_c() {}
    void preLoad_dyl_create();
    void preLoad_dyl_remove();
    bool preLoad_dyl();
    void checkProgSelect();
    int draw();
    void progInDraw();
    void progSelDraw();
    void progOutDraw();
    void progSetDraw();
    void progSet2Draw();
    void progChangeDraw();
    void warningInDraw();
    void warningDispDraw();
    void warningOutDraw();
    void nintendoInDraw();
    void nintendoOutDraw();
    void dolbyInDraw();
    void dolbyOutDraw();
    void dolbyOutDraw2();
    void dvdWaitDraw();
    void nextSceneChange();
    ~dScnLogo_c();
    int create();
    void dvdDataLoad();
    void setProgressiveMode(u8);
    u8 getProgressiveMode();
    bool isProgressiveMode();
    void setRenderMode();


    void logoInitHd();


    mDoDvdThd_mountXArchive_c* aramMount(const char* i_arcPath, JKRHeap* i_heap) {
        return mDoDvdThd_mountXArchive_c::create(i_arcPath, 0, JKRArchive::MOUNT_ARAM, i_heap);
    }

    mDoDvdThd_mountXArchive_c* onMemMount(const char* i_arcPath) {
        return mDoDvdThd_mountXArchive_c::create(i_arcPath, 0, JKRArchive::MOUNT_MEM, NULL);
    }
    
    static void onOpeningCut() {
    }

    static u8 isOpeningCut() {
        return 0;
    }
    

public:
    /* 0x1C4 */ request_of_phase_process_class field_0x1c4;
    /* 0x1CC */ mDoDvdThd_toMainRam_c* sceneCommand;
    /* 0x1D0 */ u32 field_0x1d0;
    /* 0x1D4 */ dDlst_2D_c* mWarning;
    /* 0x1D8 */ dDlst_2D_c* mWarningStart;
    /* 0x1DC */ dDlst_2D_c* mDolbyLogo;
    /* 0x1E0 */ dDlst_2D_c* mProgressiveChoice;
    /* 0x1E4 */ dDlst_2D_c* mProgressiveYes;
    /* 0x1E8 */ dDlst_2D_c* mProgressiveNo;
    /* 0x1EC */ dDlst_2D_c* mProgressiveSel;
    /* 0x1F0 */ request_of_phase_process_class* m_preLoad_dylPhase;
    /* 0x1F4 */ ResTIMG* mProgressivePro;
    /* 0x1F8 */ ResTIMG* mProgressiveInter;
    /* 0x1FC */ u8 mExecCommand;
    /* 0x1FD */ u8 field_0x209;
    /* 0x1FE */ u8 field_0x20a;
    /* 0x1FF */ u8 field_0x20b;
    /* 0x200 */ u16 mTimer;
    /* 0x202 */ u16 field_0x20e;
    /* 0x204 */ u16 field_0x210;
    /* 0x206 */ u16 field_0x212;
    /* 0x208 */ u16 field_0x214;
    /* 0x20C */ u32 field_0x218;
    /* 0x210 */ mDoDvdThd_mountXArchive_c* mpField0Command;
    /* 0x214 */ mDoDvdThd_mountXArchive_c* mpAlAnmCommand;
    /* 0x218 */ u8 field_0x228[4];
    /* 0x21C */ mDoDvdThd_mountXArchive_c* mpFmapResCommand;
    /* 0x220 */ mDoDvdThd_mountXArchive_c* mpDmapResCommand;
    /* 0x224 */ mDoDvdThd_mountXArchive_c* mpPadFmapResCommand;  // HD: the maps on the GamePad
    /* 0x228 */ mDoDvdThd_mountXArchive_c* mpPadDmapResCommand;
    /* 0x22C */ mDoDvdThd_mountXArchive_c* mpCollectResCommand;
    /* 0x230 */ u8 field_0x238[4];
    /* 0x234 */ mDoDvdThd_mountXArchive_c* mpItemIconCommand;
    /* 0x238 */ mDoDvdThd_mountXArchive_c* mpRingResCommand;
    /* 0x23C */ u8 field_0x244[4];
    /* 0x240 */ mDoDvdThd_mountXArchive_c* mpPlayerNameCommand;
    /* 0x244 */ mDoDvdThd_mountXArchive_c* mpItemInfResCommand;
    /* 0x248 */ mDoDvdThd_mountXArchive_c* mpButtonCommand;
    /* 0x24C */ u8 field_0x254[4];
    /* 0x250 */ mDoDvdThd_mountXArchive_c* mpBmgResCommand;
    /* 0x254 */ mDoDvdThd_mountXArchive_c* mpMsgComCommand;
    /* 0x258 */ mDoDvdThd_mountXArchive_c* mpMsgResCommand[7];
    /* 0x274 */ u8 field_0x280[0x10];
    /* 0x284 */ mDoDvdThd_mountXArchive_c* mpFontResCommand;
    /* 0x288 */ mDoDvdThd_mountXArchive_c* mpMain2DCommand;
    /* 0x28C */ mDoDvdThd_mountXArchive_c* mpRubyResCommand;
    /* 0x290 */ mDoDvdThd_toMainRam_c* mParticleCommand;
    /* 0x294 */ mDoDvdThd_toMainRam_c* mItemTableCommand;
    /* 0x298 */ mDoDvdThd_toMainRam_c* mEnemyItemCommand;
};

static int phase_0(dScnLogo_c* logo);
static int phase_1(dScnLogo_c* logo);
static int phase_2(dScnLogo_c* logo);

typedef int (*dScnLogo_Method)(dScnLogo_c*);;

#endif /* D_S_D_S_LOGO_H */
