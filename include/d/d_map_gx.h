#ifndef D_MAP_D_MAP_GX_H
#define D_MAP_D_MAP_GX_H

#include <revolution/gx.h>

/*
 * HD: what the map renderers use of the system (GX2) and of the layer that runs GX on top of it.
 * The names of the layer's own functions are ours.
 */
extern "C" {
void GX2Invalidate(u32 type, const void* ptr, u32 size);
void GX2SetAttribBuffer(u32 index, u32 size, u32 stride, const void* ptr);
void GX2DrawIndexedEx(u32 primitive, u32 count, u32 indexType, const void* indices, u32 baseVertex,
                      u32 numInstances);
void GX2SetLineWidth(f32 width);
void DCZeroRange(void* ptr, u32 size);

/* memory that is good until the frame has been drawn */
void* GXHD_allocFrame(u32 size, u32 align);
/* gives the shaders and their registers to GX2, before drawing without GXBegin */
void GXHD_flushState(int, int, int, int, int);
/* counts the draws */
void GXHD_countDraw(int);
void GXHD_setOption(int bit, int on);
void GXHD_setPolygonOffsetEnable(BOOL front, BOOL back);
void GX2SetPolygonOffset(f32 frontOffset, f32 frontScale, f32 backOffset, f32 backScale, f32 clamp);

/* a picture that is drawn into has no memory of its own: the layer knows it by a made-up address */
void* GXHD_allocImageKey(u32 size);
void GXHD_freeImageKey(void* key);
void* GXHD_getImage(int format, u16 width, u16 height, void* key, int);
void GXHD_deleteImage(void* key);

/* false while there is no shader for the current state */
extern u8 GXHD_shaderReady;
/* set with GXSetArray */
extern const void* GXHD_array[26];
/* false in the game for the Hero mode, where left and right are swapped */
extern u8 g_mapNotMirrored;
}

enum {
    GX2_INVALIDATE_ATTRIB_BUFFER = 0x41,
    GX2_PRIM_LINES = 2,
    GX2_PRIM_TRIANGLES = 4,
    GX2_INDEX_U16 = 4,
};

#endif /* D_MAP_D_MAP_GX_H */
