/*
 * HD: the textures that stand for GX's pictures, found by the address of the picture (open addressing, 4096 places).
 * They come with the file (.gtx), are converted from GX's formats, or are buffers that the game copies into.
 */
#include <RVL_Wrap/GXHDSystem.h>
#include <m_Do/m_Do_hd_system.h>

extern "C" {

enum { TEXTURE_NUM = 0x1000, KEY_WORD_NUM = 0x80 };
enum { USE_TARGET = GX2_SURFACE_USE_TEXTURE | GX2_SURFACE_USE_COLOR_BUFFER };
/* addresses that are no memory: names for pictures without data */
enum { IMAGE_KEY_START = 0xC0000000, IMAGE_KEY_END = 0xC0020000 };

struct GXHD_CachedTexture {
    /* 0x00 */ GX2Texture texture;
    /* 0x9C */ u32 size;  // width << 16 | height
    /* 0xA0 */ u32 mode;  // GXHD_TexObj::mode
    /* 0xA4 */ u8 isValid;
    /* 0xA5 */ u8 isLoaded;  // the memory belongs to the file
};

extern GXHD_CachedTexture* GXHD_textures;
extern u32 GXHD_textureNum;
extern u32 GXHD_freeTextures[TEXTURE_NUM];
extern u32 GXHD_textureKeys[TEXTURE_NUM];
extern u32 GXHD_textureTable[TEXTURE_NUM];
extern u32 GXHD_noTextureMode;
extern u32 GXHD_targetTextureMode;
extern GX2Texture GXHD_noTexture;

extern u32 GXHD_imageKeyNum;
extern u32 GXHD_imageKeyBits[KEY_WORD_NUM];

int GXHD_initTargetTexture(GX2Texture* o_texture, int i_format, u16 i_width, u16 i_height, int);
/* number of the texture for a texture object: finds, converts or fetches it */
u32 GXHD_findTexture(const void* i_texObj);

static inline u32 getKey(u32 i_image) { return i_image & ~0x1F; }
static inline u32 getPlace(u32 i_image) { return i_image >> 5 & (TEXTURE_NUM - 1); }
static inline u32 getNext(u32 i_place) { return (i_place + 1) & (TEXTURE_NUM - 1); }

/* a buffer that the game copies pictures into */
void* GXHD_getImage(int i_format, u16 i_width, u16 i_height, void* i_key, int i_arg4) {
    u32 key = getKey((u32)i_key);
    u32 place = getPlace((u32)i_key);
    for (; GXHD_textureKeys[place] != 0; place = getNext(place)) {
        if (GXHD_textureKeys[place] == key) {
            return &GXHD_textures[GXHD_textureTable[place]];
        }
    }
    if (GXHD_textureNum < TEXTURE_NUM - 1) {
        u32 no = GXHD_freeTextures[GXHD_textureNum];
        GXHD_CachedTexture* texture = &GXHD_textures[no];
        if (GXHD_initTargetTexture(&texture->texture, i_format, i_width, i_height, i_arg4)) {
            GXHD_textureKeys[place] = key;
            GXHD_textureTable[place] = no;
            GXHD_textureNum++;
            texture->mode = GXHD_targetTextureMode;
            texture->size = i_width << 16 | i_height;
            texture->isValid = true;
            return texture;
        }
    }
    return &GXHD_noTexture;
}

/* takes a texture out of the table and moves up those behind it that would not be found any more */
void GXHD_removeTextureAt(u32 i_place) {
    u32 no = GXHD_textureTable[i_place];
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
    for (u32 i = 0; i < 8; i++) {
        if (GXHD_boundTexture[i] == &texture->texture) {
            GXHD_boundTexture[i] = NULL;
        }
    }
    GXHD_freeTextures[--GXHD_textureNum] = no;

    for (u32 place = getNext(i_place); GXHD_textureKeys[place] != 0; place = getNext(place)) {
        u32 home = getPlace(GXHD_textureKeys[place]);
        bool isMove;
        if (home <= place) {
            isMove = i_place >= home && i_place <= place;
        } else {
            isMove = i_place >= home || i_place <= place;
        }
        if (isMove) {
            GXHD_textureKeys[i_place] = GXHD_textureKeys[place];
            GXHD_textureTable[i_place] = GXHD_textureTable[place];
            i_place = place;
        }
    }
    GXHD_textureKeys[i_place] = 0;
    GXHD_textureTable[i_place] = 0xFFFFFFFF;
}

static inline void removeTextures(u32 i_image, bool i_isTarget) {
    u32 place = getPlace(i_image);
    while (GXHD_textureKeys[place] != 0) {
        if (GXHD_textureKeys[place] == getKey(i_image) &&
            (GXHD_textures[GXHD_textureTable[place]].texture.surface.use == USE_TARGET) == i_isTarget) {
            GXHD_removeTextureAt(place);
        } else {
            place = getNext(place);
        }
    }
}

void GXHD_removeTexture(void* i_image) { removeTextures((u32)i_image, false); }

void GXHD_deleteImage(void* i_key) {
    if (!mDoHdThreadListener_c::sIsExit) {
        GX2DrawDone();
    }
    removeTextures((u32)i_key, true);
}

/* colours of a palette in the order of GX2's formats */
u16* GXHD_convertPaletteIA8(const u16* i_colors, u32 i_num) {
    u16* colors = (u16*)MEMAllocFromDefaultHeap(i_num * 2);
    for (u32 i = 0; i < i_num; i++) {
        colors[i] = i_colors[i] << 8 | i_colors[i] >> 8;
    }
    return colors;
}

u16* GXHD_convertPaletteRGB565(const u16* i_colors, u32 i_num) {
    u16* colors = (u16*)MEMAllocFromDefaultHeap(i_num * 2);
    for (u32 i = 0; i < i_num; i++) {
        u16 color = i_colors[i] >> 11 | (i_colors[i] & 0x7E0) | i_colors[i] << 11;
        colors[i] = color >> 8 | color << 8;
    }
    return colors;
}

GX2Texture* GXHD_getTextureByNo(u32 i_no) {
    if (i_no >= TEXTURE_NUM - 1 || !GXHD_textures[i_no].isValid) {
        return &GXHD_noTexture;
    }
    return &GXHD_textures[i_no].texture;
}



GX2Texture* GXHD_getTexture(const void* i_texObj) { return GXHD_getTextureByNo(GXHD_findTexture(i_texObj)); }

u32 GXHD_getTextureMode(u32 i_no) {
    if (i_no >= TEXTURE_NUM - 1 || !GXHD_textures[i_no].isValid) {
        return GXHD_noTextureMode;
    }
    return GXHD_textures[i_no].mode;
}

u32 GXHD_getTextureSize(u32 i_no) {
    if (i_no >= TEXTURE_NUM - 1 || !GXHD_textures[i_no].isValid) {
        return 0;
    }
    return GXHD_textures[i_no].size;
}

/* a texture that came with a file, for the picture that it replaces */
u32 GXHD_registTexture(const GXHD_TexObj* i_texObj, const GX2Texture* i_texture) {
    u32 key = getKey(i_texObj->image);
    u32 place = getPlace(i_texObj->image);
    for (; GXHD_textureKeys[place] != 0; place = getNext(place)) {
        if (GXHD_textureKeys[place] == key) {
            return GXHD_textureTable[place];
        }
    }
    if (GXHD_textureNum >= TEXTURE_NUM - 1) {
        return 0xFFFFFFFF;
    }
    u32 no = GXHD_freeTextures[GXHD_textureNum];
    GXHD_CachedTexture* texture = &GXHD_textures[no];
    GXHD_textureKeys[place] = key;
    GXHD_textureTable[place] = no;
    texture->texture = *i_texture;
    texture->size = i_texObj->size;
    GXHD_textureNum++;
    texture->mode = i_texObj->mode;
    texture->isValid = true;
    texture->isLoaded = true;
    return no;
}

GX2Texture* GXHD_findSurface(const void* i_image) {
    for (u32 place = getPlace((u32)i_image); GXHD_textureKeys[place] != 0; place = getNext(place)) {
        if (GXHD_textureKeys[place] == getKey((u32)i_image)) {
            return &GXHD_textures[GXHD_textureTable[place]].texture;
        }
    }
    return NULL;
}

/* the four by four matrix that GXSetProjectionv's numbers stand for */
void GXHD_makeProjection(const f32* i_param, Mtx44 o_mtx) {
    int type = i_param[0];
    if (type != GX_PERSPECTIVE && type != GX_ORTHOGRAPHIC) {
        return;
    }
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            o_mtx[i][j] = 0.0f;
        }
    }
    int column = type == GX_PERSPECTIVE ? 2 : 3;
    o_mtx[0][0] = i_param[1];
    o_mtx[0][column] = i_param[2];
    o_mtx[1][1] = i_param[3];
    o_mtx[1][column] = i_param[4];
    o_mtx[2][2] = i_param[5];
    o_mtx[2][3] = i_param[6];
    if (type == GX_PERSPECTIVE) {
        o_mtx[3][2] = -1.0f;
    } else {
        o_mtx[3][3] = 1.0f;
    }
}

bool GXHD_isImageKey(const void* i_key) { return (u32)i_key >= IMAGE_KEY_START && (u32)i_key < IMAGE_KEY_END; }

/* a name for a picture that only exists as a texture */
void* GXHD_allocImageKey(u32) {
    for (u32 i = 0; i < KEY_WORD_NUM; i++) {
        u32 isFree = ~GXHD_imageKeyBits[i];
        if (isFree != 0) {
            u32 no = i * 32 + __builtin_clz(isFree);
            GXHD_imageKeyNum++;
            GXHD_imageKeyBits[no >> 5] |= 1 << (31 - (no & 31));
            return (void*)(IMAGE_KEY_START + no * 32);
        }
    }
    return NULL;
}

void GXHD_freeImageKey(void* i_key) {
    if (!GXHD_isImageKey(i_key)) {
        return;
    }
    u32 no = ((u32)i_key - IMAGE_KEY_START) >> 5;
    u32 bit = 1 << (31 - (no & 31));
    if (GXHD_imageKeyBits[no >> 5] & bit) {
        GXHD_imageKeyBits[no >> 5] &= ~bit;
        GXHD_imageKeyNum--;
    }
}

}
