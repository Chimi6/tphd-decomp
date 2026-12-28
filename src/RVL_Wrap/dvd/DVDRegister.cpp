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
    STAT_READ = 6,
    STAT_READ_TIME = 7,
    STAT_INFLATED = 8
};
enum { CACHE_NONE = 0, CACHE_PLAIN = 1, CACHE_PACKED = 2 };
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
    enum { STATE_FREE = 0, STATE_READING = 1, STATE_READ = 2, SIZE = 0x80000, NUM = 3 };

    /* 0x000 */ u8 state;
    /* 0x004 */ s32 fileHandle;
    /* 0x008 */ void* buffer;
    /* 0x00C */ u32 position;
    /* 0x010 */ u8 cmdBlock[0xA80];
    /* 0xA90 */ s32 size;
    /* 0xA94 */ u32 field_0xa94;
};

struct DVDHD_AsyncData {
    /* 0x00 */ void* callback;
    /* 0x04 */ void* param;
    /* 0x08 */ OSMessageQueue* queue;
};

struct DVDHD_AsyncResult {
    /* 0x00 */ void* callback;
    /* 0x04 */ DVDHD_AsyncBuffer* buffer;
    /* 0x08 */ u32 field_0x8[7];
    /* 0x24 */ s32 status;
};

/* an open folder: the command block comes first */
struct DVDHD_Dir {
    /* 0x00 */ FSCmdBlock* cmdBlock;
    /* 0x04 */ s32 dirHandle;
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

void DVDHD_addStat(u32 i_no, u32 i_value);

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

BOOL DVDOpenDir(const char* i_path, DVDDir* i_dir) {
    DVDHD_Dir* dir = (DVDHD_Dir*)i_dir;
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

BOOL DVDReadDir(DVDDir* i_dir, DVDDirEntry* o_entry) {
    DVDHD_Dir* dir = (DVDHD_Dir*)i_dir;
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

BOOL DVDCloseDir(DVDDir* i_dir) {
    DVDHD_Dir* dir = (DVDHD_Dir*)i_dir;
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

/* packed size, size and path of every compressed file */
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

s32 DVDGetEntryLength(u32 i_entry) {
    DVDHD_Entry* entry = DVDHD_getEntry(i_entry);
    return entry != NULL ? entry->size : 0;
}

}
