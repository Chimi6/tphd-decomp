/*
 * HD: files made of files: .pack (names in alphabetical order), and the parts of .gtx that the layer looks at.
 */
#include <RVL_Wrap/GXHDSystem.h>
#include <revolution/os.h>

int stricmp(const char*, const char*);

struct GXHD_PackEntry {
    /* 0x0 */ u32 name;  // from the start of the file
    /* 0x4 */ u32 data;
    /* 0x8 */ u32 size;
    /* 0xC */ u32 field_0xC;
};

struct GXHD_Pack {
    /* 0x00 */ u32 field_0x00;
    /* 0x04 */ s32 num;
    /* 0x08 */ u32 field_0x08[2];
    /* 0x10 */ GXHD_PackEntry entry[1];
};

/* the header of a .gtx file and of each of its blocks */
struct GXHD_GfdHeader {
    /* 0x00 */ u32 magic;  // Gfx2
    /* 0x04 */ u32 headerSize;
    /* 0x08 */ u32 majorVersion;
    /* 0x0C */ u32 minorVersion;
    /* 0x10 */ u32 gpuVersion;
    /* 0x14 */ u32 alignMode;
};

struct GXHD_GfdBlock {
    /* 0x00 */ u32 magic;
    /* 0x04 */ u32 headerSize;
    /* 0x08 */ u32 majorVersion;
    /* 0x0C */ u32 minorVersion;
    /* 0x10 */ u32 type;
    /* 0x14 */ u32 dataSize;
    /* 0x18 */ u32 field_0x18[2];
};

/* the shapes of a model follow its textures in a .gtx file */
struct GXHD_MeshBlock {
    /* 0x0 */ u32 magic;
    /* 0x4 */ u32 size;  // to the next block
};

enum {
    GFD_END = 1,
    GFD_TEXTURE = 0xB,
    GFD_TEXTURE_IMAGE = 0xC,
    GFD_TEXTURE_MIPMAPS = 0xD,
};

enum {
    MAGIC_GFX2 = 'Gfx2',
    MAGIC_GMX2 = 'GMX2',
    MAGIC_MESH = 'MESH',
    MAGIC_VERT = 'VERT',
    MAGIC_INDX = 'INDX',
    MAGIC_VMAP = 'VMAP',
    MAGIC_ENDX = 'ENDX',
};

extern "C" {

GX2Texture* GXHD_getGtxTexture(u32 i_index, void* i_file) {
    const GXHD_GfdHeader* header = (const GXHD_GfdHeader*)i_file;
    if (header == NULL || header->magic != MAGIC_GFX2 || header->headerSize != 0x20 || header->majorVersion != 7 ||
        header->minorVersion != 1 || header->gpuVersion != 2 || header->alignMode != 1) {
        return NULL;
    }
    GX2Texture* texture = NULL;
    u32 textures = 0;
    for (GXHD_GfdBlock* block = (GXHD_GfdBlock*)((u8*)i_file + 0x20); block->type != GFD_END;) {
        u8* data = (u8*)(block + 1);
        switch (block->type) {
        case GFD_TEXTURE:
            textures++;
            if (textures == i_index + 1) {
                texture = (GX2Texture*)data;
            }
            break;
        case GFD_TEXTURE_IMAGE:
            if (textures == i_index + 1) {
                if ((u32)data & (texture->surface.alignment - 1)) {
                    OSReport("Warning: Texture image data buffers are not aligned in the file\n");
                    return NULL;
                }
                texture->surface.image = data;
            }
            break;
        case GFD_TEXTURE_MIPMAPS:
            if (textures == i_index + 1) {
                if ((u32)data & (texture->surface.alignment - 1)) {
                    OSReport("Warning: Texture mip data buffers are not aligned in the file\n");
                    return NULL;
                }
                texture->surface.mipmaps = data;
            }
            break;
        }
        block = (GXHD_GfdBlock*)(data + block->dataSize);
    }
    return texture;
}

static inline const GXHD_MeshBlock* nextBlock(const GXHD_MeshBlock* i_block) {
    return (const GXHD_MeshBlock*)((const u8*)i_block + i_block->size);
}

static inline bool isMeshFile(const void* i_file) {
    return i_file != NULL && ((const u32*)i_file)[0] == MAGIC_GMX2 && ((const u32*)i_file)[1] == 8;
}

u32 GXHD_getMeshNum(const void* i_file) {
    if (!isMeshFile(i_file)) {
        return 0;
    }
    u32 num = 0;
    const GXHD_MeshBlock* block = (const GXHD_MeshBlock*)((const u8*)i_file + 8);
    for (; block->magic != MAGIC_ENDX; block = nextBlock(block)) {
        if (block->magic == MAGIC_MESH) {
            num++;
        }
    }
    return num;
}

/* gives the shape its vertices, too */
void* GXHD_getMesh(u32 i_index, void* i_file) {
    if (!isMeshFile(i_file)) {
        return NULL;
    }
    GXHD_Shape* shape = NULL;
    u32 num = 0;
    const GXHD_MeshBlock* block = (const GXHD_MeshBlock*)((u8*)i_file + 8);
    for (; block->magic != MAGIC_ENDX; block = nextBlock(block)) {
        void* data = (void*)(block + 1);
        switch (block->magic) {
        case MAGIC_MESH:
            num++;
            if (num == i_index + 1) {
                shape = (GXHD_Shape*)data;
            }
            break;
        case MAGIC_VERT:
            if (num == i_index + 1) {
                shape->vertices = data;
            }
            break;
        case MAGIC_INDX:
            if (num == i_index + 1) {
                shape->indices = data;
            }
            break;
        case MAGIC_VMAP:
            if (num == i_index + 1) {
                shape->field_0x0C[1] = (u32)data;
            }
            break;
        }
    }
    return shape;
}

u32 GXHD_getPackEntrySize(const void* i_pack, u32 i_no) {
    const GXHD_Pack* pack = (const GXHD_Pack*)i_pack;
    if (pack == NULL || i_no >= (u32)pack->num) {
        return 0;
    }
    return pack->entry[i_no].size;
}

const void* GXHD_getPackEntry(const void* i_pack, u32 i_no) {
    const GXHD_Pack* pack = (const GXHD_Pack*)i_pack;
    if (pack == NULL || i_no >= (u32)pack->num) {
        return NULL;
    }
    return (const u8*)pack + pack->entry[i_no].data;
}

/* -1: there is none with that name */
int GXHD_findPackEntry(const void* i_pack, const char* i_name) {
    const GXHD_Pack* pack = (const GXHD_Pack*)i_pack;
    if (pack == NULL || i_name == NULL) {
        return -1;
    }
    if (*i_name == '/') {
        i_name++;
    }
    int low = 0;
    int high = pack->num - 1;
    while (high >= low) {
        int middle = (high + low) >> 1;
        int order = stricmp(i_name, (const char*)pack + pack->entry[middle].name);
        if (order > 0) {
            low = middle + 1;
        } else if (order < 0) {
            high = middle - 1;
        } else {
            return middle;
        }
    }
    return -1;
}

u32 GXHD_getSizeInPack(const void* i_pack, const char* i_name) {
    return GXHD_getPackEntrySize(i_pack, GXHD_findPackEntry(i_pack, i_name));
}

const void* GXHD_findInPack(const void* i_pack, const char* i_name) {
    return GXHD_getPackEntry(i_pack, GXHD_findPackEntry(i_pack, i_name));
}

}
