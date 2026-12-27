/**
 * d_chain_packet.cpp
 * HD: draws a chain of single links along a line of points
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_chain_packet.h"
#include "d/actor/d_grass.h"
#include "d/d_kankyo.h"
#include "m_Do/m_Do_mtx.h"
#include <revolution/kpad.h>

// the model of a link, in the game's data
extern Vec l_chainPos[];
extern Vec2 l_chainTexCoord[];
extern u8 l_chainMatDL[0x80];
extern u8 l_chainDL[0x60];

// the rotation that turns the Z axis to a direction
void dChain_getDirectionQuat(Quaternion* o_quat, const cXyz* i_direction);

int dChain_packet_c::m_users;

dChain_packet_c::~dChain_packet_c() {
    m_users--;
    if (m_users == 0) {
        GXHD_setDisplayListTexture(l_chainMatDL, 0, 0xffffff);
    }
}

void dChain_packet_c::draw() {
    static const GXColor kColor = {255, 255, 255, 255};

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetArray(GX_VA_POS, l_chainPos, sizeof(Vec));
    GXSetArray(GX_VA_TEX0, l_chainTexCoord, sizeof(Vec2));
    dKy_GxFog_tevstr_set(mpTevStr);
    GXCallDisplayList(l_chainMatDL, sizeof(l_chainMatDL));

    GXColorS10 color;
    color.r = mpTevStr->AmbCol.r;
    color.g = mpTevStr->AmbCol.g;
    color.b = mpTevStr->AmbCol.b;
    color.a = mpTevStr->AmbCol.a;
    GXSetTevColorS10(GX_TEVREG0, color);
    GXSetTevColor(GX_TEVREG1, kColor);
    GXSetCurrentMtx(GX_PNMTX0);

    const f32 linkLength = 6.75f * mScale.z;
    cXyz* point = mpPoint;
    cXyz pos = *point;
    point++;
    s16 angle = 0;  // every link is turned by a quarter against the last one
    for (int i = 0; i < mPointNum - 1; i++, point++) {
        cXyz direction = *point - pos;
        f32 length = direction.abs();
        if (direction.normalizeRS()) {
            Quaternion quat;
            dChain_getDirectionQuat(&quat, &direction);
            while (length > 0.0f) {
                mDoMtx_stack_c::transS(pos.x, pos.y, pos.z);
                mDoMtx_stack_c::quatM(&quat);
                mDoMtx_stack_c::ZrotM(angle);
                mDoMtx_stack_c::scaleM(mScale.x, mScale.y, mScale.z);
                mDoMtx_stack_c::revConcat(j3dSys.getViewMtx());
                GXLoadPosMtxImm(mDoMtx_stack_c::get(), GX_PNMTX0);
                GXCallDisplayList(l_chainDL, sizeof(l_chainDL));
                pos += direction * linkLength;
                length -= linkLength;
                angle += 0x4000;
            }
        }
    }
}
