/*
 * HD: matrices. They stay here until the next draw, which gives the ones its shader uses to GX2 as registers.
 */
#include <RVL_Wrap/GXHD.h>
#include <cstring>

/* where the game's 640 x 456 picture is shown: 1920 x 1080 on the television, 854 x 480 on the GamePad */
static inline s32 toTvX(s32 i_x) { return (f32)i_x * 1920.0f / 640.0f + 0.5f; }
static inline s32 toTvY(s32 i_y) { return (f32)i_y * 1080.0f / 456.0f + 0.5f; }
static inline s32 toPadX(s32 i_x) { return (f32)i_x * 854.0f / 640.0f + 0.5f; }
static inline s32 toPadY(s32 i_y) { return (f32)i_y * 480.0f / 456.0f + 0.5f; }

enum { OPTION_REAL_SIZE = 0 };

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

void GXProject(f32 i_x, f32 i_y, f32 i_z, const f32 i_mtx[3][4], const f32* i_projection, const f32* i_viewport,
               f32* o_x, f32* o_y, f32* o_z) {
    Vec pos = {i_x, i_y, i_z};
    Vec view;
    Vec screen;
    Mtx44 projection;
    PSMTXMultVec(i_mtx, &pos, &view);
    GXHD_makeProjection(i_projection, projection);
    PSMTX44MultVec(projection, &view, &screen);
    f32 width = 0.5f * i_viewport[2];
    f32 height = 0.5f * i_viewport[3];
    f32 depth = 0.5f * i_viewport[5];
    *o_x = screen.x * width + i_viewport[0] + width;
    *o_y = i_viewport[1] - screen.y * height + height;
    *o_z = screen.z * depth + i_viewport[4] + depth;
}

extern f32 GXHD_viewportX, GXHD_viewportY, GXHD_viewportWidth, GXHD_viewportHeight, GXHD_viewportNear, GXHD_viewportFar;
extern u32 GXHD_scissorLeft, GXHD_scissorTop, GXHD_scissorWidth, GXHD_scissorHeight;

void GXSetViewport(f32 i_left, f32 i_top, f32 i_width, f32 i_height, f32 i_near, f32 i_far) {
    GXHD_viewportX = i_left;
    GXHD_viewportY = i_top;
    GXHD_viewportWidth = i_width;
    GXHD_viewportHeight = i_height;
    GXHD_viewportNear = i_near;
    GXHD_viewportFar = i_far;
    if (GXHD_getOption(OPTION_REAL_SIZE)) {
        GX2SetViewport(i_left, i_top, i_width, i_height, i_near, i_far);
    } else if (dHd_getDrawScreen() == 1) {
        GX2SetViewport(toPadX(i_left), toPadY(i_top), toPadX(i_width), toPadY(i_height), i_near, i_far);
    } else {
        GX2SetViewport(toTvX(i_left), toTvY(i_top), toTvX(i_width), toTvY(i_height), i_near, i_far);
    }
}

void GXSetScissor(u32 i_left, u32 i_top, u32 i_width, u32 i_height) {
    GXHD_scissorLeft = i_left;
    GXHD_scissorTop = i_top;
    GXHD_scissorWidth = i_width;
    GXHD_scissorHeight = i_height;
    if (GXHD_getOption(OPTION_REAL_SIZE)) {
        GX2SetScissor(i_left, i_top, i_width, i_height);
        return;
    }
    if (i_left + i_width > 640) {
        i_width = 640 - i_left;
    }
    if (i_top + i_height > 456) {
        i_height = 456 - i_top;
    }
    if (dHd_getDrawScreen() == 1) {
        GX2SetScissor(toPadX(i_left), toPadY(i_top), toPadX(i_width), toPadY(i_height));
    } else {
        GX2SetScissor(toTvX(i_left), toTvY(i_top), toTvX(i_width), toTvY(i_height));
    }
}

void GXSetClipMode(GXClipMode) {}

}
