#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/J3DGraphBase/J3DShapeDraw.h"
#include <RVL_Wrap/GXHDSystem.h>

// HD: the display list stays as it is. The finished shape only notes, in two bits a texture coordinate, that its
// vertices choose the matrix of this coordinate too.
void J3DShapeDraw::addTexMtxIndexInDL(GXAttr attr, u32 valueBase) {
    GXHD_Shape* shape = GXHD_findShape(mDisplayList);
    if (shape != NULL)
        shape->texMtxMode |= (valueBase == 0 ? 1 : 2) << ((attr - GX_VA_TEX0MTXIDX) * 2);
}

J3DShapeDraw::J3DShapeDraw(const u8* displayList, u32 displayListSize) {
    mDisplayList = (void*)displayList;
    mDisplayListSize = displayListSize;
}

void J3DShapeDraw::draw() const {
    GXCallDisplayList(mDisplayList, mDisplayListSize);
}

J3DShapeDraw::~J3DShapeDraw() {}
