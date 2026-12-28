/*
 * HD: lights and colour channels. The vertex shader does the lighting; the lights are copied as they are.
 */
#include <RVL_Wrap/GXHD.h>
#include <cmath>
#include <cstring>

#define LIGHT(obj) ((GXHD_LightObj*)(obj))

extern "C" {
/* they follow the projection in the vertex shader's block */
extern f32 GXHD_fogColor[4];
extern f32 GXHD_fogParam[4];
extern u32 GXHD_fogReg;  // the colour without its alpha, as it was given
extern u8 GXHD_fogType;
extern f32 GXHD_fogNoise[2];

void GXInitLightAttn(GXLightObj* o_light, f32 a0, f32 a1, f32 a2, f32 k0, f32 k1, f32 k2) {
    Vec cosAttn = {a0, a1, a2};
    Vec distAttn = {k0, k1, k2};
    LIGHT(o_light)->cosAttn = cosAttn;
    LIGHT(o_light)->distAttn = distAttn;
}

void GXInitLightSpot(GXLightObj* o_light, f32 i_cutoff, GXSpotFn i_func) {
    Vec a = {1.0f, 0.0f, 0.0f};
    if (i_cutoff <= 0.0f || i_cutoff > 90.0f) {
        i_func = GX_SP_OFF;
    }

    f32 r = cosf(i_cutoff * 3.1415927f / 180.0f);
    f32 d;
    switch (i_func) {
    case GX_SP_FLAT:
        a.x = -1000.0f * r;
        a.y = 1000.0f;
        break;
    case GX_SP_COS:
        d = 1.0f - r;
        a.x = -(r / d);
        a.y = 1.0f / d;
        break;
    case GX_SP_COS2:
        d = 1.0f - r;
        a.x = 0.0f;
        a.y = -(r / d);
        a.z = 1.0f / d;
        break;
    case GX_SP_SHARP:
        d = (1.0f - r) * (1.0f - r);
        a.x = r * (r - 2.0f) / d;
        a.y = 2.0f / d;
        a.z = -1.0f / d;
        break;
    case GX_SP_RING1:
        d = (1.0f - r) * (1.0f - r);
        a.x = -4.0f * r / d;
        a.y = 4.0f * (r + 1.0f) / d;
        a.z = -4.0f / d;
        break;
    case GX_SP_RING2:
        d = (1.0f - r) * (1.0f - r);
        a.x = 1.0f - (r + r) * r / d;
        a.y = 4.0f * r / d;
        a.z = -2.0f / d;
        break;
    case GX_SP_OFF:
    default:
        break;
    }
    LIGHT(o_light)->cosAttn = a;
}

void GXInitLightDistAttn(GXLightObj* o_light, f32 i_dist, f32 i_bright, GXDistAttnFn i_func) {
    Vec k = {1.0f, 0.0f, 0.0f};
    if (i_dist < 0.0f || i_bright <= 0.0f || i_bright >= 1.0f) {
        i_func = GX_DA_OFF;
    }

    switch (i_func) {
    case GX_DA_GENTLE:
        k.y = (1.0f - i_bright) / (i_bright * i_dist);
        break;
    case GX_DA_MEDIUM:
        k.y = 0.5f * (1.0f - i_bright) / (i_bright * i_dist);
        k.z = 0.5f * (1.0f - i_bright) / (i_bright * i_dist * i_dist);
        break;
    case GX_DA_STEEP:
        k.z = (1.0f - i_bright) / (i_bright * i_dist * i_dist);
        break;
    case GX_DA_OFF:
    default:
        break;
    }
    LIGHT(o_light)->distAttn = k;
}

void GXInitLightPos(GXLightObj* o_light, f32 x, f32 y, f32 z) {
    Vec pos = {x, y, z};
    LIGHT(o_light)->pos = pos;
}

void GXInitLightColor(GXLightObj* o_light, GXColor i_color) {
    LIGHT(o_light)->color = i_color;
}

void GXInitLightDir(GXLightObj* o_light, f32 x, f32 y, f32 z) {
    Vec dir = {x, y, z};
    LIGHT(o_light)->dir = dir;
}

void GXLoadLightObjImm(const GXLightObj* i_light, GXLightID i_id) {
    memcpy(&GXHD_light[31 - __builtin_clz(i_id)], i_light, sizeof(GXHD_LightObj));
}

}

static void setChanColor(u32 i_chan, const GXColor& i_color, f32 (*o_float)[4], GXColor* o_reg) {
    u32 no = i_chan & 1;
    f32* color = o_float[no];
    GXColor& reg = o_reg[no];

    switch (i_chan & ~1) {
    case GX_COLOR0:
        color[0] = i_color.r * (1.0f / 255.0f);
        color[1] = i_color.g * (1.0f / 255.0f);
        color[2] = i_color.b * (1.0f / 255.0f);
        GXHD_xfDirty |= reg.r != i_color.r || reg.g != i_color.g || reg.b != i_color.b;
        reg.r = i_color.r;
        reg.g = i_color.g;
        reg.b = i_color.b;
        break;
    case GX_ALPHA0:
        color[3] = i_color.a * (1.0f / 255.0f);
        GXHD_xfDirty |= reg.a != i_color.a;
        reg.a = i_color.a;
        break;
    case GX_COLOR0A0:
        color[0] = i_color.r * (1.0f / 255.0f);
        color[1] = i_color.g * (1.0f / 255.0f);
        color[2] = i_color.b * (1.0f / 255.0f);
        color[3] = i_color.a * (1.0f / 255.0f);
        GXHD_xfDirty |= reg.r != i_color.r || reg.g != i_color.g || reg.b != i_color.b || reg.a != i_color.a;
        reg = i_color;
        break;
    }
}

extern "C" {

void GXSetChanAmbColor(GXChannelID i_chan, GXColor i_color) {
    setChanColor(i_chan, i_color, GXHD_ambColor, GXHD_ambReg);
}

void GXSetChanMatColor(GXChannelID i_chan, GXColor i_color) {
    setChanColor(i_chan, i_color, GXHD_matColor, GXHD_matReg);
}

void GXSetNumChans(u8 i_num) {
    GXHD_store(GXHD_numChans, i_num, GXHD_shaderDirty);
}

void GXSetChanCtrl(GXChannelID i_chan, GXBool i_enable, GXColorSrc i_ambSrc, GXColorSrc i_matSrc, u32 i_lights,
                   GXDiffuseFn i_diffuse, GXAttnFn i_attn) {
    if (i_chan == GX_COLOR0A0 || i_chan == GX_COLOR1A1) {
        GXSetChanCtrl((GXChannelID)(i_chan - GX_COLOR0A0), i_enable, i_ambSrc, i_matSrc, i_lights, i_diffuse, i_attn);
        GXSetChanCtrl((GXChannelID)(i_chan - GX_COLOR0A0 + GX_ALPHA0), i_enable, i_ambSrc, i_matSrc, i_lights,
                      i_diffuse, i_attn);
        return;
    }

    /* one number for how it is lit: the specular one has no other choices */
    u32 kind = i_attn != GX_AF_SPEC ? (i_attn - GX_AF_SPOT) * 3 + i_diffuse : 7;
    GXHD_store(GXHD_chanEnable[i_chan], i_enable, GXHD_shaderDirty);
    GXHD_store(GXHD_chanMatSrc[i_chan], i_matSrc, GXHD_shaderDirty);
    GXHD_store(GXHD_chanLights[i_chan], i_lights, GXHD_shaderDirty);
    GXHD_store(GXHD_chanCtrl[i_chan], (i_ambSrc << 3 | kind) & 0xFF, GXHD_shaderDirty);
}

void GXHD_setFog(GXFogType i_type, f32 i_a, f32 i_b, f32 i_c, GXColor i_color) {
    GXHD_store(GXHD_fogType, i_type, GXHD_shaderDirty);
    if (i_type == GX_FOG_NONE) {
        return;
    }

    /* two numbers of 0 to 20 in one */
    s32 noise = (s32)(GXHD_fogNoise[0] * 20.0f) + (s32)(GXHD_fogNoise[1] * 20.0f * 21.0f);
    f32 packed = noise;
    u32 reg = i_color.r << 24 | i_color.g << 16 | i_color.b << 8;
    GXHD_xfDirty |= reg != GXHD_fogReg || i_a != GXHD_fogParam[0] || i_b != GXHD_fogParam[1] ||
                    i_c != GXHD_fogParam[2] || packed != GXHD_fogParam[3];
    GXHD_fogReg = reg;
    GXHD_fogParam[0] = i_a;
    GXHD_fogParam[1] = i_b;
    GXHD_fogParam[2] = i_c;
    GXHD_fogParam[3] = packed;
    GXHD_fogColor[0] = i_color.r * (1.0f / 255.0f);
    GXHD_fogColor[1] = i_color.g * (1.0f / 255.0f);
    GXHD_fogColor[2] = i_color.b * (1.0f / 255.0f);
}

void GXSetFog(GXFogType i_type, f32 i_start, f32 i_end, f32 i_near, f32 i_far, GXColor i_color) {
    f32 a = 0.0f, b = 0.0f, c = 0.0f;
    if (i_type & 8) {
        /* flat projection */
        if (i_end > i_start) {
            a = (i_far - i_near) / (i_end - i_start);
            c = (i_start - i_near) / (i_end - i_start);
        }
    } else if (i_end > i_start && i_far > i_near) {
        a = i_far * i_near / ((i_far - i_near) * (i_end - i_start));
        b = i_far / (i_far - i_near);
        c = i_start / (i_end - i_start);
    } else {
        b = 0.5f;
    }
    GXHD_setFog(i_type, a, b, c, i_color);
}

}
