#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/JKernel/JKRGtx.h"
#include "JSystem/J3DGraphLoader/J3DModelLoader.h"
#include "JSystem/J3DGraphLoader/J3DShapeFactory.h"
#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "JSystem/JUtility/JUTFont.h"
#include "JSystem/JUtility/JUTTexture.h"
#include "m_Do/m_Do_hd_system.h"
#include <gx.h>
#include <revolution/dvd.h>
#include <cstdio>
#include <cstring>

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
const char* DVDHD_getEntryName(u32 i_entry);
const void* GXHD_findInPack(const void* i_pack, const char* i_name);
extern void* (*MEMAllocFromDefaultHeapEx)(u32 size, s32 align);
extern void (*MEMFreeToDefaultHeap)(void* ptr);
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

// The packs with the textures (.gtx) and shapes (.gmx) of the archive that is being mounted: its own one, then
// one for each archive inside of it. How long the original's table is, is not known.
static int l_packEntry[64];

// "/tex/Object/x.pack" with ".pack" replaced by "/root/directory/file.gtx"; the shapes are in "/geo/", as .gmx
static void makeGtxPath(char* o_path, const char* i_arcPath, const char* i_root, const char* i_dir,
                        const char* i_name, bool i_isTexture) {
    strcpy(o_path, i_isTexture ? "/tex/" : "/geo/");
    strcpy(o_path + 5, i_arcPath + 5);
    char* end = strrchr(o_path, '.');
    if (end == NULL) {
        end = o_path + strlen(o_path);
    }
    if (i_dir != NULL) {
        sprintf(end, "/%s/%s/%s.%s", i_root, i_dir, i_name, i_isTexture ? "gtx" : "gmx");
    } else {
        sprintf(end, "/%s/%s.%s", i_root, i_name, i_isTexture ? "gtx" : "gmx");
    }
}

// an archive that lies in another one that is in the memory
static SArcDataInfo* getInnerArchive(SArcDataInfo* i_info, u32 i_index) {
    SArcHeader* header = (SArcHeader*)((u8*)i_info - sizeof(SArcHeader));
    JKRArchive::SDIFileEntry* files = (JKRArchive::SDIFileEntry*)((u8*)i_info + i_info->file_entry_offset);
    u8* data = (u8*)header + header->header_length + header->file_data_offset;
    SArcHeader* inner = (SArcHeader*)(data + files[i_index].data_offset);
    return (SArcDataInfo*)((u8*)inner + inner->header_length);
}

// counts what a file has, and keeps the number of its first texture and its first shape
static void countGtx(u16* o_entry, const void* i_file, u32* io_textureNum, u32* io_shapeNum) {
    if (o_entry == NULL || i_file == NULL) {
        return;
    }

    mDoHdThreadBusy_c busy;
    if (mDoHdThreadListener_c::sIsPause) {
        mDoHdThreadListener_c::wait();
    }
    if (mDoHdThreadListener_c::sIsExit) {
        return;
    }

    if (*(u32*)i_file == 'Gfx2') {
        u32 num = GFDGetTextureCount(i_file);
        if (o_entry[1] == 0xFFFF) {
            o_entry[1] = *io_textureNum;
        }
        *io_textureNum += num;
    } else {
        u32 num = GXHD_getMeshNum(i_file);
        if (o_entry[2] == 0xFFFF) {
            o_entry[2] = *io_shapeNum;
        }
        *io_shapeNum += num;
    }
}

// how many files beside the archive replace a part of this one: a model has textures and shapes
static int getGtxNum(const char* i_ext) {
    if (stricmp(i_ext, ".bmd") == 0 || stricmp(i_ext, ".bdl") == 0) {
        return 2;
    }
    if (stricmp(i_ext, ".bti") == 0 || stricmp(i_ext, ".bfn") == 0) {
        return 1;
    }
    return 0;
}

void JKRArchive::mountGtx() {
    if (mArcInfoBlock == NULL || mGtxPacks != NULL) {
        return;
    }
    const char* arcPath = DVDHD_getEntryName(mEntryNum);
    if (arcPath == NULL || strncmp(arcPath, "/res/", 5) != 0) {
        return;
    }

    char path[0x200];
    strcpy(path, arcPath);
    *strrchr(path, '.') = 0;
    strcat(path, ".pack");
    l_packEntry[0] = DVDConvertPathToEntrynum(path);
    mGtxPackNum = 1;

    mGtxTable = (u16(*)[3])JKRHeap::alloc(mArcInfoBlock->num_file_entries * sizeof(*mGtxTable), 0, mHeap);
    for (u32 i = 0; i < mArcInfoBlock->num_file_entries; i++) {
        mGtxTable[i][0] = 0xFFFF;
        mGtxTable[i][1] = 0xFFFF;
        mGtxTable[i][2] = 0xFFFF;
    }

    for (u32 i = 0; i < mArcInfoBlock->num_nodes; i++) {
        for (u32 j = mNodes[i].first_file_index; j < mNodes[i].first_file_index + mNodes[i].num_entries; j++) {
            const char* name = mStringTable + (mFiles[j].type_flags_and_name_offset & 0xFFFFFF);
            const char* ext = strrchr(name, '.');
            if (ext == NULL) {
                continue;
            }

            int num = getGtxNum(ext);
            if (num != 0) {
                mGtxTable[j][0] = mGtxFileNum;
                mGtxFileNum += num;
            } else if (stricmp(ext, ".arc") == 0 && mMountMode == MOUNT_MEM) {
                SArcDataInfo* info = getInnerArchive(mArcInfoBlock, j);
                strcpy(path, "/res/Object/");
                strcpy(path + 12, name);
                strcpy(path + 12 + (ext - name), ".pack");
                l_packEntry[mGtxPackNum++] = DVDConvertPathToEntrynum(path);

                u32 first = mGtxFileNum;
                SDIDirEntry* node = (SDIDirEntry*)((u8*)info + info->node_offset);
                SDIFileEntry* files = (SDIFileEntry*)((u8*)info + info->file_entry_offset);
                const char* strings = (const char*)info + info->string_table_offset;
                for (u32 k = 0; k < info->num_nodes; k++, node++) {
                    for (u32 l = node->first_file_index; l < node->first_file_index + node->num_entries; l++) {
                        const char* innerExt = strrchr(strings + (files[l].type_flags_and_name_offset & 0xFFFFFF), '.');
                        if (innerExt != NULL) {
                            mGtxFileNum += getGtxNum(innerExt);
                        }
                    }
                }
                if (first != mGtxFileNum) {
                    mGtxTable[j][0] = first;
                }
            }
        }
    }

    if (mGtxFileNum == 0) {
        JKRHeap::free(mGtxTable, mHeap);
        mGtxTable = NULL;
        mGtxPackNum = 0;
        return;
    }

    mGtxFiles = (void**)JKRHeap::alloc(mGtxFileNum * sizeof(void*), 0, mHeap);
    mGtxPacks = (void**)JKRHeap::alloc(mGtxPackNum * sizeof(void*), 0, mHeap);
    for (u32 i = 0; i < mGtxPackNum; i++) {
        DVDFileInfo file;
        if (DVDFastOpen(l_packEntry[i], &file)) {
            mGtxPacks[i] = MEMAllocFromDefaultHeapEx(file.length, 0x1000);
            if (mGtxPacks[i] != NULL && DVDReadPrio(&file, mGtxPacks[i], file.length, 0, 2) != (s32)file.length) {
                MEMFreeToDefaultHeap(mGtxPacks[i]);
                mGtxPacks[i] = NULL;
            }
            DVDClose(&file);
        } else {
            mGtxPacks[i] = NULL;
        }
    }

    int pack = 0;
    const char* root = mStringTable + mNodes[0].name_offset;
    for (u32 i = 0; i < mArcInfoBlock->num_nodes; i++) {
        const char* dir = i != 0 ? mStringTable + mNodes[i].name_offset : NULL;
        for (u32 j = mNodes[i].first_file_index; j < mNodes[i].first_file_index + mNodes[i].num_entries; j++) {
            const char* name = mStringTable + (mFiles[j].type_flags_and_name_offset & 0xFFFFFF);
            const char* ext = strrchr(name, '.');
            if (ext == NULL) {
                continue;
            }

            int num = getGtxNum(ext);
            if (num != 0) {
                for (int k = 0; k < num; k++) {
                    makeGtxPath(path, arcPath, root, dir, name, k == 0);
                    void* file = (void*)GXHD_findInPack(mGtxPacks[0], path);
                    mGtxFiles[mGtxTable[j][0] + k] = file;
                    countGtx(mGtxTable[j], file, &field_0x74, &field_0x7c);
                }
            } else if (stricmp(ext, ".arc") == 0 && mMountMode == MOUNT_MEM) {
                SArcDataInfo* info = getInnerArchive(mArcInfoBlock, j);
                char innerPath[0x200];
                strcpy(innerPath, "/res/Object/");
                strcpy(innerPath + 12, name);
                pack++;

                u32 no = mGtxTable[j][0];
                SDIDirEntry* nodes = (SDIDirEntry*)((u8*)info + info->node_offset);
                SDIFileEntry* files = (SDIFileEntry*)((u8*)info + info->file_entry_offset);
                const char* strings = (const char*)info + info->string_table_offset;
                const char* innerRoot = strings + nodes[0].name_offset;
                for (u32 k = 0; k < info->num_nodes; k++) {
                    const char* innerDir = k != 0 ? strings + nodes[k].name_offset : NULL;
                    for (u32 l = nodes[k].first_file_index; l < nodes[k].first_file_index + nodes[k].num_entries; l++) {
                        const char* innerName = strings + (files[l].type_flags_and_name_offset & 0xFFFFFF);
                        const char* innerExt = strrchr(innerName, '.');
                        if (innerExt == NULL) {
                            continue;
                        }
                        int innerNum = getGtxNum(innerExt);
                        for (int m = 0; m < innerNum; m++) {
                            makeGtxPath(path, innerPath, innerRoot, innerDir, innerName, m == 0);
                            void* file = (void*)GXHD_findInPack(mGtxPacks[pack], path);
                            mGtxFiles[no++] = file;
                            countGtx(mGtxTable[j], file, &field_0x74, &field_0x7c);
                        }
                    }
                }
            }
        }
    }

    if (field_0x74 != 0) {
        field_0x70 = (void**)JKRHeap::alloc(field_0x74 * sizeof(void*), 0, mHeap);
        for (u32 i = 0; i < field_0x74; i++) {
            field_0x70[i] = NULL;
        }
    }
    if (field_0x7c != 0) {
        field_0x78 = (void**)JKRHeap::alloc(field_0x7c * sizeof(void*), 0, mHeap);
        for (u32 i = 0; i < field_0x7c; i++) {
            field_0x78[i] = NULL;
        }
    }
}
