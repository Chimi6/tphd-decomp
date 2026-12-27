/*
 * HD: what happens to a pixel after the shader goes to GX2 at once.
 */
#include <RVL_Wrap/GXHD.h>

enum { OPTION_KEEP_ALPHA = 2 };
enum { LOGIC_OP_COPY = 0xCC, COMBINE_ADD = 0, COMBINE_REV_SUB = 4, FACTOR_ZERO = 0, FACTOR_ONE = 1 };

static const u32 l_srcFactor[8] = {0, 1, 8, 9, 4, 5, 6, 7};
static const u32 l_dstFactor[8] = {0, 1, 2, 3, 4, 5, 6, 7};
static const u32 l_compare[8] = {0, 1, 2, 3, 4, 5, 6, 7};
static const u32 l_logicOp[16] = {0x00, 0x88, 0x44, 0xCC, 0x22, 0xAA, 0x66, 0xEE,
                                  0x11, 0x99, 0x55, 0xDD, 0x33, 0xBB, 0x77, 0xFF};

/* the alpha of the picture is only scaled, never replaced: pictures that are laid over others need it */
static void setBlendKeepAlpha(u32 i_src, u32 i_dst) {
    u32 src = l_srcFactor[i_src];
    u32 dst = l_dstFactor[i_dst];
    GX2SetColorControl(LOGIC_OP_COPY, 0xFF, 0, 1);
    GX2SetBlendControl(0, src, dst, COMBINE_ADD, 1, FACTOR_ZERO, dst, COMBINE_ADD);
}

static void setChannelMask() {
    u32 mask = (GXHD_colorUpdate ? 7 : 0) | (GXHD_alphaUpdate ? 8 : 0);
    GX2SetTargetChannelMasks(mask, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF);
}

extern "C" {

void GXSetBlendMode(GXBlendMode i_type, GXBlendFactor i_src, GXBlendFactor i_dst, GXLogicOp i_op) {
    if (GXHD_getOption(OPTION_KEEP_ALPHA)) {
        if (i_type == GX_BM_NONE) {
            setBlendKeepAlpha(GX_BL_ONE, GX_BL_ZERO);
        } else {
            setBlendKeepAlpha(i_src, i_dst);
        }
        return;
    }

    switch (i_type) {
    case GX_BM_NONE:
        GX2SetColorControl(LOGIC_OP_COPY, 0, 0, 1);
        break;
    case GX_BM_BLEND: {
        u32 src = l_srcFactor[i_src];
        u32 dst = l_dstFactor[i_dst];
        GX2SetColorControl(LOGIC_OP_COPY, 0xFF, 0, 1);
        GX2SetBlendControl(0, src, dst, COMBINE_ADD, 0, src, dst, COMBINE_ADD);
        break;
    }
    case GX_BM_LOGIC:
        GX2SetColorControl(l_logicOp[i_op], 0, 0, 1);
        break;
    case GX_BM_SUBTRACT:
        GX2SetColorControl(LOGIC_OP_COPY, 0xFF, 0, 1);
        GX2SetBlendControl(0, FACTOR_ONE, FACTOR_ONE, COMBINE_REV_SUB, 0, FACTOR_ONE, FACTOR_ONE, COMBINE_REV_SUB);
        break;
    }
}

void GXSetColorUpdate(GXBool i_update) {
    GXHD_colorUpdate = i_update;
    setChannelMask();
}

void GXSetAlphaUpdate(GXBool i_update) {
    if (!GXHD_getOption(OPTION_KEEP_ALPHA)) {
        GXHD_alphaUpdate = i_update;
        setChannelMask();
    }
}

void GXSetZMode(GXBool i_test, GXCompare i_func, GXBool i_write) {
    /* there is no depth on the GamePad's screen */
    if (dHd_getDrawScreen() != 1) {
        GX2SetDepthOnlyControl(i_test, i_write, l_compare[i_func]);
    }
}

/* nothing of that is left in HD */
void GXSetZCompLoc(GXBool) {}
void GXSetDither(GXBool) {}

}
