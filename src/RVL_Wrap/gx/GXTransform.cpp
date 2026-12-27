/*
 * HD: matrices. They stay here until the next draw, which gives the ones its shader uses to GX2 as registers.
 */
#include <RVL_Wrap/GXHD.h>
#include <cstring>

extern "C" {

void GXSetProjection(const f32 i_mtx[4][4], GXProjectionType) {
    GXHD_xfDirty |= memcmp(i_mtx, GXHD_projection, sizeof(Mtx44)) != 0;
    PSMTX44Copy(i_mtx, GXHD_projection);
}

void GXSetProjectionv(const f32* i_param) {
    GXHD_xfDirty = 1;
    GXHD_makeProjection(i_param, GXHD_projection);
}

static inline void copyMatrix(const f32 i_mtx[3][4], f32 o_mtx[3][4], int i_rows) {
    for (int i = 0; i < i_rows; i++) {
        for (int j = 0; j < 4; j++) {
            o_mtx[i][j] = i_mtx[i][j];
        }
    }
}

void GXLoadPosMtxImm(const f32 i_mtx[3][4], u32 i_id) {
    copyMatrix(i_mtx, GXHD_matrix[i_id / 3], 3);
}

void GXLoadPosMtxIndx(u16 i_index, u32 i_id) {
    u32 offset = i_index * GXHD_arrayStride[GX_POS_MTX_ARRAY];
    GXLoadPosMtxImm((const f32(*)[4])((const u8*)GXHD_array[GX_POS_MTX_ARRAY] + offset), i_id);
}

void GXLoadNrmMtxImm(const f32 i_mtx[3][4], u32 i_id) {
    f32(*mtx)[4] = GXHD_nrmMatrix[i_id / 3];
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            mtx[i][j] = i_mtx[i][j];
        }
        mtx[i][3] = 0.0f;
    }
}

void GXLoadNrmMtxImm3x3(const f32 i_mtx[3][3], u32 i_id) {
    f32(*mtx)[4] = GXHD_nrmMatrix[i_id / 3];
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            mtx[i][j] = i_mtx[i][j];
        }
        mtx[i][3] = 0.0f;
    }
}

void GXLoadNrmMtxIndx3x3(u16 i_index, u32 i_id) {
    if (GXHD_array[GX_NRM_MTX_ARRAY] != NULL) {
        u32 offset = i_index * GXHD_arrayStride[GX_NRM_MTX_ARRAY];
        GXLoadNrmMtxImm3x3((const f32(*)[3])((const u8*)GXHD_array[GX_NRM_MTX_ARRAY] + offset), i_id);
    }
}

void GXSetCurrentMtx(u32 i_id) {
    GXHD_currentMtx = i_id;
}

void GXLoadTexMtxImm(const f32 i_mtx[][4], u32 i_id, GXTexMtxType i_type) {
    f32(*mtx)[4] = GXHD_matrix[i_id / 3];
    if (i_type == GX_MTX3x4) {
        copyMatrix(i_mtx, mtx, 3);
    } else {
        copyMatrix(i_mtx, mtx, 2);
        mtx[2][0] = 0.0f;
        mtx[2][1] = 0.0f;
        mtx[2][2] = 0.0f;
        mtx[2][3] = 1.0f;
    }
}

void GXLoadTexMtxIndx(u16 i_index, u32 i_id, GXTexMtxType i_type) {
    u32 offset = i_index * GXHD_arrayStride[GX_TEX_MTX_ARRAY];
    GXLoadTexMtxImm((const f32(*)[4])((const u8*)GXHD_array[GX_TEX_MTX_ARRAY] + offset), i_id, i_type);
}

}
