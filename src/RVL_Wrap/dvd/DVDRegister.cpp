/*
 * HD: the register of all files on the disc. The console's file system is slow at opening files, so lists that were
 * made before say which files there are, how long they are, which are compressed (zlib) and which stay in memory.
 * The names of the functions are the original's where it prints them, the others are ours.
 */
#include <RVL_Wrap/GXHDSystem.h>
#include <cstring>
#include <cstdlib>

enum { ENTRY_NUM = 0x4000, ENTRY_MAX = 0x2000, STAT_INFLATED = 8 };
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
