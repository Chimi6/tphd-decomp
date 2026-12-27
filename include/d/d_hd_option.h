#ifndef D_HD_OPTION_H
#define D_HD_OPTION_H

#include "d/d_com_inf_game.h"
#include "d/d_hd_pad.h"
#include "d/d_input_action.h"

// HD: what a setting of the option menu changes, in the save file and in the game

extern "C" {
void GX2SetTVGamma(f32 i_gamma);
void GX2SetDRCGamma(f32 i_gamma);
}

// how strongly an action answers: one number, or one for each axis (-1 turns it around)
struct dInputScale_c {
    /* 0x00 */ union {
        f32 mValue;
        dInputStick_c* mAxis;
    };
};

class dInputScaleRef_c;
void dInputMap_findScale(dInputMap_c* i_map, dInputScaleRef_c* o_scale, const char* i_name);

class dInputScaleRef_c {
public:
    dInputScaleRef_c(const char* i_name) {
        mName = i_name;
        mMap = 0;
        dInputMap_findScale(g_inputMaps[0], this, i_name);
    }

    dInputScale_c* get() {
        dInputMap_c* map = g_inputMaps[mMap];
        if (map->mVersion != (u32)mVersion) {
            dInputMap_findScale(map, this, mName);
        }
        return mScale;
    }

    /* 0x0 */ dInputScale_c* mScale;
    /* 0x4 */ const char* mName;
    /* 0x8 */ s16 mMap;
    /* 0xA */ s16 mVersion;
};

inline void dMo_setCameraInvert(u8 i_invert) {
    static dInputScaleRef_c l_camera("CameraControl");

    dInputStick_c* scale = l_camera.get()->mAxis;
    scale->x = (i_invert & 1) ? -1.0f : 1.0f;
    scale->y = (i_invert & 2) ? -1.0f : 1.0f;

    dSv_player_config_c& config = g_dComIfG_gameInfo.info.getPlayer().getConfig();
    config.setCameraControl((config.getCameraControl() & ~3) | (i_invert & 3));
}

inline void dMo_setSwimInvert(u8 i_invert) {
    static dInputScaleRef_c l_swim("SwimInvert");

    dInputStick_c* scale = l_swim.get()->mAxis;
    scale->x = (i_invert & 1) ? -1.0f : 1.0f;
    scale->y = (i_invert & 2) ? -1.0f : 1.0f;

    dSv_player_config_c& config = g_dComIfG_gameInfo.info.getPlayer().getConfig();
    config.setCameraControl((config.getCameraControl() & ~0xC) | ((i_invert & 3) << 2));
}

inline void dMo_setAim(u8 i_aim) {
    dSv_player_config_c& config = g_dComIfG_gameInfo.info.getPlayer().getConfig();
    config.setCameraControl((config.getCameraControl() & ~0x10) | ((i_aim & 1) << 4));
}

inline void dMo_setMotionControl(u8 i_off) {
    static dInputScaleRef_c l_motion("CameraMotionControl");

    l_motion.get()->mValue = i_off == 0 ? 2.0f : 0.0f;
    g_dComIfG_gameInfo.info.getPlayer().getConfig().setMotionControl(i_off);
}

inline void dMo_setBrightness(u8 i_brightness) {
    // the TV and the GamePad
    f32 tvGamma[6] = {0.8f, 0.9f, 1.0f, 1.1f, 1.2f, 1.3f};
    f32 drcGamma[6] = {0.91f, 1.112f, 1.333f, 1.4f, 1.466f, 1.533f};

    g_dComIfG_gameInfo.info.getPlayer().getConfig().setBrightness(i_brightness);
    GX2SetTVGamma(tvGamma[i_brightness - 1]);
    GX2SetDRCGamma(drcGamma[i_brightness - 1]);
}

#endif /* D_HD_OPTION_H */
