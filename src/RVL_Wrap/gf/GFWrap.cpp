/* The short forms of the graphics calls: in HD they are the ordinary ones, one after the other */
#include <revolution/gx.h>

void GFSetGenMode2(u8 i_texGenNum, u8 i_chanNum, u8 i_tevStageNum, u8 i_indStageNum, GXCullMode i_cullMode) {
    GXSetNumTexGens(i_texGenNum);
    GXSetNumChans(i_chanNum);
    GXSetNumTevStages(i_tevStageNum);
    GXSetNumIndStages(i_indStageNum);
    GXSetCullMode(i_cullMode);
}

void GFSetChanAmbColor(GXChannelID i_chan, GXColor i_color) {
    GXSetChanAmbColor(i_chan, i_color);
}

void GFSetBlendModeEtc(GXBlendMode i_mode, GXBlendFactor i_src, GXBlendFactor i_dst, GXLogicOp i_op,
                       u8 i_colorUpdate, u8 i_alphaUpdate, u8 i_dither) {
    GXSetBlendMode(i_mode, i_src, i_dst, i_op);
    GXSetColorUpdate(i_colorUpdate);
    GXSetAlphaUpdate(i_alphaUpdate);
}

void GFSetZMode(u8 i_isOn, GXCompare i_func, u8 i_isUpdate) {
    GXSetZMode(i_isOn, i_func, i_isUpdate);
}

void GFSetFog(GXFogType i_type, f32 i_startZ, f32 i_endZ, f32 i_nearZ, f32 i_farZ, GXColor i_color) {
    GXSetFog(i_type, i_startZ, i_endZ, i_nearZ, i_farZ, i_color);
}
