/*
 * HD: a heap of whole pages, for the two fast heaps of the console.
 */
#include <RVL_Wrap/GXHDSystem.h>
#include <cstring>

GXHD_PageHeap::GXHD_PageHeap() {
    pages = NULL;
    start = 0;
    freeNum = 0;
    pageNum = 0;
}

void GXHD_PageHeap::init(u32 i_start, u32 i_size) {
    start = (i_start + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    pageNum = (i_start + i_size - start) / PAGE_SIZE;
    pages = (u16*)MEMAllocFromDefaultHeap(pageNum * sizeof(u16));
    memset(pages, 0, pageNum * sizeof(u16));
    freeNum = pageNum;
    pages[0] = pageNum;
}

void GXHD_PageHeap::exit() {
    u16* mem = pages;
    start = 0;
    pageNum = 0;
    freeNum = 0;
    MEMFreeToDefaultHeap(mem);
    pages = NULL;
}

/* the first gap that is large enough; gaps next to each other become one on the way */
void* GXHD_PageHeap::alloc(u32 i_size) {
    u32 num = (i_size + PAGE_SIZE - 1) / PAGE_SIZE;
    if (num == 0 || num > freeNum) {
        return NULL;
    }
    for (u32 i = 0; i < pageNum; i += pages[i] & ~IS_USED) {
        if (pages[i] & IS_USED) {
            continue;
        }
        while (i + pages[i] < pageNum && !(pages[i + pages[i]] & IS_USED)) {
            u32 next = i + pages[i];
            pages[i] += pages[next];
            pages[next] = 0;
        }
        u32 gap = pages[i];
        if (num <= gap) {
            pages[i] = num | IS_USED;
            if (gap != num) {
                pages[i + num] = gap - num;
            }
            freeNum -= num;
            return (void*)(start + i * PAGE_SIZE);
        }
    }
    return NULL;
}

void GXHD_PageHeap::free(void* i_mem) {
    u32 mem = (u32)i_mem;
    if (mem < start || mem > start + pageNum * PAGE_SIZE) {
        return;
    }
    u32 no = (mem - start) / PAGE_SIZE;
    if (pages[no] & IS_USED) {
        pages[no] &= ~IS_USED;
        freeNum += pages[no];
    }
}
