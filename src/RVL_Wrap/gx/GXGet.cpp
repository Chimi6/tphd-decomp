/*
 * HD: the state that can be asked for.
 */
#include <RVL_Wrap/GXHD.h>

extern "C" {

extern f32 GXHD_viewportX, GXHD_viewportY, GXHD_viewportWidth, GXHD_viewportHeight, GXHD_viewportNear, GXHD_viewportFar;
extern u32 GXHD_scissorLeft, GXHD_scissorTop, GXHD_scissorWidth, GXHD_scissorHeight;

void GXGetViewportv(f32* o_viewport) {
    o_viewport[0] = GXHD_viewportX;
    o_viewport[1] = GXHD_viewportY;
    o_viewport[2] = GXHD_viewportWidth;
    o_viewport[3] = GXHD_viewportHeight;
    o_viewport[4] = GXHD_viewportNear;
    o_viewport[5] = GXHD_viewportFar;
}

void GXGetProjectionv(f32* o_param) {
    bool ortho = GXHD_projection[3][3] != 0.0f;
    int column = ortho ? 3 : 2;
    o_param[0] = ortho ? 1.0f : 0.0f;
    o_param[1] = GXHD_projection[0][0];
    o_param[2] = GXHD_projection[0][column];
    o_param[3] = GXHD_projection[1][1];
    o_param[4] = GXHD_projection[1][column];
    o_param[5] = GXHD_projection[2][2];
    o_param[6] = GXHD_projection[2][3];
}

void GXGetScissor(u32* o_left, u32* o_top, u32* o_width, u32* o_height) {
    *o_left = GXHD_scissorLeft;
    *o_top = GXHD_scissorTop;
    *o_width = GXHD_scissorWidth;
    *o_height = GXHD_scissorHeight;
}

u16 GXGetTexObjWidth(const GXTexObj* i_tex) { return ((const GXHD_TexObj*)i_tex)->size >> 16; }
u16 GXGetTexObjHeight(const GXTexObj* i_tex) { return ((const GXHD_TexObj*)i_tex)->size; }
GXTexFmt GXGetTexObjFmt(const GXTexObj* i_tex) { return (GXTexFmt)(((const GXHD_TexObj*)i_tex)->format & 0xFF); }
GXTexWrapMode GXGetTexObjWrapS(const GXTexObj* i_tex) {
    return (GXTexWrapMode)(((const GXHD_TexObj*)i_tex)->mode & 3);
}
GXTexWrapMode GXGetTexObjWrapT(const GXTexObj* i_tex) {
    return (GXTexWrapMode)(((const GXHD_TexObj*)i_tex)->mode >> 2 & 3);
}
u32 GXGetTexObjTlut(const GXTexObj* i_tex) { return ((const GXHD_TexObj*)i_tex)->image & 0x1F; }

}

/* there is no list of commands of the game's own: GX2 has one, see GXHD_init */
extern "C" void GXHD_init();
extern "C" GXFifoObj* GXInit(void* i_base, u32 i_size) {
    GXHD_init();
    return NULL;
}

extern "C" void GXGetGPStatus(GXBool* o_overhi, GXBool* o_underlow, GXBool* o_readIdle, GXBool* o_cmdIdle,
                              GXBool* o_brkpt) {
    *o_overhi = GX_FALSE;
    *o_underlow = GX_FALSE;
    *o_readIdle = GX_FALSE;
    *o_cmdIdle = GX_FALSE;
    *o_brkpt = GX_FALSE;
}

extern "C" f32 GXGetYScaleFactor(u16 i_efbHeight, u16 i_xfbHeight) {
    return (f32)i_xfbHeight / (f32)i_efbHeight;
}

extern "C" u16 GXGetNumXfbLines(u16 i_efbHeight, f32 i_scale) {
    return (f32)i_efbHeight * i_scale;
}

/* another matrix for a texture coordinate, from a display list */
extern "C" void GXHD_setTexCoordMtx(u32 i_coord, u32 i_mtx) {
    GXHD_store(GXHD_texGen[i_coord].mtx, i_mtx, GXHD_shaderDirty);
}
