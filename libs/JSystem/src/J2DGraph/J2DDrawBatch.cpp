#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/J2DGraph/J2DDrawBatch.h"
#include "JSystem/J2DGraph/J2DMaterial.h"
#include "d/d_map_gx.h"
#include <gx.h>

// HD: this file is new

extern "C" void GX2DrawEx(u32 primitive, u32 count, u32 first, u32 numInstances);

namespace {
struct J2DBatchVtx {
    void setPos(const Mtx i_mtx, f32 i_x, f32 i_y) {
        x = i_mtx[0][0] * i_x + i_mtx[0][1] * i_y + i_mtx[0][3];
        y = i_mtx[1][0] * i_x + i_mtx[1][1] * i_y + i_mtx[1][3];
        z = 0.0f;
    }

    // the colour and the alpha come from the corner or from the material, as the material says
    void setColor(J2DColorBlock* i_block, JUtility::TColor i_material, JUtility::TColor i_corner) {
        JUtility::TColor rgb = i_block->getColorChan(0)->getMatSrc() ? i_corner : i_material;
        JUtility::TColor alpha = i_block->getColorChan(1)->getMatSrc() ? i_corner : i_material;
        color = ((u32)rgb & 0xFFFFFF00) | ((u32)alpha & 0xFF);
    }

    void setTexCoord(const JGeometry::TVec2<s16>& i_texCoord) {
        s = i_texCoord.x * (1.0f / 256.0f);
        t = i_texCoord.y * (1.0f / 256.0f);
    }

    void setAlpha(int i_alpha) { color = (color & 0xFFFFFF00) | i_alpha; }

    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ u32 color;
    /* 0x10 */ f32 s;
    /* 0x14 */ f32 t;
};  // Size: 0x18
}  // namespace

static J2DMaterial* sBatchMaterial;
static J2DBatchVtx* sBatchVtx;
static int sBatchVtxNum;
static int sBatchLevel;

static const Mtx sIdentity = {
    {1.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.0f, 0.0f},
};

bool J2DCanDrawBatch(J2DMaterial* i_material) {
    return i_material != NULL && i_material->isDrawBatch();
}

void J2DBeginDrawBatch() {
    sBatchLevel++;
}

void J2DFlushDrawBatch() {
    if (sBatchVtxNum == 0) {
        return;
    }

    // the vertices have their final colours already
    J2DColorBlock* block = sBatchMaterial->getColorBlock();
    u8 alphaSrc = block->getColorChan(1)->getMatSrc();
    u8 colorSrc = block->getColorChan(0)->getMatSrc();
    block->getColorChan(0)->setMatSrc(1);
    block->getColorChan(1)->setMatSrc(1);
    sBatchMaterial->setGX();
    GXLoadPosMtxImm(sIdentity, 0);

    GXHD_flushState(0, 1, 1, 0, 0);
    GX2Invalidate(0x41, sBatchVtx, sBatchVtxNum * sizeof(J2DBatchVtx));
    GX2SetAttribBuffer(0, sBatchVtxNum * sizeof(J2DBatchVtx), sizeof(J2DBatchVtx), sBatchVtx);
    GX2DrawEx(0x13, sBatchVtxNum, 0, 1);  // quads
    GXHD_countDraw(8);

    sBatchMaterial->getColorBlock()->getColorChan(0)->setMatSrc(colorSrc);
    sBatchMaterial->getColorBlock()->getColorChan(1)->setMatSrc(alphaSrc);
    sBatchVtxNum = 0;
    sBatchVtx = NULL;
}

bool J2DDrawBatch(J2DMaterial* i_material, const Mtx i_mtx, const JGeometry::TBox2<f32>& i_bounds,
                  const JUtility::TColor* i_color, const JGeometry::TVec2<s16>* i_texCoord, int i_alpha) {
    if (!J2DCanDrawBatch(i_material) || sBatchLevel <= 0) {
        J2DFlushDrawBatch();
        return false;
    }

    // what has been collected must have the same material, and lie right before the new vertices
    if (i_material != sBatchMaterial ||
        (sBatchVtxNum != 0 && sBatchVtx + sBatchVtxNum != GXHD_allocFrame(0, 1)))
    {
        J2DFlushDrawBatch();
    }

    J2DColorBlock* block = i_material->getColorBlock();
    JUtility::TColor matColor = *block->getMatColor(0);
    J2DBatchVtx* vtx =
        (J2DBatchVtx*)GXHD_allocFrame(4 * sizeof(J2DBatchVtx), sBatchVtxNum == 0 ? 0x40 : 1);

    vtx[0].setPos(i_mtx, i_bounds.i.x, i_bounds.i.y);
    vtx[0].setColor(block, matColor, i_color[0]);
    vtx[0].setTexCoord(i_texCoord[0]);
    vtx[1].setPos(i_mtx, i_bounds.f.x, i_bounds.i.y);
    vtx[1].setColor(block, matColor, i_color[1]);
    vtx[1].setTexCoord(i_texCoord[1]);
    vtx[2].setPos(i_mtx, i_bounds.f.x, i_bounds.f.y);
    vtx[2].setColor(block, matColor, i_color[3]);
    vtx[2].setTexCoord(i_texCoord[3]);
    vtx[3].setPos(i_mtx, i_bounds.i.x, i_bounds.f.y);
    vtx[3].setColor(block, matColor, i_color[2]);
    vtx[3].setTexCoord(i_texCoord[2]);

    if (i_alpha >= 0) {
        if (block->getColorChan(1)->getMatSrc() == 1) {
            // not the mask and the corners one would expect, but that is what HD does
            for (int i = 0; i < 4; i++) {
                vtx[i].color = (vtx[i].color & 0x00FFFFFF) | (i_color[i].a * i_alpha / 255);
            }
        } else {
            vtx[0].setAlpha(i_alpha);
            vtx[1].setAlpha(i_alpha);
            vtx[2].setAlpha(i_alpha);
            vtx[3].setAlpha(i_alpha);
        }
    }

    sBatchVtxNum += 4;
    if (sBatchVtxNum == 4) {
        sBatchVtx = vtx;
        sBatchMaterial = i_material;
    }
    return true;
}

void J2DEndDrawBatch() {
    sBatchLevel--;
    if (sBatchLevel == 0) {
        J2DFlushDrawBatch();
    }
}
