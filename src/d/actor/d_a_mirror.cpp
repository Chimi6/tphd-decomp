/**
 * d_a_mirror.cpp
 * Mirror of Twilight
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep

#include "d/actor/d_a_mirror.h"
#include "JSystem/J3DGraphBase/J3DDrawBuffer.h"
#include "JSystem/J3DGraphBase/J3DMaterial.h"
#include "d/actor/d_a_player.h"
#include "d/d_com_inf_game.h"
#include <gf/GFGeometry.h>
#include <gf/GFLight.h>
#include "m_Do/m_Do_gx2.h"
#include "m_Do/m_Do_lib.h"

enum {
    GX2_COMPARE_NEVER = 0,
    GX2_COMPARE_EQUAL = 2,
    GX2_STENCIL_KEEP = 0,
    GX2_STENCIL_ZERO = 1,
    GX2_STENCIL_INCR_CLAMP = 3,
    GX2_CLEAR_DEPTH = 1 << 0,
    GX2_CLEAR_STENCIL = 1 << 1,
};

extern "C" {
void GX2SetStencilMask(u8 frontMask, u8 frontWriteMask, u8 frontRef, u8 backMask, u8 backWriteMask, u8 backRef);
void GX2SetDepthStencilControl(u32 depthTest, u32 depthWrite, u32 depthCompare, u32 stencilTest,
                               u32 backfaceStencil, u32 frontFunc, u32 frontZPass, u32 frontZFail,
                               u32 frontFail, u32 backFunc, u32 backZPass, u32 backZFail, u32 backFail);
void GX2ClearDepthStencilEx(GX2DepthBuffer*, f32 depth, u8 stencil, u32 mode);
/* the depth buffer of the main picture */
GX2DepthBuffer* GXHD_getDepthBuffer();
/* sets the layer's own state again after a direct GX2 call that changes it */
void GXHD_restoreContext();
}

void JMAVECLerp(const Vec* i_a, const Vec* i_b, Vec* o_out, f32 i_rate);

/* HD: how far a point is from a quad: across the floor from its box, in height from its lower edge */
static f32 calcQuadDistance(const cXyz* i_pos, const dMirror_box_c* i_box) {
    f32 x0 = i_box->min.x - i_pos->x;
    f32 z0 = i_box->min.z - i_pos->z;
    f32 y = i_pos->y - i_box->min.y;
    f32 x1 = i_pos->x - i_box->max.x;
    f32 z1 = i_pos->z - i_box->max.z;
    f32 dist = fabsf(y) + (x0 >= 0.0f ? x0 : 0.0f);
    dist += z0 >= 0.0f ? z0 : 0.0f;
    dist += x1 >= 0.0f ? x1 : 0.0f;
    return dist + (z1 >= 0.0f ? z1 : 0.0f);
}

static BOOL daMirror_c_createHeap(fopAc_ac_c* i_this) {
    return ((daMirror_c*)i_this)->createHeap();
}

static char* l_arcName = "Mirror";

static char* l_arcName2 = "MR-Table";

static u8 l_emptyImage[0x20] ATTRIBUTE_ALIGN(32);

dMirror_packet_c::dMirror_packet_c() {
    mQuadCount = 1;
    // HD: an empty texture: only glass with a texture of its own gets a real one
    GXInitTexObj(&mTexObj, l_emptyImage, 0, 0, GX_TF_RGBA8, GX_REPEAT, GX_REPEAT, GX_FALSE);
    reset();
}

void dMirror_packet_c::reset() {
    mModelCount = 0;
}

void dMirror_packet_c::calcMinMax() {
    mMinVal.set(FLT_MAX, FLT_MAX, FLT_MAX);
    mMaxVal.set(-FLT_MAX, -FLT_MAX, -FLT_MAX);

    // HD: a box for each quad of the glass and one around all of them
    for (int i = 0; i < mQuadCount; i++) {
        dMirror_box_c* box = &mBox[i];
        box->min.set(FLT_MAX, FLT_MAX, FLT_MAX);
        box->max.set(-FLT_MAX, -FLT_MAX, -FLT_MAX);

        for (int j = 0; j < 4; j++) {
            const cXyz& pos = mQuad[i][j];
            if (pos.x < box->min.x) {
                box->min.x = pos.x;
            }
            if (pos.x > box->max.x) {
                box->max.x = pos.x;
            }
            if (pos.y < box->min.y) {
                box->min.y = pos.y;
            }
            if (pos.y > box->max.y) {
                box->max.y = pos.y;
            }
            if (pos.z < box->min.z) {
                box->min.z = pos.z;
            }
            if (pos.z > box->max.z) {
                box->max.z = pos.z;
            }
        }

        if (box->min.x < mMinVal.x) {
            mMinVal.x = box->min.x;
        }
        if (box->max.x > mMaxVal.x) {
            mMaxVal.x = box->max.x;
        }
        if (box->min.y < mMinVal.y) {
            mMinVal.y = box->min.y;
        }
        if (box->max.y > mMaxVal.y) {
            mMaxVal.y = box->max.y;
        }
        if (box->min.z < mMinVal.z) {
            mMinVal.z = box->min.z;
        }
        if (box->max.z > mMaxVal.z) {
            mMaxVal.z = box->max.z;
        }
    }
}

int dMirror_packet_c::entryModel(J3DModel* i_model) {
    if (mModelCount >= 0x40) {
        return 0;
    }

    mModels[mModelCount++] = i_model;
    return 1;
}

void dMirror_packet_c::drawQuads(int i_count, u32 i_mask) {
    GXBegin(GX_QUADS, GX_VTXFMT0, i_count * 4);
    for (int i = 0; (i_mask >> i) != 0; i++) {
        if (i_mask & (1 << i)) {
            for (int j = 0; j < 4; j++) {
                GXPosition3f32(mQuad[i][j].x, mQuad[i][j].y, mQuad[i][j].z);
            }
        }
    }
    GXEnd();
}

void dMirror_packet_c::mirrorZdraw(f32* i_projection) {
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXColor color = {0, 0, 0, 0xFF};
    GXSetTevColor(GX_TEVREG0, color);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetZCompLoc(GX_TRUE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_OR);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_OR, GX_GREATER, 0);
    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, g_clearColor);
    GXSetFogRangeAdj(0, 0, NULL);
    GXSetCullMode(GX_CULL_BACK);
    GXSetNumIndStages(0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetZMode(GX_ENABLE, GX_GEQUAL, GX_ENABLE);
    GXLoadPosMtxImm(j3dSys.getViewMtx(), 0);
    GXSetCurrentMtx(0);

    // HD: only the nearest quad is a mirror, together with those at the same height
    int drawCount = 0;
    u32 drawMask = 0;
    if (mQuadCount > 1) {
        f32 nearest = FLT_MAX;
        for (int i = 0; i < mQuadCount; i++) {
            f32 dist = calcQuadDistance(&dComIfGd_getView()->lookat.eye, &mBox[i]);
            if (dist < nearest - 0.0001f) {
                nearest = dist;
                drawCount = 1;
                drawMask = 1 << i;
                for (int j = 0; j < mQuadCount; j++) {
                    if (j != i && fabsf(mBox[i].min.y - mBox[j].min.y) < 0.0001f) {
                        drawCount++;
                        drawMask |= 1 << j;
                    }
                }
            }
        }

        if (drawCount != 0) {
            drawQuads(drawCount, drawMask);
        }
    } else {
        GXBegin(GX_QUADS, GX_VTXFMT0, mQuadCount * 4);
        cXyz* quad = mQuad[0];
        for (int i = 0; i < mQuadCount * 4; quad++, i++) {
            GXPosition3f32(quad->x, quad->y, quad->z);
        }
        GXEnd();
    }

    if (mQuadCount > 1) {
        // HD: the quads are marked in the stencil buffer, then the depth is cleared everywhere else
        GXSetColorUpdate(GX_DISABLE);
        GXSetAlphaUpdate(GX_DISABLE);
        GXSetNumChans(0);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);

        GX2SetStencilMask(0xFF, 0xFF, 0, 0xFF, 0xFF, 0);
        GX2SetDepthStencilControl(FALSE, FALSE, GX2_COMPARE_ALWAYS, TRUE, FALSE, GX2_COMPARE_ALWAYS,
                                  GX2_STENCIL_INCR_CLAMP, GX2_STENCIL_INCR_CLAMP, GX2_STENCIL_KEEP,
                                  GX2_COMPARE_NEVER, GX2_STENCIL_KEEP, GX2_STENCIL_KEEP,
                                  GX2_STENCIL_KEEP);
        if (drawCount != 0) {
            drawQuads(drawCount, drawMask);
        }

        GX2SetDepthStencilControl(TRUE, TRUE, GX2_COMPARE_ALWAYS, TRUE, FALSE, GX2_COMPARE_EQUAL,
                                  GX2_STENCIL_ZERO, GX2_STENCIL_ZERO, GX2_STENCIL_ZERO,
                                  GX2_COMPARE_NEVER, GX2_STENCIL_KEEP, GX2_STENCIL_KEEP,
                                  GX2_STENCIL_KEEP);
        static const Mtx44 l_projection = {
            {1.0f, 0.0f, 0.0f, 0.0f},
            {0.0f, 1.0f, 0.0f, 0.0f},
            {0.0f, 0.0f, 1.0f, 0.0f},
            {0.0f, 0.0f, 0.0f, 1.0f},
        };
        GXSetProjection(l_projection, GX_ORTHOGRAPHIC);
        GXLoadPosMtxImm(mDoMtx_getIdentity(), 0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(-1.0f, 1.0f, 1.0f);
        GXPosition3f32(1.0f, 1.0f, 1.0f);
        GXPosition3f32(1.0f, -1.0f, 1.0f);
        GXPosition3f32(-1.0f, -1.0f, 1.0f);
        GXEnd();

        GXSetProjectionv(i_projection);
        GXSetColorUpdate(GX_ENABLE);
        GXSetAlphaUpdate(GX_DISABLE);
    } else if (mViewScale.y > 0.0f) {
        // HD: the depth buffer is cleared directly
        GX2DepthBuffer* depthBuffer = GXHD_getDepthBuffer();
        GX2ClearDepthStencilEx(depthBuffer, depthBuffer->clearDepth, depthBuffer->clearStencil,
                               GX2_CLEAR_DEPTH | GX2_CLEAR_STENCIL);
        GXHD_restoreContext();

        GXSetColorUpdate(GX_DISABLE);
        GXSetAlphaUpdate(GX_DISABLE);
        GXSetZMode(GX_ENABLE, GX_ALWAYS, GX_ENABLE);
        GXLoadPosMtxImm(j3dSys.getViewMtx(), 0);

        if (GXGetTexObjWidth(&mTexObj)) {
            GXLoadTexObj(&mTexObj, GX_TEXMAP0);
            GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 60);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetNumChans(0);
            GXSetNumTexGens(1);
            GXSetZCompLoc(GX_FALSE);
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S8, 0);
            GXBegin(GX_QUADS, GX_VTXFMT0, mQuadCount * 4);

            static s8 const l_texCoord[4][2] = {
                {0x00, 0x00},
                {0x01, 0x00},
                {0x01, 0x01},
                {0x00, 0x01},
            };

            cXyz* quad = mQuad[0];
            for (int i = 0; i < mQuadCount * 4; quad++, i++) {
                GXPosition3f32(quad->x, quad->y, quad->z);
                GXTexCoord2s8(l_texCoord[i & 3][0], l_texCoord[i & 3][1]);
            }
        } else {
            GXBegin(GX_QUADS, GX_VTXFMT0, mQuadCount * 4);
            cXyz* quad = mQuad[0];
            for (int i = 0; i < mQuadCount * 4; quad++, i++) {
                GXPosition3f32(quad->x, quad->y, quad->z);
            }
        }
        GXEnd();

        GXSetColorUpdate(GX_ENABLE);
        GXSetAlphaUpdate(GX_DISABLE);
    }
}

void dMirror_packet_c::modelDraw(J3DModel* i_model, Mtx param_1) {
    Mtx& model_mtx = i_model->getBaseTRMtx();
    cXyz sp28(model_mtx[0][3], model_mtx[1][3], model_mtx[2][3]);

    cXyz sp1C;
    cMtx_multVec(param_1, &sp28, &sp1C);

    cXyz sp10;
    cMtx_multVec(j3dSys.getViewMtx(), &sp28, &sp10);

    if (mViewScale.y > 0.0f && sp1C.z > sp10.z) {
        return;
    }

    dScnKy_env_light_c* kankyo = dKy_getEnvlight();
    JUT_ASSERT(0, kankyo != NULL);

    GXColor color = {0};
    color.r = kankyo->bg_amb_col[0].r;
    color.g = kankyo->bg_amb_col[0].g;
    color.b = kankyo->bg_amb_col[0].b;
    color.a = kankyo->bg_amb_col[0].a;

    J3DModelData* modelData = i_model->getModelData();
    u16 materialNum = modelData->getMaterialNum();
    for (u16 i = 0; i < materialNum; i++) {
        J3DMatPacket* matPacket = i_model->getMatPacket(i);
        J3DShapePacket* shapePacket = matPacket->getShapePacket();
        J3DShape* shape = shapePacket->getShape();

        if (!shape->checkFlag(1)) {
            J3DMaterial* material = modelData->getMaterialNodePointer(i);
            u32 texGenNum = material->getTexGenBlock()->getTexGenNum();
            u8 colorChanNum = material->getColorBlock()->getColorChanNum();
            u8 tevStageNum = material->getTevBlock()->getTevStageNum();
            u8 indTexStageNum = material->getIndBlock()->getIndTexStageNum();

            material->load();
            matPacket->callDL();
            shape->loadPreDrawSetting();
            if (shapePacket->getDisplayListObj() != NULL) {
                shapePacket->getDisplayListObj()->callDL();
            }

            GFSetGenMode2(texGenNum, (GXChannelID)colorChanNum, (GXTevStageID)tevStageNum,
                          indTexStageNum, GX_CULL_FRONT);
            GFSetChanAmbColor(GX_COLOR0, color);
            shapePacket->setBaseMtxPtr((Mtx*)param_1);
            shapePacket->drawFast();
            shapePacket->setBaseMtxPtr((Mtx*)j3dSys.getViewMtx());
        }
        shape->resetVcdVatCache();
    }
}

void dMirror_packet_c::mainDraw() {
    j3dSys.reinitGX();

    f32 projection[7];
    GXGetProjectionv(projection);

    u32 scissor[4];
    GXGetScissor(&scissor[0], &scissor[1], &scissor[2], &scissor[3]);

    f32 minX = FLT_MAX;
    f32 minY = FLT_MAX;
    f32 maxX = -FLT_MAX;
    f32 maxY = -FLT_MAX;

    f32 left = scissor[0];
    f32 right = left + scissor[2];
    f32 top = scissor[1];
    f32 bottom = top + scissor[3];

    view_class* view = dComIfGd_getView();
    f32 nearZ = -view->near;

    // HD: all quads are cut off at the near plane, then the points are projected together
    cXyz points[QUAD_MAX * 5];
    int pointNum = 0;
    for (int i = 0; i < mQuadCount; i++) {
        cXyz corner[4];
        for (int j = 0; j < 4; j++) {
            cMtx_multVec(view->viewMtx, &mQuad[i][j], &corner[j]);
        }

        bool behind = corner[3].z >= nearZ;
        for (int j = 0; j < 4; j++) {
            const cXyz& prev = corner[(j + 3) % 4];
            if (corner[j].z < nearZ) {
                if (behind) {
                    JMAVECLerp(&prev, &corner[j], &points[pointNum++],
                               (prev.z - nearZ) / (prev.z - corner[j].z));
                }
                points[pointNum++] = corner[j];
                behind = false;
            } else {
                if (!behind) {
                    JMAVECLerp(&prev, &corner[j], &points[pointNum++],
                               (nearZ - prev.z) / (corner[j].z - prev.z));
                }
                behind = true;
            }
        }
    }

    if (pointNum == 0) {
        return;
    }

    f32 tangent = tanf(MTXDegToRad(view->fovy * 0.5f));
    view_port_class* view_port = dComIfGd_getViewport();

    f32 x_orig;
    f32 y_orig;
    f32 width;
    f32 height;
    if (view_port->x_orig != 0.0f) {
        x_orig = (((view_port->x_orig * 2.0f) + view_port->width) * 0.5f) - (FB_WIDTH / 2);
        width = FB_WIDTH;
    } else {
        x_orig = view_port->x_orig;
        width = view_port->width;
    }

    if (view_port->y_orig != 0.0f) {
        y_orig = (((view_port->y_orig * 2.0f) + view_port->height) * 0.5f) - (FB_HEIGHT / 2);
        height = FB_HEIGHT;
    } else {
        y_orig = view_port->y_orig;
        height = view_port->height;
    }

    cXyz* point = points;
    for (int i = 0; i < pointNum; i++, point++) {
        point->y = point->y / (point->z * tangent);
        point->x = point->x / (view->aspect * (-point->z * tangent));
        point->x = x_orig + ((1.0f + point->x) * (width * 0.5f));
        point->y = y_orig + ((1.0f + point->y) * (height * 0.5f));

        point->x = cLib_minMaxLimit<f32>(point->x, left, right);
        point->y = cLib_minMaxLimit<f32>(point->y, top, bottom);

        if (point->x < minX) {
            minX = point->x;
        }
        if (point->x > maxX) {
            maxX = point->x;
        }
        if (point->y < minY) {
            minY = point->y;
        }
        if (point->y > maxY) {
            maxY = point->y;
        }
    }

    if (fabsf(maxX - minX) < 8.0f || fabsf(maxY - minY) < 8.0f) {
        return;
    }

    if (GXHD_isMirror) {
        f32 oldMinX = minX;
        minX = FB_WIDTH - maxX;
        maxX = FB_WIDTH - oldMinX;
    }

    GXSetScissor((u32)minX, (u32)minY, (u32)(maxX - minX), (u32)(maxY - minY));

    // HD: a mirrored view for each quad
    Mtx viewMtx[QUAD_MAX];
    for (int i = 0; i < mQuadCount; i++) {
        cXyz* quad = mQuad[i];
        cXyz vec0 = quad[1] - quad[0];
        cXyz vec1 = quad[2] - quad[1];
        cXyz normal = vec0.outprod(vec1);
        normal.normalizeZP();

        f32 plane = (normal.x * quad[0].x) + (normal.y * quad[0].y) + (normal.z * quad[0].z);
        f32 eyeDist = ((normal.x * view->lookat.eye.x) + (normal.y * view->lookat.eye.y) +
                       (normal.z * view->lookat.eye.z)) -
                      plane;
        f32 centerDist = ((normal.x * view->lookat.center.x) + (normal.y * view->lookat.center.y) +
                          (normal.z * view->lookat.center.z)) -
                         plane;

        cXyz eye = view->lookat.eye - (normal * (2.0f * eyeDist));
        cXyz center = view->lookat.center - (normal * (2.0f * centerDist));

        cXyz up(0.0f, 1.0f, 0.0f);
        if (mViewScale.y > 0.0f) {
            vec0 = eye - view->lookat.eye;
            vec1 = vec0.outprod(view->lookat.up);
            up = vec0.outprod(vec1);
            up.normalizeZP();
            up *= cXyz(-1.0f, -1.0f, -1.0f);
        }

        mDoMtx_lookAt(viewMtx[i], &eye, &center, &up, view->bank);
        mDoMtx_stack_c::scaleS(mViewScale);
        cMtx_concat(mDoMtx_stack_c::get(), viewMtx[i], viewMtx[i]);
    }

    J3DShape::resetVcdVatCache();

    for (int i = 0; i < mModelCount; i++) {
        int quadNo = 0;
        // HD: an upright glass shows everything, on the floor each model belongs to the nearest quad
        if (mQuadCount > 1 || !(mBox[0].max.y - mBox[0].min.y > 0.1f)) {
            Mtx& modelMtx = mModels[i]->getBaseTRMtx();
            cXyz pos(modelMtx[0][3], modelMtx[1][3], modelMtx[2][3]);
            const cXyz& eye = view->lookat.eye;

            f32 nearest = FLT_MAX;
            quadNo = -1;
            for (int j = 0; j < mQuadCount; j++) {
                const dMirror_box_c& box = mBox[j];
                if ((pos.x < box.min.x && eye.x < box.min.x) ||
                    (pos.z < box.min.z && eye.z < box.min.z) ||
                    (pos.x > box.max.x && eye.x > box.max.x) ||
                    (pos.z > box.max.z && eye.z > box.max.z))
                {
                    continue;
                }

                f32 dist = calcQuadDistance(&pos, &box);
                if (dist < nearest) {
                    nearest = dist;
                    quadNo = j;
                }
            }
        }

        if (quadNo >= 0) {
            modelDraw(mModels[i], viewMtx[quadNo]);
        }
    }

    j3dSys.reinitGX();
    mirrorZdraw(projection);
    GXSetScissor(scissor[0], scissor[1], scissor[2], scissor[3]);
}

void dMirror_packet_c::draw() {
    if (j3dSys.mDrawMode == 8) {
        return;
    }

    mDoLib_clipper::changeFar(dComIfGd_getView()->far);
    if (!mDoLib_clipper::clip(j3dSys.getViewMtx(), &mMaxVal, &mMinVal)) {
        mainDraw();
    }

    mDoLib_clipper::resetFar();
    reset();
}

daMirror_c::daMirror_c() {
    m_entryModel = &daMirror_c::entryModel;
}

dMirror_packet_c::~dMirror_packet_c() {}

BOOL daMirror_c::createHeap() {
    J3DModelData* modelData = (J3DModelData*)dComIfG_getObjectRes(l_arcName, 4);
    mpModel = mDoExt_J3DModel__create(modelData, 0x80000, 0x11000084);
    if (mpModel == NULL) {
        return false;
    }

    return true;
}

void daMirror_c::setModelMtx() {
    mpModel->setBaseScale(scale);

    mDoMtx_stack_c::transS(current.pos.x, current.pos.y, current.pos.z);
    mDoMtx_stack_c::YrotM(shape_angle.y);
    mDoMtx_stack_c::XrotM(shape_angle.x);
    mDoMtx_stack_c::ZrotM(0x2000);
    mpModel->setBaseTRMtx(mDoMtx_stack_c::get());
}

static int daMirror_create(daMirror_c* i_this) {
    fopAcM_ct(i_this, daMirror_c);
    return i_this->daMirror_c::create();
}

/* HD: two opposite corners of each of the six places */
extern cXyz l_floorCorner[6][2];

int daMirror_c::create() {
    static cXyz const l_mirrorQuad[4] = {
        cXyz(-50.0f, 100.0f, 0.0f),
        cXyz(50.0f, 100.0f, 0.0f),
        cXyz(50.0f, 0.0f, 0.0f),
        cXyz(-50.0f, 0.0f, 0.0f),
    };
    static cXyz const l_mirrorLook(0.0f, 50.0f, 0.0f);

    if (getSw() != 0xFF && !fopAcM_isSwitch(this, getSw())) {
        return cPhs_COMPLEATE_e;
    }

    if (m_myObj != NULL) {
        return cPhs_INIT_e;
    }

    int type = getType();
    if (type == 2) {
        int phase_state = dComIfG_resLoad(this, l_arcName);
        switch (phase_state) {
        default:
            return phase_state;
        case cPhs_COMPLEATE_e:
            if (!fopAcM_entrySolidHeap(this, daMirror_c_createHeap, 0x1540)) {
                return cPhs_ERROR_e;
            }
            break;
        }

        setModelMtx();
        mDoLib_setResTimgObj((ResTIMG*)dComIfG_getObjectRes(l_arcName, 7), &mPacket.getTexObj(), 0,
                             NULL);
        Vec src[4] = {
            {-72.5f, 145.0f, 0.0f},
            {72.5f, 145.0f, 0.0f},
            {72.5f, 0.0f, 0.0f},
            {-72.5f, 0.0f, 0.0f},
        };
        mDoMtx_stack_c::scaleS(scale);
        mDoMtx_stack_c::revConcat(mpModel->getBaseTRMtx());
        cMtx_multVecArray(mDoMtx_stack_c::get(), src, mPacket.getQuad(), 4);
        mPacket.getViewScale().set(-1.0f, 1.0f, 1.0f);
    } else {
        if (type == 1) {
            if (strcmp(dComIfGp_getStartStageName(), "F_SP117") == 0 &&
                dComIfGp_getStartStageRoomNo() == 2)
            {
                // HD: here the floor reflects in six places of its own
                mPacket.getViewScale().set(1.0f, -1.0f, 1.0f);
                mPacket.setQuadCount(6);
                cXyz* quad = mPacket.getQuad();
                for (int i = 0; i < 6; i++, quad += 4) {
                    const cXyz& p0 = l_floorCorner[i][0];
                    const cXyz& p1 = l_floorCorner[i][1];
                    quad[0].set(p0.x, p0.y, p0.z);
                    quad[1].set(p1.x, p0.y, p0.z);
                    quad[2].set(p1.x, p0.y, p1.z);
                    quad[3].set(p0.x, p0.y, p1.z);
                }

                m_myObj = this;
                mPacket.calcMinMax();
                mDoMtx_stack_c::multVec(&l_mirrorLook, &eyePos);
                return cPhs_COMPLEATE_e;
            }

            scale *= 10.0f;
            mPacket.getViewScale().set(1.0, -1.0, 1.0);
        } else {
            if (type == 3) {
                int phase_state = dComIfG_resLoad(this, l_arcName2);
                switch (phase_state) {
                default:
                    return phase_state;
                case cPhs_COMPLEATE_e:
                    mDoLib_setResTimgObj((ResTIMG*)dComIfG_getObjectRes(l_arcName2, 0x25),
                                         &mPacket.getTexObj(), 0, NULL);
                    break;
                }
            }

            mPacket.getViewScale().set(-1.0f, 1.0f, 1.0f);
        }

        mDoMtx_stack_c::transS(current.pos.x, current.pos.y, current.pos.z);
        mDoMtx_stack_c::YrotM(shape_angle.y);
        mDoMtx_stack_c::XrotM(shape_angle.x);
        mDoMtx_stack_c::scaleM(scale.x, scale.y, scale.z);
        mDoMtx_stack_c::multVecArray(l_mirrorQuad, mPacket.getQuad(), 4);
    }

    m_myObj = this;
    mPacket.calcMinMax();
    mDoMtx_stack_c::multVec(&l_mirrorLook, &eyePos);
    return cPhs_COMPLEATE_e;
}

int daMirror_c::Delete() {
    int type = getType();
    if (type == 2) {
        dComIfG_resDelete(this, l_arcName);
    } else if (type == 3) {
        dComIfG_resDelete(this, l_arcName2);
    }

    m_myObj = NULL;
    return 1;
}

static int daMirror_Delete(daMirror_c* i_this) {
    return i_this->Delete();
}

static int daMirror_execute(daMirror_c* i_this) {
    return i_this->execute();
}

int daMirror_c::execute() {
    if (this != m_myObj) {
        if (m_myObj == NULL) {
            if (create() == cPhs_ERROR_e) {
                fopAcM_delete(this);
            }
        }

        return 1;
    }

    daPy_py_c* player = daPy_getLinkPlayerActorClass();
    JUT_ASSERT(0, player != NULL);

    if (mPacket.getViewScale().y > 0.0f && player->getKandelaarFlamePos() &&
        fopAcM_searchActorDistance2(this, player) < 40000.0f)
    {
        if (fopAcM_seenActorAngleY(this, player) < 0x4000) {
            daPy_py_c::setLookPos(&eyePos);
        }
    }

    return 1;
}

int daMirror_c::draw() {
    if (this != daMirror_c::m_myObj) {
        return 1;
    }

    if (mpModel != NULL) {
        g_env_light.settingTevStruct(0x10, &current.pos, &tevStr);
        g_env_light.setLightTevColorType(mpModel, &tevStr);
        mDoExt_modelUpdateDL(mpModel);
    }

    dComIfGd_getOpaListMirror()->entryImm(&mPacket, 0);
    return 1;
}

static int daMirror_draw(daMirror_c* i_this) {
    return i_this->draw();
}

int daMirror_c::entryModel(J3DModel* i_model) {
    return mPacket.entryModel(i_model);
}

static actor_method_class daMirror_METHODS = {
    (process_method_func)daMirror_create,  (process_method_func)daMirror_Delete,
    (process_method_func)daMirror_execute, (process_method_func)NULL,
    (process_method_func)daMirror_draw,
};

actor_process_profile_definition g_profile_MIRROR = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 7,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_MIRROR_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daMirror_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_MIRROR_e,
    /* Actor SubMtd */ &daMirror_METHODS,
    /* Status       */ fopAcStts_UNK_0x40000_e | fopAcStts_NOPAUSE_e,
    /* Group        */ fopAc_UNK_GROUP_5_e,
    /* Cull Type    */ fopAc_CULLBOX_0_e,
};
