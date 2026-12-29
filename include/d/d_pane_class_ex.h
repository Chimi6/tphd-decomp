#ifndef D_PANE_D_PANE_CLASS_EX_H
#define D_PANE_D_PANE_CLASS_EX_H

#include "d/d_pane_class.h"

class J2DAnmBase;
class JKRArchive;
class JKRFileLoader;

// HD: new. A pane that brings an animation of its own; the class name is in the program, the names of
// the functions and members are guesses. Nothing makes one.
class CPaneMgrEx : public CPaneMgr {
public:
    // what the animation is, and whether it goes to the whole screen, the pane or the pane's material
    enum AnmType_e {
        ANM_NONE = 0,
        ANM_TRANSFORM_KEY_SCREEN = 1,
        ANM_TRANSFORM_KEY_PANE = 2,
        ANM_TRANSFORM_FULL_SCREEN = 3,
        ANM_TRANSFORM_FULL_PANE = 4,
        ANM_COLOR_KEY_SCREEN = 5,
        ANM_COLOR_KEY_PANE = 6,
        ANM_COLOR_KEY_MATERIAL = 7,
        ANM_COLOR_FULL_SCREEN = 8,
        ANM_COLOR_FULL_PANE = 9,
        ANM_COLOR_FULL_MATERIAL = 10,
        ANM_TEX_PATTERN_SCREEN = 11,
        ANM_TEX_PATTERN_PANE = 12,
        ANM_TEX_PATTERN_MATERIAL = 13,
        ANM_TEXTURE_SRT_SCREEN = 14,
        ANM_TEXTURE_SRT_PANE = 15,
        ANM_TEXTURE_SRT_MATERIAL = 16,
        ANM_TEV_REG_SCREEN = 17,
        ANM_TEV_REG_PANE = 18,
        ANM_TEV_REG_MATERIAL = 19,
        ANM_VISIBILITY_SCREEN = 20,
        ANM_VISIBILITY_PANE = 21,
        ANM_VTX_COLOR_KEY_SCREEN = 22,
        ANM_VTX_COLOR_KEY_PANE = 23,
        ANM_VTX_COLOR_FULL_SCREEN = 24,
        ANM_VTX_COLOR_FULL_PANE = 25,
    };

    CPaneMgrEx(J2DScreen* i_scrn, u64 i_tag, void* i_anmData, u8 i_anmType, u8 i_flags,
               JKRExpHeap* i_heap);
    CPaneMgrEx(J2DScreen* i_scrn, u64 i_tag, const char* i_anmName, JKRFileLoader* i_loader,
               u8 i_anmType, u8 i_flags, JKRExpHeap* i_heap);
    virtual ~CPaneMgrEx();

    void setAnimation(J2DAnmBase* i_anm);
    void initiateAnimation(J2DScreen* i_scrn, void* i_anmData, u8 i_anmType, u8 i_flags);
    void clearAnimation(u8 i_anmType);

private:
    /* 0x6C */ J2DScreen* mpScreen;
    /* 0x70 */ J2DAnmBase* mpAnm;
    /* 0x74 */ f32 mAnmSpeed;
    /* 0x78 */ f32 mAnmFrame;
    /* 0x7C */ u8 mAnmType;
};  // Size: 0x80

#endif /* D_PANE_D_PANE_CLASS_EX_H */
