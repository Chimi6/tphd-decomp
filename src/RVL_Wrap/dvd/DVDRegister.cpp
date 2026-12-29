/*
 * HD: the register of all files on the disc. The console's file system is slow at opening files, so lists that were
 * made before say which files there are, how long they are, which are compressed (zlib) and which stay in memory.
 * The names of the functions are the original's where it prints them, the others are ours.
 */
#include <RVL_Wrap/GXHDSystem.h>
#include "m_Do/m_Do_hd_fs.h"
#include <cstring>
#include <cstdlib>

enum { ENTRY_NUM = 0x4000, ENTRY_MAX = 0x2000 };
/* what is counted: calls and milliseconds of each kind */
enum {
    STAT_CONVERT = 0,
    STAT_CONVERT_TIME = 1,
    STAT_UNLISTED = 2,
    STAT_UNLISTED_TIME = 3,
    STAT_OPEN = 4,
    STAT_OPEN_TIME = 5,
    STAT_READ = 6,
    STAT_READ_TIME = 7,
    STAT_INFLATED = 8,
    STAT_NUM = 9
};
enum { CACHE_NONE = 0, CACHE_PLAIN = 1, CACHE_PACKED = 2 };
/* files that can be read ahead at the same time */
enum { PRELOAD_NUM = 10 };
/* what FSOpenFile gives back instead of stopping the program: no such file, no access */
enum { OPEN_ERROR_FLAGS = 0x48 };
/* the lists of compressed files have this many letters in front of each path */
enum { PACKED_PREFIX_LENGTH = 10 };

struct DVDHD_Entry {
    /* 0x00 */ char* path;
    /* 0x04 */ s32 size;
    /* 0x08 */ u8 isCompressed;
    /* 0x0C */ s32 packedSize;
    /* 0x10 */ void* cache;
    /* 0x14 */ u8 isLoaded;
    /* 0x15 */ u8 cacheType;
};

/* DVDFileInfo is smaller than on the Wii */
struct DVDHD_FileInfo {
    /* 0x00 */ u32 field_0x00[6];
    /* 0x18 */ u32 length;
    /* 0x1C */ u32 field_0x1c[3];
};

/* from zlib */
struct DVDHD_InflateStream {
    /* 0x00 */ void* nextIn;
    /* 0x04 */ s32 availIn;
    /* 0x08 */ u32 totalIn;
    /* 0x0C */ void* nextOut;
    /* 0x10 */ s32 availOut;
    /* 0x14 */ u32 totalOut;
    /* 0x18 */ u32 field_0x18[8];
};

/* one of the three buffers that a compressed file is read into, while another one is unpacked */
struct DVDHD_AsyncBuffer {
    enum { STATE_FREE = 0, STATE_READING = 1, STATE_READ = 2, STATE_OPENING = 3, SIZE = 0x80000, NUM = 3 };

    /* 0x000 */ u8 state;
    /* 0x004 */ s32 fileHandle;
    /* 0x008 */ void* buffer;
    /* 0x00C */ u32 position;
    /* 0x010 */ u8 cmdBlock[0xA80];
    /* 0xA90 */ s32 size;
    /* 0xA94 */ s32 entryNum;  // only for files that are read ahead
};

typedef void (*DVDHD_AsyncCallback)(FSClient* client, FSCmdBlock* block, s32 status, void* param);

struct DVDHD_AsyncData {
    /* 0x00 */ DVDHD_AsyncCallback callback;
    /* 0x04 */ void* param;
    /* 0x08 */ OSMessageQueue* queue;
};

struct DVDHD_AsyncResult {
    /* 0x00 */ void* callback;
    /* 0x04 */ DVDHD_AsyncBuffer* buffer;
    /* 0x08 */ u32 field_0x8[7];
    /* 0x24 */ s32 status;
};

struct DVDHD_DirEntry {
    /* 0x00 */ FSStat stat;
    /* 0x64 */ char name[0x100];
};

extern "C" {
char* strdup(const char*);
int inflateInit2_(DVDHD_InflateStream*, int windowBits, const char* version, int size);
int inflate(DVDHD_InflateStream*, int flush);
int inflateEnd(DVDHD_InflateStream*);

extern OSMutex DVDHD_mutex;
extern DVDHD_Entry DVDHD_entries[ENTRY_NUM];
extern u32 DVDHD_entryNum;
extern char DVDHD_path[];
/* the files that are open, for messages about ones that were not closed */
extern s32 DVDHD_openNum;
extern u32 DVDHD_openEntries[];

extern FSClient* DVDHD_client;
extern FSCmdBlock* DVDHD_cmdBlock;
/* whether files that no list names are looked for on the disc */
extern u8 DVDHD_searchDisc;
extern s32 DVDHD_stats[STAT_NUM];
extern DVDHD_AsyncBuffer DVDHD_preloads[PRELOAD_NUM];
/* the lists of all files, of the compressed ones and of those that stay in memory */
extern const char* DVDHD_sizeListName;
extern const char* DVDHD_packedListName;
extern const char* DVDHD_cachedListName;
/* the end of a compressed file's name */
extern const char* DVDHD_packedSuffix;

struct DVDHD_StateChange {
    /* 0x00 */ void (*callback)(FSClient* client, s32 state);
    /* 0x04 */ void* param;
    /* 0x08 */ OSMessageQueue* queue;
};

void FSInit();
s32 FSGetLastError(FSClient* client);
void FSSetStateChangeNotification(FSClient* client, DVDHD_StateChange* params);
s32 FSSetCmdPriority(FSCmdBlock* block, u8 priority);
s32 FSOpenFileAsync(FSClient* client, FSCmdBlock* block, const char* path, const char* mode, s32* handle,
                    u32 errorFlags, DVDHD_AsyncData* async);
s32 FSCloseFileAsync(FSClient* client, FSCmdBlock* block, s32 handle, u32 errorFlags, DVDHD_AsyncData* async);

s32 FSGetStat(FSClient* client, FSCmdBlock* block, const char* path, FSStat* stat, u32 errorFlags);
s32 FSOpenDir(FSClient* client, FSCmdBlock* block, const char* path, s32* handle, u32 errorFlags);
s32 FSReadDir(FSClient* client, FSCmdBlock* block, s32 handle, DVDHD_DirEntry* entry, u32 errorFlags);
s32 FSCloseDir(FSClient* client, FSCmdBlock* block, s32 handle, u32 errorFlags);
s32 FSReadFileWithPos(FSClient* client, FSCmdBlock* block, void* buffer, u32 size, u32 count, u32 position,
                      s32 handle, u32 flags, u32 errorFlags);
s32 FSReadFileWithPosAsync(FSClient* client, FSCmdBlock* block, void* buffer, u32 size, u32 count, u32 position,
                           s32 handle, u32 flags, u32 errorFlags, DVDHD_AsyncData* async);
DVDHD_AsyncResult* FSGetAsyncResult(OSMessage* message);
extern void* (*MEMAllocFromDefaultHeap)(u32 size);

void TrackFileOpen(u32 i_entry) {
    DVDHD_openEntries[DVDHD_openNum++] = i_entry;
}

DVDHD_Entry* DVDHD_getEntry(u32 i_entry) {
    DVDHD_Entry* entry = NULL;
    OSLockMutex(&DVDHD_mutex);
    if (i_entry < ENTRY_NUM) {
        entry = &DVDHD_entries[i_entry];
    }
    OSUnlockMutex(&DVDHD_mutex);
    return entry;
}

/* the path without "/vol/content" */
const char* DVDHD_getEntryName(u32 i_entry) {
    DVDHD_Entry* entry = DVDHD_getEntry(i_entry);
    return entry != NULL ? entry->path + 12 : NULL;
}

void TrackFileClose(u32 i_entry) {
    for (s32 i = 0; i < DVDHD_openNum; i++) {
        if (DVDHD_openEntries[i] == i_entry) {
            DVDHD_openEntries[i] = DVDHD_openEntries[--DVDHD_openNum];
            return;
        }
    }
    OSReport("TrackFileClose(): Mismatched file close: %d %s\n", i_entry, DVDHD_getEntryName(i_entry));
}

/* the console's path of a file on the disc */
char* DVDHD_makePath(const char* i_path) {
    strcpy(DVDHD_path, "/vol/content");
    if (i_path[0] != '/' && i_path[0] != '\\') {
        strcat(DVDHD_path, "/");
    }
    strcat(DVDHD_path, i_path);
    for (u32 i = 0; DVDHD_path[i] != '\0'; i++) {
        if (DVDHD_path[i] == '\\') {
            DVDHD_path[i] = '/';
        }
    }
    return DVDHD_path;
}

/* the place of a path in the table, or the free one where it belongs; large and small letters are the same */
u32 DVDHD_findEntry(const char* i_path) {
    u32 hash = 0;
    for (const char* c = i_path; *c != '\0'; c++) {
        u32 letter = (u8)*c;
        if (letter >= 'A' && letter <= 'Z') {
            letter += 'a' - 'A';
        }
        hash = hash * 101 + letter;
    }
    u32 no = hash & (ENTRY_NUM - 1);
    while (DVDHD_entries[no].path != NULL && stricmp(DVDHD_entries[no].path, i_path) != 0) {
        no = (no + 1) & (ENTRY_NUM - 1);
    }
    return no;
}

void DVDHD_addStat(s32 i_no, s32 i_value) {
    if (i_no < STAT_NUM) {
        __atomic_fetch_add(&DVDHD_stats[i_no], i_value, __ATOMIC_RELAXED);
    }
}

static inline void addTime(u32 i_no, OSTick i_start) {
    s64 ticks = (s32)(OSGetTick() - i_start);
    DVDHD_addStat(i_no, (u64)(ticks * 1000) / OS_TIMER_CLOCK);
}

s32 DVDConvertPathToEntrynum(const char* i_path) {
    OSTick start = OSGetTick();
    OSLockMutex(&DVDHD_mutex);
    DVDHD_addStat(STAT_CONVERT, 1);
    char* path = DVDHD_makePath(i_path);
    s32 no = DVDHD_findEntry(path);
    if (DVDHD_entries[no].path != NULL && stricmp(DVDHD_entries[no].path, path) == 0) {
        OSUnlockMutex(&DVDHD_mutex);
        addTime(STAT_CONVERT_TIME, start);
        return no;
    }

    OSTick unlistedStart = OSGetTick();
    DVDHD_addStat(STAT_UNLISTED, 1);
    if (!DVDHD_searchDisc) {
        OSReport("dvd.cpp : %s not found in register\n", path);
        OSUnlockMutex(&DVDHD_mutex);
        addTime(STAT_UNLISTED_TIME, unlistedStart);
        addTime(STAT_CONVERT_TIME, start);
        return -1;
    }

    FSStat stat;
    if (FSGetStat(DVDHD_client, DVDHD_cmdBlock, path, &stat, FS_ERROR_FLAG_ALL) == 0 && DVDHD_entryNum < ENTRY_MAX) {
        DVDHD_entryNum++;
        no = DVDHD_findEntry(path);
        DVDHD_entries[no].path = strdup(path);
        DVDHD_entries[no].size = stat.mSize;
        OSUnlockMutex(&DVDHD_mutex);
        addTime(STAT_UNLISTED_TIME, unlistedStart);
        addTime(STAT_CONVERT_TIME, start);
        return no;
    }

    OSUnlockMutex(&DVDHD_mutex);
    addTime(STAT_UNLISTED_TIME, unlistedStart);
    addTime(STAT_CONVERT_TIME, start);
    return -1;
}

/* a file that is in memory: copied, or unpacked if it is still compressed there */
s32 DVDReadPrioCachedData(DVDHD_Entry* i_entry, void* o_data, s32 i_length, s32 i_offset) {
    s32 result = 0;
    if (i_entry->cacheType == CACHE_PLAIN) {
        OSGetTick();
        memcpy(o_data, (u8*)i_entry->cache + i_offset, i_length);
        DCFlushRange(o_data, i_entry->size);
        return i_length;
    }
    if (i_entry->cacheType == CACHE_PACKED) {
        OSGetTick();
        if (i_offset > 0) {
            OSReport("File: %s is compressed and being read with an offset\n", i_entry->path);
            OSPanic(__FILE__, __LINE__, "DVDReadPrioCachedData - offset not supported\n");
        }
        DVDHD_InflateStream stream;
        memset(&stream, 0, sizeof(stream));
        /* 15 bits, a header of zlib or gzip */
        if (inflateInit2_(&stream, 15 + 32, "1.2.5", sizeof(stream)) != 0) {
            return -1;
        }
        stream.availIn = i_entry->packedSize;
        stream.nextIn = i_entry->cache;
        stream.availOut = i_length;
        stream.nextOut = o_data;
        do {
            u32 error = inflate(&stream, 0);
            /* a dictionary is needed, or the data is broken */
            if (error == 2 || (error >= (u32)-4 && error <= (u32)-3)) {
                inflateEnd(&stream);
                return -1;
            }
        } while (stream.availIn != 0);
        DCFlushRange(o_data, stream.totalOut);
        DVDHD_addStat(STAT_INFLATED, i_entry->packedSize);
        inflateEnd(&stream);
        result = i_length;
    }
    return result;
}

s32 DVDReadPrio(DVDFileInfo* i_info, void* o_data, s32 i_length, s32 i_offset, s32 i_prio) {
    OSTick start = OSGetTick();
    DVDHD_addStat(STAT_READ, 1);
    s32 length = i_length;
    if ((s32)(i_info->length - i_offset) < length) {
        length = i_info->length - i_offset;
    }

    DVDHD_Entry* entry = DVDHD_getEntry(i_info->entryNum);
    if (entry->isLoaded) {
        s32 result = DVDReadPrioCachedData(entry, o_data, length, i_offset);
        addTime(STAT_READ_TIME, start);
        return result;
    }

    OSTick readStart = OSGetTick();
    s32 done = 0;
    if (i_info->isAsync) {
        if (i_offset > 0) {
            OSReport("File: %s is compressed and being accessed with an offset\n", entry->path);
            OSPanic(__FILE__, __LINE__, "DVDReadPrioCachedData - offset not supported\n");
        }

        DVDHD_InflateStream stream;
        memset(&stream, 0, sizeof(stream));
        if (inflateInit2_(&stream, 15 + 32, "1.2.5", sizeof(stream)) != 0) {
            return -1;
        }

        OSMessageQueue queue;
        OSMessage messages[DVDHD_AsyncBuffer::NUM];
        OSInitMessageQueue(&queue, messages, DVDHD_AsyncBuffer::NUM);

        DVDHD_AsyncBuffer* buffers = (DVDHD_AsyncBuffer*)i_info->asyncBuffers;
        u32 readPos = 0;
        u32 unpackPos = 0;
        s32 wait = FALSE;
        while (done < length) {
            for (int i = 0; i < DVDHD_AsyncBuffer::NUM; i++) {
                DVDHD_AsyncBuffer* buffer = &buffers[i];
                if (buffer->state == DVDHD_AsyncBuffer::STATE_FREE && readPos < (u32)entry->packedSize) {
                    DVDHD_AsyncData async;
                    async.callback = NULL;
                    async.param = buffer;
                    async.queue = &queue;
                    buffer->position = readPos;
                    buffer->state = DVDHD_AsyncBuffer::STATE_READING;
                    s32 size = entry->packedSize - readPos;
                    if (size > DVDHD_AsyncBuffer::SIZE) {
                        size = DVDHD_AsyncBuffer::SIZE;
                    }
                    buffer->size =
                        FSReadFileWithPosAsync(DVDHD_client, (FSCmdBlock*)buffer->cmdBlock, buffer->buffer, 1, size,
                                               readPos, buffer->fileHandle, 0, FS_ERROR_FLAG_ALL, &async);
                    if (buffer->size < 0) {
                        return -1;
                    }
                    readPos += size;
                }
            }

            OSMessage message;
            if (OSReceiveMessage(&queue, &message, wait)) {
                DVDHD_AsyncResult* result = FSGetAsyncResult(&message);
                result->buffer->state = DVDHD_AsyncBuffer::STATE_READ;
                result->buffer->size = result->status;
                if (result->status < 0) {
                    return -1;
                }
            }

            wait = TRUE;
            for (int i = 0; i < DVDHD_AsyncBuffer::NUM; i++) {
                DVDHD_AsyncBuffer* buffer = &buffers[i];
                if (buffer->state != DVDHD_AsyncBuffer::STATE_READ) {
                    continue;
                }
                wait = FALSE;
                if (buffer->position == unpackPos) {
                    unpackPos += buffer->size;
                    stream.nextIn = buffer->buffer;
                    stream.availIn = buffer->size;
                    if (buffer->size != 0) {
                        stream.nextOut = (u8*)o_data + done;
                        stream.availOut = length - done;
                        do {
                            u32 error = inflate(&stream, 0);
                            if (error == 2 || (error >= (u32)-4 && error <= (u32)-3)) {
                                inflateEnd(&stream);
                                return -1;
                            }
                        } while (stream.availIn != 0);
                        DCFlushRange((u8*)o_data + done, stream.totalOut - done);
                        done = stream.totalOut;
                        buffer->state = DVDHD_AsyncBuffer::STATE_FREE;
                    }
                    break;
                }
            }
            DVDHD_addStat(STAT_INFLATED, unpackPos);
        }

        inflateEnd(&stream);
        addTime(STAT_READ_TIME, start);
    } else {
        while (done < length) {
            s32 size = length - done;
            if (size > DVDHD_AsyncBuffer::SIZE) {
                size = DVDHD_AsyncBuffer::SIZE;
            }
            s32 result = FSReadFileWithPos(DVDHD_client, (FSCmdBlock*)i_info->cmdBlock, i_info->buffer, 1, size,
                                           i_offset + done, i_info->fileHandle, 0, FS_ERROR_FLAG_ALL);
            if (result < 0) {
                addTime(STAT_READ_TIME, readStart);
                return -1;
            }
            memcpy((u8*)o_data + done, i_info->buffer, result);
            DCFlushRange((u8*)o_data + done, result);
            DVDHD_addStat(STAT_INFLATED, result);
            done += result;
        }
        addTime(STAT_READ_TIME, start);
    }
    return done;
}

BOOL DVDClose(DVDFileInfo* i_info) {
    if (i_info == NULL) {
        return FALSE;
    }
    if (i_info->isAsync) {
        DVDHD_AsyncBuffer* buffers = (DVDHD_AsyncBuffer*)i_info->asyncBuffers;
        for (int i = 0; i < DVDHD_AsyncBuffer::NUM; i++) {
            FSCloseFile(DVDHD_client, (FSCmdBlock*)buffers[i].cmdBlock, buffers[i].fileHandle, FS_ERROR_FLAG_NONE);
            MEMFreeToDefaultHeap(buffers[i].buffer);
        }
        MEMFreeToDefaultHeap(i_info->asyncBuffers);
        i_info->asyncBuffers = NULL;
        return TRUE;
    }
    if (i_info->fileHandle == -1) {
        return FALSE;
    }
    TrackFileClose(i_info->startAddr);
    FSCloseFile(DVDHD_client, (FSCmdBlock*)i_info->cmdBlock, i_info->fileHandle, FS_ERROR_FLAG_NONE);
    i_info->fileHandle = -1;
    MEMFreeToDefaultHeap(i_info->buffer);
    i_info->buffer = NULL;
    MEMFreeToDefaultHeap(i_info->cmdBlock);
    i_info->cmdBlock = NULL;
    return TRUE;
}

/* a file that stays in memory is read here when it is opened for the first time */
static inline void loadCache(s32 i_entryNum) {
    DVDHD_Entry* entry = &DVDHD_entries[i_entryNum];
    if (entry->isLoaded) {
        return;
    }
    DVDFileInfo info;
    if (entry->cacheType == CACHE_PLAIN) {
        entry->cacheType = CACHE_NONE;
        if (DVDFastOpen(i_entryNum, &info)) {
            DVDReadPrio(&info, entry->cache, info.length, 0, 2);
            entry->isLoaded = true;
        }
        DVDClose(&info);
        entry->cacheType = CACHE_PLAIN;
    } else if (entry->cacheType == CACHE_PACKED) {
        entry->cacheType = CACHE_NONE;
        char path[0x100];
        strcpy(path, entry->path);
        strcat(path, DVDHD_packedSuffix);
        if (DVDFastOpen(DVDHD_findEntry(path), &info)) {
            DVDReadPrio(&info, entry->cache, info.length, 0, 2);
            entry->isLoaded = true;
        }
        DVDClose(&info);
        entry->cacheType = CACHE_PACKED;
    }
}

BOOL DVDFastOpen(s32 i_entryNum, DVDFileInfo* o_info) {
    loadCache(i_entryNum);

    OSTick start = OSGetTick();
    DVDHD_Entry* entry = DVDHD_getEntry(i_entryNum);
    DVDHD_addStat(STAT_OPEN, 1);
    memset(o_info, 0, sizeof(DVDFileInfo));
    o_info->fileHandle = -1;
    if (entry != NULL) {
        char path[0x100];
        if (entry->isCompressed) {
            strcpy(path, entry->path);
            strcat(path, DVDHD_packedSuffix);
            DVDHD_AsyncBuffer* buffers = (DVDHD_AsyncBuffer*)MEMAllocFromDefaultHeapEx(
                sizeof(DVDHD_AsyncBuffer) * DVDHD_AsyncBuffer::NUM, 0x40);
            for (int i = 0; i < DVDHD_AsyncBuffer::NUM; i++) {
                DVDHD_AsyncBuffer* buffer = &buffers[i];
                buffer->state = DVDHD_AsyncBuffer::STATE_FREE;
                buffer->size = 0;
                buffer->position = 0;
                buffer->buffer = MEMAllocFromDefaultHeapEx(DVDHD_AsyncBuffer::SIZE, 0x40);
                FSInitCmdBlock((FSCmdBlock*)buffer->cmdBlock);
                if (FSOpenFile(DVDHD_client, (FSCmdBlock*)buffer->cmdBlock, path, "r", &buffer->fileHandle,
                               OPEN_ERROR_FLAGS) != 0) {
                    /* also frees the ones that were not set yet */
                    for (int j = 0; j < DVDHD_AsyncBuffer::NUM; j++) {
                        MEMFreeToDefaultHeap(buffers[j].buffer);
                    }
                    MEMFreeToDefaultHeap(buffers);
                    return FALSE;
                }
            }
            o_info->startAddr = i_entryNum;
            o_info->entryNum = i_entryNum;
            o_info->length = entry->size;
            o_info->isAsync = TRUE;
            o_info->asyncBuffers = buffers;
            o_info->buffer = NULL;
            o_info->cmdBlock = NULL;
            addTime(STAT_OPEN_TIME, start);
            return TRUE;
        }

        o_info->cmdBlock = MEMAllocFromDefaultHeap(sizeof(FSCmdBlock));
        if (o_info->cmdBlock != NULL) {
            FSInitCmdBlock((FSCmdBlock*)o_info->cmdBlock);
            o_info->buffer = MEMAllocFromDefaultHeapEx(DVDHD_AsyncBuffer::SIZE, 0x40);
            if (o_info->buffer != NULL) {
                strcpy(path, entry->path);
                o_info->entryNum = i_entryNum;
                if (entry->isCompressed) {
                    o_info->isAsync = TRUE;
                    strcat(path, DVDHD_packedSuffix);
                }
                if (FSOpenFile(DVDHD_client, (FSCmdBlock*)o_info->cmdBlock, path, "r", &o_info->fileHandle,
                               OPEN_ERROR_FLAGS) == 0) {
                    TrackFileOpen(i_entryNum);
                    o_info->startAddr = i_entryNum;
                    o_info->length = entry->size;
                    addTime(STAT_OPEN_TIME, start);
                    return TRUE;
                }
                MEMFreeToDefaultHeap(o_info->buffer);
                o_info->buffer = NULL;
            }
            MEMFreeToDefaultHeap(o_info->cmdBlock);
            o_info->cmdBlock = NULL;
        }
    }
    addTime(STAT_OPEN_TIME, start);
    return FALSE;
}

BOOL DVDOpen(const char* i_path, DVDFileInfo* o_info) {
    return DVDFastOpen(DVDConvertPathToEntrynum(i_path), o_info);
}

/* HD: reads at once and calls the function at the end */
BOOL DVDReadAsyncPrio(DVDFileInfo* i_info, void* o_data, s32 i_length, s32 i_offset, DVDCallback i_callback,
                      s32 i_prio) {
    s32 result = DVDReadPrio(i_info, o_data, i_length, i_offset, i_prio);
    if (i_callback != NULL) {
        i_callback(result, i_info);
    }
    return TRUE;
}

BOOL DVDOpenDir(const char* i_path, DVDDir* dir) {
    OSLockMutex(&DVDHD_mutex);
    char* path = DVDHD_makePath(i_path);
    dir->dirHandle = -1;
    dir->cmdBlock = (FSCmdBlock*)MEMAllocFromDefaultHeap(0xA80);
    if (dir->cmdBlock != NULL) {
        FSInitCmdBlock(dir->cmdBlock);
        if (FSOpenDir(DVDHD_client, dir->cmdBlock, path, &dir->dirHandle, FS_ERROR_FLAG_ALL) == 0) {
            OSUnlockMutex(&DVDHD_mutex);
            return TRUE;
        }
        MEMFreeToDefaultHeap(dir->cmdBlock);
        dir->cmdBlock = NULL;
    }
    OSUnlockMutex(&DVDHD_mutex);
    return FALSE;
}

BOOL DVDReadDir(DVDDir* dir, DVDDirEntry* o_entry) {
    if (dir != NULL && dir->cmdBlock != NULL && dir->dirHandle != -1 && o_entry != NULL) {
        DVDHD_DirEntry entry;
        if (FSReadDir(DVDHD_client, dir->cmdBlock, dir->dirHandle, &entry, FS_ERROR_FLAG_ALL) == 0) {
            /* the name is only good until the next call: it stays on the stack */
            o_entry->name = entry.name;
            o_entry->entryNum = -1;
            o_entry->isDir = entry.stat.mFlags >> 31;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL DVDCloseDir(DVDDir* dir) {
    if (dir != NULL && dir->dirHandle != -1) {
        FSCloseDir(DVDHD_client, dir->cmdBlock, dir->dirHandle, FS_ERROR_FLAG_ALL);
        dir->dirHandle = -1;
        MEMFreeToDefaultHeap(dir->cmdBlock);
        dir->cmdBlock = NULL;
        return TRUE;
    }
    return FALSE;
}

BOOL DVDChangeDir(const char* i_path) {
    return FALSE;
}

s32 DVDGetDriveStatus() {
    return 0;
}

/* a list that is read into memory: texts one after the other, each with a 0 at its end */
static inline char* loadList(DVDHD_FileInfo* o_info) {
    char* list = (char*)MEMAllocFromDefaultHeap(o_info->length);
    DVDReadPrio((DVDFileInfo*)o_info, list, o_info->length, 0, 2);
    return list;
}

/* path and size of every file */
BOOL PrepopulateFileRegisterFromFile(const char* i_listName) {
    OSReport("PrepopulateFileRegisterFromFile %s\n", i_listName);
    OSGetTick();
    DVDHD_FileInfo info;
    BOOL result = DVDOpen(i_listName, (DVDFileInfo*)&info) != FALSE;
    if (result) {
        char* list = loadList(&info);
        u32 pos = 0;
        do {
            const char* name = &list[pos];
            pos += strlen(name) + 1;
            const char* number = &list[pos];
            u32 length = strlen(number);
            s32 size = atoi(number);
            pos += length + 1;
            if (DVDHD_entryNum < ENTRY_MAX) {
                DVDHD_entryNum++;
                char* path = DVDHD_makePath(name);
                DVDHD_Entry* entry = &DVDHD_entries[DVDHD_findEntry(path)];
                char* copy = strdup(path);
                entry->isLoaded = false;
                entry->isCompressed = false;
                entry->cacheType = CACHE_NONE;
                entry->cache = NULL;
                entry->size = size;
                entry->path = copy;
                entry->packedSize = 0;
            }
        } while (pos <= info.length - 1);
        MEMFreeToDefaultHeap(list);
        result = DVDClose((DVDFileInfo*)&info) != FALSE;
    }
    OSGetTick();
    OSGetSystemInfo();
    return result;
}

/* packed size, size, one more text and path of every compressed file */
BOOL RegisterCompressedFileInfo(const char* i_listName) {
    OSReport("RegisterCompressedFileInfo %s\n", i_listName);
    OSGetTick();
    DVDHD_FileInfo info;
    BOOL result = DVDOpen(i_listName, (DVDFileInfo*)&info) != FALSE;
    if (result) {
        char* list = loadList(&info);
        u32 pos = 0;
        do {
            const char* text = &list[pos];
            u32 length = strlen(text);
            s32 packedSize = atoi(text);
            pos += length + 1;
            text = &list[pos];
            length = strlen(text);
            s32 size = atoi(text);
            pos += length + 1;
            /* a text between them is not used */
            pos += strlen(&list[pos]) + 1;
            const char* name = &list[pos];
            pos += strlen(name) + 1;
            char* path = DVDHD_makePath(name + PACKED_PREFIX_LENGTH);
            DVDHD_Entry* entry = &DVDHD_entries[DVDHD_findEntry(path)];
            char* copy = strdup(path);
            entry->cacheType = CACHE_NONE;
            entry->packedSize = packedSize;
            entry->cache = NULL;
            entry->isLoaded = false;
            entry->isCompressed = true;
            entry->path = copy;
            entry->size = size;
        } while (pos <= info.length - 1);
        MEMFreeToDefaultHeap(list);
        result = DVDClose((DVDFileInfo*)&info) != FALSE;
    }
    OSGetTick();
    OSGetSystemInfo();
    return result;
}

/* the files that stay in memory once they were read */
BOOL RegisterFileCacheData(const char* i_listName) {
    OSReport("RegisterFileCacheData %s\n", i_listName);
    DVDHD_FileInfo info;
    BOOL result = DVDOpen(i_listName, (DVDFileInfo*)&info) != FALSE;
    if (result) {
        char* list = loadList(&info);
        u32 pos = 0;
        do {
            const char* name = &list[pos];
            pos += strlen(name) + 1;
            DVDHD_Entry* entry = &DVDHD_entries[DVDHD_findEntry(DVDHD_makePath(name))];
            entry->cacheType = CACHE_PLAIN;
            entry->cache = MEMAllocFromDefaultHeapEx(entry->size, 0x40);
        } while (pos <= info.length - 1);
        MEMFreeToDefaultHeap(list);
        result = DVDClose((DVDFileInfo*)&info) != FALSE;
    }
    return result;
}

static void stateChangeCallback(FSClient* i_client, s32 i_state) {
    s32 error = FSGetLastError(i_client);
    OSReport("dvd.cpp : Volume state of client 0x%08x changed to %d\n", i_client, i_state);
    OSReport("dvd.cpp : Last error: %d\n", error);
}

/* gives up all files that are read ahead */
void DVDHD_clearPreload() {
    for (int i = 0; i < PRELOAD_NUM; i++) {
        DVDHD_AsyncBuffer* preload = &DVDHD_preloads[i];
        if (preload->entryNum >= 0) {
            if (preload->state == DVDHD_AsyncBuffer::STATE_READ) {
                DVDHD_Entry* entry = &DVDHD_entries[preload->entryNum];
                entry->isLoaded = false;
                entry->cache = NULL;
                entry->cacheType = CACHE_NONE;
            }
            preload->entryNum = -1;
            preload->state = DVDHD_AsyncBuffer::STATE_FREE;
            if (preload->buffer != NULL) {
                MEMFreeToDefaultHeap(preload->buffer);
            }
            preload->buffer = NULL;
        }
    }
}

void DVDInit() {
    if (DVDHD_client == NULL) {
        FSInit();
        DVDHD_client = (FSClient*)MEMAllocFromDefaultHeap(sizeof(FSClient));
        FSAddClient(DVDHD_client, FS_ERROR_FLAG_NONE);
        DVDHD_StateChange params;
        params.param = NULL;
        params.queue = NULL;
        params.callback = stateChangeCallback;
        FSSetStateChangeNotification(DVDHD_client, &params);
        OSInitMutex(&DVDHD_mutex);
    }
    if (DVDHD_cmdBlock == NULL) {
        DVDHD_cmdBlock = (FSCmdBlock*)MEMAllocFromDefaultHeap(sizeof(FSCmdBlock));
        FSInitCmdBlock(DVDHD_cmdBlock);
    }

    if (PrepopulateFileRegisterFromFile(DVDHD_sizeListName)) {
        DVDHD_searchDisc = false;
    }
    RegisterCompressedFileInfo(DVDHD_packedListName);
    RegisterFileCacheData(DVDHD_cachedListName);

    memset(DVDHD_preloads, 0, sizeof(DVDHD_preloads));
    for (int i = 0; i < PRELOAD_NUM; i++) {
        DVDHD_preloads[i].entryNum = -1;
        FSInitCmdBlock((FSCmdBlock*)DVDHD_preloads[i].cmdBlock);
        FSSetCmdPriority((FSCmdBlock*)DVDHD_preloads[i].cmdBlock, 17);
    }
    DVDHD_clearPreload();
}

s32 DVDGetEntryLength(u32 i_entry) {
    DVDHD_Entry* entry = DVDHD_getEntry(i_entry);
    return entry != NULL ? entry->size : 0;
}

static inline u32 fromLittleEndian(u32 i_value) {
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    return __builtin_bswap32(i_value);
#else
    return i_value;
#endif
}

/* looks at a file on the disc again: its size may have changed. The size of a compressed file is in its last word */
void GXHD_dvdForget(const char* i_path) {
    OSLockMutex(&DVDHD_mutex);
    char* path = DVDHD_makePath(i_path);
    DVDHD_Entry* entry = &DVDHD_entries[DVDHD_findEntry(path)];
    if (entry->path != NULL && stricmp(entry->path, path) == 0) {
        FSStat stat;
        if (entry->isCompressed) {
            char packedPath[0x100];
            strcpy(packedPath, path);
            strcat(packedPath, DVDHD_packedSuffix);
            if (FSGetStat(DVDHD_client, DVDHD_cmdBlock, packedPath, &stat, FS_ERROR_FLAG_ALL) == 0) {
                entry->packedSize = stat.mSize;
                s32 handle;
                if (FSOpenFile(DVDHD_client, DVDHD_cmdBlock, packedPath, "r", &handle, OPEN_ERROR_FLAGS) == 0) {
                    u32 size[0x10] __attribute__((aligned(0x40)));
                    if (FSReadFileWithPos(DVDHD_client, DVDHD_cmdBlock, size, 4, 1, stat.mSize - 4, handle, 0,
                                          FS_ERROR_FLAG_ALL) == 1) {
                        entry->size = fromLittleEndian(size[0]);
                    }
                    FSCloseFile(DVDHD_client, DVDHD_cmdBlock, handle, FS_ERROR_FLAG_NONE);
                }
            }
        } else if (FSGetStat(DVDHD_client, DVDHD_cmdBlock, path, &stat, FS_ERROR_FLAG_ALL) == 0) {
            entry->size = stat.mSize;
        }
    }
    OSUnlockMutex(&DVDHD_mutex);
}

static void preloadCloseCallback(FSClient* i_client, FSCmdBlock* i_block, s32 i_status, void* i_param) {
    if (i_status != 0) {
        OSReport("File preload DVDPreloadCloseCB error");
    }
}

static inline s32 getDiscSize(DVDHD_AsyncBuffer* i_preload) {
    DVDHD_Entry* entry = &DVDHD_entries[i_preload->entryNum];
    return entry->isCompressed ? entry->packedSize : entry->size;
}

static inline void closePreload(DVDHD_AsyncBuffer* i_preload) {
    DVDHD_AsyncData async;
    async.callback = preloadCloseCallback;
    async.param = NULL;
    async.queue = NULL;
    FSCloseFileAsync(DVDHD_client, (FSCmdBlock*)i_preload->cmdBlock, i_preload->fileHandle, FS_ERROR_FLAG_NONE,
                     &async);
}

static inline void freePreload(DVDHD_AsyncBuffer* i_preload) {
    i_preload->state = DVDHD_AsyncBuffer::STATE_FREE;
    i_preload->entryNum = -1;
    if (i_preload->buffer != NULL) {
        MEMFreeToDefaultHeap(i_preload->buffer);
    }
    i_preload->buffer = NULL;
}

static void preloadReadCallback(FSClient* i_client, FSCmdBlock* i_block, s32 i_status, void* i_param);

/* reads the next piece of a file that is read ahead; false if that cannot be */
static inline bool readPreload(DVDHD_AsyncBuffer* i_preload) {
    s32 size = getDiscSize(i_preload) - i_preload->position;
    if (size > DVDHD_AsyncBuffer::SIZE) {
        size = DVDHD_AsyncBuffer::SIZE;
    }
    DVDHD_AsyncData async;
    async.callback = preloadReadCallback;
    async.param = i_preload;
    async.queue = NULL;
    i_preload->size = FSReadFileWithPosAsync(DVDHD_client, (FSCmdBlock*)i_preload->cmdBlock,
                                             (u8*)i_preload->buffer + i_preload->position, 1, size,
                                             i_preload->position, i_preload->fileHandle, 0, FS_ERROR_FLAG_ALL, &async);
    return i_preload->size >= 0;
}

static void preloadReadCallback(FSClient* i_client, FSCmdBlock* i_block, s32 i_status, void* i_param) {
    DVDHD_AsyncBuffer* preload = (DVDHD_AsyncBuffer*)i_param;
    if (i_status >= 0) {
        preload->position += i_status;
        if ((s32)preload->position >= getDiscSize(preload)) {
            DVDHD_Entry* entry = &DVDHD_entries[preload->entryNum];
            preload->state = DVDHD_AsyncBuffer::STATE_READ;
            entry->cache = preload->buffer;
            entry->cacheType = entry->isCompressed ? CACHE_PACKED : CACHE_PLAIN;
            entry->isLoaded = true;
            closePreload(preload);
            return;
        }
        if (readPreload(preload)) {
            return;
        }
    }
    freePreload(preload);
    closePreload(preload);
}

static void preloadOpenCallback(FSClient* i_client, FSCmdBlock* i_block, s32 i_status, void* i_param) {
    DVDHD_AsyncBuffer* preload = (DVDHD_AsyncBuffer*)i_param;
    if (i_status >= 0) {
        preload->state = DVDHD_AsyncBuffer::STATE_READING;
        preload->position = 0;
        if (readPreload(preload)) {
            return;
        }
    }
    freePreload(preload);
    closePreload(preload);
}

/* starts to read a whole file into memory while the game goes on */
BOOL DVDHD_preload(const char* i_path, BOOL i_clear) {
    s32 no = DVDConvertPathToEntrynum(i_path);
    if (no < 0) {
        return FALSE;
    }
    if (i_clear) {
        DVDHD_clearPreload();
    }
    int i;
    for (i = 0; i < PRELOAD_NUM - 1; i++) {
        if (DVDHD_preloads[i].entryNum < 0) {
            break;
        }
    }
    DVDHD_Entry* entry = &DVDHD_entries[no];
    s32 size = entry->isCompressed ? entry->packedSize : entry->size;
    DVDHD_AsyncBuffer* preload = &DVDHD_preloads[i];
    if (preload->entryNum >= 0 || preload->state != DVDHD_AsyncBuffer::STATE_FREE || entry->cacheType != CACHE_NONE) {
        return FALSE;
    }

    preload->size = 0;
    preload->entryNum = no;
    preload->state = DVDHD_AsyncBuffer::STATE_OPENING;
    preload->buffer = MEMAllocFromDefaultHeapEx(size, 0x40);
    DVDHD_AsyncData async;
    async.queue = NULL;
    async.param = preload;
    async.callback = preloadOpenCallback;
    char path[0x100];
    strcpy(path, entry->path);
    if (entry->isCompressed) {
        strcat(path, DVDHD_packedSuffix);
    }
    if (FSOpenFileAsync(DVDHD_client, (FSCmdBlock*)preload->cmdBlock, path, "r", &preload->fileHandle,
                        OPEN_ERROR_FLAGS, &async) >= 0) {
        return TRUE;
    }
    if (preload->buffer != NULL) {
        MEMFreeToDefaultHeap(preload->buffer);
    }
    preload->buffer = NULL;
    preload->state = DVDHD_AsyncBuffer::STATE_FREE;
    preload->entryNum = -1;
    return FALSE;
}

s32 DVDGetFileInfoStatus(const DVDFileInfo* i_info) {
    return 0;
}

/* frees the files that stay in memory */
void DVDHD_freeCache() {
    for (int i = 0; i < ENTRY_NUM; i++) {
        if (DVDHD_entries[i].cache != NULL) {
            MEMFreeToDefaultHeap(DVDHD_entries[i].cache);
            DVDHD_entries[i].cache = NULL;
            DVDHD_entries[i].isLoaded = false;
        }
    }
}

void DVDHD_clearStats() {
    for (int i = 0; i < STAT_NUM; i++) {
        DVDHD_stats[i] = 0;
    }
}

s32 DVDHD_getStat(s32 i_no) {
    if (i_no < STAT_NUM) {
        return DVDHD_stats[i_no];
    }
    return 0;
}

}

FSClient* DVDGetFSClient() {
    return DVDHD_client;
}
