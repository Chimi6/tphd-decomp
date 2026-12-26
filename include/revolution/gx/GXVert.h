#ifndef _REVOLUTION_GX_GXVERT_H_
#define _REVOLUTION_GX_GXVERT_H_

#include <revolution/types.h>
#include <revolution/os.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GXFIFO_ADDR 0xCC008000

typedef union {
    u8  u8;
    u16 u16;
    u32 u32;
    u64 u64;
    s8  s8;
    s16 s16;
    s32 s32;
    s64 s64;
    f32 f32;
    f64 f64;
} PPCWGPipe;

#ifdef __MWERKS__
volatile PPCWGPipe GXWGFifo AT_ADDRESS(GXFIFO_ADDR);
#else
#define GXWGFifo (*(volatile PPCWGPipe *)GXFIFO_ADDR)
#endif

/*
 * HD has no FIFO: a vertex goes to a buffer of floats that GXHD_end draws with GX2. Whole numbers are scaled
 * by the number of fraction bits of their format there and then. The names of these variables are ours.
 */
extern f32* GXHD_vertexPtr;
/* attributes in use (from the top bit on), the current one, the scale of each one */
extern u32 GXHD_attrMask;
extern u32 GXHD_attrNow;
extern const f32* GXHD_attrScale;

static inline void GXHD_nextAttr(void) {
    u32 now = GXHD_attrNow;
    u32 rest = (GXHD_attrMask << ((now + 1) & 31)) | (GXHD_attrMask >> ((32 - (now + 1)) & 31));
    GXHD_attrNow = (now + (rest != 0 ? __builtin_clz(rest) : 32) + 1) & 31;
}

static inline void GXHD_write1(f32 x) {
    f32* p = GXHD_vertexPtr;
    p[0] = x;
    GXHD_vertexPtr = p + 1;
    GXHD_nextAttr();
}

static inline void GXHD_write2(f32 x, f32 y) {
    f32* p = GXHD_vertexPtr;
    p[0] = x;
    p[1] = y;
    GXHD_vertexPtr = p + 2;
    GXHD_nextAttr();
}

static inline void GXHD_write3(f32 x, f32 y, f32 z) {
    f32* p = GXHD_vertexPtr;
    p[0] = x;
    p[1] = y;
    p[2] = z;
    GXHD_vertexPtr = p + 3;
    GXHD_nextAttr();
}

static inline void GXHD_writeColor(u32 color) {
    u32* p = (u32*)GXHD_vertexPtr;
    p[0] = color;
    GXHD_vertexPtr = (f32*)(p + 1);
    GXHD_nextAttr();
}

#define FUNC_1PARAM(name, T) \
static inline void name##1##T(const T x) { GXWGFifo.T = x; }

#define FUNC_3PARAM(name, T) \
static inline void name##3##T(const T x, const T y, const T z) { GXWGFifo.T = x; GXWGFifo.T = y; GXWGFifo.T = z; }

#define FUNC_4PARAM(name, T) \
static inline void name##4##T(const T x, const T y, const T z, const T w) { GXWGFifo.T = x; GXWGFifo.T = y; GXWGFifo.T = z; GXWGFifo.T = w; }

#define FUNC_SCALED1(name, T) \
static inline void name##1##T(const T x) { f32 s = GXHD_attrScale[GXHD_attrNow]; GXHD_write1(s * x); }

#define FUNC_SCALED2(name, T) \
static inline void name##2##T(const T x, const T y) { f32 s = GXHD_attrScale[GXHD_attrNow]; GXHD_write2(s * x, s * y); }

#define FUNC_SCALED3(name, T) \
static inline void name##3##T(const T x, const T y, const T z) { f32 s = GXHD_attrScale[GXHD_attrNow]; GXHD_write3(s * x, s * y, s * z); }

/* a flat position gets z = 0 */
#define FUNC_FLAT(name, T) \
static inline void name##2##T(const T x, const T y) { f32 s = GXHD_attrScale[GXHD_attrNow]; GXHD_write3(s * x, s * y, 0.0f); }

/* real functions in HD: they read the arrays of GXSetArray */
#define FUNC_INDEX8(name)    void name##1x8(const u8 x);
#define FUNC_INDEX16(name)   void name##1x16(const u16 x);

// GXCmd
FUNC_1PARAM(GXCmd, u8)
FUNC_1PARAM(GXCmd, u16)
FUNC_1PARAM(GXCmd, u32)

// GXParam
FUNC_1PARAM(GXParam, u8)
FUNC_1PARAM(GXParam, u16)
FUNC_1PARAM(GXParam, u32)
FUNC_1PARAM(GXParam, s8)
FUNC_1PARAM(GXParam, s16)
FUNC_1PARAM(GXParam, s32)
FUNC_1PARAM(GXParam, f32)
FUNC_3PARAM(GXParam, f32)
FUNC_4PARAM(GXParam, f32)

// GXPosition
static inline void GXPosition3f32(const f32 x, const f32 y, const f32 z) { GXHD_write3(x, y, z); }
FUNC_SCALED3(GXPosition, u8)
FUNC_SCALED3(GXPosition, s8)
FUNC_SCALED3(GXPosition, u16)
FUNC_SCALED3(GXPosition, s16)
static inline void GXPosition2f32(const f32 x, const f32 y) { GXHD_write3(x, y, 0.0f); }
FUNC_FLAT(GXPosition, u8)
FUNC_FLAT(GXPosition, s8)
FUNC_FLAT(GXPosition, u16)
FUNC_FLAT(GXPosition, s16)
FUNC_INDEX16(GXPosition)
FUNC_INDEX8(GXPosition)

// GXNormal
static inline void GXNormal3f32(const f32 x, const f32 y, const f32 z) { GXHD_write3(x, y, z); }
FUNC_SCALED3(GXNormal, s16)
FUNC_SCALED3(GXNormal, s8)
FUNC_INDEX16(GXNormal)
FUNC_INDEX8(GXNormal)

// GXColor
static inline void GXColor4u8(const u8 r, const u8 g, const u8 b, const u8 a) { GXHD_writeColor((r << 24) | (g << 16) | (b << 8) | a); }
static inline void GXColor1u32(const u32 x) { GXHD_writeColor(x); }
FUNC_INDEX16(GXColor)
FUNC_INDEX8(GXColor)

// GXTexCoord
static inline void GXTexCoord2f32(const f32 x, const f32 y) { GXHD_write2(x, y); }
FUNC_SCALED2(GXTexCoord, s16)
FUNC_SCALED2(GXTexCoord, u16)
FUNC_SCALED2(GXTexCoord, s8)
FUNC_SCALED2(GXTexCoord, u8)
static inline void GXTexCoord1f32(const f32 x) { GXHD_write1(x); }
FUNC_SCALED1(GXTexCoord, s16)
FUNC_SCALED1(GXTexCoord, u16)
FUNC_SCALED1(GXTexCoord, s8)
FUNC_SCALED1(GXTexCoord, u8)
FUNC_INDEX16(GXTexCoord)
FUNC_INDEX8(GXTexCoord)

// GXMatrixIndex
FUNC_1PARAM(GXMatrixIndex, u8)

#undef FUNC_1PARAM
#undef FUNC_3PARAM
#undef FUNC_4PARAM
#undef FUNC_SCALED1
#undef FUNC_SCALED2
#undef FUNC_SCALED3
#undef FUNC_FLAT
#undef FUNC_INDEX8
#undef FUNC_INDEX16

#ifdef __cplusplus
}
#endif

#endif
