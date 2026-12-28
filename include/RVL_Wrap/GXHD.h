#ifndef RVL_WRAP_GXHD_H
#define RVL_WRAP_GXHD_H

#include <revolution/gx.h>
#include <revolution/mtx.h>

/*
 * HD: the state of the layer that runs GX on top of GX2. The setters only store what they get and remember
 * whether it was new; GXHD_flushState picks the shader and hands the rest over right before a draw.
 * The names in here are ours.
 */
struct GXHD_TevStage {
    /* 0x00 */ u32 texCoord;
    /* 0x04 */ u32 texMap;
    /* 0x08 */ u32 color;  // GX_COLOR0A0 = 0, GX_COLOR1A1 = 1, none = 2
    /* 0x0C */ u32 indStage;  // 4: not indirect
    /* 0x10 */ u32 indFormat;
    /* 0x14 */ u32 indBias;
    /* 0x18 */ u32 indMtx;
    /* 0x1C */ u32 indWrapS;
    /* 0x20 */ u32 indWrapT;
};

struct GXHD_TexGen {
    /* 0x0 */ u32 func;  // GXTexGenType << 1 | normalize
    /* 0x4 */ u32 src;
    /* 0x8 */ u32 mtx;
    /* 0xC */ u32 postMtx;
};

struct GXHD_TevOp {
    /* 0x0 */ u8 op;
    /* 0x1 */ u8 reg;
    /* 0x2 */ u8 mode;  // bias | scale << 2 | clamp << 4
};

/* what one stage calculates */
struct GXHD_TevCombine {
    GXHD_TevCombine();

    /* 0x00 */ u8 colorIn[4];
    /* 0x04 */ GXHD_TevOp colorOp;
    /* 0x07 */ u8 alphaIn[4];
    /* 0x0B */ GXHD_TevOp alphaOp;
    /* 0x0E */ u8 texture;  // number in GXHD_ShaderKey::texture, as large as numTextures: none
    /* 0x0F */ u8 color;  // GXHD_TevStage::color
    /* 0x10 */ u8 texSwap;  // two bits for each of red, green, blue, alpha
    /* 0x11 */ u8 rasSwap;
};

struct GXHD_KeyChannel {
    GXHD_KeyChannel();

    /* 0x0 */ u8 lights;  // bits: numbers in GXHD_usedLight
    /* 0x1 */ u8 ctrl;
};

struct GXHD_KeyIndStage {
    GXHD_KeyIndStage();

    /* 0x0 */ u8 texture;  // the texture that moves another | wrap s << 5
    /* 0x1 */ u8 format;  // bias | format << 3
};

/* a texture with the coordinate that it is read with */
struct GXHD_KeyTexture {
    GXHD_KeyTexture();

    /* 0x0 */ u8 src;  // GXTexGenSrc, 0xFF: the vertices do not have it
    /* 0x1 */ u8 mtx;  // place in GXHD_usedMtx + 1, 0: none; from 0xFD on: 0x100 - the one a vertex has with it
    /* 0x2 */ u8 postMtx;
    /* 0x3 */ u8 func;  // GXHD_TexGen::func
};

struct GXHD_KeyHeader {
    GXHD_KeyHeader();

    /* 0x0 */ u8 vertex;  // normal | colours << 1 | texture coordinates << 3 | instancing << 7
    /* 0x1 */ u8 numTextures;
    /* 0x2 */ u8 numIndStages;
    /* 0x3 */ u8 numTevStages;
    /* 0x4 */ u8 mtxMode;  // number of matrices that the vertices choose from, 0: one for all
    /* 0x5 */ u8 channels;  // four bits: lit, four bits: material colour from the vertex
    /* 0x6 */ u8 alphaCompare;  // comp0 | comp1 << 3 | op << 6; 0x3F: GX2's own test does it
    /* 0x7 */ u8 fogType;
};

/*
 * Everything that a pair of vertex and pixel shader depends on. The names of the shaders in Shaders.pack are made
 * from a checksum of it; only the parts that are in use count.
 */
struct GXHD_ShaderKey : GXHD_KeyHeader {
    GXHD_ShaderKey();
    void read(const char* i_text);
    u32 getHash() const;
    u32 getLightNum() const;
    u8 getMaxMtx() const;

    /* 0x008 */ GXHD_TevCombine tev[16];
    /* 0x128 */ GXHD_KeyChannel channel[4];
    /* 0x130 */ GXHD_KeyIndStage indStage[8];
    /* 0x140 */ GXHD_KeyTexture texture[24];
    /* 0x1A0 */ u8 instance;  // bits: what each instance has of its own
};

/* the parts of an instance, in this order; GXHD_ShaderKey::instance */
enum GXHD_InstanceFlag {
    GXHD_INSTANCE_MATRIX = 0x01,  // 3 x 4 numbers
    GXHD_INSTANCE_AMBIENT = 0x02,  // the ambient colour, 4 bytes
    GXHD_INSTANCE_TEV_PREV = 0x04,  // a TEV register, 4 x 16 bits
    GXHD_INSTANCE_TEV_REG0 = 0x08,
    GXHD_INSTANCE_TEV_REG1 = 0x10,
    GXHD_INSTANCE_TEV_REG2 = 0x20,
    GXHD_INSTANCE_FOG = 0x40,  // colour in 4 bytes, 4 numbers, the last is not used
};

struct GXHD_LightObj {
    /* 0x00 */ u32 field_0x00[3];
    /* 0x0C */ GXColor color;
    /* 0x10 */ Vec cosAttn;
    /* 0x1C */ Vec distAttn;
    /* 0x28 */ Vec pos;
    /* 0x34 */ Vec dir;
};

struct GXHD_TexObj {
    /* 0x00 */ u32 magic;
    /* 0x04 */ u32 image;  // with the number of the palette in the low bits
    /* 0x08 */ u32 size;  // width << 16 | height
    /* 0x0C */ u32 format;
    /* 0x10 */ u32 mode;  // wrap s, wrap t << 2, mag << 4, min << 5, aniso << 8, bias << 10
    /* 0x14 */ u32 lod;  // min | max << 8, in 1/16
    /* 0x18 */ u32 field_0x18[2];
};

struct GXHD_TlutObj {
    /* 0x0 */ u32 magic;
    /* 0x4 */ void* lut;
    /* 0x8 */ u32 format;  // format | number of colours << 16
};

struct GX2Texture;

extern "C" {
/* not 0: the shader (first) or the light and matrix registers (second) have to be set again */
extern u32 GXHD_shaderDirty;
extern u32 GXHD_xfDirty;

extern u32 GXHD_numIndStages;
extern u32 GXHD_numTexGens;
extern u32 GXHD_numChans;
extern u32 GXHD_currentMtx;
extern GXHD_TevStage GXHD_tevStage[16];
extern u8 GXHD_swapTable[4][4];
extern u32 GXHD_rasSwap[16];
extern u32 GXHD_texSwap[16];
extern f32 GXHD_tevKColor[4][4];
extern u32 GXHD_tevKColorSel[16];
extern u32 GXHD_tevKAlphaSel[16];
extern u32 GXHD_indTexOrder[4][2];  // coordinate, texture
extern f32 GXHD_indTexMtx[4][2][4];
extern GXHD_TexGen GXHD_texGen[8];
extern f32 GXHD_tevColor[4][4];
extern f32 GXHD_alphaRef[2];
extern GXHD_ShaderKey GXHD_shaderKey;

extern Mtx44 GXHD_projection;
extern f32 GXHD_ambColor[2][4];
extern f32 GXHD_matColor[2][4];
extern GXColor GXHD_ambReg[2];
extern GXColor GXHD_matReg[2];
extern u8 GXHD_chanEnable[4];
extern u32 GXHD_chanMatSrc[4];
extern u32 GXHD_chanLights[4];
extern u32 GXHD_chanCtrl[4];
extern GXHD_LightObj GXHD_light[8];
extern Mtx GXHD_nrmMatrix[10];
/* positions (from 0) and texture coordinates (from GX_TEXMTX0) */
extern Mtx GXHD_matrix[];

extern u8 GXHD_colorUpdate;
extern u8 GXHD_alphaUpdate;
extern u32 GXHD_cullFront;
extern u32 GXHD_cullBack;
extern u32 GXHD_polygonMode;
extern u32 GXHD_polygonModeFront;
extern u32 GXHD_polygonModeBack;
extern u32 GXHD_polygonOffsetFront;
extern u32 GXHD_polygonOffsetBack;
extern u32 GXHD_polygonOffsetPoint;
extern u8 GXHD_isMirror;

/* the vertex formats; the scale is what a whole number is multiplied with */
extern u32 GXHD_vtxDesc[26];
extern u32 GXHD_vtxCnt[8][26];
extern u32 GXHD_vtxType[8][26];
extern u32 GXHD_vtxFrac[8][26];
extern f32 GXHD_vtxScale[8][26];
extern const void* GXHD_array[26];
extern u32 GXHD_arrayStride[26];

/* the draw between GXBegin and GXHD_end */
extern u32 GXHD_vertexSize;
extern u32 GXHD_vertexCount;
extern u32 GXHD_primitive;
extern u32 GXHD_mtxMode;
extern void* GXHD_vertexBuffer;
extern u8 GXHD_isDrawing;
extern u8 GXHD_hasVertices;
extern u32* GXHD_nowCnt;
extern u32* GXHD_nowType;

extern u32 GXHD_texMode[8];
extern GX2Texture* GXHD_texture[8];
extern u32 GXHD_texSize[8];
extern GXTlutObj* GXHD_tlut[20];

extern u8 GXHD_shaderReady;

int GXHD_getOption(int i_no);
void GXHD_flushState(int i_normal, int i_colors, int i_texCoords, int i_mtxMode, int);
void GXHD_countDraw(int i_kind);
/* the vertices behind this display list have changed */
void GXHD_invalidateShape(const void* i_displayList);
/* what every instance has of its own: a list with one entry each, and which of GXHD_InstanceFlag an entry holds */
void GXHD_setInstanceArray(const void* i_array, u32 i_stride);
void GXHD_setInstancing(u32 i_flags, u32 i_num);
const void* GXHD_getInstanceArray();
u32 GXHD_getInstanceStride();
u32 GXHD_getInstanceFlags();
u32 GXHD_getInstanceNum();
/* a finished block of matrices for the vertex shader in place of the current ones, or NULL */
void GXHD_setMatrixBlock(const void* i_block, u32 i_size);
/* which matrix a texture coordinate uses */
void GXHD_setTexCoordMtx(u32 i_coord, u32 i_mtx);
void GXHD_setPolygonOffsetEnable(BOOL i_front, BOOL i_back);
void GX2SetPolygonOffset(f32 frontOffset, f32 frontScale, f32 backOffset, f32 backScale, f32 clamp);
void* GXHD_allocFrame(u32 size, u32 align);
GX2Texture* GXHD_getTexture(const void* i_texObj);
/* the four by four matrix that GXSetProjectionv's numbers stand for */
void GXHD_makeProjection(const f32* i_param, Mtx44 o_mtx);
void GXHD_setFog(GXFogType i_type, f32 i_a, f32 i_b, f32 i_c, GXColor i_color);

void GX2SetPolygonControl(u32 frontFace, u32 cullFront, u32 cullBack, u32 polyMode, u32 polyModeFront,
                          u32 polyModeBack, u32 offsetFront, u32 offsetBack, u32 offsetPoint);
void GX2SetAlphaTest(u32 enable, u32 compare, f32 ref);
void GX2SetColorControl(u32 op, u32 blendEnable, u32 multiWrite, u32 colorWrite);
void GX2SetBlendControl(u32 target, u32 colorSrc, u32 colorDst, u32 colorOp, u32 separate, u32 alphaSrc,
                        u32 alphaDst, u32 alphaOp);
void GX2SetTargetChannelMasks(u32, u32, u32, u32, u32, u32, u32, u32);
void GX2SetDepthOnlyControl(u32 test, u32 write, u32 compare);
void GX2Invalidate(u32 type, const void* ptr, u32 size);
void GX2SetAttribBuffer(u32 index, u32 size, u32 stride, const void* ptr);
void GX2SetViewport(f32 x, f32 y, f32 width, f32 height, f32 nearZ, f32 farZ);
void GX2SetScissor(u32 x, u32 y, u32 width, u32 height);
void GX2DrawEx(u32 primitive, u32 count, u32 offset, u32 numInstances);
void GX2DrawIndexedEx(u32 primitive, u32 count, u32 indexType, const void* indices, u32 offset, u32 numInstances);
void DCZeroRange(void* ptr, u32 size);
}

int dHd_getDrawScreen();

/* stores a value and remembers in io_dirty whether it was a new one */
template <typename T>
inline void GXHD_store(T& o_state, u32 i_value, u32& io_dirty) {
    io_dirty |= o_state != i_value;
    o_state = i_value;
}

#endif /* RVL_WRAP_GXHD_H */
