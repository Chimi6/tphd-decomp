/*
 * HD: pictures in GX's formats become GX2 textures. A picture is first written as plain rows of pixels, with its
 * smaller versions, then GX2 copies that into the order that the graphics chip reads fastest.
 */
#include <RVL_Wrap/GXHDSystem.h>
#include <revolution/os.h>
#include <cstring>

extern "C" {

enum { TEXTURE_NUM = 0x1000 };
/* bytes of a block of pixels in GX's formats; GX_TF_RGBA8 uses two */
enum { BLOCK_SIZE = 0x20 };
enum { MAX_TLUT_FORMAT = 3 };

struct GXHD_CachedTexture {
    /* 0x00 */ GX2Texture texture;
    /* 0x9C */ u32 size;
    /* 0xA0 */ u32 mode;
    /* 0xA4 */ u8 isValid;
    /* 0xA5 */ u8 isLoaded;
};

typedef void* (*GXHD_PaletteFunc)(const u16* i_colors, u32 i_num);

extern GXHD_CachedTexture* GXHD_textures;
extern u32 GXHD_textureNum;
extern u32 GXHD_freeTextures[TEXTURE_NUM];
extern u32 GXHD_textureKeys[TEXTURE_NUM];
extern u32 GXHD_textureTable[TEXTURE_NUM];
extern GX2Texture GXHD_noTexture;
/* by the format of the surface: which channels are red, green, blue and alpha */
extern const u32 GXHD_formatCompMap[0x36];

u16* GXHD_convertPaletteIA8(const u16* i_colors, u32 i_num);
u16* GXHD_convertPaletteRGB565(const u16* i_colors, u32 i_num);
u32* GXHD_convertPaletteRGB5A3(const u16* i_colors, u32 i_num);

static inline u32 getMemSize(const GX2Texture* i_texture) {
    return (i_texture->surface.imageSize + i_texture->surface.mipmapSize + 0x1F) & ~0x1F;
}

void GXHD_initTexture(GX2Texture* o_texture, u32 i_width, u32 i_height, u32 i_depth, u32 i_mipNum, u32 i_format,
                      u32 i_dim) {
    o_texture->surface.dim = i_dim;
    o_texture->surface.width = i_width;
    o_texture->surface.height = i_height;
    o_texture->surface.depth = i_depth;
    o_texture->surface.mipLevels = i_mipNum;
    o_texture->surface.format = i_format;
    o_texture->surface.aa = 0;
    o_texture->surface.use = GX2_SURFACE_USE_TEXTURE;
    o_texture->surface.tileMode = GX2_TILE_MODE_DEFAULT;
    o_texture->surface.swizzle = 0;
    o_texture->viewFirstMip = 0;
    o_texture->viewNumMips = i_mipNum;
    o_texture->viewFirstSlice = 0;
    o_texture->viewNumSlices = i_depth;
    o_texture->compMap = GXHD_formatCompMap[i_format & 0x3F];
    GX2CalcSurfaceSizeAndAlignment(&o_texture->surface);
    GX2InitTextureRegs(o_texture);
}

/* the texture for everything that has none is a grey and blue chequerboard */
void GXHD_initTextures() {
    GXHD_initTexture(&GXHD_noTexture, 64, 64, 1, 1, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8, GX2_SURFACE_DIM_TEXTURE_2D);
    GX2InitTexturePtrs(&GXHD_noTexture.surface, MEMAllocFromDefaultHeapEx(GXHD_noTexture.surface.imageSize,
                                                                         GXHD_noTexture.surface.alignment));
    u32* pixels = (u32*)MEMAllocFromDefaultHeap(GXHD_noTexture.surface.imageSize);
    for (u32 i = 0; i < 64 * 64; i++) {
        pixels[i] = ((i >> 6) ^ i) & 4 ? 0x7F7FBFFF : 0xBFBFBFFF;
    }
    GX2Surface linear = GXHD_noTexture.surface;
    linear.image = pixels;
    linear.tileMode = GX2_TILE_MODE_LINEAR_SPECIAL;
    GX2CalcSurfaceSizeAndAlignment(&linear);
    GX2Invalidate(GX2_INVALIDATE_CPU_TEXTURE, pixels, linear.imageSize);
    GX2CopySurface(&linear, 0, 0, &GXHD_noTexture.surface, 0, 0);
    MEMFreeToDefaultHeap(pixels);
    GX2Invalidate(GX2_INVALIDATE_CPU_TEXTURE, GXHD_noTexture.surface.image, GXHD_noTexture.surface.imageSize);

    GXHD_textures = (GXHD_CachedTexture*)MEMAllocFromDefaultHeapEx((TEXTURE_NUM - 1) * sizeof(GXHD_CachedTexture), 0x20);
    for (u32 i = 0; i < TEXTURE_NUM - 1; i++) {
        GXHD_freeTextures[i] = i;
    }
    GXHD_textureNum = 0;
    memset(GXHD_textureKeys, 0, sizeof(GXHD_textureKeys));
    memset(GXHD_textureTable, 0xFF, sizeof(GXHD_textureTable));
}

void GXHD_removeAllTextures() {
    for (u32 i = 0; i < TEXTURE_NUM; i++) {
        if (GXHD_textureKeys[i] != 0) {
            u32 no = GXHD_textureTable[i];
            GXHD_CachedTexture* texture = &GXHD_textures[no];
            if (!texture->isLoaded) {
                if ((u32)texture->texture.surface.image >= 0xF4000000) {
                    GXHD_freeMem(texture->texture.surface.image);
                } else {
                    MEMFreeToDefaultHeap(texture->texture.surface.image);
                }
            }
            texture->isValid = false;
            texture->isLoaded = false;
            texture->texture.surface.image = NULL;
            GXHD_freeTextures[--GXHD_textureNum] = no;
        }
    }
    memset(GXHD_textureKeys, 0, sizeof(GXHD_textureKeys));
    memset(GXHD_textureTable, 0xFF, sizeof(GXHD_textureTable));
}

void GXHD_exitTextures() {
    GXHD_removeAllTextures();
    MEMFreeToDefaultHeap(GXHD_textures);
    GXHD_textures = NULL;
    MEMFreeToDefaultHeap(GXHD_noTexture.surface.image);
    GXHD_noTexture.surface.image = NULL;
}

/* how many sizes of the picture there are: as many as the filter asks for and the size allows */
u16 GXHD_getMipNum(const GXHD_TexObj* i_texObj) {
    if ((i_texObj->mode >> 5 & 7) <= GX_LINEAR) {
        return 1;
    }
    u16 max = 32 - __builtin_clz((i_texObj->size | i_texObj->size >> 16) & 0xFFFF);
    u16 num = (i_texObj->lod >> 12 & 0xF) + 1;
    return num < max ? num : max;
}

/* memory for a texture with plain rows of pixels */
bool GXHD_allocLinearTexture(GX2Texture* o_texture, u16 i_width, u16 i_height, u16 i_mipNum, u32 i_format) {
    GXHD_initTexture(o_texture, i_width, i_height, 1, i_mipNum, i_format, GX2_SURFACE_DIM_TEXTURE_2D);
    o_texture->surface.tileMode = GX2_TILE_MODE_LINEAR_SPECIAL;
    GX2CalcSurfaceSizeAndAlignment(&o_texture->surface);
    u32 size = getMemSize(o_texture);
    void* mem = MEMAllocFromDefaultHeapEx(size, 0x20);
    GX2InitTexturePtrs(&o_texture->surface, mem);
    if (mem == NULL) {
        return false;
    }
    DCZeroRange(mem, size);
    return true;
}

/* the final texture out of the plain one, which is given back */
bool GXHD_finishTexture(GX2Texture* o_texture, GX2Texture* i_linear, u32 i_compMap) {
    GXHD_initTexture(o_texture, i_linear->surface.width, i_linear->surface.height, 1, i_linear->surface.mipLevels,
                     i_linear->surface.format, GX2_SURFACE_DIM_TEXTURE_2D);
    u32 size = getMemSize(o_texture);
    void* mem = MEMAllocFromDefaultHeapEx(size, o_texture->surface.alignment);
    GX2InitTexturePtrs(&o_texture->surface, mem);
    if (mem == NULL) {
        MEMFreeToDefaultHeap(i_linear->surface.image);
        i_linear->surface.image = NULL;
        i_linear->surface.mipmaps = NULL;
        return false;
    }
    DCZeroRange(mem, size);
    GX2Invalidate(GX2_INVALIDATE_CPU_TEXTURE, i_linear->surface.image,
                  i_linear->surface.imageSize + i_linear->surface.mipmapSize);
    for (u32 i = 0; i < i_linear->surface.mipLevels; i++) {
        GX2CopySurface(&i_linear->surface, i, 0, &o_texture->surface, i, 0);
    }
    if (i_compMap != GX2_COMP_MAP_NONE) {
        o_texture->compMap = i_compMap;
        GX2InitTextureRegs(o_texture);
    }
    GX2Invalidate(GX2_INVALIDATE_CPU_TEXTURE, o_texture->surface.image, size);
    MEMFreeToDefaultHeap(i_linear->surface.image);
    i_linear->surface.image = NULL;
    i_linear->surface.mipmaps = NULL;
    return true;
}

/* where a pixel is in GX's blocks: the number of the pixel for blocks of i_blockWidth x i_blockHeight */
static inline u32 getBlock(u32 i_x, u32 i_y, u16 i_width, u32 i_blockWidth, u32 i_blockHeight) {
    return i_y / i_blockHeight * ((i_width + i_blockWidth - 1) / i_blockWidth) + i_x / i_blockWidth;
}

static inline u32 getIndex4(u32 i_x, u32 i_y, u16 i_width) {
    return getBlock(i_x, i_y, i_width, 8, 8) * 32 | (i_y & 7) * 4 | (i_x >> 1 & 3);
}

static inline u32 getIndex8(u32 i_x, u32 i_y, u16 i_width) {
    return getBlock(i_x, i_y, i_width, 8, 4) * 32 | (i_y & 3) * 8 | (i_x & 7);
}

static inline u32 getIndex16(u32 i_x, u32 i_y, u16 i_width) {
    return getBlock(i_x, i_y, i_width, 4, 4) * 16 | (i_y & 3) * 4 | (i_x & 3);
}

/* bytes of one size of a picture */
static inline u32 getDataSize(u16 i_width, u16 i_height, int i_blockWidth, int i_blockHeight) {
    return (i_width + i_blockWidth - 1) / i_blockWidth * ((i_height + i_blockHeight - 1) / i_blockHeight) * BLOCK_SIZE;
}

static inline u16 getMipLength(u16 i_length, u32 i_level, u16 i_min) {
    u16 length = i_length >> i_level;
    return length < i_min ? i_min : length;
}

static inline void* getMipImage(const GX2Texture& i_texture, u32 i_level) {
    if (i_level < 1) {
        return i_texture.surface.image;
    }
    if (i_level == 1) {
        return i_texture.surface.mipmaps;
    }
    return (u8*)i_texture.surface.mipmaps + i_texture.surface.mipLevelOffset[i_level - 1];
}

/* GX_TF_I4: 16 shades become 256 */
void GXHD_readI4(u8* o_pixels, const u8* i_image, u16 i_width, u16 i_height) {
    if (i_width == 1) {
        for (u32 y = 0; y < i_height; y++) {
            o_pixels[y] = (i_image[getIndex4(0, y, i_width)] >> 4) * 0x11;
        }
        return;
    }
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x += 2) {
            u32 index = getIndex4(x, y, i_width);
            u8* pixel = &o_pixels[y * i_width + x];
            pixel[0] = (i_image[index] >> 4) * 0x11;
            pixel[1] = (i_image[index] & 0xF) * 0x11;
        }
    }
}

bool GXHD_convertI4(GX2Texture* o_texture, const u8* i_image, u16 i_width, u16 i_height, u16 i_mipNum) {
    GX2Texture linear;
    if (!GXHD_allocLinearTexture(&linear, i_width, i_height, i_mipNum, GX2_SURFACE_FORMAT_UNORM_R8)) {
        return false;
    }
    for (u32 i = 0; i < i_mipNum; i++) {
        u16 width = getMipLength(i_width, i, 1);
        u16 height = getMipLength(i_height, i, 1);
        GXHD_readI4((u8*)getMipImage(linear, i), i_image, width, height);
        i_image += getDataSize(width, height, 8, 8);
    }
    return GXHD_finishTexture(o_texture, &linear, GX2_COMP_MAP_RRRR);
}

void GXHD_readI8(u8* o_pixels, const u8* i_image, u16 i_width, u16 i_height) {
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x++) {
            o_pixels[y * i_width + x] = i_image[getIndex8(x, y, i_width)];
        }
    }
}

bool GXHD_convertI8(GX2Texture* o_texture, const u8* i_image, u16 i_width, u16 i_height, u16 i_mipNum) {
    GX2Texture linear;
    if (!GXHD_allocLinearTexture(&linear, i_width, i_height, i_mipNum, GX2_SURFACE_FORMAT_UNORM_R8)) {
        return false;
    }
    for (u32 i = 0; i < i_mipNum; i++) {
        u16 width = getMipLength(i_width, i, 1);
        u16 height = getMipLength(i_height, i, 1);
        GXHD_readI8((u8*)getMipImage(linear, i), i_image, width, height);
        i_image += getDataSize(width, height, 8, 4);
    }
    return GXHD_finishTexture(o_texture, &linear, GX2_COMP_MAP_RRRR);
}

/* GX_TF_IA4: alpha in the high bits, the shade in the low ones, as in GX2's format */
void GXHD_readIA4(u8* o_pixels, const u8* i_image, u16 i_width, u16 i_height) {
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x++) {
            u8 color = i_image[getIndex8(x, y, i_width)];
            o_pixels[y * i_width + x] = (color & 0xF) | (color >> 4) << 4;
        }
    }
}

bool GXHD_convertIA4(GX2Texture* o_texture, const u8* i_image, u16 i_width, u16 i_height, u16 i_mipNum) {
    GX2Texture linear;
    if (!GXHD_allocLinearTexture(&linear, i_width, i_height, i_mipNum, GX2_SURFACE_FORMAT_UNORM_R4_G4)) {
        return false;
    }
    for (u32 i = 0; i < i_mipNum; i++) {
        u16 width = getMipLength(i_width, i, 1);
        u16 height = getMipLength(i_height, i, 1);
        GXHD_readIA4((u8*)getMipImage(linear, i), i_image, width, height);
        i_image += getDataSize(width, height, 8, 4);
    }
    return GXHD_finishTexture(o_texture, &linear, GX2_COMP_MAP_RRRG);
}

/* GX_TF_IA8: the shade comes first now, alpha second */
void GXHD_readIA8(u8* o_pixels, const u8* i_image, u16 i_width, u16 i_height) {
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x++) {
            u32 index = getIndex16(x, y, i_width) * 2;
            u8* pixel = &o_pixels[(y * i_width + x) * 2];
            pixel[0] = i_image[index + 1];
            pixel[1] = i_image[index];
        }
    }
}

bool GXHD_convertIA8(GX2Texture* o_texture, const u8* i_image, u16 i_width, u16 i_height, u16 i_mipNum) {
    GX2Texture linear;
    if (!GXHD_allocLinearTexture(&linear, i_width, i_height, i_mipNum, GX2_SURFACE_FORMAT_UNORM_R8_G8)) {
        return false;
    }
    for (u32 i = 0; i < i_mipNum; i++) {
        u16 width = getMipLength(i_width, i, 1);
        u16 height = getMipLength(i_height, i, 1);
        GXHD_readIA8((u8*)getMipImage(linear, i), i_image, width, height);
        i_image += getDataSize(width, height, 4, 4);
    }
    return GXHD_finishTexture(o_texture, &linear, GX2_COMP_MAP_RRRG);
}

/* GX_TF_RGB565: red and blue change places, then the two bytes */
void GXHD_readRGB565(u16* o_pixels, const u16* i_image, u16 i_width, u16 i_height) {
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x++) {
            u16 color = i_image[getIndex16(x, y, i_width)];
            color = color >> 11 | (color & 0x7E0) | color << 11;
            o_pixels[y * i_width + x] = color >> 8 | color << 8;
        }
    }
}

bool GXHD_convertRGB565(GX2Texture* o_texture, const u16* i_image, u16 i_width, u16 i_height, u16 i_mipNum) {
    GX2Texture linear;
    if (!GXHD_allocLinearTexture(&linear, i_width, i_height, i_mipNum, GX2_SURFACE_FORMAT_UNORM_R5_G6_B5)) {
        return false;
    }
    for (u32 i = 0; i < i_mipNum; i++) {
        u16 width = getMipLength(i_width, i, 1);
        u16 height = getMipLength(i_height, i, 1);
        GXHD_readRGB565((u16*)getMipImage(linear, i), i_image, width, height);
        i_image += getDataSize(width, height, 4, 4) / sizeof(u16);
    }
    return GXHD_finishTexture(o_texture, &linear, GX2_COMP_MAP_NONE);
}

/*
 * GX_TF_RGB5A3 has no counterpart and becomes four bytes. The low bits stay 0: the brightest colour is 0xF8, or 0xF0
 * for pixels with alpha, whose highest value is 0xE0.
 */
static inline u32 getColorRGB5A3(u16 i_color) {
    if (i_color & 0x8000) {
        return (i_color >> 10 & 0x1F) << 27 | (i_color >> 5 & 0x1F) << 19 | (i_color & 0x1F) << 11 | 0xFF;
    }
    return (i_color >> 8 & 0xF) << 28 | (i_color >> 4 & 0xF) << 20 | (i_color & 0xF) << 12 | (i_color >> 12 & 7) << 5;
}

void GXHD_readRGB5A3(u32* o_pixels, const u16* i_image, u16 i_width, u16 i_height) {
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x++) {
            o_pixels[y * i_width + x] = getColorRGB5A3(i_image[getIndex16(x, y, i_width)]);
        }
    }
}

bool GXHD_convertRGB5A3(GX2Texture* o_texture, const u16* i_image, u16 i_width, u16 i_height, u16 i_mipNum) {
    GX2Texture linear;
    if (!GXHD_allocLinearTexture(&linear, i_width, i_height, i_mipNum, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8)) {
        return false;
    }
    for (u32 i = 0; i < i_mipNum; i++) {
        u16 width = getMipLength(i_width, i, 1);
        u16 height = getMipLength(i_height, i, 1);
        GXHD_readRGB5A3((u32*)getMipImage(linear, i), i_image, width, height);
        i_image += getDataSize(width, height, 4, 4) / sizeof(u16);
    }
    return GXHD_finishTexture(o_texture, &linear, GX2_COMP_MAP_NONE);
}

/* GX_TF_RGBA8: a block is 16 times alpha and red, then 16 times green and blue */
void GXHD_readRGBA8(u32* o_pixels, const u8* i_image, u16 i_width, u16 i_height) {
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x++) {
            const u8* src = &i_image[getBlock(x, y, i_width, 4, 4) * 64 | (y & 3) * 8 | (x & 3) * 2];
            o_pixels[y * i_width + x] = src[1] << 24 | src[0x20] << 16 | src[0x21] << 8 | src[0];
        }
    }
}

bool GXHD_convertRGBA8(GX2Texture* o_texture, const u8* i_image, u16 i_width, u16 i_height, u16 i_mipNum) {
    GX2Texture linear;
    if (!GXHD_allocLinearTexture(&linear, i_width, i_height, i_mipNum, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8)) {
        return false;
    }
    for (u32 i = 0; i < i_mipNum; i++) {
        u16 width = getMipLength(i_width, i, 1);
        u16 height = getMipLength(i_height, i, 1);
        GXHD_readRGBA8((u32*)getMipImage(linear, i), i_image, width, height);
        i_image += getDataSize(width, height, 4, 4) * 2;
    }
    return GXHD_finishTexture(o_texture, &linear, GX2_COMP_MAP_NONE);
}

/* the pixels of a row are in the other order */
static inline u8 swapPixels(u8 i_row) {
    return i_row << 6 | (i_row << 2 & 0x30) | (i_row >> 2 & 0x0C) | i_row >> 6;
}

/* 4 x 4 pixels: two colours with swapped bytes, four rows */
void GXHD_readCMPRBlock(u8* o_block, const u8* i_block) {
    o_block[0] = i_block[1];
    o_block[1] = i_block[0];
    o_block[2] = i_block[3];
    o_block[3] = i_block[2];
    o_block[4] = swapPixels(i_block[4]);
    o_block[5] = swapPixels(i_block[5]);
    o_block[6] = swapPixels(i_block[6]);
    o_block[7] = swapPixels(i_block[7]);
}

/* GX_TF_CMPR stays compressed (BC1); GX keeps four blocks together */
void GXHD_readCMPR(u8* o_blocks, const u8* i_image, u16 i_width, u16 i_height) {
    for (u32 y = 0; y < i_height; y += 4) {
        for (u32 x = 0; x < i_width; x += 4) {
            GXHD_readCMPRBlock(&o_blocks[(y / 4 * (i_width >> 2) + x / 4) * 8],
                               &i_image[getBlock(x, y, i_width, 8, 8) * 32 | (y & 4) * 4 | (x & 4) * 2]);
        }
    }
}

bool GXHD_convertCMPR(GX2Texture* o_texture, const u8* i_image, u16 i_width, u16 i_height, u16 i_mipNum) {
    GX2Texture linear;
    if (!GXHD_allocLinearTexture(&linear, i_width, i_height, i_mipNum, GX2_SURFACE_FORMAT_UNORM_BC1)) {
        return false;
    }
    for (u32 i = 0; i < i_mipNum; i++) {
        u16 width = getMipLength(i_width, i, 4);
        u16 height = getMipLength(i_height, i, 4);
        GXHD_readCMPR((u8*)getMipImage(linear, i), i_image, width, height);
        i_image += getDataSize(width, height, 8, 8);
    }
    return GXHD_finishTexture(o_texture, &linear, GX2_COMP_MAP_NONE);
}

/* pictures with a palette: every pixel gets its colour, of four or of two bytes */
void GXHD_readC8Color32(u32* o_pixels, const u8* i_image, const u32* i_colors, u16 i_width, u16 i_height) {
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x++) {
            o_pixels[y * i_width + x] = i_colors[i_image[getIndex8(x, y, i_width)]];
        }
    }
}

void GXHD_readC8Color16(u16* o_pixels, const u8* i_image, const u16* i_colors, u16 i_width, u16 i_height) {
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x++) {
            o_pixels[y * i_width + x] = i_colors[i_image[getIndex8(x, y, i_width)]];
        }
    }
}

void GXHD_readC4Color32(u32* o_pixels, const u8* i_image, const u32* i_colors, u16 i_width, u16 i_height) {
    if (i_width == 1) {
        for (u32 y = 0; y < i_height; y++) {
            o_pixels[y] = i_colors[i_image[getIndex4(0, y, i_width)] >> 4];
        }
        return;
    }
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x += 2) {
            u32 index = getIndex4(x, y, i_width);
            u32* pixel = &o_pixels[y * i_width + x];
            pixel[0] = i_colors[i_image[index] >> 4];
            pixel[1] = i_colors[i_image[index] & 0xF];
        }
    }
}

void GXHD_readC4Color16(u16* o_pixels, const u8* i_image, const u16* i_colors, u16 i_width, u16 i_height) {
    if (i_width == 1) {
        for (u32 y = 0; y < i_height; y++) {
            o_pixels[y] = i_colors[i_image[getIndex4(0, y, i_width)] >> 4];
        }
        return;
    }
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x += 2) {
            u32 index = getIndex4(x, y, i_width);
            u16* pixel = &o_pixels[y * i_width + x];
            pixel[0] = i_colors[i_image[index] >> 4];
            pixel[1] = i_colors[i_image[index] & 0xF];
        }
    }
}

void GXHD_readC14Color32(u32* o_pixels, const u16* i_image, const u32* i_colors, u16 i_width, u16 i_height) {
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x++) {
            o_pixels[y * i_width + x] = i_colors[i_image[getIndex16(x, y, i_width)] & 0x3FFF];
        }
    }
}

void GXHD_readC14Color16(u16* o_pixels, const u16* i_image, const u16* i_colors, u16 i_width, u16 i_height) {
    for (u32 y = 0; y < i_height; y++) {
        for (u32 x = 0; x < i_width; x++) {
            o_pixels[y * i_width + x] = i_colors[i_image[getIndex16(x, y, i_width)] & 0x3FFF];
        }
    }
}

/* by GXTlutFmt */
static const GXHD_PaletteFunc l_paletteFunc[MAX_TLUT_FORMAT] = {
    (GXHD_PaletteFunc)GXHD_convertPaletteIA8,
    (GXHD_PaletteFunc)GXHD_convertPaletteRGB565,
    (GXHD_PaletteFunc)GXHD_convertPaletteRGB5A3,
};
static const u32 l_paletteColorSize[MAX_TLUT_FORMAT] = {2, 2, 4};
static const u32 l_paletteFormat[MAX_TLUT_FORMAT] = {
    GX2_SURFACE_FORMAT_UNORM_R8_G8,
    GX2_SURFACE_FORMAT_UNORM_R5_G6_B5,
    GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8,
};
static const u32 l_paletteCompMap[MAX_TLUT_FORMAT] = {GX2_COMP_MAP_RRRG, GX2_COMP_MAP_NONE, GX2_COMP_MAP_NONE};

bool GXHD_convertPalette(GX2Texture* o_texture, const u8* i_image, u16 i_width, u16 i_height, u16 i_mipNum,
                         int i_format, u32 i_tlut) {
    const GXHD_TlutObj* tlut = (const GXHD_TlutObj*)GXHD_tlut[i_tlut];
    u32 tlutFormat = tlut->format & 0xFFFF;
    u32 colorSize = l_paletteColorSize[tlutFormat];
    void* colors = l_paletteFunc[tlutFormat]((const u16*)tlut->lut, tlut->format >> 16);
    GX2Texture linear;
    if (!GXHD_allocLinearTexture(&linear, i_width, i_height, i_mipNum, l_paletteFormat[tlutFormat])) {
        return false;
    }
    if (i_format == GX_TF_C8) {
        for (u32 i = 0; i < i_mipNum; i++) {
            u16 width = getMipLength(i_width, i, 1);
            u16 height = getMipLength(i_height, i, 1);
            if (colorSize == 4) {
                GXHD_readC8Color32((u32*)getMipImage(linear, i), i_image, (u32*)colors, width, height);
            } else {
                GXHD_readC8Color16((u16*)getMipImage(linear, i), i_image, (u16*)colors, width, height);
            }
            i_image += getDataSize(width, height, 8, 4);
        }
    } else if (i_format == GX_TF_C4) {
        for (u32 i = 0; i < i_mipNum; i++) {
            u16 width = getMipLength(i_width, i, 1);
            u16 height = getMipLength(i_height, i, 1);
            if (colorSize == 4) {
                GXHD_readC4Color32((u32*)getMipImage(linear, i), i_image, (u32*)colors, width, height);
            } else {
                GXHD_readC4Color16((u16*)getMipImage(linear, i), i_image, (u16*)colors, width, height);
            }
            i_image += getDataSize(width, height, 8, 8);
        }
    } else if (i_format == GX_TF_C14X2) {
        for (u32 i = 0; i < i_mipNum; i++) {
            u16 width = getMipLength(i_width, i, 1);
            u16 height = getMipLength(i_height, i, 1);
            if (colorSize == 4) {
                GXHD_readC14Color32((u32*)getMipImage(linear, i), (const u16*)i_image, (u32*)colors, width, height);
            } else {
                GXHD_readC14Color16((u16*)getMipImage(linear, i), (const u16*)i_image, (u16*)colors, width, height);
            }
            i_image += getDataSize(width, height, 4, 4);
        }
    }
    MEMFreeToDefaultHeap(colors);
    return GXHD_finishTexture(o_texture, &linear, l_paletteCompMap[tlutFormat]);
}

/* the texture for a picture in the game's memory; names of pictures without data have none */
bool GXHD_convertTexture(GX2Texture* o_texture, const GXHD_TexObj* i_texObj) {
    if (GXHD_isImageKey((void*)i_texObj->image)) {
        return false;
    }
    int format = GXGetTexObjFmt((GXTexObj*)i_texObj);
    u16 width = GXGetTexObjWidth((GXTexObj*)i_texObj);
    u16 height = GXGetTexObjHeight((GXTexObj*)i_texObj);
    u16 mipNum = GXHD_getMipNum(i_texObj);
    u32 image = i_texObj->image;
    switch (format) {
    case GX_TF_I4:
        return GXHD_convertI4(o_texture, (u8*)image, width, height, mipNum);
    case GX_TF_I8:
        return GXHD_convertI8(o_texture, (u8*)image, width, height, mipNum);
    case GX_TF_IA4:
        return GXHD_convertIA4(o_texture, (u8*)image, width, height, mipNum);
    case GX_TF_IA8:
        return GXHD_convertIA8(o_texture, (u8*)image, width, height, mipNum);
    case GX_TF_RGB565:
        return GXHD_convertRGB565(o_texture, (u16*)image, width, height, mipNum);
    case GX_TF_RGB5A3:
        return GXHD_convertRGB5A3(o_texture, (u16*)image, width, height, mipNum);
    case GX_TF_RGBA8:
        return GXHD_convertRGBA8(o_texture, (u8*)image, width, height, mipNum);
    case GX_TF_CMPR:
        return GXHD_convertCMPR(o_texture, (u8*)image, width, height, mipNum);
    case GX_TF_C4:
    case GX_TF_C8:
    case GX_TF_C14X2:
        return GXHD_convertPalette(o_texture, (u8*)(image & ~0x1F), width, height, mipNum, format, image & 0x1F);
    }
    return false;
}

/* number of the texture for a texture object; a picture that is not known yet is converted */
u32 GXHD_findTexture(const void* i_texObj) {
    const GXHD_TexObj* texObj = (const GXHD_TexObj*)i_texObj;
    u32 key = texObj->image & ~0x1F;
    u32 place = texObj->image >> 5 & (TEXTURE_NUM - 1);
    for (; GXHD_textureKeys[place] != 0; place = (place + 1) & (TEXTURE_NUM - 1)) {
        if (GXHD_textureKeys[place] == key) {
            return GXHD_textureTable[place];
        }
    }
    if (GXHD_textureNum < TEXTURE_NUM - 1) {
        u32 no = GXHD_freeTextures[GXHD_textureNum];
        if (GXHD_convertTexture(&GXHD_textures[no].texture, texObj)) {
            GXHD_CachedTexture* texture = &GXHD_textures[no];
            GXHD_textureKeys[place] = key;
            GXHD_textureTable[place] = no;
            texture->size = texObj->size;
            texture->mode = texObj->mode;
            texture->isValid = true;
            GXHD_textureNum++;
            return no;
        }
    }
    return 0xFFFFFFFF;
}

/* a texture that can be drawn into, in the console's fast memory when i_isFast is set and there is room */
bool GXHD_allocTargetTexture(GX2Texture* o_texture, u16 i_width, u16 i_height, u16 i_mipNum, u32 i_format,
                             u32 i_compMap, int i_isFast) {
    GXHD_initTexture(o_texture, i_width, i_height, 1, i_mipNum, i_format, GX2_SURFACE_DIM_TEXTURE_2D);
    o_texture->surface.use = GX2_SURFACE_USE_TEXTURE | GX2_SURFACE_USE_COLOR_BUFFER;
    GX2CalcSurfaceSizeAndAlignment(&o_texture->surface);
    u32 size = getMemSize(o_texture);
    void* mem = NULL;
    if (i_isFast) {
        mem = GXHD_allocMem(size, o_texture->surface.alignment);
    }
    if (mem == NULL) {
        mem = MEMAllocFromDefaultHeapEx(size, o_texture->surface.alignment);
    }
    GX2InitTexturePtrs(&o_texture->surface, mem);
    if (mem == NULL) {
        return false;
    }
    DCZeroRange(mem, size);
    GX2Invalidate(GX2_INVALIDATE_CPU_TEXTURE, o_texture->surface.image, size);
    if (i_compMap != GX2_COMP_MAP_NONE) {
        o_texture->compMap = i_compMap;
        GX2InitTextureRegs(o_texture);
    }
    return true;
}

/* the same for a format of GX */
int GXHD_initTargetTexture(GX2Texture* o_texture, int i_format, u16 i_width, u16 i_height, int i_isFast) {
    switch (i_format) {
    case GX_TF_I4:
    case GX_TF_I8:
        return GXHD_allocTargetTexture(o_texture, i_width, i_height, 1, GX2_SURFACE_FORMAT_UNORM_R8,
                                       GX2_COMP_MAP_RRRR, i_isFast);
    case GX_TF_IA4:
    case GX_TF_IA8:
        return GXHD_allocTargetTexture(o_texture, i_width, i_height, 1, GX2_SURFACE_FORMAT_UNORM_R8_G8,
                                       GX2_COMP_MAP_RRRG, i_isFast);
    case GX_TF_RGB565:
        return GXHD_allocTargetTexture(o_texture, i_width, i_height, 1, GX2_SURFACE_FORMAT_UNORM_R5_G6_B5,
                                       GX2_COMP_MAP_NONE, i_isFast);
    case GX_TF_RGB5A3:
    case GX_TF_RGBA8:
    case GX_TF_CMPR:
        return GXHD_allocTargetTexture(o_texture, i_width, i_height, 1, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8,
                                       GX2_COMP_MAP_NONE, i_isFast);
    }
    return false;
}

/* colours of a palette as four bytes */
u32* GXHD_convertPaletteRGB5A3(const u16* i_colors, u32 i_num) {
    u32* colors = (u32*)MEMAllocFromDefaultHeap(i_num * 4);
    for (u32 i = 0; i < i_num; i++) {
        colors[i] = getColorRGB5A3(i_colors[i]);
    }
    return colors;
}

}
