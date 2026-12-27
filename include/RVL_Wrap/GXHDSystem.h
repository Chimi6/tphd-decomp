#ifndef RVL_WRAP_GXHDSYSTEM_H
#define RVL_WRAP_GXHDSYSTEM_H

#include <RVL_Wrap/GXHD.h>
#include <m_Do/m_Do_gx2.h>
#include <revolution/os.h>

/*
 * HD: what the layer itself needs of the system (graphics library, memory) and what its files share.
 * A port replaces the functions of the system; the names starting with GXHD_ are ours.
 */
struct GX2ContextState;

struct GX2Rect {
    /* 0x0 */ s32 left;
    /* 0x4 */ s32 top;
    /* 0x8 */ s32 right;
    /* 0xC */ s32 bottom;
};

struct GX2Point {
    /* 0x0 */ s32 x;
    /* 0x4 */ s32 y;
};

enum {
    GX2_SCAN_TARGET_TV = 1,
    GX2_SCAN_TARGET_DRC = 4,

    GX2_INVALIDATE_ATTRIB = 0x41,
    GX2_INVALIDATE_CPU = 1 << 6,
    GX2_INVALIDATE_CPU_TEXTURE = GX2_INVALIDATE_CPU | GX2_INVALIDATE_TEXTURE,

    /* which channels of the texture are r, g, b and a; 4: always 0, 5: always 1 */
    GX2_COMP_MAP_RRRR = 0x00000000,
    GX2_COMP_MAP_RRRG = 0x00000001,
    GX2_COMP_MAP_RGB1 = 0x00010205,
    GX2_COMP_MAP_NONE = 0x04040405,

    /* plain rows of pixels, for copies by the graphics chip */
    GX2_TILE_MODE_LINEAR_SPECIAL = 16,

    GX2_SURFACE_FORMAT_UNORM_R8 = 0x01,
    GX2_SURFACE_FORMAT_UNORM_R4_G4 = 0x02,
    GX2_SURFACE_FORMAT_UNORM_R5_G6_B5 = 0x08,
    GX2_SURFACE_FORMAT_UNORM_BC1 = 0x31,
};

/* what is in a compiled shader; only the parts that the layer reads */
struct GX2AttribVar {
    /* 0x0 */ const char* name;
    /* 0x4 */ u32 type;
    /* 0x8 */ u32 count;
    /* 0xC */ s32 location;
};

struct GX2VertexShader {
    /* 0x000 */ u32 field_0x000[0x104 / 4];
    /* 0x104 */ u32 numAttribVars;
    /* 0x108 */ GX2AttribVar* attribVars;
};

struct GX2PixelShader;

struct GX2FetchShader {
    /* 0x00 */ u32 field_0x00[3];
    /* 0x0C */ void* program;
    /* 0x10 */ u32 field_0x10[4];
};

struct GX2AttribStream {
    /* 0x00 */ s32 location;
    /* 0x04 */ u32 buffer;
    /* 0x08 */ u32 offset;
    /* 0x0C */ u32 format;
    /* 0x10 */ u32 indexType;  // 0: by vertex, 1: by instance
    /* 0x14 */ u32 divisor;
    /* 0x18 */ u32 compMap;
    /* 0x1C */ u32 endianSwap;
};

/*
 * A heap that gives out whole pages of 4 KB. One half word a page: how many pages the block or the gap that starts
 * there has, the highest bit is set for a block that is in use.
 */
struct GXHD_PageHeap {
    enum { PAGE_SIZE = 0x1000, IS_USED = 0x8000 };

    GXHD_PageHeap();
    void init(u32 i_start, u32 i_size);
    void exit();
    void* alloc(u32 i_size);
    void free(void* i_mem);

    /* 0x0 */ u32 start;
    /* 0x4 */ u32 pageNum;
    /* 0x8 */ u32 freeNum;
    /* 0xC */ u16* pages;
};

/* a file of shaders that the layer uses for itself: copies, blur, light and depth effects */
struct GXHD_CopyShader {
    GXHD_CopyShader(const char* i_name, const GX2AttribStream* i_streams, u32 i_streamNum);
    ~GXHD_CopyShader();
    void* operator new(size_t i_size);
    void operator delete(void* i_shader);

    /* 0x00 */ GX2FetchShader fetchShader;
    /* 0x20 */ GX2VertexShader* vertexShader;
    /* 0x24 */ GX2PixelShader* pixelShader;
};

/* the shaders for one state of GX */
struct GXHD_Shader {
    GXHD_Shader(const GXHD_ShaderKey& i_key, const char* i_name);
    ~GXHD_Shader();
    void* operator new(size_t i_size);
    void operator delete(void* i_shader);
    void load(const char* i_name);
    void bind(const GX2FetchShader* i_fetchShader);

    /* 0x00 */ u8 isReady;
    /* 0x04 */ GX2VertexShader* vertexShader;
    /* 0x08 */ GX2PixelShader* pixelShader;
    /* 0x0C */ GX2FetchShader* fetchShader;
    /* 0x10 */ GX2FetchShader* deformFetchShader[2];  // position, or position and normal, in a buffer of their own
    /* 0x18 */ GXHD_ShaderKey key;
};

/* all shaders: a table by the checksum of the key (open addressing, 2048 places) */
struct GXHD_ShaderTable {
    enum { SHADER_NUM = 0x800, COPY_SHADER_NUM = 11 };

    GXHD_ShaderTable();
    ~GXHD_ShaderTable();
    void removeAll();
    void loadCopyShaders();
    void add(u32 i_hash, GXHD_Shader* i_shader);
    void reload();
    GXHD_Shader* find(const GXHD_ShaderKey& i_key);

    /* 0x0000 */ u32 num;
    /* 0x0004 */ GXHD_Shader* shaders[SHADER_NUM - 1];
    /* 0x2000 */ u32 hashes[SHADER_NUM];
    /* 0x4000 */ GXHD_Shader* table[SHADER_NUM];
    /* 0x6000 */ u8 isMissing;  // the game asked for one that is not there
    /* 0x6004 */ GXHD_CopyShader* copyShaders[COPY_SHADER_NUM];
    /* 0x6030 */ u32 field_0x6030;
};

extern "C" {
void GX2SetTVEnable(BOOL);
void GX2SetDRCEnable(BOOL);
void GX2SetupContextStateEx(GX2ContextState*, u32 flags);
void GX2SetContextState(GX2ContextState*);
void GX2AllocateTilingApertureEx(GX2Surface*, u32 level, u32 slice, u32 endian, u32* o_handle, void** o_ptr);
void GX2FreeTilingAperture(u32 handle);
void GX2ClearBuffersEx(GX2ColorBuffer*, GX2DepthBuffer*, u8 stencil, u32 flags, f32 r, f32 g, f32 b, f32 a, f32 depth);
void GX2SetShaderModeEx(u32 mode, u32 vsGprs, u32 vsStack, u32 gsGprs, u32 gsStack, u32 psGprs, u32 psStack);
void GX2CopyColorBufferToScanBuffer(const GX2ColorBuffer*, u32 target);
void GX2SwapScanBuffers();
void GX2Flush();
void GX2DrawDone();
void GX2Init(const u32* i_attributes);
void GX2Shutdown();
void GX2CalcTVSize(u32 mode, u32 format, u32 bufferNum, u32* o_size, u32* o_scale);
void GX2CalcDRCSize(u32 mode, u32 format, u32 bufferNum, u32* o_size, u32* o_scale);
void GX2SetTVBuffer(void*, u32 size, u32 mode, u32 format, u32 bufferNum);
void GX2SetDRCBuffer(void*, u32 size, u32 mode, u32 format, u32 bufferNum);
void GX2CalcColorBufferAuxInfo(const GX2ColorBuffer*, u32* o_size, u32* o_align);
void GX2SetSwapInterval(u32);
u32 GX2GetSwapInterval();
void GX2GetSwapStatus(u32* o_swapNum, u32* o_flipNum, OSTime* o_lastFlip, OSTime* o_lastVsync);
void GX2WaitForVsync();
u32 GX2GetGPUTimeout();
void GX2SetMiscParam(u32 no, u32 value);
u32 GX2GetMiscParam(u32 no);
void GX2PrintGPUStatus();
void GX2RSetAllocator(void* (*i_alloc)(u32 flags, u32 size, u32 align), void (*i_free)(u32 flags, void*));
u32 GX2RGetDebugOptions();
u32 GX2TempGetResourceCount();
void GX2TempDumpResources();
void GX2CopySurface(const GX2Surface*, u32 srcLevel, u32 srcSlice, GX2Surface*, u32 dstLevel, u32 dstSlice);
void GX2ConvertDepthBufferToTextureSurface(const GX2DepthBuffer*, GX2Surface*, u32 level, u32 slice);
void GX2CopySurfaceEx(const GX2Surface*, u32 srcLevel, u32 srcSlice, GX2Surface*, u32 dstLevel, u32 dstSlice,
                      u32 numRects, const GX2Rect*, const GX2Point*);
void GX2SetCullOnlyControl(u32 frontFace, u32 cullFront, u32 cullBack);
void GX2DebugTagUserString(u32 type, const char*, ...);
void GX2DebugTagUserStringVA(u32 type, const char*, va_list);
/* from the library that comes with GX2: a copy that is drawn, between a call with TRUE and one with FALSE */
void GX2UTSetCopyState(BOOL);
void GX2UTCopySurfaceRectOp(const GX2Surface*, u32 srcLevel, u32 srcSlice, const GX2Rect*, GX2Surface*, u32 dstLevel,
                            u32 dstSlice, const GX2Rect*);

u32 GX2CalcFetchShaderSizeEx(u32 streamNum, u32 type, u32 mode);
void GX2InitFetchShaderEx(GX2FetchShader*, void* program, u32 streamNum, const GX2AttribStream*, u32 type, u32 mode);
void GX2SetFetchShader(const GX2FetchShader*);
void GX2SetVertexShader(const GX2VertexShader*);
void GX2SetPixelShader(const GX2PixelShader*);
void GX2SetVertexUniformBlock(u32 no, u32 size, const void*);
void GX2SetPixelUniformBlock(u32 no, u32 size, const void*);
void GX2InitSamplerClamping(GX2Sampler*, u32 s, u32 t, u32 r);
void GX2InitSamplerLOD(GX2Sampler*, f32 min, f32 max, f32 bias);
/* from the library for .gsh and .gtx files */
GX2VertexShader* GFDGetVertexShaderPointer(u32 no, const void* i_file);
GX2PixelShader* GFDGetPixelShaderPointer(u32 no, const void* i_file);

extern void* (*MEMAllocFromDefaultHeap)(u32 size);
extern void* (*MEMAllocFromDefaultHeapEx)(u32 size, s32 align);
extern void (*MEMFreeToDefaultHeap)(void*);
void LCDealloc(void*);
BOOL LCEnableDMA();
void LCDisableDMA();
u32 OSGetShutdownReason();
void OSMemoryBarrier();
void ProcUIRegisterCallback(u32 i_type, u32 (*i_callback)(void*), void* i_arg, u32 i_priority);
/* a heap of the console: 0 is the fast memory, 1 the large one, 8 the one that only the program in front has */
struct MEMExpHeap {
    /* 0x00 */ u32 field_0x00[6];
    /* 0x18 */ u8* start;
    /* 0x1C */ u8* end;
};
MEMExpHeap* MEMGetBaseHeapHandle(u32 no);
void* OSBlockSet(void*, u8 value, u32 size);

void GXHD_freeMem(void* i_mem);
/* a file in a .pack */
const void* GXHD_findInPack(const void* i_pack, const char* i_name);
u32 GXHD_getSizeInPack(const void* i_pack, const char* i_name);
void GXHD_dvdForget(const char* i_name);

/* the parts of the layer are started and ended one after the other */
void GXHD_initLibrary();
void GXHD_exitLibrary();
void GXHD_initMemory();
void GXHD_exitMemory();
void GXHD_initShaders();
void GXHD_exitShaders();
void GXHD_initState();
void GXHD_exitState();
void GXHD_initTextures();
void GXHD_exitTextures();
void GXHD_initShapes();
void GXHD_exitShapes();
void GXHD_initCopy();
void GXHD_exitCopy();
void GXHD_initTimer();
void GXHD_beginTimer();
void GXHD_endTimer();
void GXHD_initCapture();
void GXHD_exitCapture();
void GXHD_beginCapture();
void GXHD_capture(bool i_request);
/* waits until at most i_num pictures have not been shown yet */
void GXHD_waitForSwap(u32 i_num);
/* the clock without the time that the game was not in front */
OSTime GXHD_getTime();

void GXHD_initColorBufferSurface(GX2ColorBuffer* o_buffer, u32 i_width, u32 i_height, u32 i_format, u32 i_aa);
void GXHD_initColorBuffer(GX2ColorBuffer* o_buffer, u32 i_width, u32 i_height, u32 i_format, u32 i_aa);
void GXHD_initDepthBuffer(GX2DepthBuffer* o_buffer, u32 i_width, u32 i_height, u32 i_format, u32 i_aa);
void GXHD_restoreContext();
GX2DepthBuffer* GXHD_getDepthBuffer();
void GXHD_drawColorCopy(GX2ColorBuffer* i_src, GX2Texture* i_dst, bool i_mirror, int);

/* one group of a model's triangles as a buffer of vertices, made from its display list or loaded with the model */
struct GXHD_Shape {
    /* 0x00 */ void* vertices;
    /* 0x04 */ u16 stride;
    /* 0x06 */ u16 vertexNum;
    /* 0x08 */ void* indices;
    /* 0x0C */ u32 indexNum;
    /* 0x10 */ u32 field_0x10;
    /* 0x14 */ u16 mtxMode;
    /* 0x16 */ u16 texMtxMode;  // two bits by texture coordinate: its vertices have the number of a matrix
    /* 0x18 */ u32 field_0x18[2];
    /* 0x20 */ const void* arrays[12];  // where the vertices came from: position to the last texture coordinate
    /* 0x50 */ u8 isValid;
    /* 0x51 */ u8 isLoaded;  // the memory belongs to the file
};

/* the shape of a display list, NULL: it cannot be drawn like that */
GXHD_Shape* GXHD_getShape(const void* i_displayList, u32 i_size);
/* the same without making a new one */
GXHD_Shape* GXHD_findShape(const void* i_displayList);
void GXHD_matrixIndex(u8 i_id);

/* whether an address is one that the texture cache gave out in place of a picture */
bool GXHD_isImageKey(const void* i_key);

/* the texture with this number, its sampler's mode and its size as GXHD_texMode and GXHD_texSize hold them */
GX2Texture* GXHD_getTextureByNo(u32 i_no);
u32 GXHD_getTextureMode(u32 i_no);
u32 GXHD_getTextureSize(u32 i_no);

/* the textures and their modes that GX2 has now */
extern GX2Texture* GXHD_boundTexture[8];
extern u32 GXHD_boundTexMode[8];
extern GX2DepthBuffer GXHD_mainDepthBuffer;
extern GX2ColorBuffer GXHD_padColorBuffer;
extern GX2ContextState* GXHD_mainContext;
}

static inline void GX2InitTexturePtrs(GX2Surface* o_surface, void* i_image) {
    o_surface->image = i_image;
    o_surface->mipmaps = o_surface->mipLevels > 1 ? (u8*)i_image + o_surface->mipLevelOffset[0] : NULL;
}

#endif /* RVL_WRAP_GXHDSYSTEM_H */
