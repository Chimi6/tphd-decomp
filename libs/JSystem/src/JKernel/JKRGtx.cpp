#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/JKernel/JKRGtx.h"
#include "JSystem/J3DGraphLoader/J3DModelLoader.h"
#include "JSystem/J3DGraphLoader/J3DShapeFactory.h"
#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JUtility/JUTFont.h"
#include "JSystem/JUtility/JUTTexture.h"
#include <gx.h>

// HD: this file is new

extern "C" {
void* GXHD_allocImageKey();
const void* GXHD_getGtxTexture(u32 index, const void* gtx);
void GXHD_registTexture(GXTexObj obj, const void* surface);
const void* GXHD_getMesh(u32 index, const void* mesh);
void GXHD_registShape(void* key, const void* mesh);
u32 GXHD_getMeshNum(const void* mesh);
u32 GFDGetTextureCount(const void* gtx);
int stricmp(const char* a, const char* b);
}

static void* registTexture(ResTIMG* i_timg, const void* i_surface) {
    void* key = GXHD_allocImageKey();
    i_timg->imageOffset = (uintptr_t)key - (uintptr_t)i_timg;

    JUTTexture texture(i_timg, 0);
    GXHD_registTexture(texture.getTexObj(), i_surface);
    return key;
}

void JKRGtxSetModel(void** io_texKeys, void** io_shapeKeys, void* i_model, const void* i_gtx, const void* i_mesh) {
    J3DModelFileData* file = (J3DModelFileData*)i_model;
    J3DModelBlock* block = file->mBlocks;
    for (u32 i = 0; i < file->mBlockNum; i++) {
        if (block->mBlockType == 'TEX1') {
            J3DTextureBlock* texBlock = (J3DTextureBlock*)block;
            ResTIMG* timg = (ResTIMG*)((uintptr_t)block + (uintptr_t)texBlock->mpTextureRes);
            for (u32 j = 0; j < texBlock->mTextureNum; j++) {
                if (timg[j].imageOffset != 0) {
                    if (io_texKeys[j] != NULL) {
                        timg[j].imageOffset = (uintptr_t)io_texKeys[j] - (uintptr_t)&timg[j];
                    } else {
                        io_texKeys[j] = registTexture(&timg[j], GXHD_getGtxTexture(j, i_gtx));
                    }
                }
            }
        } else if (block->mBlockType == 'SHP1') {
            J3DShapeBlock* shapeBlock = (J3DShapeBlock*)block;
            J3DShapeInitData* shape = (J3DShapeInitData*)((uintptr_t)block + (uintptr_t)shapeBlock->mpShapeInitData);
            J3DShapeDrawInitData* draw = (J3DShapeDrawInitData*)((uintptr_t)block + (uintptr_t)shapeBlock->mpDrawInitData);
            uintptr_t displayList = (uintptr_t)block + (uintptr_t)shapeBlock->mpDisplayListData;
            int no = 0;
            for (u32 j = 0; j < shapeBlock->mShapeNum; j++) {
                for (u32 k = 0; k < shape[j].mMtxGroupNum; k++) {
                    if (io_shapeKeys[no] == NULL) {
                        io_shapeKeys[no] = GXHD_allocImageKey();
                        GXHD_registShape(io_shapeKeys[no], GXHD_getMesh(no, i_mesh));
                    }
                    draw[shape[j].mDrawInitDataIndex + k].mDisplayListIndex = (uintptr_t)io_shapeKeys[no] - displayList;
                    no++;
                }
            }
        }
        block = (J3DModelBlock*)((uintptr_t)block + block->mBlockSize);
    }
}

void JKRGtxSetFont(void** io_texKeys, void* i_font, const void* i_gtx) {
    ResFONT* font = (ResFONT*)i_font;
    u8* block = font->data;
    for (u32 i = 0; i < font->numBlocks; i++) {
        ResFONT::GLY1* glyph = (ResFONT::GLY1*)block;
        if (glyph->magic == 'GLY1') {
            u32 num = (glyph->size - sizeof(ResFONT::GLY1)) / glyph->textureSize;
            for (u32 j = 0; j < num; j++) {
                if (io_texKeys[j] == NULL) {
                    io_texKeys[j] = &glyph->data[j * glyph->textureSize];

                    GXTexObj obj;
                    GXInitTexObj(&obj, io_texKeys[j], glyph->textureWidth, glyph->textureHeight,
                                 (GXTexFmt)glyph->textureFormat, GX_CLAMP, GX_CLAMP, GX_FALSE);
                    GXInitTexObjLOD(&obj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                                    GX_ANISO_1);
                    GXHD_registTexture(obj, GXHD_getGtxTexture(j, i_gtx));
                }
            }
            break;
        }
        block += glyph->size;
    }
}

void JKRGtxSetTexture(void** io_texKeys, ResTIMG* i_timg, const void* i_gtx) {
    if (*io_texKeys != NULL) {
        i_timg->imageOffset = (uintptr_t)*io_texKeys - (uintptr_t)i_timg;
    } else {
        *io_texKeys = registTexture(i_timg, GXHD_getGtxTexture(0, i_gtx));
    }
}

void JKRGtxSetArchive(void** io_texKeys, void** io_shapeKeys, void* i_archive, void** i_gtxFiles) {
    SArcHeader* header = (SArcHeader*)i_archive;
    SArcDataInfo* info = (SArcDataInfo*)((u8*)header + header->header_length);
    JKRArchive::SDIDirEntry* dir = (JKRArchive::SDIDirEntry*)((u8*)info + info->node_offset);
    JKRArchive::SDIFileEntry* files = (JKRArchive::SDIFileEntry*)((u8*)info + info->file_entry_offset);
    const char* names = (const char*)info + info->string_table_offset;
    u8* data = (u8*)info + header->file_data_offset;

    int texNo = 0;
    int shapeNo = 0;
    int gtxNo = 0;
    for (u32 i = 0; i < info->num_nodes; i++, dir++) {
        for (u32 j = dir->first_file_index; j < dir->first_file_index + dir->num_entries; j++) {
            const char* extension = NULL;
            for (const char* c = names + (files[j].type_flags_and_name_offset & 0xFFFFFF); *c != 0; c++) {
                if (*c == '.') {
                    extension = c;
                }
            }

            if (extension == NULL || (stricmp(extension, ".bti") != 0 && stricmp(extension, ".bmd") != 0 &&
                                      stricmp(extension, ".bdl") != 0 && stricmp(extension, ".bfn") != 0))
            {
                continue;
            }

            void* gtx = i_gtxFiles[gtxNo];
            if (gtx == NULL) {
                continue;
            }

            void* file = data + files[j].data_offset;
            if (*(u32*)file == 'J3D2') {
                // the meshes are in a file of their own, right after the textures
                JKRGtxSetModel(&io_texKeys[texNo], &io_shapeKeys[shapeNo], file, gtx, i_gtxFiles[gtxNo + 1]);
                texNo += GFDGetTextureCount(i_gtxFiles[gtxNo]);
                gtxNo++;
                shapeNo += GXHD_getMeshNum(i_gtxFiles[gtxNo]);
                gtxNo++;
            } else if (*(u32*)file == 'FONT') {
                JKRGtxSetFont(&io_texKeys[texNo], file, gtx);
                texNo += GFDGetTextureCount(i_gtxFiles[gtxNo]);
                gtxNo++;
            } else {
                JKRGtxSetTexture(&io_texKeys[texNo], (ResTIMG*)file, gtx);
                texNo += GFDGetTextureCount(i_gtxFiles[gtxNo]);
                gtxNo++;
            }
        }
    }
}
