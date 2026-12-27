/*
 * HD: right before a draw the state that the setters collected becomes a shader, uniform blocks and textures.
 */
#include <RVL_Wrap/GXHDSystem.h>

enum { TEX_USE_NUM = 20, NO_TEXTURE = 0xFF, INDIRECT_TEXTURE = 0x400, INVALIDATE_UNIFORM_BLOCK = 0x44 };

extern "C" {

/* what the shader was chosen for */
extern int GXHD_drawNormal;
extern int GXHD_drawColors;
extern int GXHD_drawTexCoords;
extern int GXHD_drawMtxMode;
extern u32 GXHD_drawTexMtx;  // two bits by texture coordinate: a vertex has its number of a texture matrix
/* one instance after the other in a buffer, or the positions of a model that is bent by the processor */
extern const void* GXHD_instanceArray;
extern u32 GXHD_instanceStride;
extern u32 GXHD_lastInstanceStride;
extern u32 GXHD_instanceFlags;
extern u32 GXHD_lastInstanceFlags;
extern u32 GXHD_instanceNum;
/* a finished block of matrices instead of GXHD_matrix */
extern const void* GXHD_matrixBlock;
extern u32 GXHD_matrixBlockSize;

/* what the shader numbers itself: matrices of the texture coordinates, lights, textures with their coordinate */
extern u32 GXHD_usedMtxNum;
extern u32 GXHD_usedMtx[24];
extern u32 GXHD_usedLightNum;
extern u32 GXHD_usedLight[8];
extern u32 GXHD_usedTexture[TEX_USE_NUM];
extern u32 GXHD_stageTexture[16];
extern u32 GXHD_rawTextures;  // bits: these textures move others and are read as they are
extern u32 GXHD_rawTexMode;

/* the values for the shader's uniform blocks */
extern Mtx GXHD_posMtx;
extern f32 GXHD_stageKColor[16][4];
extern f32 GXHD_stageIndMtx[8][2][4];

extern GX2Sampler GXHD_sampler[8];
/* the game's texture filters can be replaced (from 6 and 3 on: not) */
extern u8 GXHD_isLodBias;
extern int GXHD_lodBias;

extern const u32 GXHD_xyFilter[8];
extern const u32 GXHD_mipFilter[8];
extern const u32 GXHD_anisoTable[4];
extern const u32 GXHD_clampTable[4];

void GXHD_copyIndMtx(f32 o_mtx[2][4], const f32 i_mtx[2][4]) {
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 4; j++) {
            o_mtx[i][j] = i_mtx[i][j];
        }
    }
}

void GXHD_copyPosMtx(Mtx o_mtx, const Mtx i_mtx) {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 4; j++) {
            o_mtx[i][j] = i_mtx[i][j];
        }
    }
}

/* the constant colour of a stage: an eighth of white, one of the four colours or one of their channels */
void GXHD_getStageKColor(f32* o_color, u32 i_stage) {
    u32 sel = GXHD_tevKColorSel[i_stage];
    if (sel < 8) {
        o_color[0] = o_color[1] = o_color[2] = 1.0f - sel * 0.125f;
    } else if (sel >= GX_TEV_KCSEL_K0 && sel < GX_TEV_KCSEL_K0_R) {
        const f32* color = GXHD_tevKColor[sel - GX_TEV_KCSEL_K0];
        o_color[0] = color[0];
        o_color[1] = color[1];
        o_color[2] = color[2];
    } else if (sel >= GX_TEV_KCSEL_K0_R && sel < 32) {
        o_color[0] = o_color[1] = o_color[2] = GXHD_tevKColor[sel & 3][(sel - GX_TEV_KCSEL_K0_R) >> 2];
    }

    sel = GXHD_tevKAlphaSel[i_stage];
    if (sel < 8) {
        o_color[3] = 1.0f - sel * 0.125f;
    } else if (sel >= GX_TEV_KASEL_K0_R && sel < 32) {
        o_color[3] = GXHD_tevKColor[sel & 3][(sel - GX_TEV_KASEL_K0_R) >> 2];
    }
}

/* two stages with the same number read the same texture at the same place */
u32 GXHD_getStageTextureId(const GXHD_TevStage* i_stage) {
    u32 id = i_stage->indStage << 8 | i_stage->texMap | i_stage->texCoord << 4;
    if ((s32)i_stage->indStage < 4) {
        id |= i_stage->indFormat << 12 | i_stage->indBias << 16 | i_stage->indMtx << 20 | i_stage->indWrapS << 24 |
              i_stage->indWrapT << 28;
    }
    return id;
}

/* the shader's number for a texture matrix */
u32 GXHD_useMtx(u32 i_vertexMtx, u32 i_mtx, u32* io_list, u32* io_num) {
    if (GXHD_drawMtxMode != 0 && i_vertexMtx != 0) {
        return 0x100 - i_vertexMtx;
    }
    if (i_mtx == GX_IDENTITY || i_mtx == GX_PTIDENTITY) {
        return 0;
    }
    for (u32 i = 0; i < *io_num; i++) {
        if (io_list[i] == i_mtx) {
            return i + 1;
        }
    }
    io_list[*io_num] = i_mtx;
    return ++*io_num;
}

static inline u8 getSwap(u32 i_table) {
    const u8* swap = GXHD_swapTable[i_table];
    return swap[0] | swap[1] << 2 | swap[2] << 4 | swap[3] << 6;
}

static inline u8 getTexSrc(u32 i_src, int i_normal, u32 i_texCoords) {
    bool isThere;
    if (i_src == GX_TG_POS) {
        isThere = true;
    } else if (i_src == GX_TG_NRM) {
        isThere = i_normal != 0;
    } else {
        isThere = (i_src >= GX_TG_TEX0 && i_src < GX_TG_TEX0 + i_texCoords) || i_src == GX_TG_COLOR0 ||
                  i_src == GX_TG_COLOR1;
    }
    return isThere ? i_src : 0xFF;
}

/* TRUE: the texture is there already */
static inline bool findTexture(u32 i_stage, u32 i_id, u32 i_num) {
    for (u32 i = 0; i < i_num; i++) {
        if (GXHD_usedTexture[i] == i_id) {
            GXHD_stageTexture[i_stage] = i;
            return i != TEX_USE_NUM;
        }
    }
    GXHD_stageTexture[i_stage] = TEX_USE_NUM;
    return false;
}

static inline void addTexture(u32 i_no, u32 i_id, u32 i_coord, int i_normal, u32 i_texCoords) {
    const GXHD_TexGen& gen = GXHD_texGen[i_coord];
    GXHD_KeyTexture& texture = GXHD_shaderKey.texture[i_no];
    texture.src = getTexSrc(gen.src, i_normal, i_texCoords);
    texture.mtx = GXHD_useMtx(GXHD_drawTexMtx >> (i_coord * 2) & 3, gen.mtx, GXHD_usedMtx, &GXHD_usedMtxNum);
    texture.postMtx = GXHD_useMtx(0, gen.postMtx, GXHD_usedMtx, &GXHD_usedMtxNum);
    texture.func = gen.func;
    GXHD_usedTexture[i_no] = i_id;
}

static inline bool isIndirect(const GXHD_TevStage& i_stage) {
    return i_stage.indStage < GXHD_numIndStages && i_stage.indMtx != 0;
}

/* makes the key of the state and looks for its shader */
void GXHD_chooseShader(int i_normal, int i_colors, u32 i_texCoords) {
    u32 num = 0;
    u32 indNum = 0;
    GXHD_usedMtxNum = 0;
    GXHD_rawTextures = 0;
    GXHD_countDraw(1);

    /* the textures that move others come first */
    for (u32 i = 0; i < GXHD_shaderKey.numTevStages; i++) {
        GXHD_TevStage& stage = GXHD_tevStage[i];
        if (isIndirect(stage)) {
            if (stage.texCoord >= GXHD_numTexGens) {
                stage.texCoord = 0;
                stage.indWrapS = GX_ITW_0;
                stage.indWrapT = GX_ITW_0;
            }
            const u32* order = GXHD_indTexOrder[stage.indStage];
            u32 id = order[1] | INDIRECT_TEXTURE | order[0] << 4;
            if (!findTexture(i, id, num)) {
                addTexture(num, id, order[0], i_normal, i_texCoords);
                if ((s32)stage.indWrapS % 6 != 0 || (s32)stage.indWrapT % 6 != 0) {
                    GXHD_rawTextures |= 1 << num;
                }
                GXHD_stageTexture[i] = num++;
            }
        } else if ((s32)stage.texMap < GX_MAX_TEXMAP && stage.texCoord < GXHD_numTexGens) {
            u32 id = GXHD_getStageTextureId(&stage);
            if (!findTexture(i, id, num)) {
                addTexture(num, id, stage.texCoord, i_normal, i_texCoords);
                GXHD_stageTexture[i] = num++;
            }
        } else {
            GXHD_stageTexture[i] = NO_TEXTURE;
        }
        GXHD_shaderKey.tev[i].texSwap = getSwap(GXHD_texSwap[i]);
        GXHD_shaderKey.tev[i].rasSwap = getSwap(GXHD_rasSwap[i]);
    }

    /* then those that are moved */
    if (GXHD_numIndStages != 0) {
        for (u32 i = 0; i < GXHD_shaderKey.numTevStages; i++) {
            const GXHD_TevStage& stage = GXHD_tevStage[i];
            u32 indTexture = GXHD_stageTexture[i];
            if (indTexture == NO_TEXTURE || !isIndirect(stage)) {
                continue;
            }
            u32 id = GXHD_getStageTextureId(&stage);
            if (!findTexture(i, id, num)) {
                addTexture(num, id, stage.texCoord, i_normal, i_texCoords);
                if (GXHD_rawTextures & 1 << indTexture) {
                    GXHD_rawTextures |= 1 << num;
                }
                GXHD_shaderKey.indStage[indNum].texture = indTexture | stage.indWrapS << 5;
                GXHD_shaderKey.indStage[indNum].format = stage.indFormat << 3 | stage.indBias;
                indNum++;
                GXHD_stageTexture[i] = num++;
            }
        }
    }

    u32 stageNum = GXHD_shaderKey.numTevStages;
    for (u32 i = 0; i < stageNum; i++) {
        GXHD_shaderKey.tev[i].texture = num < GXHD_stageTexture[i] ? num : GXHD_stageTexture[i];
        GXHD_shaderKey.tev[i].color = GXHD_tevStage[i].color;
    }
    /* what the last stage writes is the result, whatever register it names */
    GXHD_shaderKey.tev[(s32)stageNum - 1].colorOp.reg = 0;
    GXHD_shaderKey.tev[(s32)stageNum - 1].alphaOp.reg = 0;

    GXHD_shaderKey.instance = GXHD_instanceFlags;
    GXHD_shaderKey.numTextures = num;
    GXHD_shaderKey.numIndStages = indNum;
    GXHD_shaderKey.vertex = i_normal | i_colors << 1 | i_texCoords << 3 | (GXHD_instanceFlags != 0 ? 0x80 : 0);
    GXHD_shaderKey.channels = 0;
    GXHD_shaderKey.mtxMode = GXHD_drawMtxMode;

    GXHD_usedLightNum = 0;
    for (u32 i = 0; i < 4; i++) {
        if ((i & 1) >= GXHD_numChans) {
            continue;
        }
        GXHD_shaderKey.channels |= (GXHD_chanEnable[i] | GXHD_chanMatSrc[i] << 4) << i;
        if (!GXHD_chanEnable[i]) {
            continue;
        }
        u32 lights = 0;
        for (u32 light = 0; GXHD_chanLights[i] >> light != 0; light++) {
            if (GXHD_chanLights[i] & 1 << light) {
                u32 no = 0;
                while (no < GXHD_usedLightNum && GXHD_usedLight[no] != light) {
                    no++;
                }
                if (no >= GXHD_usedLightNum) {
                    GXHD_usedLight[GXHD_usedLightNum++] = light;
                }
                lights |= 1 << no;
            }
        }
        GXHD_shaderKey.channel[i].lights = lights;
        GXHD_shaderKey.channel[i].ctrl = GXHD_chanCtrl[i];
    }

    GXHD_Shader* shader = ((GXHD_ShaderTable*)GXHD_copyShaders)->find(GXHD_shaderKey);
    if (shader == NULL || !shader->isReady) {
        GXHD_shaderReady = false;
        return;
    }
    const GX2FetchShader* fetchShader = NULL;
    if (GXHD_instanceStride != 0 && GXHD_instanceFlags == 0) {
        fetchShader = shader->deformFetchShader[GXHD_instanceStride != 12];
    }
    shader->bind(fetchShader);
    GXHD_shaderReady = true;
}

/* the numbers of GXHD_TexObj::mode in GX2's words */
void GXHD_makeSampler(GX2Sampler* o_sampler, u32 i_mode) {
    GX2InitSamplerClamping(o_sampler, GXHD_clampTable[i_mode & 3], GXHD_clampTable[i_mode >> 2 & 3], 2);
    u32 min = i_mode >> 5 & 7;
    GX2InitSamplerXYFilter(o_sampler, GXHD_xyFilter[i_mode >> 4 & 1], GXHD_xyFilter[min],
                           GXHD_anisoTable[i_mode >> 8 & 3]);
    GX2InitSamplerZMFilter(o_sampler, GX2_TEX_Z_FILTER_POINT, GXHD_mipFilter[min]);
    GX2InitSamplerLOD(o_sampler, 0.0f, 15.999f, (s8)(i_mode >> 10) * 0.1f);
}

/* the graphics chip reads the uniform blocks the other way round */
static inline void copySwapped(void* o_dst, const void* i_src, u32 i_wordNum) {
    for (u32 i = 0; i < i_wordNum; i++) {
        ((u32*)o_dst)[i] = __builtin_bswap32(((const u32*)i_src)[i]);
    }
}

static inline u8* allocBlock(u32 i_size) {
    u8* block = (u8*)GXHD_allocFrame((i_size + 0x1F) & ~0x1F, 0x100);
    DCZeroRange(block, i_size);
    return block;
}

static inline void setVertexBlock(u32 i_no, void* i_block, u32 i_size, int i_kind) {
    GX2Invalidate(INVALIDATE_UNIFORM_BLOCK, i_block, i_size);
    GX2SetVertexUniformBlock(i_no, i_size, i_block);
    GXHD_countDraw(i_kind);
}


static inline void copyVec(void* o_dst, const Vec& i_src) { copySwapped(o_dst, &i_src, 3); }

void GXHD_flushState(int i_normal, int i_colors, int i_texCoords, int i_mtxMode, int i_texMtx) {
    GXHD_shaderDirty |= GXHD_drawNormal != i_normal || GXHD_drawColors != i_colors ||
                        GXHD_drawTexCoords != i_texCoords || GXHD_drawMtxMode != i_mtxMode ||
                        GXHD_drawTexMtx != (u32)i_texMtx || GXHD_lastInstanceStride != GXHD_instanceStride ||
                        GXHD_lastInstanceFlags != GXHD_instanceFlags;
    GXHD_drawNormal = i_normal;
    GXHD_drawColors = i_colors;
    GXHD_drawTexCoords = i_texCoords;
    GXHD_drawMtxMode = i_mtxMode;
    GXHD_drawTexMtx = i_texMtx;
    GXHD_lastInstanceStride = GXHD_instanceStride;
    GXHD_lastInstanceFlags = GXHD_instanceFlags;
    GXHD_countDraw(0);
    if (GXHD_shaderDirty) {
        GXHD_chooseShader(i_normal, i_colors, i_texCoords);
        GXHD_shaderDirty = 0;
    }

    const GXHD_ShaderKey& key = GXHD_shaderKey;
    for (u32 i = 0; i < key.numTevStages; i++) {
        GXHD_getStageKColor(GXHD_stageKColor[i], i);
    }
    int indNum = 0;
    int lastTexture = -1;
    for (int i = 0; i < key.numTevStages; i++) {
        const GXHD_TevStage& stage = GXHD_tevStage[i];
        int texture = GXHD_stageTexture[i];
        if (texture != NO_TEXTURE && isIndirect(stage) && texture > lastTexture) {
            lastTexture = texture;
            f32(*mtx)[4] = GXHD_stageIndMtx[indNum];
            GXHD_copyIndMtx(mtx, GXHD_indTexMtx[stage.indMtx & 3]);
            /* the movement is counted in pixels of the texture */
            mtx[0][3] = 1.0f / (f32)(GXHD_texSize[stage.texMap] >> 16);
            mtx[1][3] = 1.0f / (f32)(GXHD_texSize[stage.texMap] & 0xFFFF);
            indNum++;
        }
    }
    GXHD_copyPosMtx(GXHD_posMtx, GXHD_matrix[GXHD_currentMtx / 3]);

    /* vertex shader, 1: projection, colours, fog */
    if (GXHD_xfDirty) {
        GXHD_xfDirty = 0;
        u8* block = allocBlock(0xA0);
        copySwapped(block, GXHD_projection, 0xA0 / 4);
        if (GXHD_isMirror) {
            /* the signs */
            ((u32*)block)[0] ^= 0x80;
            ((u32*)block)[3] ^= 0x80;
        }
        setVertexBlock(1, block, 0xA0, 2);
    }

    /* 2: the matrix, or all that the vertices choose from */
    if (key.mtxMode != 0) {
        if (GXHD_matrixBlock != NULL) {
            GX2SetVertexUniformBlock(2, GXHD_matrixBlockSize, GXHD_matrixBlock);
            GXHD_countDraw(4);
        } else {
            u32 size = i_mtxMode * sizeof(Mtx);
            u8* block = allocBlock(size);
            copySwapped(block, GXHD_matrix, size / 4);
            setVertexBlock(2, block, size, 4);
        }
    } else {
        u8* block = allocBlock(0x40);
        copySwapped(block, GXHD_posMtx, sizeof(Mtx) / 4);
        setVertexBlock(2, block, sizeof(Mtx), 3);
    }

    /* 3: matrices of the texture coordinates */
    if (GXHD_usedMtxNum != 0) {
        u32 size = GXHD_usedMtxNum * sizeof(Mtx);
        u8* block = allocBlock(size);
        for (u32 i = 0; i < GXHD_usedMtxNum; i++) {
            copySwapped(block + i * sizeof(Mtx), GXHD_matrix[GXHD_usedMtx[i] / 3], sizeof(Mtx) / 4);
        }
        setVertexBlock(3, block, size, 5);
    } else {
        GX2SetVertexUniformBlock(3, 0, NULL);
    }

    /* 4: lights */
    if (GXHD_usedLightNum != 0) {
        u32 size = GXHD_usedLightNum * 0x50;
        u8* block = allocBlock(size);
        for (u32 i = 0; i < GXHD_usedLightNum; i++) {
            const GXHD_LightObj& light = GXHD_light[GXHD_usedLight[i]];
            u8* p = block + i * 0x50;
            f32 color[4] = {light.color.r * (1.0f / 255.0f), light.color.g * (1.0f / 255.0f),
                            light.color.b * (1.0f / 255.0f), light.color.a * (1.0f / 255.0f)};
            copySwapped(p, color, 4);
            copyVec(p + 0x10, light.pos);
            copyVec(p + 0x20, light.dir);
            copyVec(p + 0x30, light.cosAttn);
            copyVec(p + 0x40, light.distAttn);
        }
        setVertexBlock(4, block, size, 6);
    } else {
        GX2SetVertexUniformBlock(4, 0, NULL);
    }

    /* pixel shader, 1: registers, constants by stage, matrices of indirect textures, references of the alpha test */
    u32 constSize = key.numTevStages * 16;
    u32 indSize = key.numIndStages * 32;
    u32 alphaSize = key.alphaCompare != 0x3F ? 16 : 0;
    u32 pixelSize = 0x40 + constSize + indSize + alphaSize;
    u8* pixel = allocBlock(pixelSize);
    copySwapped(pixel, GXHD_tevColor, 16);
    copySwapped(pixel + 0x40, GXHD_stageKColor, constSize / 4);
    copySwapped(pixel + 0x40 + constSize, GXHD_stageIndMtx, indSize / 4);
    copySwapped(pixel + 0x40 + constSize + indSize, GXHD_alphaRef, alphaSize / 4);
    GX2Invalidate(INVALIDATE_UNIFORM_BLOCK, pixel, pixelSize);
    GX2SetPixelUniformBlock(1, pixelSize, pixel);
    GXHD_countDraw(7);

    for (u32 i = 0; i < key.numTextures; i++) {
        u32 map = GXHD_usedTexture[i] & 0xF;
        if (GXHD_boundTexture[i] != GXHD_texture[map]) {
            GX2SetPixelTexture(GXHD_texture[map], i);
            GXHD_boundTexture[i] = GXHD_texture[map];
        }

        u32 mode = GXHD_rawTexMode;
        if (!(GXHD_rawTextures >> i & 1)) {
            mode = GXHD_texMode[map];
            if ((u32)GXHD_fetchMode <= GX_LIN_MIP_LIN && (mode >> 5 & 7) <= GX_LIN_MIP_LIN) {
                mode = (mode & ~0xE0) | GXHD_fetchMode << 5;
            }
            if ((u32)GXHD_fetchOption <= GX_ANISO_4 && (mode >> 8 & 3) <= GX_ANISO_4) {
                mode = (mode & ~0x300) | GXHD_fetchOption << 8;
            }
            if (GXHD_isLodBias) {
                mode = (mode & ~0x3FC00) | (GXHD_lodBias / 10 & 0xFF) << 10;
            }
        }
        if (GXHD_boundTexMode[i] != mode) {
            GXHD_makeSampler(&GXHD_sampler[i], mode);
            GX2SetPixelSampler(&GXHD_sampler[i], i);
            GXHD_boundTexMode[i] = mode;
        }
    }
}

void GXHD_initState() {
    for (u32 i = 0; i < 8; i++) {
        GX2InitSampler(&GXHD_sampler[i], 0, 0);
        GXHD_boundTexMode[i] = 0xFFFFFFFF;
        GXHD_boundTexture[i] = NULL;
    }
}

void GXHD_exitState() {}

void GXHD_setInstanceArray(const void* i_array, u32 i_stride) {
    GXHD_instanceArray = i_array;
    GXHD_instanceStride = i_stride;
}

const void* GXHD_getInstanceArray() { return GXHD_instanceArray; }
u32 GXHD_getInstanceStride() { return GXHD_instanceStride; }

void GXHD_setInstancing(u32 i_flags, u32 i_num) {
    GXHD_instanceFlags = i_flags;
    GXHD_instanceNum = i_num >= 1 ? i_num : 1;
}

u32 GXHD_getInstanceFlags() { return GXHD_instanceFlags; }
u32 GXHD_getInstanceNum() { return GXHD_instanceNum; }

void GXHD_setMatrixBlock(const void* i_block, u32 i_size) {
    GXHD_matrixBlock = i_block;
    GXHD_matrixBlockSize = i_size;
}

void GXHD_setMirror(bool i_isMirror) {
    GXHD_xfDirty |= i_isMirror != GXHD_isMirror;
    GXHD_isMirror = i_isMirror;
}

/* buffers to draw into: the colour with a second size when it is copied without its samples */
void GXHD_initColorBufferSurface(GX2ColorBuffer* o_buffer, u32 i_width, u32 i_height, u32 i_format, u32 i_aa) {
    o_buffer->surface.dim = GX2_SURFACE_DIM_TEXTURE_2D;
    o_buffer->surface.width = i_width;
    o_buffer->surface.height = i_height;
    o_buffer->surface.depth = 1;
    o_buffer->surface.mipLevels = 1;
    o_buffer->surface.format = i_format;
    o_buffer->surface.aa = i_aa;
    o_buffer->surface.mipmaps = NULL;
    o_buffer->surface.tileMode = GX2_TILE_MODE_DEFAULT;
    o_buffer->surface.swizzle = 0;
    o_buffer->viewMip = 0;
    o_buffer->viewFirstSlice = 0;
    o_buffer->viewNumSlices = 1;
    GX2CalcSurfaceSizeAndAlignment(&o_buffer->surface);
    GX2InitColorBufferRegs(o_buffer);
}

void GXHD_initColorBuffer(GX2ColorBuffer* o_buffer, u32 i_width, u32 i_height, u32 i_format, u32 i_aa) {
    o_buffer->surface.use = 0x80000003;
    GXHD_initColorBufferSurface(o_buffer, i_width, i_height, i_format, i_aa);
    if (o_buffer->surface.aa != i_aa) {
        GX2Surface surface = o_buffer->surface;
        surface.aa = i_aa;
        surface.use = GX2_SURFACE_USE_TEXTURE | GX2_SURFACE_USE_COLOR_BUFFER;
        GX2CalcSurfaceSizeAndAlignment(&surface);
        o_buffer->surface.imageSize = surface.imageSize;
        o_buffer->surface.alignment = surface.alignment;
    }
}

void GXHD_initDepthBuffer(GX2DepthBuffer* o_buffer, u32 i_width, u32 i_height, u32 i_format, u32 i_aa) {
    o_buffer->surface.dim = GX2_SURFACE_DIM_TEXTURE_2D;
    o_buffer->surface.width = i_width;
    o_buffer->surface.height = i_height;
    o_buffer->surface.depth = 1;
    o_buffer->surface.mipLevels = 1;
    o_buffer->surface.format = i_format;
    o_buffer->surface.aa = i_aa;
    if (i_format == GX2_SURFACE_FORMAT_UNORM_R24_X8 || i_format == GX2_SURFACE_FORMAT_FLOAT_D24_S8) {
        o_buffer->surface.use = GX2_SURFACE_USE_DEPTH_BUFFER;
    } else {
        o_buffer->surface.use = GX2_SURFACE_USE_DEPTH_BUFFER | GX2_SURFACE_USE_TEXTURE;
    }
    o_buffer->surface.tileMode = GX2_TILE_MODE_DEFAULT;
    o_buffer->surface.swizzle = 0;
    o_buffer->viewMip = 0;
    o_buffer->viewFirstSlice = 0;
    o_buffer->viewNumSlices = 1;
    o_buffer->hiZPtr = NULL;
    o_buffer->hiZSize = 0;
    o_buffer->clearDepth = 1.0f;
    o_buffer->clearStencil = 0;
    GX2CalcSurfaceSizeAndAlignment(&o_buffer->surface);
    GX2InitDepthBufferRegs(o_buffer);
}

}
