/*
 * HD: display lists of models are run once: their vertices become a buffer of floats with triangles only, which is
 * drawn from then on. The shapes are found by the address of the display list (open addressing, 4096 places).
 */
#include <RVL_Wrap/GXHDSystem.h>
#include <cstring>

extern "C" {

enum { SHAPE_NUM = 0x1000 };

extern GXHD_Shape GXHD_shapes[SHAPE_NUM];
extern const void* GXHD_shapeKeys[SHAPE_NUM];
extern GXHD_Shape* GXHD_shapeTable[SHAPE_NUM];
/* the shapes that are not in use, from [GXHD_shapeNum] on */
extern GXHD_Shape* GXHD_freeShapes[SHAPE_NUM];
extern u32 GXHD_shapeNum;
extern u32 GXHD_shapeFrame;

/* bytes in the display list by GXAttrType, bytes in the buffer by GXAttr */
extern const u32 GXHD_listAttrSize[4];
extern const u32 GXHD_vertexAttrSize[26];

/* (in 4-byte words) */
void __bzero(void*, u32);

static inline u32 getPlace(const void* i_key) { return (u32)i_key >> 5 & (SHAPE_NUM - 1); }
static inline u32 getNext(u32 i_place) { return (i_place + 1) & (SHAPE_NUM - 1); }

void GXHD_initShapes() {
    GXHD_shapeFrame = 0;
    GXHD_shapeNum = 0;
    __bzero(GXHD_shapes, sizeof(GXHD_shapes) / 4);
    __bzero(GXHD_shapeKeys, SHAPE_NUM);
    __bzero(GXHD_shapeTable, SHAPE_NUM);
    for (u32 i = 0; i < SHAPE_NUM; i++) {
        GXHD_freeShapes[i] = &GXHD_shapes[i];
    }
}

static inline void freeShape(u32 i_place) {
    if (!GXHD_shapeTable[i_place]->isLoaded) {
        MEMFreeToDefaultHeap(GXHD_shapeTable[i_place]->vertices);
        MEMFreeToDefaultHeap(GXHD_shapeTable[i_place]->indices);
    }
    GXHD_shapeTable[i_place]->isLoaded = false;
    GXHD_shapeTable[i_place]->vertices = NULL;
    GXHD_shapeTable[i_place]->indices = NULL;
    GXHD_shapeTable[i_place]->isValid = false;
    GXHD_freeShapes[--GXHD_shapeNum] = GXHD_shapeTable[i_place];
}

void GXHD_removeAllShapes() {
    for (u32 i = 0; i < SHAPE_NUM; i++) {
        if (GXHD_shapeKeys[i] != NULL) {
            freeShape(i);
            GXHD_shapeKeys[i] = NULL;
            GXHD_shapeTable[i] = NULL;
        }
    }
}

void GXHD_exitShapes() { GXHD_removeAllShapes(); }

/* whether the shape was made from the arrays that are set now */
int GXHD_isShapeCurrent(const GXHD_Shape* i_shape) {
    if (!i_shape->isLoaded) {
        for (u32 i = 0; i < 12; i++) {
            if (GXHD_vtxDesc[GX_VA_POS + i] != GX_NONE && GXHD_array[GX_VA_POS + i] != i_shape->arrays[i]) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

/* a shape that comes with the file of its model */
void GXHD_registShape(const void* i_key, const void* i_mesh) {
    u32 place = getPlace(i_key);
    while (GXHD_shapeKeys[place] != NULL) {
        if (GXHD_shapeKeys[place] == i_key) {
            return;
        }
        place = getNext(place);
    }
    if (GXHD_shapeNum >= SHAPE_NUM - 1) {
        return;
    }
    GXHD_Shape* shape = GXHD_freeShapes[GXHD_shapeNum];
    GXHD_shapeKeys[place] = i_key;
    GXHD_shapeTable[place] = shape;
    for (int i = 0; i < 8; i++) {
        ((u32*)shape)[i] = ((const u32*)i_mesh)[i];
    }
    shape->isLoaded = true;
    shape->isValid = true;
    GXHD_shapeNum++;
}

GXHD_Shape* GXHD_findShape(const void* i_key) {
    for (u32 place = getPlace(i_key); GXHD_shapeKeys[place] != NULL; place = getNext(place)) {
        if (GXHD_shapeKeys[place] == i_key) {
            return GXHD_shapeTable[place];
        }
    }
    return NULL;
}

/* one vertex of the display list, gives the place of the next one */
const u8* GXHD_readVertex(const u8* i_list) {
    for (u32 attr = GX_VA_PNMTXIDX; attr <= GX_VA_TEX7MTXIDX; attr++) {
        if (GXHD_vtxDesc[attr] != GX_NONE) {
            GXHD_matrixIndex(*i_list++);
        }
    }
    if (GXHD_vtxDesc[GX_VA_POS] == GX_INDEX16) {
        GXPosition1x16(*(const u16*)i_list);
        i_list += 2;
    } else {
        GXPosition1x8(*i_list++);
    }
    if (GXHD_vtxDesc[GX_VA_NRM] != GX_NONE) {
        if (GXHD_vtxDesc[GX_VA_NRM] == GX_INDEX16) {
            GXNormal1x16(*(const u16*)i_list);
            i_list += 2;
        } else {
            GXNormal1x8(*i_list++);
        }
    }
    for (u32 attr = GX_VA_CLR0; attr <= GX_VA_CLR1; attr++) {
        if (GXHD_vtxDesc[attr] != GX_NONE) {
            if (GXHD_vtxDesc[attr] == GX_INDEX16) {
                GXColor1x16(*(const u16*)i_list);
                i_list += 2;
            } else {
                GXColor1x8(*i_list++);
            }
        }
    }
    for (u32 attr = GX_VA_TEX0; attr <= GX_VA_TEX7; attr++) {
        if (GXHD_vtxDesc[attr] != GX_NONE) {
            if (GXHD_vtxDesc[attr] == GX_INDEX16) {
                GXTexCoord1x16(*(const u16*)i_list);
                i_list += 2;
            } else {
                GXTexCoord1x8(*i_list++);
            }
        }
    }
    return i_list;
}

/* writes a vertex again that is already in the buffer */
static inline void copyVertices(const u8* i_first, u32 i_backSecond, u32 i_stride) {
    memcpy(GXHD_vertexPtr, i_first, i_stride);
    memcpy((u8*)GXHD_vertexPtr + i_stride, (u8*)GXHD_vertexPtr - i_backSecond, i_stride);
    GXHD_vertexPtr = (f32*)((u8*)GXHD_vertexPtr + i_stride * 2);
}

void GXHD_readTriangles(const u8* i_list, u32 i_num) {
    for (u32 i = 0; i < i_num; i++) {
        i_list = GXHD_readVertex(i_list);
    }
}

void GXHD_readStrip(const u8* i_list, u32 i_num, u32 i_stride) {
    i_list = GXHD_readVertex(i_list);
    i_list = GXHD_readVertex(i_list);
    i_list = GXHD_readVertex(i_list);
    for (u32 i = 3; i < i_num; i++) {
        if (i & 1) {
            copyVertices((u8*)GXHD_vertexPtr - i_stride, i_stride * 2, i_stride);
        } else {
            copyVertices((u8*)GXHD_vertexPtr - i_stride * 3, i_stride, i_stride);
        }
        i_list = GXHD_readVertex(i_list);
    }
}

void GXHD_readFan(const u8* i_list, u32 i_num, u32 i_stride) {
    const u8* first = (const u8*)GXHD_vertexPtr;
    i_list = GXHD_readVertex(i_list);
    i_list = GXHD_readVertex(i_list);
    i_list = GXHD_readVertex(i_list);
    for (u32 i = 3; i < i_num; i++) {
        copyVertices(first, i_stride, i_stride);
        i_list = GXHD_readVertex(i_list);
    }
}

void GXHD_readQuads(const u8* i_list, u32 i_num, u32 i_stride) {
    for (u32 i = 0; i < i_num; i += 4) {
        const u8* first = (const u8*)GXHD_vertexPtr;
        i_list = GXHD_readVertex(i_list);
        i_list = GXHD_readVertex(i_list);
        i_list = GXHD_readVertex(i_list);
        copyVertices(first, i_stride, i_stride);
        i_list = GXHD_readVertex(i_list);
    }
}

int GXHD_makeShape(GXHD_Shape* o_shape, const u8* i_list, u32 i_size) {
    /* a key of the texture cache is no display list */
    if (GXHD_isImageKey(i_list)) {
        return FALSE;
    }

    GXHD_attrMask = 0;
    u32 stride = 0;
    u32 listStride = 0;
    u16 mtxMode = 0;
    for (u32 attr = 0; attr < 26; attr++) {
        u32 type = GXHD_vtxDesc[attr];
        if (type == GX_NONE) {
            continue;
        }
        if (attr >= GX_VA_POS && type == GX_DIRECT) {
            return FALSE;
        }
        GXHD_attrMask |= 1 << (31 - attr);
        stride += GXHD_vertexAttrSize[attr];
        listStride += GXHD_listAttrSize[type];
        if (attr < GX_VA_POS) {
            mtxMode = 20;
        }
    }

    const u8* end = i_list + i_size;
    u32 vertexNum = 0;
    for (const u8* p = i_list; p < end;) {
        u32 command = *p++ & 0xF8;
        if (command == GX_NOP) {
            continue;
        }
        if (command != GX_QUADS && command != GX_TRIANGLES && command != GX_TRIANGLESTRIP &&
            command != GX_TRIANGLEFAN) {
            return FALSE;
        }
        u16 num = *(const u16*)p;
        if (command == GX_QUADS) {
            vertexNum += num / 4 * 6;
        } else if (command == GX_TRIANGLESTRIP || command == GX_TRIANGLEFAN) {
            vertexNum += num * 3 - 6;
        } else {
            vertexNum += num;
        }
        p += listStride * num + 2;
    }

    if (o_shape->vertices == NULL) {
        __bzero(o_shape, 8);
        o_shape->vertexNum = vertexNum;
        o_shape->mtxMode = mtxMode;
        o_shape->stride = stride;
        void* vertices = MEMAllocFromDefaultHeapEx((stride * vertexNum + 0x1F) & ~0x1F, 0x40);
        o_shape->indices = NULL;
        o_shape->indexNum = 0;
        o_shape->vertices = vertices;
        for (u32 i = 0; i < 12; i++) {
            o_shape->arrays[i] = GXHD_vtxDesc[GX_VA_POS + i] != GX_NONE ? GXHD_array[GX_VA_POS + i] : NULL;
        }
    } else if (o_shape->stride != stride || o_shape->vertexNum != vertexNum || o_shape->mtxMode != mtxMode) {
        return FALSE;
    }

    GXHD_isDrawing = true;
    GXHD_nowCnt = GXHD_vtxCnt[0];
    GXHD_nowType = GXHD_vtxType[0];
    GXHD_attrScale = GXHD_vtxScale[0];
    GXHD_vertexPtr = (f32*)o_shape->vertices;
    GXHD_attrNow = GXHD_attrMask != 0 ? __builtin_clz(GXHD_attrMask) : 32;
    DCZeroRange(o_shape->vertices, o_shape->stride * o_shape->vertexNum);

    while (i_list < end) {
        u32 command = *i_list++ & 0xF8;
        if (command == GX_NOP) {
            continue;
        }
        if (command != GX_QUADS && command != GX_TRIANGLES && command != GX_TRIANGLESTRIP &&
            command != GX_TRIANGLEFAN) {
            GXHD_isDrawing = false;
            return FALSE;
        }
        u32 num = *(const u16*)i_list;
        const u8* vertices = i_list + 2;
        if (command == GX_TRIANGLES) {
            GXHD_readTriangles(vertices, num);
        } else if (command == GX_TRIANGLESTRIP) {
            GXHD_readStrip(vertices, num, stride);
        } else if (command == GX_TRIANGLEFAN) {
            GXHD_readFan(vertices, num, stride);
        } else {
            GXHD_readQuads(vertices, num, stride);
        }
        i_list += listStride * num + 2;
    }

    GX2Invalidate(GX2_INVALIDATE_ATTRIB, o_shape->vertices, o_shape->stride * o_shape->vertexNum);
    GXHD_isDrawing = false;
    o_shape->isLoaded = false;
    o_shape->isValid = true;
    return TRUE;
}

GXHD_Shape* GXHD_getShape(const void* i_displayList, u32 i_size) {
    u32 place = getPlace(i_displayList);
    while (GXHD_shapeKeys[place] != NULL) {
        if (GXHD_shapeKeys[place] == i_displayList && GXHD_isShapeCurrent(GXHD_shapeTable[place])) {
            if (!GXHD_shapeTable[place]->isValid) {
                GXHD_makeShape(GXHD_shapeTable[place], (const u8*)i_displayList, i_size);
            }
            return GXHD_shapeTable[place];
        }
        place = getNext(place);
    }
    if (GXHD_shapeNum < SHAPE_NUM - 1) {
        GXHD_Shape* shape = GXHD_freeShapes[GXHD_shapeNum];
        if (GXHD_makeShape(shape, (const u8*)i_displayList, i_size)) {
            GXHD_shapeKeys[place] = i_displayList;
            GXHD_shapeNum++;
            GXHD_shapeTable[place] = shape;
            return shape;
        }
    }
    return NULL;
}

/* the vertices have changed: the shapes made from this display list are made again */
void GXHD_invalidateShape(const void* i_displayList) {
    for (u32 place = getPlace(i_displayList); GXHD_shapeKeys[place] != NULL; place = getNext(place)) {
        if (GXHD_shapeKeys[place] == i_displayList && !GXHD_shapeTable[place]->isLoaded) {
            GXHD_shapeTable[place]->isValid = false;
        }
    }
}

/* takes a shape out of the table and moves up those behind it that would not be found any more */
void GXHD_removeShapeAt(u32 i_place) {
    freeShape(i_place);
    for (u32 place = getNext(i_place); GXHD_shapeKeys[place] != NULL; place = getNext(place)) {
        u32 home = getPlace(GXHD_shapeKeys[place]);
        bool isMove;
        if (home <= place) {
            isMove = i_place >= home && i_place <= place;
        } else {
            isMove = i_place >= home || i_place <= place;
        }
        if (isMove) {
            GXHD_shapeKeys[i_place] = GXHD_shapeKeys[place];
            GXHD_shapeTable[i_place] = GXHD_shapeTable[place];
            i_place = place;
        }
    }
    GXHD_shapeTable[i_place] = NULL;
    GXHD_shapeKeys[i_place] = NULL;
}

void GXHD_removeShape(const void* i_displayList) {
    u32 place = getPlace(i_displayList);
    while (GXHD_shapeKeys[place] != NULL) {
        if (GXHD_shapeKeys[place] == i_displayList) {
            GXHD_removeShapeAt(place);
        } else {
            place = getNext(place);
        }
    }
}

}
