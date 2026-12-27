/*
 * HD: the texture stages. All of it is input of the pixel shader: what changes its code marks the shader as
 * out of date, the colours are only registers.
 */
#include <RVL_Wrap/GXHD.h>
#include <cmath>

extern "C" {

void GXSetNumIndStages(u8 i_num) {
    GXHD_store(GXHD_numIndStages, i_num, GXHD_shaderDirty);
}

void GXSetIndTexOrder(GXIndTexStageID i_stage, GXTexCoordID i_coord, GXTexMapID i_map) {
    GXHD_store(GXHD_indTexOrder[i_stage][0], i_coord, GXHD_shaderDirty);
    GXHD_store(GXHD_indTexOrder[i_stage][1], i_map, GXHD_shaderDirty);
}

/* not supported */
void GXSetIndTexCoordScale(GXIndTexStageID, GXIndTexScale, GXIndTexScale) {}

void GXSetIndTexMtx(GXIndTexMtxID i_id, const f32 i_mtx[2][3], s8 i_exp) {
    /* the hardware has five bits for the exponent */
    f32 scale = powf(2.0f, (s32)((u32)i_exp << 27) >> 27);
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 3; j++) {
            GXHD_indTexMtx[i_id][i][j] = i_mtx[i][j] * scale;
        }
    }
}

void GXSetTevIndirect(GXTevStageID i_stage, GXIndTexStageID i_ind, GXIndTexFormat i_format, GXIndTexBiasSel i_bias,
                      GXIndTexMtxID i_mtx, GXIndTexWrap i_wrapS, GXIndTexWrap i_wrapT, GXBool, GXBool,
                      GXIndTexAlphaSel) {
    GXHD_TevStage& stage = GXHD_tevStage[i_stage];
    GXHD_store(stage.indStage, i_ind, GXHD_shaderDirty);
    GXHD_store(stage.indFormat, i_format, GXHD_shaderDirty);
    GXHD_store(stage.indBias, i_bias, GXHD_shaderDirty);
    GXHD_store(stage.indMtx, i_mtx, GXHD_shaderDirty);
    GXHD_store(stage.indWrapS, i_wrapS, GXHD_shaderDirty);
    GXHD_store(stage.indWrapT, i_wrapT, GXHD_shaderDirty);
}

void GXSetTevDirect(GXTevStageID i_stage) {
    GXHD_store(GXHD_tevStage[i_stage].indStage, 4, GXHD_shaderDirty);
}

void GXSetTevColorIn(GXTevStageID i_stage, GXTevColorArg a, GXTevColorArg b, GXTevColorArg c, GXTevColorArg d) {
    u8* in = GXHD_shaderKey.tev[i_stage].colorIn;
    GXHD_store(in[0], a, GXHD_shaderDirty);
    GXHD_store(in[1], b, GXHD_shaderDirty);
    GXHD_store(in[2], c, GXHD_shaderDirty);
    GXHD_store(in[3], d, GXHD_shaderDirty);
}

void GXSetTevColorOp(GXTevStageID i_stage, GXTevOp i_op, GXTevBias i_bias, GXTevScale i_scale, GXBool i_clamp,
                     GXTevRegID i_reg) {
    GXHD_TevOp& op = GXHD_shaderKey.tev[i_stage].colorOp;
    GXHD_store(op.op, i_op, GXHD_shaderDirty);
    GXHD_store(op.reg, i_reg, GXHD_shaderDirty);
    GXHD_store(op.mode, (u8)(i_bias | i_scale << 2 | i_clamp << 4), GXHD_shaderDirty);
}

void GXSetTevAlphaIn(GXTevStageID i_stage, GXTevAlphaArg a, GXTevAlphaArg b, GXTevAlphaArg c, GXTevAlphaArg d) {
    u8* in = GXHD_shaderKey.tev[i_stage].alphaIn;
    GXHD_store(in[0], a, GXHD_shaderDirty);
    GXHD_store(in[1], b, GXHD_shaderDirty);
    GXHD_store(in[2], c, GXHD_shaderDirty);
    GXHD_store(in[3], d, GXHD_shaderDirty);
}

void GXSetTevAlphaOp(GXTevStageID i_stage, GXTevOp i_op, GXTevBias i_bias, GXTevScale i_scale, GXBool i_clamp,
                     GXTevRegID i_reg) {
    GXHD_TevOp& op = GXHD_shaderKey.tev[i_stage].alphaOp;
    GXHD_store(op.op, i_op, GXHD_shaderDirty);
    GXHD_store(op.reg, i_reg, GXHD_shaderDirty);
    GXHD_store(op.mode, (u8)(i_bias | i_scale << 2 | i_clamp << 4), GXHD_shaderDirty);
}

static void setPlainOp(GXTevStageID i_stage) {
    GXSetTevColorOp(i_stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
}

static void setPlainAlphaOp(GXTevStageID i_stage) {
    GXSetTevAlphaOp(i_stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
}

void GXSetTevOp(GXTevStageID i_stage, GXTevMode i_mode) {
    /* the first stage works on the lit colour, the others on what the one before made */
    GXTevColorArg color = i_stage == GX_TEVSTAGE0 ? GX_CC_RASC : GX_CC_CPREV;
    GXTevAlphaArg alpha = i_stage == GX_TEVSTAGE0 ? GX_CA_RASA : GX_CA_APREV;

    switch (i_mode) {
    case GX_MODULATE:
        GXSetTevColorIn(i_stage, GX_CC_ZERO, color, GX_CC_TEXC, GX_CC_ZERO);
        setPlainOp(i_stage);
        GXSetTevAlphaIn(i_stage, GX_CA_ZERO, alpha, GX_CA_TEXA, GX_CA_ZERO);
        setPlainAlphaOp(i_stage);
        break;
    case GX_DECAL:
        GXSetTevColorIn(i_stage, color, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        setPlainOp(i_stage);
        /* HD: always the alpha of the texture, the reference takes the one from before */
        GXSetTevAlphaIn(i_stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        setPlainAlphaOp(i_stage);
        break;
    case GX_BLEND:
        GXSetTevColorIn(i_stage, color, GX_CC_ZERO, GX_CC_TEXC, GX_CC_TEXC);
        setPlainOp(i_stage);
        GXSetTevAlphaIn(i_stage, alpha, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO);
        setPlainAlphaOp(i_stage);
        break;
    case GX_REPLACE:
        GXSetTevColorIn(i_stage, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        setPlainOp(i_stage);
        GXSetTevAlphaIn(i_stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        setPlainAlphaOp(i_stage);
        break;
    case GX_PASSCLR:
        GXSetTevColorIn(i_stage, GX_CC_RASC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        setPlainOp(i_stage);
        GXSetTevAlphaIn(i_stage, GX_CA_RASA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        setPlainAlphaOp(i_stage);
        break;
    }
}

void GXSetTevColor(GXTevRegID i_reg, GXColor i_color) {
    GXHD_tevColor[i_reg][0] = i_color.r * (1.0f / 255.0f);
    GXHD_tevColor[i_reg][1] = i_color.g * (1.0f / 255.0f);
    GXHD_tevColor[i_reg][2] = i_color.b * (1.0f / 255.0f);
    GXHD_tevColor[i_reg][3] = i_color.a * (1.0f / 255.0f);
}

void GXSetTevColorS10(GXTevRegID i_reg, GXColorS10 i_color) {
    GXHD_tevColor[i_reg][0] = i_color.r * (1.0f / 255.0f);
    GXHD_tevColor[i_reg][1] = i_color.g * (1.0f / 255.0f);
    GXHD_tevColor[i_reg][2] = i_color.b * (1.0f / 255.0f);
    GXHD_tevColor[i_reg][3] = i_color.a * (1.0f / 255.0f);
}

/* tests that always give the same result become "always" or "never" */
static void simplifyCompare(u32& io_comp, u8& io_ref) {
    if ((io_comp == GX_LEQUAL && io_ref == 255) || (io_comp == GX_GEQUAL && io_ref == 0) || io_comp == GX_ALWAYS) {
        io_comp = GX_ALWAYS;
        io_ref = 0;
    } else if ((io_comp == GX_GREATER && io_ref == 255) || (io_comp == GX_LESS && io_ref == 0) ||
               io_comp == GX_NEVER) {
        io_comp = GX_NEVER;
        io_ref = 0;
    }
}

/* GXCompare in GX2's numbers, and the opposite test of each one */
static const u32 l_compare[8] = {0, 1, 2, 3, 4, 5, 6, 7};
static const u32 l_opposite[8] = {GX_ALWAYS, GX_GEQUAL, GX_NEQUAL, GX_GREATER, GX_LEQUAL, GX_EQUAL, GX_LESS, GX_NEVER};

void GXSetAlphaCompare(GXCompare i_comp0, u8 i_ref0, GXAlphaOp i_op, GXCompare i_comp1, u8 i_ref1) {
    u32 comp0 = i_comp0, comp1 = i_comp1, op = i_op;
    u8 ref0 = i_ref0, ref1 = i_ref1;
    simplifyCompare(comp0, ref0);
    simplifyCompare(comp1, ref1);

    if (comp0 == comp1 && ref0 == ref1 && (op == GX_AOP_AND || op == GX_AOP_OR)) {
        comp1 = GX_ALWAYS;
        ref1 = 0;
        op = GX_AOP_AND;
    }

    if (comp0 != GX_ALWAYS && comp0 != GX_NEVER && comp1 != GX_ALWAYS && comp1 != GX_NEVER) {
        /* two real tests: the shader does them */
        GXHD_store(GXHD_shaderKey.alphaCompare, (u8)(comp0 | comp1 << 3 | op << 6), GXHD_shaderDirty);
        GXHD_alphaRef[0] = ref0 * (1.0f / 255.0f);
        GXHD_alphaRef[1] = ref1 * (1.0f / 255.0f);
        GX2SetAlphaTest(0, GX_ALWAYS, 0.0f);
        return;
    }

    GXHD_store(GXHD_shaderKey.alphaCompare, 0x3F, GXHD_shaderDirty);
    bool second = false;
    switch (op) {
    case GX_AOP_AND:
        second = comp0 == GX_ALWAYS || comp1 == GX_NEVER;
        break;
    case GX_AOP_OR:
        second = comp0 == GX_NEVER || comp1 == GX_ALWAYS;
        break;
    case GX_AOP_XOR:
        if (comp0 == GX_ALWAYS) {
            comp1 = l_opposite[comp1];
            second = true;
        } else if (comp0 == GX_NEVER) {
            second = true;
        } else if (comp1 == GX_ALWAYS) {
            comp0 = l_opposite[comp0];
        }
        break;
    case GX_AOP_XNOR:
        if (comp0 == GX_NEVER) {
            comp1 = l_opposite[comp1];
            second = true;
        } else if (comp0 == GX_ALWAYS) {
            second = true;
        } else if (comp1 == GX_NEVER) {
            comp0 = l_opposite[comp0];
        }
        break;
    }
    if (second) {
        GX2SetAlphaTest(comp1 != GX_ALWAYS, l_compare[comp1], ref1 * (1.0f / 255.0f));
    } else {
        GX2SetAlphaTest(comp0 != GX_ALWAYS, l_compare[comp0], ref0 * (1.0f / 255.0f));
    }
}

void GXSetTevOrder(GXTevStageID i_stage, GXTexCoordID i_coord, GXTexMapID i_map, GXChannelID i_color) {
    GXHD_TevStage& stage = GXHD_tevStage[i_stage];
    u32 color = i_color == GX_COLOR_ZERO || i_color == GX_COLOR_NULL ? 2 : i_color - GX_COLOR0A0;
    GXHD_store(stage.texCoord, i_coord, GXHD_shaderDirty);
    GXHD_store(stage.texMap, i_map, GXHD_shaderDirty);
    GXHD_store(stage.color, color, GXHD_shaderDirty);
}

void GXSetNumTevStages(u8 i_num) {
    GXHD_store(GXHD_shaderKey.numTevStages, i_num, GXHD_shaderDirty);
}

void GXSetTevKColor(GXTevKColorID i_id, GXColor i_color) {
    GXHD_tevKColor[i_id][0] = i_color.r * (1.0f / 255.0f);
    GXHD_tevKColor[i_id][1] = i_color.g * (1.0f / 255.0f);
    GXHD_tevKColor[i_id][2] = i_color.b * (1.0f / 255.0f);
    GXHD_tevKColor[i_id][3] = i_color.a * (1.0f / 255.0f);
}

void GXSetTevKColorSel(GXTevStageID i_stage, GXTevKColorSel i_sel) {
    GXHD_tevKColorSel[i_stage] = i_sel;
}

void GXSetTevKAlphaSel(GXTevStageID i_stage, GXTevKAlphaSel i_sel) {
    GXHD_tevKAlphaSel[i_stage] = i_sel;
}

void GXSetTevSwapMode(GXTevStageID i_stage, GXTevSwapSel i_ras, GXTevSwapSel i_tex) {
    GXHD_store(GXHD_rasSwap[i_stage], i_ras, GXHD_shaderDirty);
    GXHD_store(GXHD_texSwap[i_stage], i_tex, GXHD_shaderDirty);
}

void GXSetTevSwapModeTable(GXTevSwapSel i_table, GXTevColorChan r, GXTevColorChan g, GXTevColorChan b,
                           GXTevColorChan a) {
    u8* table = GXHD_swapTable[i_table];
    GXHD_store(table[0], r, GXHD_shaderDirty);
    GXHD_store(table[1], g, GXHD_shaderDirty);
    GXHD_store(table[2], b, GXHD_shaderDirty);
    GXHD_store(table[3], a, GXHD_shaderDirty);
}

}
