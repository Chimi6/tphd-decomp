#ifndef M_DO_M_DO_HD_FS_H
#define M_DO_M_DO_HD_FS_H

#include <types.h>

// HD: the part of the Wii U's file system library that the game's own code calls.

struct FSClient {
    u8 data[0x1700];
};

struct FSCmdBlock {
    u8 data[0xA80];
};

struct FSStat {
    /* 0x00 */ u32 mFlags;
    /* 0x04 */ u32 field_0x4[3];
    /* 0x10 */ u32 mSize;
    /* 0x14 */ u8 field_0x14[0x50];
};

#define FS_ERROR_FLAG_NONE 0
#define FS_ERROR_FLAG_ALL -1

extern "C" {
extern void* (*MEMAllocFromDefaultHeapEx)(u32 size, s32 align);
extern void (*MEMFreeToDefaultHeap)(void* ptr);

s32 FSAddClient(FSClient* client, u32 errorFlags);
s32 FSDelClient(FSClient* client, u32 errorFlags);
void FSInitCmdBlock(FSCmdBlock* block);
s32 FSOpenFile(FSClient* client, FSCmdBlock* block, const char* path, const char* mode, s32* handle,
               u32 errorFlags);
s32 FSGetStatFile(FSClient* client, FSCmdBlock* block, s32 handle, FSStat* stat, u32 errorFlags);
s32 FSReadFile(FSClient* client, FSCmdBlock* block, void* buffer, u32 size, u32 count, s32 handle, u32 flags,
               u32 errorFlags);
s32 FSWriteFile(FSClient* client, FSCmdBlock* block, const void* buffer, u32 size, u32 count, s32 handle, u32 flags,
                u32 errorFlags);
s32 FSCloseFile(FSClient* client, FSCmdBlock* block, s32 handle, u32 errorFlags);
}

#endif /* M_DO_M_DO_HD_FS_H */
