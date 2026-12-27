/**
 * m_Do_graphic.cpp
 * Graphics Management Functions
 */

#include "m_Do/machine.h" // IWYU pragma: keep

#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include "JSystem/J2DGraph/J2DPrint.h"
#include "JSystem/J3DGraphBase/J3DDrawBuffer.h"
#include "JSystem/JAWExtSystem/JAWExtSystem.h"
#include "JSystem/JFramework/JFWSystem.h"
#include "JSystem/JParticle/JPADrawInfo.h"
#include "JSystem/JUtility/JUTConsole.h"
#include "JSystem/JUtility/JUTDbPrint.h"
#include "JSystem/JUtility/JUTProcBar.h"
#include "JSystem/JUtility/JUTTexture.h"
#include "SSystem/SComponent/c_math.h"
#include "d/actor/d_a_player.h"
#include "d/d_com_inf_game.h"
#include "d/d_rvl_fb_copy.h"
#include "d/d_menu_collect.h"
#include "d/d_jcam_editor.h"
#include "d/d_jpreviewer.h"
#include <base/PPCArch.h>
#include "f_ap/f_ap_game.h"
#include "f_op/f_op_camera_mng.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_graphic.h"
#include "m_Do/m_Do_hd_system.h"
#include "m_Do/m_Do_gx2.h"
#include "d/d_map_gx.h"
#include "d/d_hd_screen.h"
#include "m_Do/m_Do_machine.h"
#include "m_Do/m_Do_main.h"
#include "d/d_debug_viewer.h"
#include "d/d_meter2_info.h"
#include "d/d_s_play.h"
#include "DynamicLink.h"
#include <cstring>

#if PLATFORM_WII || PLATFORM_SHIELD
#include <revolution/sc.h>
#include "m_Re/m_Re_controller_pad.h"
#include "d/d_home_button.h"
#endif

#if PLATFORM_WII
#include "d/d_cursor_mng.h"
#endif

class mDoGph_HIO_c : public JORReflexible {
public:
    mDoGph_HIO_c() {
        id = 0;
    }

    void entryHIO() {
        if (id == 0) {
            id = mDoHIO_CREATE_CHILD("グラフィック", this);
        }
    }

    void listenPropertyEvent(const JORPropertyEvent*) {}
    void genMessage(JORMContext*) {}

    /* 0x4 */ s8 id;
};

static void drawQuad(f32 param_0, f32 param_1, f32 param_2, f32 param_3) {
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2f32(param_0, param_1);
    GXPosition2f32(param_2, param_1);
    GXPosition2f32(param_2, param_3);
    GXPosition2f32(param_0, param_3);
    GXEnd();
}

#if DEBUG
class dDlst_heapMap_c : public dDlst_base_c {
public:
    dDlst_heapMap_c() {
        m_heap = NULL;
    }

    void set(JKRExpHeap*, f32, f32, f32, f32);

    virtual void draw();

    /* 0x04 */ JKRExpHeap* m_heap;
    /* 0x08 */ f32 field_0x8;
    /* 0x0C */ f32 field_0xc;
    /* 0x10 */ f32 field_0x10;
    /* 0x14 */ f32 field_0x14;
};

void dDlst_heapMap_c::draw() {
    JUT_ASSERT(111, m_heap != NULL);

    static const GXColor l_noUsedColor = {0x00, 0x00, 0x80, 0xC8};
    static const GXColor l_usedColor = {0xFF, 0x00, 0x00, 0xC8};
    static const GXColor l_tempColor = {0x00, 0xFF, 0x00, 0xC8};

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE, GX_TEVPREV);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_SET);
    GXSetZCompLoc(GX_ENABLE);
    GXSetZMode(GX_DISABLE, GX_ALWAYS, GX_DISABLE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, g_clearColor);
    GXSetCullMode(GX_CULL_NONE);
    GXSetDither(GX_ENABLE);
    GXSetClipMode(GX_CLIP_DISABLE);

    GXLoadPosMtxImm(cMtx_getIdentity(), 0);
    GXSetCurrentMtx(0);

    GXSetTevColor(GX_TEVREG0, l_noUsedColor);
    drawQuad(field_0x8, field_0xc, field_0x10, field_0x14);

    f32 var_f29 = field_0x10 - field_0x8;
    f32 sp4C = field_0x14 - field_0xc;
    f32 sp48 = var_f29 * sp4C;
    
    uintptr_t start_addr = (uintptr_t)m_heap->getStartAddr();
    uintptr_t end_addr = (uintptr_t)m_heap->getEndAddr();
    u32 sp40 = end_addr - start_addr;
    f32 sp3C = sp48 / (f32)sp40;

    for (JKRExpHeap::CMemBlock* block = m_heap->getUsedFirst(); block != NULL; block = block->getNextBlock()) {
        JUT_ASSERT(162, block->isValid());

        GXSetTevColor(GX_TEVREG0, block->isTempMemBlock() ? l_tempColor : l_usedColor);

        u32 sp38 = (m_heap->getSize(block + 1) + block->getAlignment()) + 0x10;
        f32 var_f30 = (f32)sp38 * sp3C;
        uintptr_t sp34 = (uintptr_t)block - start_addr;
        f32 sp30 = (f32)sp34 * sp3C;
        
        f32 var_f28 = std::floor(sp30 / var_f29);

        f32 sp2C = sp30 - (var_f29 * var_f28);
        f32 sp28 = field_0x8 + sp2C;

        f32 var_f31 = field_0xc + var_f28;
        f32 var_f27 = 1.0f + var_f31;
        f32 sp24 = var_f29 - sp2C;

        if (var_f30 <= sp24) {
            drawQuad(sp28, var_f31, sp28 + var_f30, var_f27);
        } else {
            if (sp24 > 0.0f) {
                drawQuad(sp28, var_f31, field_0x10, var_f27);
                var_f30 -= sp24;
                var_f31 = var_f27;
            }

            var_f28 = std::floor(var_f30 / var_f29);
            if (var_f28 > 0.0f) {
                var_f27 = var_f31 + var_f28;
                drawQuad(field_0x8, var_f31, field_0x10, var_f27);
                var_f30 -= var_f29 * var_f28;
                var_f31 = var_f27;
            }
            drawQuad(field_0x8, var_f31, field_0x8 + var_f30, 1.0f + var_f31);
        }
    }

    dComIfGp_getCurrentGrafPort()->setup2D();
}

void dDlst_heapMap_c::set(JKRExpHeap* i_heap, f32 param_1, f32 param_2, f32 param_3, f32 param_4) {
    m_heap = i_heap;
    field_0x8 = param_1;
    field_0xc = param_2;
    field_0x10 = param_3;
    field_0x14 = param_4;
}

static dDlst_heapMap_c l_heapMap;
static int l_heapMapMode;

static void drawHeapMap() {
    if (mDoCPd_c::getHoldL(PAD_3) && mDoCPd_c::getHoldR(PAD_3) && mDoCPd_c::getTrigY(PAD_3)) {
        l_heapMapMode = (l_heapMapMode + 1) % 7;
        if (l_heapMapMode != 0) {
            JKRExpHeap* heap = NULL;
            if (l_heapMapMode == 1) {
                heap = mDoExt_getArchiveHeap();
                OSReport_Error("アーカイブヒープマップ表示\n");
            } else if (l_heapMapMode == 3) {
                heap = mDoExt_getGameHeap();
                OSReport_Error("ゲームヒープマップ表示\n");
            } else if (l_heapMapMode == 2) {
#if PLATFORM_WII || PLATFORM_SHIELD
                heap = (JKRExpHeap*)DynamicModuleControlBase::getHeap();
                OSReport_Error("ダイナミックリンクヒープマップ表示\n");
#endif
            } else if (l_heapMapMode == 4) {
                heap = mDoExt_getZeldaHeap();
                OSReport_Error("ゼルダヒープマップ表示\n");
            } else if (l_heapMapMode == 5) {
                heap = mDoExt_getJ2dHeap();
                OSReport_Error("Ｊ２Ｄヒープマップ表示\n");
            } else if (l_heapMapMode == 6) {
                heap = mDoExt_getCommandHeap();
                OSReport_Error("コマンドヒープマップ表示\n");
            }

            l_heapMap.set(heap, 300.0f, 300.0f, 600.0f, 390.0f);
        }
    }

    if (l_heapMapMode != 0) {
        dComIfGd_set2DXlu(&l_heapMap);
    }
}

#endif

static ResTIMG* createTimg(u16 width, u16 height, u32 format) {
    u32 bufferSize = GXGetTexBufferSize(width, height, format, GX_FALSE, 0) + 0x20;
    ResTIMG* timg;

    #if PLATFORM_GCN
    timg = (ResTIMG*)JKRAlloc(bufferSize, 0x20);
    #else
    timg = (ResTIMG*)JKRHeap::getRootHeap2()->alloc(bufferSize, 0x20);
    #endif

    if (timg == NULL) {
        return NULL;
    }

    cLib_memSet(timg, 0, bufferSize);
    timg->format = format;
    timg->alphaEnabled = false;
    timg->width = width;
    timg->height = height;
    timg->minFilter = GX_LINEAR;
    timg->magFilter = GX_LINEAR;
    timg->mipmapCount = 1;
    timg->imageOffset = 0x20;
    return timg;
}

JUTFader* mDoGph_gInf_c::mFader;

#if PLATFORM_WII || PLATFORM_SHIELD
ResTIMG* mDoGph_gInf_c::m_fullFrameBufferTimg;
void* mDoGph_gInf_c::m_fullFrameBufferTex;
#endif

ResTIMG* mDoGph_gInf_c::mFrameBufferTimg;

void* mDoGph_gInf_c::mFrameBufferTex;

ResTIMG* mDoGph_gInf_c::mZbufferTimg;

void* mDoGph_gInf_c::mZbufferTex;

f32 mDoGph_gInf_c::mFadeRate;

f32 mDoGph_gInf_c::mFadeSpeed;

GXColor mDoGph_gInf_c::mBackColor = {0, 0, 0, 0};

GXColor mDoGph_gInf_c::mFadeColor = {0, 0, 0, 0};

u8 mDoGph_gInf_c::mBlureFlag;

u8 mDoGph_gInf_c::mBlureRate;

u8 mDoGph_gInf_c::mFade;

bool mDoGph_gInf_c::mAutoForcus;

// HD: the pictures that blooms and blurs are made in: half as large as the screen
#define HALF_BUFFER_WIDTH 480
#define HALF_BUFFER_HEIGHT 270
static void* l_halfBufferKey[2];
static GXTexObj l_halfBufferObj[2];

// HD: particles and other see-through things are drawn into a buffer of their own, half as wide and half
// as high as the television's picture, and then laid over it
#define EFFECT_BUFFER_WIDTH 960
#define EFFECT_BUFFER_HEIGHT 540
static GX2Texture l_effectTexture;
static GX2ColorBuffer l_effectColorBuffer;
static GX2DepthBuffer l_effectDepthBuffer;
static GX2Sampler l_pointSampler;
static GX2Sampler l_linearSampler;
// how many draws there had been when the effects began
static int l_effectDrawCount;
// whether the depth of this frame has been copied
static u8 l_isDepthCopied;
// whether the buffer still has the effects that have been laid over the picture
static u8 l_isEffectBufferUsed;

static void initColorBuffer(GX2ColorBuffer* i_buffer, u32 i_width, u32 i_height, u32 i_format, u32 i_aa) {
    i_buffer->surface.dim = GX2_SURFACE_DIM_TEXTURE_2D;
    i_buffer->surface.width = i_width;
    i_buffer->surface.height = i_height;
    i_buffer->surface.depth = 1;
    i_buffer->surface.mipLevels = 1;
    i_buffer->surface.format = i_format;
    i_buffer->surface.aa = i_aa;
    i_buffer->surface.mipmaps = NULL;
    i_buffer->surface.tileMode = GX2_TILE_MODE_DEFAULT;
    i_buffer->surface.swizzle = 0;
    i_buffer->viewMip = 0;
    i_buffer->viewFirstSlice = 0;
    i_buffer->viewNumSlices = 1;
    GX2CalcSurfaceSizeAndAlignment(&i_buffer->surface);
    GX2InitColorBufferRegs(i_buffer);
}

static void initDepthBuffer(GX2DepthBuffer* i_buffer, u32 i_width, u32 i_height, u32 i_format, u32 i_aa) {
    i_buffer->surface.dim = GX2_SURFACE_DIM_TEXTURE_2D;
    i_buffer->surface.width = i_width;
    i_buffer->surface.height = i_height;
    i_buffer->surface.depth = 1;
    i_buffer->surface.mipLevels = 1;
    i_buffer->surface.format = i_format;
    i_buffer->surface.aa = i_aa;
    if (i_format == GX2_SURFACE_FORMAT_UNORM_R24_X8 || i_format == GX2_SURFACE_FORMAT_FLOAT_D24_S8) {
        i_buffer->surface.use = GX2_SURFACE_USE_DEPTH_BUFFER;
    } else {
        i_buffer->surface.use = GX2_SURFACE_USE_DEPTH_BUFFER | GX2_SURFACE_USE_TEXTURE;
    }
    i_buffer->surface.tileMode = GX2_TILE_MODE_DEFAULT;
    i_buffer->surface.swizzle = 0;
    i_buffer->viewMip = 0;
    i_buffer->viewFirstSlice = 0;
    i_buffer->viewNumSlices = 1;
    i_buffer->hiZPtr = NULL;
    i_buffer->hiZSize = 0;
    i_buffer->clearDepth = 1.0f;
    i_buffer->clearStencil = 0;
    GX2CalcSurfaceSizeAndAlignment(&i_buffer->surface);
    GX2InitDepthBufferRegs(i_buffer);
}

static void initTexture(GX2Texture* i_texture, u32 i_width, u32 i_height, u32 i_depth, u32 i_mipNum,
                        u32 i_format, u32 i_dim) {
    // which part of a texel red, green, blue and alpha come from (4: always 0, 5: always 1), by format
    enum { R = 0x00040405, RG = 0x00010405, RGB = 0x00010205, RGBA = 0x00010203, ABGR = 0x03020100, NONE = 0x04040405 };
    static const u32 l_compMap[] = {
        NONE, R,    RG,   NONE, NONE, R,    R,    RG,   RGB,  RGB,  RGBA, RGBA,
        ABGR, R,    R,    RG,   RG,   NONE, NONE, NONE, NONE, NONE, RGB,  NONE,
        NONE, RGBA, RGBA, ABGR, RG,   RG,   RG,   RGBA, RGBA, NONE, RGBA, RGBA,
    };

    i_texture->surface.dim = i_dim;
    i_texture->surface.width = i_width;
    i_texture->surface.height = i_height;
    i_texture->surface.depth = i_depth;
    i_texture->surface.mipLevels = i_mipNum;
    i_texture->surface.format = i_format;
    i_texture->surface.aa = 0;
    i_texture->surface.use = GX2_SURFACE_USE_TEXTURE;
    i_texture->surface.tileMode = GX2_TILE_MODE_DEFAULT;
    i_texture->surface.swizzle = 0;
    i_texture->viewFirstMip = 0;
    i_texture->viewNumMips = i_mipNum;
    i_texture->viewFirstSlice = 0;
    i_texture->viewNumSlices = i_depth;
    i_texture->compMap = l_compMap[i_format & 0x3F];
    GX2CalcSurfaceSizeAndAlignment(&i_texture->surface);
    GX2InitTextureRegs(i_texture);
}

void mDoGph_gInf_c::create() {
    VISetTrapFilter(0);

    JFWDisplay::createManager(NULL, JKRHeap::getRootHeap2(), JUTXfb::UNK_2, true);
    JFWDisplay::getManager()->setDrawDoneMethod(JFWDisplay::UNK_METHOD_1);

    JUTFader* faderPtr = new JUTFader(0, 0, JUTVideo::getManager()->getRenderMode()->fbWidth,
                                      JUTVideo::getManager()->getRenderMode()->efbHeight,
                                      JUtility::TColor(0, 0, 0, 0));
    setFader(faderPtr);
    JFWDisplay::getManager()->setFader(faderPtr);
    JUTProcBar::getManager()->setVisibleHeapBar(false);
    JUTProcBar::getManager()->setVisible(false);
    JUTDbPrint::getManager()->setVisible(false);

    for (int i = 0; i < 2; i++) {
        l_halfBufferKey[i] = GXHD_allocImageKey(HALF_BUFFER_WIDTH * HALF_BUFFER_HEIGHT * 4);
        GXInitTexObj(&l_halfBufferObj[i], l_halfBufferKey[i], HALF_BUFFER_WIDTH, HALF_BUFFER_HEIGHT,
                     GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
        GXInitTexObjLOD(&l_halfBufferObj[i], GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                        GX_ANISO_1);
        GXHD_getImage(GX_TF_RGBA8, HALF_BUFFER_WIDTH, HALF_BUFFER_HEIGHT, l_halfBufferKey[i], 1);
    }

    l_effectColorBuffer.surface.use = GX2_SURFACE_USE_TEXTURE | GX2_SURFACE_USE_COLOR_BUFFER;
    initColorBuffer(&l_effectColorBuffer, EFFECT_BUFFER_WIDTH, EFFECT_BUFFER_HEIGHT,
                    GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8, 0);
    initDepthBuffer(&l_effectDepthBuffer, EFFECT_BUFFER_WIDTH, EFFECT_BUFFER_HEIGHT,
                    GX2_SURFACE_FORMAT_UNORM_R24_X8, 0);
    u32 hiz_size = 0;
    u32 hiz_align = 0;
    GX2CalcDepthBufferHiZInfo(&l_effectDepthBuffer, &hiz_size, &hiz_align);
    l_effectColorBuffer.surface.image =
        GXHD_allocMem(l_effectColorBuffer.surface.imageSize, l_effectColorBuffer.surface.alignment);
    l_effectDepthBuffer.surface.image =
        GXHD_allocMem(l_effectDepthBuffer.surface.imageSize, l_effectDepthBuffer.surface.alignment);
    l_effectDepthBuffer.hiZPtr = GXHD_allocMem(hiz_size, hiz_align);
    GX2InitDepthBufferHiZEnable(&l_effectDepthBuffer, l_effectDepthBuffer.hiZPtr != NULL);

    // the same memory as a texture
    initTexture(&l_effectTexture, EFFECT_BUFFER_WIDTH, EFFECT_BUFFER_HEIGHT, 1, 1,
                GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8, GX2_SURFACE_DIM_TEXTURE_2D);
    l_effectTexture.surface.image = l_effectColorBuffer.surface.image;
    l_effectTexture.surface.mipmaps =
        l_effectTexture.surface.mipLevels > 1 ?
            (u8*)l_effectTexture.surface.image + l_effectTexture.surface.mipLevelOffset[0] :
            NULL;

    mFrameBufferTimg = createTimg(EFFECT_BUFFER_WIDTH, EFFECT_BUFFER_HEIGHT, GX_TF_RGBA8);
    mFrameBufferTex = (char*)mFrameBufferTimg + sizeof(ResTIMG);
    GXHD_getImage(GX_TF_RGBA8, EFFECT_BUFFER_WIDTH, EFFECT_BUFFER_HEIGHT, mFrameBufferTex, 1);

    mZbufferTimg = createTimg(EFFECT_BUFFER_WIDTH, EFFECT_BUFFER_HEIGHT, GX_TF_IA8);
    mZbufferTex = (char*)mZbufferTimg + sizeof(ResTIMG);
    GXHD_getImage(GX_TF_IA8, EFFECT_BUFFER_WIDTH, EFFECT_BUFFER_HEIGHT, mZbufferTex, 0);

    GX2InitSampler(&l_pointSampler, GX2_TEX_CLAMP_CLAMP, GX2_TEX_XY_FILTER_POINT);
    GX2InitSamplerXYFilter(&l_pointSampler, GX2_TEX_XY_FILTER_POINT, GX2_TEX_XY_FILTER_POINT, 0);
    GX2InitSamplerZMFilter(&l_pointSampler, GX2_TEX_Z_FILTER_POINT, GX2_TEX_MIP_FILTER_NONE);
    GX2InitSampler(&l_linearSampler, GX2_TEX_CLAMP_CLAMP, GX2_TEX_XY_FILTER_LINEAR);
    GX2InitSamplerXYFilter(&l_linearSampler, GX2_TEX_XY_FILTER_LINEAR, GX2_TEX_XY_FILTER_LINEAR, 0);
    GX2InitSamplerZMFilter(&l_linearSampler, GX2_TEX_Z_FILTER_POINT, GX2_TEX_MIP_FILTER_NONE);

    J2DPrint::setBuffer(0x400);
    mBlureFlag = false;
    mFade = 0;

    mBackColor = g_clearColor;
    mFadeColor = g_clearColor;

    if (SCGetAspectRatio() == 0) {
        offWide();
    } else {
        onWide();
    }

    VISetBlack(TRUE);
}

static bool data_80450BE8;

void mDoGph_gInf_c::beginRender() {
    #if PLATFORM_WII || PLATFORM_SHIELD
    VISetTrapFilter(fapGmHIO_getTrapFilter() ? 1 : 0);
    VISetGamma((VIGamma)fapGmHIO_getGamma());
    #endif

    if (data_80450BE8) {
        JUTXfb::getManager()->setDrawingXfbIndex(-1);
    }

    JFWDisplay::getManager()->beginRender();

    #if PLATFORM_WII || PLATFORM_SHIELD
    VIEnableDimming(1);
    #endif
}

#if PLATFORM_WII || PLATFORM_SHIELD
void mDoGph_gInf_c::resetDimming() {
    VIEnableDimming(0);
}
#endif

void mDoGph_gInf_c::fadeOut(f32 fadeSpeed, GXColor& fadeColor) {
    mFade = 1;
    mFadeSpeed = fadeSpeed;
    mFadeColor = fadeColor;
    mFadeRate = fadeSpeed >= 0.0f ? 0.0f : 1.0f;
}

void mDoGph_gInf_c::fadeOut_f(f32 fadeSpeed, GXColor& fadeColor) {
    mFade = 129;
    mFadeSpeed = fadeSpeed;
    mFadeColor = fadeColor;
    mFadeRate = fadeSpeed >= 0.0f ? 0.0f : 1.0f;
}

void mDoGph_gInf_c::onBlure() {
    onBlure(cMtx_getIdentity());
}

#if PLATFORM_WII || PLATFORM_SHIELD
GXTexObj mDoGph_gInf_c::m_fullFrameBufferTexObj;
#endif

GXTexObj mDoGph_gInf_c::mFrameBufferTexObj;

GXTexObj mDoGph_gInf_c::mZbufferTexObj;

mDoGph_gInf_c::bloom_c mDoGph_gInf_c::m_bloom;

Mtx mDoGph_gInf_c::mBlureMtx;

#if !PLATFORM_GCN
cXyz mDoGph_gInf_c::csr_c::m_nowEffPos(0.0f, 0.0f, 0.0f);
cXyz mDoGph_gInf_c::csr_c::m_oldEffPos(0.0f, 0.0f, 0.0f);
cXyz mDoGph_gInf_c::csr_c::m_oldOldEffPos(0.0f, 0.0f, 0.0f);
#endif

void mDoGph_gInf_c::onBlure(const Mtx m) {
    mBlureFlag = true;
    setBlureMtx(m);
}

void mDoGph_gInf_c::fadeOut(f32 fadeSpeed) {
    fadeOut(fadeSpeed, g_clearColor);
}

void darwFilter(GXColor matColor) {
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE, GX_TEVPREV);
    GXSetZCompLoc(GX_ENABLE);
    GXSetZMode(GX_DISABLE, GX_ALWAYS, GX_DISABLE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_OR);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, g_clearColor);
    GXSetFogRangeAdj(GX_DISABLE, 0, NULL);
    GXSetCullMode(GX_CULL_NONE);
    GXSetDither(GX_ENABLE);
    GXSetNumIndStages(0);

    Mtx44 mtx;
    C_MTXOrtho(mtx, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 10.0f);
    GXSetProjection(mtx, GX_ORTHOGRAPHIC);
    GXLoadPosMtxImm(cMtx_getIdentity(), GX_PNMTX0);
    GXSetChanMatColor(GX_COLOR0A0, matColor);
    GXSetCurrentMtx(0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S8, 0);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3s8(0, 0, -5);
    GXPosition3s8(1, 0, -5);
    GXPosition3s8(1, 1, -5);
    GXPosition3s8(0, 1, -5);
    GXEnd();
}

void mDoGph_gInf_c::calcFade() {
    if (mDoGph_gInf_c::mFade != 0) {
        mFadeRate += mFadeSpeed;

        if (mFadeRate < 0.0f) {
            mFadeRate = 0.0f;
            mDoGph_gInf_c::mFade = 0;
        } else {
            if (mFadeRate > 1.0f) {
                mFadeRate = 1.0f;
            }
        }
        mFadeColor.a = 255.0f * mFadeRate;
    } else {
        if (dComIfG_getBrightness() != 255) {
            mFadeColor.r = 0;
            mFadeColor.g = 0;
            mFadeColor.b = 0;
            mFadeColor.a = 255 - dComIfG_getBrightness();
        } else {
            mFadeColor.a = 0;
        }
    }

    if (mFadeColor.a != 0) {
        darwFilter(mFadeColor);
    }
}

#if PLATFORM_WII || PLATFORM_SHIELD
u32 mDoGph_gInf_c::csr_c::m_blurID;

// Matches in the scratch https://decomp.me/scratch/B3msN
void mDoGph_gInf_c::csr_c::init(float x, float y) {
    m_nowEffPos.x = x - (FB_WIDTH_BASE/2.0f);
    m_nowEffPos.y = y - (FB_HEIGHT_BASE/2.0f);
    m_oldEffPos = m_nowEffPos;
    m_oldOldEffPos = m_oldEffPos;
}

// Matches in the scratch https://www.decomp.me/scratch/39qc5
void mDoGph_gInf_c::csr_c::beforeDraw(float x, float y) {
    m_oldOldEffPos = m_oldEffPos;
    m_oldEffPos = m_nowEffPos;
    m_nowEffPos.x = x - (FB_WIDTH_BASE/2.0f);
    m_nowEffPos.y = y - (FB_HEIGHT_BASE/2.0f);
}

void mDoGph_gInf_c::csr_c::particleExecute() {
    dComIfGp_particle_levelExecute(m_blurID);
}
#endif

#if WIDESCREEN_SUPPORT
u8 mDoGph_gInf_c::mWideZoom;

int mDoGph_gInf_c::m_minX;

int mDoGph_gInf_c::m_minY;

f32 mDoGph_gInf_c::m_minXF;

f32 mDoGph_gInf_c::m_minYF;

#if PLATFORM_WII || PLATFORM_SHIELD
mDoGph_gInf_c::csr_c* mDoGph_gInf_c::m_baseCsr;

mDoGph_gInf_c::csr_c* mDoGph_gInf_c::m_csr;
#endif

#if PLATFORM_SHIELD
JKRHeap* mDoGph_gInf_c::m_heap;
#endif

u8 mDoGph_gInf_c::mWide = 1;

f32 mDoGph_gInf_c::m_aspect = 1.3571428f;

f32 mDoGph_gInf_c::m_scale = 1.0f;

f32 mDoGph_gInf_c::m_invScale = 1.0f;

int mDoGph_gInf_c::m_maxX = FB_WIDTH_BASE - 1;

int mDoGph_gInf_c::m_maxY = FB_HEIGHT_BASE - 1;

int mDoGph_gInf_c::m_width = FB_WIDTH_BASE;

int mDoGph_gInf_c::m_height = FB_HEIGHT_BASE;

f32 mDoGph_gInf_c::m_maxXF = FB_WIDTH_BASE - 1;

f32 mDoGph_gInf_c::m_maxYF = FB_HEIGHT_BASE - 1;

f32 mDoGph_gInf_c::m_widthF = FB_WIDTH_BASE;

f32 mDoGph_gInf_c::m_heightF = FB_HEIGHT_BASE;

struct tvSize {
    u16 width;
    u16 height;
};
const tvSize l_tvSize[2] = {
    {FB_WIDTH_BASE, FB_HEIGHT_BASE},
    {808, FB_HEIGHT_BASE},
};

void mDoGph_gInf_c::setTvSize() {
    const tvSize* tvsize = &l_tvSize[mWide];

    m_width = tvsize->width;
    m_height = tvsize->height;
    m_minX = -((m_width - FB_WIDTH_BASE) / 2);
    m_minY = -((m_height - FB_HEIGHT_BASE) / 2);
    m_maxX = m_minX + m_width;
    m_maxY = m_minY + m_height;

    m_widthF = m_width;
    m_heightF = m_height;
    m_minXF = m_minX;
    m_minYF = m_minY;
    m_maxXF = m_maxX;
    m_maxYF = m_maxY;

    m_aspect = m_widthF / m_heightF;
    m_scale = m_aspect / 1.3571428f;
    m_invScale = 1.0f / m_scale;
}

#if PLATFORM_WII 
inline
#endif
void mDoGph_gInf_c::onWide() {
    mWide = TRUE;
    setTvSize();
    dMeter2Info_onWide2D();
}

#if PLATFORM_WII 
inline
#endif
void mDoGph_gInf_c::offWide() {
    mWide = FALSE;
    setTvSize();
    dMeter2Info_offWide2D();
}

void mDoGph_gInf_c::onWideZoom() {
    mWideZoom = TRUE;
}

void mDoGph_gInf_c::offWideZoom() {
    mWideZoom = FALSE;
}

BOOL mDoGph_gInf_c::isWideZoom() {
    return isWide() && mWideZoom;
}

void mDoGph_gInf_c::setWideZoomProjection(Mtx44& m) {
    if (!isWideZoom()) {
        return;
    }

    f32 sp20 = m[0][0];
    f32 sp1C = m[0][2];
    f32 sp18 = m[1][1];
    f32 sp14 = m[1][2];
    f32 sp10 = m[2][2];
    f32 spC = m[2][3];

    f32 temp_f31 = spC / (sp10 - 1.0f);
    f32 sp8 = spC / sp10;

    f32 temp_f30 = ((temp_f31 * (1.0f + sp14)) / sp18);
    f32 temp_f29 = ((temp_f31 * (sp14 - 1.0f)) / sp18);
    f32 temp_f28 = ((temp_f31 * (sp1C - 1.0f)) / sp20);
    f32 temp_f27 = ((temp_f31 * (1.0f + sp1C)) / sp20);

    temp_f30 *= getInvScale();
    temp_f29 *= getInvScale();
    temp_f28 *= getInvScale();
    temp_f27 *= getInvScale();

    m[0][0] = (2.0f * temp_f31) / (temp_f27 - temp_f28);
    m[0][1] = 0.0f;
    m[0][2] = (temp_f27 + temp_f28) / (temp_f27 - temp_f28);
    m[0][3] = 0.0f;

    m[1][0] = 0.0f;
    m[1][1] = (2.0f * temp_f31) / (temp_f30 - temp_f29);
    m[1][2] = (temp_f30 + temp_f29) / (temp_f30 - temp_f29);
    m[1][3] = 0.0f;

    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = -temp_f31 / (sp8 - temp_f31);
    m[2][3] = -(sp8 * temp_f31) / (sp8 - temp_f31);

    m[3][0] = 0.0f;
    m[3][1] = 0.0f;
    m[3][2] = -1.0f;
    m[3][3] = 0.0f;
}

void mDoGph_gInf_c::setWideZoomLightProjection(Mtx& m) {
    if (!isWideZoom()) {
        return;
    }

    f32 temp_f27 = m[0][0];
    f32 temp_f26 = m[0][2];
    f32 temp_f25 = m[1][1];
    f32 temp_f24 = m[1][2];

    f32 temp_f31 = (1.0f + temp_f24) / temp_f25;
    f32 temp_f30 = (temp_f24 - 1.0f) / temp_f25;
    f32 temp_f29 = (temp_f26 - 1.0f) / temp_f27;
    f32 temp_f28 = (1.0f + temp_f26) / temp_f27;

    temp_f31 *= getInvScale();
    temp_f30 *= getInvScale();
    temp_f29 *= getInvScale();
    temp_f28 *= getInvScale();

    m[0][0] = 2.0f / (temp_f28 - temp_f29);
    m[0][1] = 0.0f;
    m[0][2] = (temp_f28 + temp_f29) / (temp_f28 - temp_f29);
    m[0][3] = 0.0f;

    m[1][0] = 0.0f;
    m[1][1] = 2.0f / (temp_f31 - temp_f30);
    m[1][2] = (temp_f31 + temp_f30) / (temp_f31 - temp_f30);
    m[1][3] = 0.0f;

    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = -1.0f;
    m[2][3] = 0.0f;
}
#endif

void mDoGph_touchToScreen(f32* io_x, f32* io_y) {
    int min_x = mDoGph_gInf_c::getMinX();
    int min_y = mDoGph_gInf_c::getMinY();
    f32 half_w = (mDoGph_gInf_c::getMaxX() - min_x) >> 1;
    f32 half_h = (mDoGph_gInf_c::getMaxY() - min_y) >> 1;
    *io_x = half_w * (*io_x + 1.0f) + min_x;
    *io_y = half_h * *io_y * (mDoGph_gInf_c::getWidthF() / mDoGph_gInf_c::getHeightF()) + min_y + half_h;
}

#if PLATFORM_WII || PLATFORM_SHIELD
void mDoGph_gInf_c::drawCsr(void) {
    if(!m_csr) {
        csr_c::init(0.0f, 0.0f);
    } else {
        // HD: where the screen is touched instead of the pointer
        dInputStick_c pos = m_csr->m_action.get()->getStick();
        mDoGph_touchToScreen(&pos.x, &pos.y);
        csr_c::beforeDraw(pos.x, pos.y);
        m_csr->draw(pos.x, pos.y);
    }
}

void mDoGph_gInf_c::entryBaseCsr(mDoGph_gInf_c::csr_c* i_entry) {
    JUT_ASSERT(876, m_baseCsr == NULL);
    m_baseCsr = i_entry;
    m_csr = i_entry;
}

void mDoGph_gInf_c::entryCsr(mDoGph_gInf_c::csr_c* i_csr) {
    m_csr = i_csr;
}

void mDoGph_gInf_c::releaseCsr(void) {
    m_csr = m_baseCsr;
}
#endif

void mDoGph_BlankingON() {}

void mDoGph_BlankingOFF() {}

static void dScnPly_BeforeOfPaint() {
    dComIfGd_reset();

    #if DEBUG
    dDbVw_deleteDrawPacketList();
    #endif
}

int mDoGph_BeforeOfDraw() {
    dScnPly_BeforeOfPaint();
    return 1;
}

int mDoGph_AfterOfDraw() {
    if (fapGmHIO_isMenu()) {
        JUTProcBar::getManager()->setVisible(false);
        JUTProcBar::getManager()->setVisibleHeapBar(false);
        JUTDbPrint::getManager()->setVisible(true);
    } else {
        int sysConsole_visible = JFWSystem::getSystemConsole()->isVisible();
#if PLATFORM_WII
        s32 port3_connected = cAPICPad_isConnect(PAD_3);
#else
        s32 port3_connected = mDoCPd_c::isConnect(PAD_3);
#endif

        BOOL procBar_visible = port3_connected && fapGmHIO_getMeter() && !sysConsole_visible;
        BOOL console_visible = port3_connected && fapGmHIO_isPrint();

        // Dev mode check
        if (!mDoMain::developmentMode) {
            procBar_visible = false;
            console_visible = false;
        }

        JUTProcBar::getManager()->setVisible(procBar_visible);
        JUTProcBar::getManager()->setVisibleHeapBar(procBar_visible);
        JUTDbPrint::getManager()->setVisible(console_visible);
    }

    GXSetZCompLoc(GX_ENABLE);
    GXSetZMode(GX_DISABLE, GX_ALWAYS, GX_DISABLE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_OR, GX_GREATER, 0);
    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, g_clearColor);
    GXSetFogRangeAdj(GX_DISABLE, 0, NULL);
    GXSetCoPlanar(GX_DISABLE);
    GXSetZTexture(GX_ZT_DISABLE, GX_TF_Z8, 0);
    GXSetDither(GX_ENABLE);
    GXSetClipMode(GX_CLIP_ENABLE);
    GXSetCullMode(GX_CULL_NONE);

    #if WIDESCREEN_SUPPORT
    struct viwidth {
        u16 unk_0x0;
        u16 unk_0x2;
    };
    static const viwidth l_viWidth[2] = {
        {670, 666},
        {686, 682},
    };

    const viwidth* viWidth = &l_viWidth[0];
    if (mDoGph_gInf_c::isWide()) {
        viWidth++;
    }

    GXRenderModeObj* renderObj = mDoMch_render_c::getRenderModeObj();
    if (renderObj->viTVmode != VI_TVMODE_PAL_INT) {
        renderObj->viWidth = viWidth->unk_0x0;
        renderObj->viXOrigin = (720 - renderObj->viWidth) / 2;
    } else {
        renderObj->viWidth = viWidth->unk_0x2;
        renderObj->viXOrigin = (720 - renderObj->viWidth) / 2;
    }
    #endif

    JUTVideo::getManager()->setRenderMode(mDoMch_render_c::getRenderModeObj());
    mDoGph_gInf_c::endFrame();
    return 1;
}

static void drawDepth2(view_class* param_0, view_port_class* param_1, int param_2) {
    static GXColorS10 l_tevColor0 = {0, 0, 0, 0};

    if (daPy_getLinkPlayerActorClass() != NULL) {
        u8 sp8 = 1;
        #if DEBUG
        if (g_envHIO.mOther.mDepthOfField)
        #endif
        {
            if (mDoGph_gInf_c::isAutoForcus()) {
                f32 sp4C[7];
                f32 sp34[6];
                f32 sp1C;
                f32 sp18;
                f32 sp14;
                GXGetProjectionv(sp4C);
                GXGetViewportv(sp34);
                GXProject(param_0->lookat.center.x, param_0->lookat.center.y,
                        param_0->lookat.center.z, param_0->viewMtx, sp4C, sp34, &sp1C, &sp18,
                        &sp14);
                
                param_2 = (0xFF0000 - (int)(16777215.0f * sp14)) >> 8;
                param_2 = cLib_minMaxLimit<int>(param_2, -0x400, 0);
            }

            fopAc_ac_c* player_p = dComIfGp_getPlayer(0);
            camera_class* camera_p = (camera_class*)dComIfGp_getCamera(0);
            f32 var_f31;
            f32 var_f29;
            f32 var_f28 = -255.0f;

            if (dCam_getBody()->Mode() != 4 && dCam_getBody()->Mode() != 7) {
                int cam_id = dComIfGp_getPlayerCameraID(0);
                camera_process_class* temp_r4 = dComIfGp_getCamera(cam_id);
                dAttention_c* attention = dComIfGp_getAttention();

                f32 var_f30;
                if (temp_r4 != NULL) {
                    var_f30 = fopCamM_GetFovy(temp_r4);
                } else {
                    var_f30 = 48.0f;
                }
                var_f30 = 60.0f / var_f30;

                if (attention->LockonTruth()) {
                    fopAc_ac_c* atn_actor =
                        fopAcM_SearchByID(daPy_getLinkPlayerActorClass()->getAtnActorID());

                    if (atn_actor != NULL) {
                        cXyz sp28;
                        sp28 = atn_actor->eyePos;
                        if (std::fabs(sp28.y - camera_p->view.lookat.eye.y) < 400.0f) {
                            sp28.y = camera_p->view.lookat.eye.y;
                        }

                        var_f29 = atn_actor->current.pos.abs(camera_p->view.lookat.eye);
                        var_f31 = var_f29 / ((SREG_F(2) + 280.0f) * var_f30);
                        var_f31 -= 0.8f;
                        if (var_f31 < 0.0f) {
                            var_f31 = 0.0f;
                        } else if (var_f31 > 1.0f) {
                            var_f31 = 1.0f;
                        }
                        var_f28 = -180.0f - 75.0f * var_f31;
                    }
                } else if (dComIfGp_event_runCheck() && var_f30 < 3.0f &&
                        g_env_light.field_0x126c < 999999.0f)
                {
                    var_f29 = g_env_light.field_0x126c;
                    var_f31 = var_f29 / ((SREG_F(2) + 80.0f) * var_f30);
                    var_f31 -= 0.8f;
                    if (var_f31 < 0.0f) {
                        var_f31 = 0.0f;
                    } else if (var_f31 > 1.0f) {
                        var_f31 = 1.0f;
                    }
                    var_f28 = -180.0f - 75.0f * var_f31;
                }
            }

            cLib_addCalc(&g_env_light.field_0x1264, var_f28, SREG_F(5) + 0.1f, SREG_F(4) + 100.0f, 0.0001f);
            l_tevColor0.a = g_env_light.field_0x1264;
            if (l_tevColor0.a <= -254) {
                l_tevColor0.a = -255;
            }

            s16 x_orig = (int)param_1->x_orig & ~7;
            s16 y_orig = (int)param_1->y_orig & ~7;
            s16 y_orig_pos = y_orig < 0 ? 0 : y_orig;

            s16 width = (int)param_1->width & ~7;
            s16 height = (int)param_1->height & ~7;

            void* zBufferTex = (void*)mDoGph_gInf_c::getZbufferTex();
            void* frameBufferTex = (void*)mDoGph_gInf_c::getFrameBufferTex();

            if (y_orig < 0) {
                height += y_orig;
                y_orig = -y_orig >> 1;
                zBufferTex =
                    (char*)zBufferTex + GXGetTexBufferSize(FB_WIDTH / 2, y_orig, GX_TF_IA8, GX_FALSE, 0);
                frameBufferTex =
                    (char*)frameBufferTex +
                    GXGetTexBufferSize(FB_WIDTH / 2, y_orig, mDoGph_gInf_c::getFrameBufferTimg()->format,
                                    GX_FALSE, 0);
            }

            u16 halfWidth = width >> 1;
            u16 halfHeight = height >> 1;
            GXRenderModeObj* sp24 = JUTGetVideoManager()->getRenderMode();
            GXSetCopyFilter(GX_FALSE, NULL, GX_TRUE, sp24->vfilter);
            GXSetTexCopySrc(x_orig, y_orig_pos, width, height);
            GXSetTexCopyDst(halfWidth, halfHeight, GX_TF_Z16, GX_TRUE);
            GXCopyTex(zBufferTex, GX_FALSE);
            GXSetTexCopySrc(x_orig, y_orig_pos, width, height);
            GXSetTexCopyDst(halfWidth, halfHeight,
                            (GXTexFmt)mDoGph_gInf_c::getFrameBufferTimg()->format, GX_TRUE);
            GXCopyTex(frameBufferTex, GX_FALSE);
            GXInitTexObj(mDoGph_gInf_c::getZbufferTexObj(), zBufferTex, halfWidth, halfHeight,
                        GX_TF_IA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
            GXInitTexObjLOD(mDoGph_gInf_c::getZbufferTexObj(), GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f,
                            GX_FALSE, GX_FALSE, GX_ANISO_1);
            GXInitTexObj(mDoGph_gInf_c::getFrameBufferTexObj(), frameBufferTex, halfWidth, halfHeight,
                        (GXTexFmt)mDoGph_gInf_c::getFrameBufferTimg()->format, GX_CLAMP, GX_CLAMP,
                        GX_FALSE);
            GXInitTexObjLOD(mDoGph_gInf_c::getFrameBufferTexObj(), GX_LINEAR, GX_LINEAR, 0.0f, 0.0f,
                            0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
            GXPixModeSync();
            GXInvalidateTexAll();
            GXLoadTexObj(mDoGph_gInf_c::getFrameBufferTexObj(), GX_TEXMAP1);
            GXLoadTexObj(mDoGph_gInf_c::getZbufferTexObj(), GX_TEXMAP0);

            if (0.0f != g_env_light.mDemoAttentionPoint) {
                if (g_env_light.mDemoAttentionPoint >= 0.0f) {
                    l_tevColor0.a = -254.0f + 509.0f * g_env_light.mDemoAttentionPoint;
                } else {
                    l_tevColor0.a = -254.0f + 509.0f * (1.0f + g_env_light.mDemoAttentionPoint);
                }
            }

            #if DEBUG
            if (g_kankyoHIO.navy.demo_adjust_SW) {
                l_tevColor0.a = g_kankyoHIO.navy.demo_focus_pos;
            }
            #endif

            GXSetTevColorS10(GX_TEVREG0, l_tevColor0);
            GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_ALPHA, GX_CH_GREEN, GX_CH_BLUE, GX_CH_RED);
            GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP3);
            GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_KONST, GX_CA_TEXA, GX_CA_KONST, GX_CA_ZERO);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_COMP_A8_EQ, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);

            GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
            GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_A0);
            GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);

            GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
            GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
            GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

            GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD2, GX_TEXMAP1, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE3, GX_CC_CPREV, GX_CC_TEXC, GX_CC_HALF, GX_CC_ZERO);
            GXSetTevColorOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
            GXSetTevAlphaOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

            GXSetZCompLoc(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
            if (g_env_light.mDemoAttentionPoint >= 0.0f) {
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
                GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_OR, GX_GREATER, 0);
            } else {
                GXSetBlendMode(GX_BM_BLEND, GX_BL_INVSRCALPHA, GX_BL_SRCALPHA, GX_LO_CLEAR);
                GXSetAlphaCompare(GX_LESS, 0xff, GX_AOP_OR, GX_LESS, 0xff);
            }

            GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, g_clearColor);
            GXSetCullMode(GX_CULL_NONE);
            GXSetDither(GX_TRUE);
            GXSetNumIndStages(0);
            Mtx44 ortho;
            C_MTXOrtho(ortho, param_1->y_orig, param_1->y_orig + param_1->height, param_1->x_orig,
                    param_1->x_orig + param_1->width, 0.0f, 10.0f);
            GXLoadPosMtxImm(cMtx_getIdentity(), 0);

            #if DEBUG
            mDoMtx_stack_c::transS(g_kankyoHIO.navy.demo_focus_offset_x, g_kankyoHIO.navy.demo_focus_offset_y, 0.0f);
            #else
            mDoMtx_stack_c::transS(0.0025f, 0.0025f, 0.0f);
            #endif
            GXLoadTexMtxImm(mDoMtx_stack_c::get(), 0x1e, GX_MTX2x4);

            #if DEBUG
            mDoMtx_stack_c::transS(-g_kankyoHIO.navy.demo_focus_offset_x, -g_kankyoHIO.navy.demo_focus_offset_y, 0.0f);
            #else
            mDoMtx_stack_c::transS(-0.0025f, -0.0025f, 0.0f);
            #endif
            GXLoadTexMtxImm(mDoMtx_stack_c::get(), 0x21, GX_MTX2x4);

            GXClearVtxDesc();
            GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S8, 0);
            GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3c);
            GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, 0x1e);
            GXSetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, 0x21);
            GXSetNumChans(0);
            GXSetNumTexGens(3);
            GXSetNumTevStages(4);
            GXSetProjection(ortho, GX_ORTHOGRAPHIC);
            GXSetCurrentMtx(0);

            if (l_tevColor0.a > -255 && sp8 == 1) {
                GXBegin(GX_QUADS, GX_VTXFMT0, 4);
                GXPosition3s16(x_orig, y_orig_pos, -5);
                GXTexCoord2s8(0, 0);
                GXPosition3s16(width, y_orig_pos, -5);
                GXTexCoord2s8(1, 0);
                GXPosition3s16(width, height, -5);
                GXTexCoord2s8(1, 1);
                GXPosition3s16(x_orig, height, -5);
                GXTexCoord2s8(0, 1);
                GXEnd();
            }

            GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
            GXSetProjection(param_0->projMtx, GX_PERSPECTIVE);
        }
    }
}

static void trimming(view_class* param_0, view_port_class* param_1) {
    UNUSED(param_0);

    s16 y_orig = (int)param_1->y_orig & ~7;
    s16 y_orig_pos = y_orig < 0 ? 0 : y_orig;
    if ((y_orig_pos == 0) && (param_1->scissor.y_orig != param_1->y_orig ||
                              (param_1->scissor.height != param_1->height)))
    {
        s32 sc_top = (int)param_1->scissor.y_orig;
        s32 sc_bottom = param_1->scissor.y_orig + param_1->scissor.height;
        GXSetNumChans(1);
        GXSetChanCtrl(GX_ALPHA0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
        GXSetNumTexGens(0);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetZCompLoc(1);
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, g_clearColor);
        GXSetCullMode(GX_CULL_NONE);
        GXSetDither(GX_TRUE);
        GXSetNumIndStages(0);
        Mtx44 ortho;
        C_MTXOrtho(ortho, 0.0f, FB_HEIGHT, 0.0f, FB_WIDTH, 0.0f, 10.0f);
        GXLoadPosMtxImm(cMtx_getIdentity(), 0);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
        GXSetProjection(ortho, GX_ORTHOGRAPHIC);
        GXSetCurrentMtx(0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 8);
        GXPosition3s16(0, 0, -5);
        GXPosition3s16(FB_WIDTH, 0, -5);
        GXPosition3s16(FB_WIDTH, sc_top, -5);
        GXPosition3s16(0, sc_top, -5);
        GXPosition3s16(0, sc_bottom, -5);
        GXPosition3s16(FB_WIDTH, sc_bottom, -5);
        GXPosition3s16(FB_WIDTH, FB_HEIGHT, -5);
        GXPosition3s16(0, FB_HEIGHT, -5);
        GXEnd();
    }
}

void mDoGph_drawFilterQuad(s8 param_0, s8 param_1) {
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2s8(0, 0);
    GXTexCoord2s8(0, 0);
    GXPosition2s8(param_0, 0);
    GXTexCoord2s8(1, 0);
    GXPosition2s8(param_0, param_1);
    GXTexCoord2s8(1, 1);
    GXPosition2s8(0, param_1);
    GXTexCoord2s8(0, 1);
    GXEnd();
}

void mDoGph_gInf_c::bloom_c::create() {
    if (m_buffer == NULL) {
        // HD: always the same picture
        m_buffer = l_halfBufferKey[0];
        GX2InitSampler(&mPointSampler, GX2_TEX_CLAMP_CLAMP, GX2_TEX_XY_FILTER_POINT);
        GX2InitSamplerXYFilter(&mPointSampler, GX2_TEX_XY_FILTER_POINT, GX2_TEX_XY_FILTER_POINT, 0);
        GX2InitSamplerZMFilter(&mPointSampler, GX2_TEX_Z_FILTER_POINT, GX2_TEX_MIP_FILTER_NONE);
        GX2InitSampler(&mLinearSampler, GX2_TEX_CLAMP_CLAMP, GX2_TEX_XY_FILTER_LINEAR);
        GX2InitSamplerXYFilter(&mLinearSampler, GX2_TEX_XY_FILTER_LINEAR, GX2_TEX_XY_FILTER_LINEAR, 0);
        GX2InitSamplerZMFilter(&mLinearSampler, GX2_TEX_Z_FILTER_POINT, GX2_TEX_MIP_FILTER_NONE);

        mEnable = false;
        mMode = 0;
        mPoint = 128;
        mBlureSize = 64;
        mBlureRatio = 128;
        mBlendColor = (GXColor){255, 255, 255, 255};
    }
}

void mDoGph_gInf_c::bloom_c::remove() {
    m_buffer = NULL;
    mMonoColor.a = 0;
}

void mDoGph_gInf_c::bloom_c::draw() {
    bool enabled = mEnable && m_buffer != NULL;
    if (mMonoColor.a != 0 || enabled) {
        GXSetViewport(0.0f, 0.0f, FB_WIDTH, FB_HEIGHT, 0.0f, 1.0f);
        GXSetScissor(0, 0, FB_WIDTH, FB_HEIGHT);
        GXLoadTexObj(getFrameBufferTexObj(), GX_TEXMAP0);
        GXSetNumChans(0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3c);
        GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_GREEN);
        GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetZCompLoc(1);
        GXSetZMode(0, GX_ALWAYS, 0);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, g_clearColor);
        GXSetFogRangeAdj(0, 0, 0);
        GXSetCullMode(GX_CULL_NONE);
        GXSetDither(1);
        Mtx44 ortho;
        C_MTXOrtho(ortho, 0.0f, 4.0f, 0.0f, 4.0f, 0.0f, 10.0f);
        GXLoadPosMtxImm(cMtx_getIdentity(), 0);
        GXSetProjection(ortho, GX_ORTHOGRAPHIC);
        GXSetCurrentMtx(0);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        #if PLATFORM_WII
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S8, 0);
        #else
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_RGB8, 0);
        #endif
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S8, 0);
        if (mMonoColor.a != 0) {
            GXSetNumTevStages(1);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C2, GX_CC_ZERO);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A2);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP1, GX_TEV_SWAP1);
            GXSetTevColor(GX_TEVREG2, mMonoColor);
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_OR);
            mDoGph_drawFilterQuad(4, 4);
        }
        if (enabled) {
            GXSetTexCopySrc(0, 0, FB_WIDTH / 2, FB_HEIGHT / 2);
            GXSetTexCopyDst(FB_WIDTH / 2, FB_HEIGHT / 2, GX_TF_RGBA8, 0);
            GXCopyTex(m_buffer, 0);
            GXSetNumTevStages(3);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_TEXC, GX_CC_TEXA, GX_CC_HALF, GX_CC_ZERO);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP1, GX_TEV_SWAP1);
            GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_TEXC, GX_CC_CPREV, GX_CC_HALF, GX_CC_C0);
            GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
            GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP3, GX_TEV_SWAP3);
            GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO);
            GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
            GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_OR);
            GXColorS10 tevColor0 = {(s16)-mPoint, (s16)-mPoint, (s16)-mPoint, 0x40};
            GXSetTevColorS10(GX_TEVREG0, tevColor0);
            GXColor tevColor1 = {mBlureRatio, mBlureRatio, mBlureRatio, mBlureRatio};
            GXSetTevColor(GX_TEVREG1, tevColor1);
            GXPixModeSync();
            mDoGph_drawFilterQuad(2, 2);
            GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
            GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
            GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
            void* zBufferTex = getZbufferTex();
            GXSetTexCopySrc(0, 0, FB_WIDTH / 2, FB_HEIGHT / 2);
            GXSetTexCopyDst(FB_WIDTH / 4, FB_HEIGHT / 4, GX_TF_RGBA8, GX_TRUE);
            GXCopyTex(zBufferTex, 0);
            GXTexObj auStack_c0;
            GXInitTexObj(&auStack_c0, zBufferTex, FB_WIDTH / 4, FB_HEIGHT / 4, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP,
                         GX_FALSE);
            GXInitTexObjLOD(&auStack_c0, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                            GX_ANISO_1);
            GXLoadTexObj(&auStack_c0, GX_TEXMAP0);
            GXSetNumTexGens(8);
            u32 iVar11 = 0x1e;
            int sVar10 = 0;
            GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3c);
            for (int texCoord = (int)GX_TEXCOORD1; texCoord < (int)GX_MAX_TEXCOORD; texCoord++) {
                GXSetTexCoordGen((GXTexCoordID)texCoord, GX_TG_MTX2x4, GX_TG_TEX0, iVar11);
                f32 dVar15 = mBlureSize * (1.0f / 6400.0f);
                mDoMtx_stack_c::transS((dVar15 * cM_scos(sVar10)) * getInvScale(),
                                       dVar15 * cM_ssin(sVar10), 0.0f);
                GXLoadTexMtxImm(mDoMtx_stack_c::get(), iVar11, GX_MTX2x4);

                iVar11 += 3;
                sVar10 += 0x2492;
            }
            GXSetNumTevStages(8);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_A1, GX_CC_ZERO);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            for (int tevStage = (int)GX_TEVSTAGE1; tevStage < 8; tevStage++) {
                GXSetTevOrder((GXTevStageID)tevStage, (GXTexCoordID)tevStage, GX_TEXMAP0,
                              GX_COLOR_NULL);
                GXSetTevColorIn((GXTevStageID)tevStage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_A1,
                                GX_CC_CPREV);
                GXSetTevColorOp((GXTevStageID)tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_TRUE, GX_TEVPREV);
                GXSetTevAlphaIn((GXTevStageID)tevStage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                                GX_CA_A0);
                GXSetTevAlphaOp((GXTevStageID)tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_TRUE, GX_TEVPREV);
            }
            GXPixModeSync();
            mDoGph_drawFilterQuad(1, 1);
            GXSetTexCopySrc(0, 0, FB_WIDTH / 4, FB_HEIGHT / 4);
            GXSetTexCopyDst(FB_WIDTH / 8, FB_HEIGHT / 8, GX_TF_RGBA8, GX_TRUE);
            GXCopyTex(zBufferTex, GX_FALSE);
            GXTexObj auStack_e0;
            GXInitTexObj(&auStack_e0, zBufferTex, FB_WIDTH / 8, FB_HEIGHT / 8, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP,
                         GX_FALSE);
            GXInitTexObjLOD(&auStack_c0, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                            GX_ANISO_1);
            GXLoadTexObj(&auStack_e0, GX_TEXMAP0);
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_OR);
            GXPixModeSync();
            GXInvalidateTexAll();
            mDoGph_drawFilterQuad(1, 1);
            GXSetTexCopySrc(0, 0, FB_WIDTH / 4, FB_HEIGHT / 4);
            GXSetTexCopyDst(FB_WIDTH / 4, FB_HEIGHT / 4, GX_TF_RGBA8, GX_FALSE);
            GXCopyTex(zBufferTex, GX_FALSE);
            GXInitTexObj(&auStack_e0, m_buffer, FB_WIDTH / 2, FB_HEIGHT / 2, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP,
                         GX_FALSE);
            GXInitTexObjLOD(&auStack_e0, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                            GX_ANISO_1);
            GXLoadTexObj(&auStack_e0, GX_TEXMAP0);
            GXSetNumTexGens(1);
            GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3c);
            GXSetNumTevStages(1);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ONE, GX_LO_OR);
            mDoGph_drawFilterQuad(2, 2);
            GXLoadTexObj(&auStack_c0, GX_TEXMAP0);
            GXSetTevColor(GX_TEVREG0, mBlendColor);
            GXSetNumTevStages(1);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                            GX_TEVPREV);
            GXSetBlendMode(GX_BM_BLEND, mMode == 1 ? GX_BL_INVDSTCLR : GX_BL_ONE, GX_BL_SRCALPHA, GX_LO_OR);
            GXPixModeSync();
            GXInvalidateTexAll();
            mDoGph_drawFilterQuad(4, 4);
        }
    }
}

static void retry_captue_frame(view_class* param_0, view_port_class* param_1, int param_2) {
    UNUSED(param_0);
    UNUSED(param_2);

    s16 x_orig = (int)param_1->x_orig & ~7;
    s16 y_orig = (int)param_1->y_orig & ~7;
    s16 width = (int)param_1->width & ~7;
    s16 height = (int)param_1->height & ~7;

    if (!dComIfGp_isPauseFlag()) {
        // HD: the picture knows its size
        ResTIMG* timg = mDoGph_gInf_c::getFrameBufferTimg();
        GXSetTexCopySrc(x_orig, y_orig, width, height);
        GXSetTexCopyDst(timg->width, timg->height, (GXTexFmt)timg->format, GX_TRUE);
        GXCopyTex(mDoGph_gInf_c::getFrameBufferTex(), GX_FALSE);
    }
}

static void motionBlure(view_class* param_0) {
    if (g_env_light.is_blure) {
        GXLoadTexObj(mDoGph_gInf_c::getFrameBufferTexObj(), GX_TEXMAP0);
        GXColor local_60;
        local_60.a = mDoGph_gInf_c::getBlureRate();
        GXSetNumChans(0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1e);
        GXSetNumTevStages(1);
        GXSetTevColor(GX_TEVREG0, local_60);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetZCompLoc(1);
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, g_clearColor);
        GXSetCullMode(GX_CULL_NONE);
        GXSetDither(GX_TRUE);
        Mtx44 ortho;
        C_MTXOrtho(ortho, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 10.0f);
        GXLoadPosMtxImm(cMtx_getIdentity(), 0);
        GXLoadTexMtxImm(mDoGph_gInf_c::getBlureMtx(), 0x1e, GX_MTX2x4);
        GXSetProjection(ortho, GX_ORTHOGRAPHIC);
        GXSetCurrentMtx(0);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        #if PLATFORM_WII
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S8, 0);
        #else
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_RGB8, 0);
        #endif
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S8, 0);
        mDoGph_drawFilterQuad(1, 1);
        GXSetProjection(param_0->projMtx, GX_PERSPECTIVE);
    }
    if (mDoGph_gInf_c::isBlure()) {
        g_env_light.is_blure = 1;
    } else {
        g_env_light.is_blure = 0;
    }
}

static void setLight() {
    GXLightObj obj;

    GXInitLightPos(&obj, -35000.0f, 0.0f, -30000.0f);
    GXInitLightDir(&obj, 0.0f, 0.0f, 0.0f);
    GXInitLightColor(&obj, g_whiteColor);
    GXInitLightDistAttn(&obj, 0.0f, 0.0f, GX_DA_GENTLE);
    GXInitLightSpot(&obj, 0.0f, GX_SP_FLAT);
    GXLoadLightObjImm(&obj, GX_LIGHT0);
}

#if DEBUG
static void captureScreenSetProjection(Mtx44& m) {
    if (fapGm_HIO_c::isCaptureScreen()) {
        f32 local_88[7];

        GXGetProjectionv(local_88);
        if (int(local_88[0]) == 0) {
            m[0][0] = local_88[1];
            m[0][1] = 0.0f;
            m[0][2] = local_88[2];
            m[0][3] = 0.0f;
            m[1][0] = 0.0f;
            m[1][1] = local_88[3];
            m[1][2] = local_88[4];
            m[1][3] = 0.0f;
            m[2][0] = 0.0f;
            m[2][1] = 0.0f;
            m[2][2] = local_88[5];
            m[2][3] = local_88[6];
            m[3][0] = 0.0f;
            m[3][1] = 0.0f;
            m[3][2] = -1.0f;
            m[3][3] = 0.0f;
            CPerspDivider divider(m, fapGm_HIO_c::getCaptureScreenDivH(), fapGm_HIO_c::getCaptureScreenDivV());
            divider.divide(m, fapGm_HIO_c::getCaptureScreenNumH(), fapGm_HIO_c::getCaptureScreenNumV());
            GXSetProjection(m, GX_PERSPECTIVE);
        } else {
            m[0][0] = local_88[1];
            m[0][1] = 0.0f;
            m[0][2] = 0.0f;
            m[0][3] = local_88[2];
            m[1][0] = 0.0f;
            m[1][1] = local_88[3];
            m[1][2] = 0.0f;
            m[1][3] = local_88[4];
            m[2][0] = 0.0f;
            m[2][1] = 0.0f;
            m[2][2] = local_88[5];
            m[2][3] = local_88[6];
            m[3][0] = 0.0f;
            m[3][1] = 0.0f;
            m[3][2] = 0.0f;
            m[3][3] = 1.0f;
            COrthoDivider divider(m, fapGm_HIO_c::getCaptureScreenDivH(), fapGm_HIO_c::getCaptureScreenDivV());
            divider.divide(m, fapGm_HIO_c::getCaptureScreenNumH(), fapGm_HIO_c::getCaptureScreenNumV());
            GXSetProjection(m, GX_ORTHOGRAPHIC);
        }
    }
}

static void captureScreenSetPort() {
    Mtx44 m;
    captureScreenSetProjection(m);
}

static void captureScreenSetScissor(scissor_class* scissor) {
    if (fapGm_HIO_c::isCaptureScreen()) {
        scissor->x_orig *= fapGm_HIO_c::getCaptureScreenDivH();
        scissor->y_orig *= fapGm_HIO_c::getCaptureScreenDivV();
        scissor->width *= fapGm_HIO_c::getCaptureScreenDivH();
        scissor->height *= fapGm_HIO_c::getCaptureScreenDivV();
        f32 f29 = fapGm_HIO_c::getCaptureScreenNumH() * 640;
        f32 f27 = (fapGm_HIO_c::getCaptureScreenNumH() + 1) * 640;
        f32 f28 = fapGm_HIO_c::getCaptureScreenNumV() * 456;
        f32 f26 = (fapGm_HIO_c::getCaptureScreenNumV() + 1) * 456;
        f32 f31 = scissor->x_orig + scissor->width;
        if (f31 < f29) {
            f31 = 0.0f;
        } else if (f31 > f27) {
            f31 = 640.0f;
        } else {
            f31 -= f29;
        }
        if (scissor->x_orig < f29) {
            scissor->x_orig = 0.0f;
        } else if (scissor->x_orig > f27) {
            scissor->x_orig = 640.0f;
        } else {
            scissor->x_orig -= f29;
        }
        scissor->width = f31 - scissor->x_orig;
        f32 f30 = scissor->y_orig + scissor->height;
        if (f30 < f28) {
            f30 = 0.0f;
        } else if (f30 > f26) {
            f30 = 456.0f;
        } else {
            f30 -= f28;
        }
        if (scissor->y_orig < f28) {
            scissor->y_orig = 0.0f;
        } else if (scissor->y_orig > f26) {
            scissor->y_orig = 456.0f;
        } else {
            scissor->y_orig -= f28;
        }
        scissor->height = f30 - scissor->y_orig;
    }
}

static void captureScreenPerspDrawInfo(JPADrawInfo& info) {
    if (fapGm_HIO_c::isCaptureScreen()) {
        Mtx44 m;
        info.getPrjMtx(m);
        m[0][0] *= 2.0f;
        m[0][2] = 0.0f;
        m[1][1] *= -2.0f;
        m[1][2] = 0.0f;
        m[2][3] = -2.0f;
        CPerspDivider divider(m, fapGm_HIO_c::getCaptureScreenDivH(), fapGm_HIO_c::getCaptureScreenDivV());
        divider.divide(m, fapGm_HIO_c::getCaptureScreenNumH(), fapGm_HIO_c::getCaptureScreenNumV());
        m[0][0] *= 0.5f;
        m[0][2] = m[0][2] * 0.5f - 0.5f;
        m[1][1] *= -0.5f;
        m[1][2] = m[1][2] * -0.5f - 0.5f;
        m[2][3] = 0.0f;
        info.setPrjMtx(m);
    }
}
#endif

static void drawItem3D() {
    Mtx item_mtx;
    dMenu_Collect3D_c::setupItem3D(item_mtx);

    #if DEBUG
    captureScreenSetPort();
    #endif

    setLight();
    j3dSys.setViewMtx(item_mtx);
    GXSetClipMode(GX_CLIP_DISABLE);
    dComIfGd_drawListItem3d();
    GXSetClipMode(GX_CLIP_ENABLE);
    j3dSys.reinitGX();
}

// HD: the layer that runs GX on top of GX2
extern int GXHD_fetchMode;
extern int GXHD_fetchOption;
extern "C" {
// where the following is drawn: 0 television, 1 GamePad, 2 a buffer of our own
void GXHD_setDrawScreen(int i_screen);
// both screens show the same picture
void GXHD_copyScreen();
// left and right are swapped: the other sides of the triangles are culled
void GXHD_setMirror(bool i_mirror);
// makes a texture of the depth that has been drawn
void GXHD_copyDepth();
// draws the copied picture and its depth over the whole screen
void GXHD_drawCopy();
}
int func_02BDE9B0();
int dHd_getDrawScreen();
bool func_02BDE9BC();
void func_02005EA4();
void func_02005EDC();
void func_0200DB84();

// HD: a variable that has another value for a while
class mDoGph_setInt_c {
public:
    mDoGph_setInt_c(int& i_var, int i_value) : mpVar(&i_var), mOld(i_var) { i_var = i_value; }
    ~mDoGph_setInt_c() { *mpVar = mOld; }

private:
    int* mpVar;
    int mOld;
};

// HD: while particles and 2D are drawn
struct mDoGph_fetchState_c {
    mDoGph_fetchState_c() : mOption(GXHD_fetchOption, 0), mMode(GXHD_fetchMode, 3) {}

    mDoGph_setInt_c mOption;
    mDoGph_setInt_c mMode;
};

#define DRAW_PARTICLE(call)                                                                        \
    {                                                                                              \
        mDoGph_fetchState_c state;                                                                 \
        call;                                                                                      \
    }

#define DRAW_LIST(call)                                                                            \
    {                                                                                              \
        mDoGph_setInt_c option(GXHD_fetchOption, 0);                                               \
        call;                                                                                      \
    }

// HD: the menus switch it on: everything is then drawn into one buffer
extern u8 g_isOneBuffer;
// HD: everything that is drawn from now on goes into the effects' buffer
static void setEffectBuffer() {
    GX2SetColorBuffer(&l_effectColorBuffer, 0);
    GX2SetDepthBuffer(&l_effectDepthBuffer);
    GX2SetViewport(0.0f, 0.0f, l_effectColorBuffer.surface.width, l_effectColorBuffer.surface.height, 0.0f, 1.0f);
    GX2SetScissor(0, 0, l_effectColorBuffer.surface.width, l_effectColorBuffer.surface.height);
}

// HD: makes the depth of the effects' buffer from the picture's
static void drawCopiedDepth() {
    int old_screen = dHd_getDrawScreen();
    GXHD_setDrawScreen(2);
    setEffectBuffer();
    GX2SetColorControl(GX2_LOGIC_OP_COPY, 0, 0, 1);
    GX2SetDepthOnlyControl(1, 1, GX2_COMPARE_ALWAYS);
    GXHD_setShader(GXHD_getCopyShader(GXHD_copyShaders, 10));
    GX2Invalidate(GX2_INVALIDATE_COLOR_BUFFER, GXHD_depthTexture.surface.image, GXHD_depthTexture.surface.imageSize);
    GX2Invalidate(GX2_INVALIDATE_DEPTH_BUFFER, GXHD_depthTexture.surface.image, GXHD_depthTexture.surface.imageSize);
    GX2Invalidate(GX2_INVALIDATE_TEXTURE, GXHD_depthTexture.surface.image, GXHD_depthTexture.surface.imageSize);
    GX2SetPixelTexture(&GXHD_depthTexture, 0);
    GX2SetPixelSampler(&l_pointSampler, 0);
    GX2DrawEx(GX2_PRIMITIVE_TRIANGLES, 3, 0, 1);
    GXHD_countDraw(8);
    GXHD_setDrawScreen(old_screen);
    l_isEffectBufferUsed = false;
}

// HD: starts drawing into the effects' buffer (the names of these two came from the wrong way round)
void mDoGph_beginMainBuffer(BOOL i_force) {
    if (i_force || !l_isDepthCopied) {
        GXHD_copyDepth();
        drawCopiedDepth();
        l_isDepthCopied = true;
    } else if (l_isEffectBufferUsed) {
        GX2ClearColor(&l_effectColorBuffer, 0.0f, 0.0f, 0.0f, 1.0f);
        GXHD_countDraw(8);
    }

    GXHD_setDrawScreen(0);
    setEffectBuffer();
    GXSetAlphaUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXHD_setOption(2, 1);
    l_effectDrawCount = GXHD_getDrawCount();
    l_isEffectBufferUsed = false;
}

// HD: lays the effects over the picture, and goes on drawing into the picture
void mDoGph_beginEffectBuffer() {
    if (GXHD_getDrawCount() != l_effectDrawCount) {
        // one triangle that covers the screen
        static const f32 l_texScale[4] = {0.5f, -0.5f, 0.5f, 0.5f};

        GXHD_setDrawScreen(2);
        GX2SetColorBuffer(&GXHD_mainColorBuffer, 0);
        GX2SetViewport(0.0f, 0.0f, GXHD_mainColorBuffer.surface.width, GXHD_mainColorBuffer.surface.height, 0.0f, 1.0f);
        GX2SetScissor(0, 0, GXHD_mainColorBuffer.surface.width, GXHD_mainColorBuffer.surface.height);
        GX2SetColorControl(GX2_LOGIC_OP_COPY, 1, 0, 1);
        GX2SetBlendControl(0, GX2_BLEND_ONE, GX2_BLEND_SRC_ALPHA, 0, 0, GX2_BLEND_ONE, GX2_BLEND_SRC_ALPHA, 0);
        GX2SetTargetChannelMasks(7, 7, 7, 7, 7, 7, 7, 7);
        GXHD_setShader(GXHD_getCopyShader(GXHD_copyShaders, 9));
        GX2SetVertexUniformReg(0, 4, l_texScale);
        GX2Invalidate(GX2_INVALIDATE_COLOR_BUFFER, l_effectTexture.surface.image, l_effectTexture.surface.imageSize);
        GX2Invalidate(GX2_INVALIDATE_TEXTURE, l_effectTexture.surface.image, l_effectTexture.surface.imageSize);
        GX2SetPixelTexture(&l_effectTexture, 0);
        GX2SetPixelSampler(&l_linearSampler, 0);
        GX2DrawEx(GX2_PRIMITIVE_TRIANGLES, 3, 0, 1);
        GXHD_countDraw(8);
        GX2Invalidate(GX2_INVALIDATE_COLOR_BUFFER, GXHD_mainColorBuffer.surface.image,
                      GXHD_mainColorBuffer.surface.imageSize);
        l_isEffectBufferUsed = true;
    }

    GXHD_setDrawScreen(0);
    GXHD_setOption(2, 0);
    GXSetAlphaUpdate(GX_FALSE);
}

// HD: what the shapes write, besides J3DSysDrawMode_OpaTexEdge and J3DSysDrawMode_Xlu
enum {
    DRAW_MODE_DEPTH_e = 8,
    DRAW_MODE_ALPHA_e = 16,
};

// HD: the depth of the ground is drawn first, so that nothing behind it costs time later
static void drawDepthFirst(view_class* i_view, view_port_class* i_port) {
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetColorUpdate(GX_FALSE);
    GXSetNumChans(0);
    GXSetNumIndStages(0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, g_clearColor);
    GXSetFogRangeAdj(GX_DISABLE, 0, NULL);
    GXSetCullMode(GX_CULL_BACK);
    GXSetDither(GX_TRUE);

    J3DShape::resetVcdVatCache();
    j3dSys.mDrawMode = DRAW_MODE_DEPTH_e;
    dComIfGd_getOpaListBG()->draw();
    dComIfGd_getOpaListDarkBG()->draw();

    // the black bars above and below, except where the camera keeps its own size
    camera_process_class* camera = dComIfGp_getCamera(dComIfGp_getPlayerCameraID(0));
    if ((camera == NULL || (camera->mCamera.mTrimSize != 0 && camera->mCamera.mTrimSize != 1)) &&
        i_view != NULL && i_port != NULL)
    {
        s16 y_orig = (int)i_port->y_orig & ~7;
        s16 y_orig_pos = y_orig < 0 ? 0 : y_orig;
        if (y_orig_pos == 0 && (i_port->scissor.y_orig != i_port->y_orig ||
                                i_port->scissor.height != i_port->height))
        {
            s32 sc_top = (int)i_port->scissor.y_orig;
            s32 sc_bottom = i_port->scissor.y_orig + i_port->scissor.height;
            GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
            GXSetCullMode(GX_CULL_NONE);
            Mtx44 ortho;
            C_MTXOrtho(ortho, 0.0f, FB_HEIGHT, 0.0f, FB_WIDTH, 0.0f, 10.0f);
            GXLoadPosMtxImm(cMtx_getIdentity(), 0);
            GXClearVtxDesc();
            GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
            GXSetProjection(ortho, GX_ORTHOGRAPHIC);
            GXSetCurrentMtx(0);
            GXBegin(GX_QUADS, GX_VTXFMT0, 8);
            GXPosition3s16(0, 0, 0);
            GXPosition3s16(FB_WIDTH, 0, 0);
            GXPosition3s16(FB_WIDTH, sc_top, 0);
            GXPosition3s16(0, sc_top, 0);
            GXPosition3s16(0, sc_bottom, 0);
            GXPosition3s16(FB_WIDTH, sc_bottom, 0);
            GXPosition3s16(FB_WIDTH, FB_HEIGHT, 0);
            GXPosition3s16(0, FB_HEIGHT, 0);
            GXEnd();
            GXSetProjection(i_view->projMtx, GX_PERSPECTIVE);
            J3DShape::resetVcdVatCache();
        }
    }

    GXSetColorUpdate(GX_TRUE);
}

// HD: writes only the alpha of the invisible things
static void drawInvisibleAlpha() {
    static const GXColor l_color = {0xFF, 0xFF, 0xFF, 0xFF};

    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetColorUpdate(GX_FALSE);
    GXSetNumChans(0);
    GXSetNumIndStages(0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevColor(GX_TEVREG0, l_color);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, g_clearColor);
    GXSetFogRangeAdj(GX_DISABLE, 0, NULL);
    GXSetCullMode(GX_CULL_BACK);
    GXSetDither(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);

    j3dSys.mDrawMode = DRAW_MODE_ALPHA_e;
    J3DShape::resetVcdVatCache();
    dComIfGd_getXluListInvisible()->draw();

    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
}

static bool isDarkOrFadeStage() {
    return strcmp(dComIfGp_getStartStageName(), "F_SP127") == 0 || (mDoGph_gInf_c::isFade() & 0x80) != 0;
}

int mDoGph_Painter() {
    // the original does not set is_error when there is no viewer
    bool is_error = false;
    mDoHdErrorViewer_c* viewer = mDoHdErrorViewer_c::sInstance;
    if (viewer != NULL) {
        viewer->move();
        is_error = viewer->isShown();
    }

    dComIfGp_particle_calcMenu();

    JFWDisplay::getManager()->setFader(mDoGph_gInf_c::getFader());
    mDoGph_gInf_c::setClearColor(mDoGph_gInf_c::getBackColor());
    mDoGph_gInf_c::beginRender();
    l_isDepthCopied = false;
    GXSetAlphaUpdate(GX_DISABLE);
    mDoGph_gInf_c::setBackColor(g_clearColor);
    j3dSys.drawInit();
    GXSetDither(GX_ENABLE);

    J2DOrthoGraph ortho(0.0f, 0.0f, FB_WIDTH, FB_HEIGHT, -1.0f, 1.0f);
    ortho.setOrtho(mDoGph_gInf_c::getMinXF(), mDoGph_gInf_c::getMinYF(), mDoGph_gInf_c::getWidthF(),
                   mDoGph_gInf_c::getHeightF(), -1.0f, 1.0f);
    ortho.setPort();
    dComIfGp_setCurrentGrafPort(&ortho);

    // HD: the screen that does not have the game shows the last picture
    if (func_02BDE9B0() || func_02BDE9BC()) {
        GXHD_setDrawScreen(!func_02BDE9B0());
        if (g_padScreen != NULL) {
            g_padScreen->drawLogo();
        }
        if (is_error) {
            mDoHdErrorViewer_c::sInstance->drawTV();
        }
        GXHD_copyScreen();
        if (func_02BDE9B0()) {
            GX2ClearColor(GXHD_getColorBuffer(), 0.0f, 0.0f, 0.0f, 0.0f);
        }
        GXHD_setDrawScreen(0);
        ortho.setPort();
    }

    dComIfGd_drawCopy2D();

    if (dComIfGp_getWindowNum() != 0) {
        dDlst_window_c* window_p = dComIfGp_getWindow(0);
        int camera_id = window_p->getCameraID();
        camera_process_class* camera_p = dComIfGp_getCamera(camera_id);

        if (camera_p != NULL) {
            dComIfGd_imageDrawShadow(camera_p->view.viewMtx);

            view_port_class* view_port = window_p->getViewPort();
            view_port_class new_port;
            if (view_port->x_orig != 0.0f || view_port->y_orig != 0.0f) {
                new_port.x_orig = 0.0f;
                new_port.y_orig = 0.0f;
                new_port.width = FB_WIDTH;
                new_port.height = FB_HEIGHT;
                new_port.near_z = view_port->near_z;
                new_port.far_z = view_port->far_z;
                new_port.scissor = view_port->scissor;
                view_port = &new_port;
            }

            GXSetViewport(view_port->x_orig, view_port->y_orig, view_port->width, view_port->height,
                          view_port->near_z, view_port->far_z);
            GXSetScissor(view_port->x_orig, view_port->y_orig, view_port->width, view_port->height);

            JPADrawInfo draw_info(camera_p->view.viewMtx, camera_p->view.fovy, camera_p->view.aspect);

            if (mDoGph_gInf_c::isWideZoom()) {
                Mtx44 proj;
                draw_info.getPrjMtx(proj);

                proj[0][0] *= 2.0f;
                proj[0][2] = 0.0f;
                proj[1][1] *= -2.0f;
                proj[1][2] = 0.0f;
                proj[2][2] = -2.0f;
                mDoGph_gInf_c::setWideZoomProjection(proj);

                proj[0][0] *= 0.5f;
                proj[0][2] = (0.5f * proj[0][2]) - 0.5f;
                proj[1][1] *= -0.5f;
                proj[1][2] = (-0.5f * proj[1][2]) - 0.5f;
                proj[2][2] = 0.0f;
                draw_info.setPrjMtx(proj);
            }

            dComIfGp_setCurrentWindow(window_p);
            dComIfGp_setCurrentView(&camera_p->view);
            dComIfGp_setCurrentViewport(view_port);
            GXSetProjection(camera_p->view.projMtx, GX_PERSPECTIVE);

            j3dSys.setViewMtx(camera_p->view.viewMtx);
            dKy_setLight();
            GXHD_setMirror(!g_mapNotMirrored && g_mapMirrorOn);

            // HD: a list that is drawn before everything, then the depth of the ground on its own
            dComIfGd_drawOpaListFirst();
            drawDepthFirst(&camera_p->view, view_port);

            {
                mDoGph_fetchState_c state;
                dComIfGd_drawOpaListSky();
                dComIfGd_drawXluListSky();
            }

            GXSetClipMode(GX_CLIP_ENABLE);
            dComIfGd_drawOpaListBG();
            dComIfGd_drawOpaListDarkBG();
            dComIfGd_drawOpaListMiddle();

            DRAW_PARTICLE(dComIfGp_particle_drawFogPri0_B(&draw_info))
            DRAW_PARTICLE(dComIfGp_particle_drawNormalPri0_B(&draw_info))

            DRAW_LIST(dComIfGd_drawShadow(camera_p->view.viewMtx))
            DRAW_LIST(dComIfGd_drawOpaList())
            DRAW_LIST(dComIfGd_drawOpaListDark())
            DRAW_LIST(dComIfGd_drawOpaListPacket())

            dComIfGd_drawXluListBG();
            dComIfGd_drawXluListDarkBG();
            drawInvisibleAlpha();

            DRAW_PARTICLE(dComIfGp_particle_drawFogPri0_A(&draw_info))
            DRAW_PARTICLE(dComIfGp_particle_drawNormalPri0_A(&draw_info))

            DRAW_LIST(dComIfGd_drawXluList())
            DRAW_LIST(dComIfGd_drawXluListDark())

            j3dSys.reinitGX();
            GXSetClipMode(GX_CLIP_ENABLE);

            if (!g_isOneBuffer) {
                GXHD_copyDepth();
                drawCopiedDepth();
                l_isDepthCopied = true;
            }

            if (!dComIfGp_isPauseFlag()) {
                motionBlure(&camera_p->view);
                drawDepth2(&camera_p->view, view_port, dComIfGp_getCameraZoomForcus(camera_id));
                GXInvalidateTexAll();
                GXSetClipMode(GX_CLIP_ENABLE);

                if (!g_isOneBuffer) {
                    GXHD_drawCopy();
                }

                if (g_env_light.is_blure == 0) {
                    DRAW_LIST(dComIfGd_drawOpaListInvisible())
                    DRAW_LIST(dComIfGd_drawXluListInvisible())
                }

                // HD: from here on particles are drawn into a smaller buffer
                if (!g_isOneBuffer) {
                    mDoGph_beginMainBuffer(FALSE);
                }

                DRAW_PARTICLE(dComIfGp_particle_drawFogPri4(&draw_info))
                DRAW_PARTICLE(dComIfGp_particle_drawProjection(&draw_info))

                {
                    mDoGph_setInt_c option(GXHD_fetchOption, 0);
                    if (!dComIfGd_getListZxlu()->isEmpty()) {
                        if (!g_isOneBuffer) {
                            mDoGph_beginEffectBuffer();
                        }
                        dComIfGd_drawListZxlu();
                        if (!g_isOneBuffer) {
                            mDoGph_beginMainBuffer(TRUE);
                        }
                    }
                }

                GXSetClipMode(GX_CLIP_ENABLE);
                dComIfGd_drawOpaListFilter();
                GXSetClipMode(GX_CLIP_ENABLE);

                DRAW_PARTICLE(dComIfGp_particle_drawFogPri1(&draw_info))
                DRAW_PARTICLE(dComIfGp_particle_draw(&draw_info))
                DRAW_PARTICLE(dComIfGp_particle_drawFogPri2(&draw_info))
                DRAW_PARTICLE(dComIfGp_particle_drawFog(&draw_info))
                DRAW_PARTICLE(dComIfGp_particle_drawFogPri3(&draw_info))
                DRAW_PARTICLE(dComIfGp_particle_drawP1(&draw_info))
                DRAW_PARTICLE(dComIfGp_particle_drawDarkworld(&draw_info))

                if (!g_isOneBuffer) {
                    mDoGph_beginEffectBuffer();
                }

                retry_captue_frame(&camera_p->view, view_port, dComIfGp_getCameraZoomForcus(camera_id));
                GXSetClipMode(GX_CLIP_ENABLE);

                if (g_env_light.is_blure == 1) {
                    DRAW_LIST(dComIfGd_drawOpaListInvisible())
                    DRAW_LIST(dComIfGd_drawXluListInvisible())
                }

                if (!g_isOneBuffer) {
                    mDoGph_beginMainBuffer(FALSE);
                }

                DRAW_PARTICLE(dComIfGp_particle_drawScreen(&draw_info))
                GXSetClipMode(GX_CLIP_ENABLE);
                DRAW_LIST(dComIfGd_drawIndScreen())

                if (!g_isOneBuffer) {
                    mDoGph_beginEffectBuffer();
                }

                if (strcmp(dComIfGp_getStartStageName(), "F_SP124") == 0) {
                    retry_captue_frame(&camera_p->view, view_port, dComIfGp_getCameraZoomForcus(camera_id));
                }

                GXSetViewport(0.0f, 0.0f, FB_WIDTH, FB_HEIGHT, 0.0f, 1.0f);

                Mtx view_mtx;
                Mtx44 proj_mtx;
                C_MTXPerspective(proj_mtx, 60.8f, mDoGph_gInf_c::getAspect(), 1.0f, 100000.0f);
                GXSetProjection(proj_mtx, GX_PERSPECTIVE);
                cXyz eye(0.0f, 0.0f, -2.0f);
                cXyz up(0.0f, 1.0f, 0.0f);
                cMtx_lookAt(view_mtx, &eye, &cXyz::Zero, &up, 0);
                j3dSys.setViewMtx(view_mtx);
                dComIfGd_drawXluList2DScreen();

                j3dSys.setViewMtx(camera_p->view.viewMtx);
                GXSetProjection(camera_p->view.projMtx, GX_PERSPECTIVE);
                j3dSys.reinitGX();

                if (g_env_light.camera_water_in_status ||
                    !strcmp(dComIfGp_getStartStageName(), "D_MN08"))
                {
                    if (mDoGph_gInf_c::getBloom()->getMonoColor()->a != 0 ||
                        mDoGph_gInf_c::getBloom()->getEnable())
                    {
                        retry_captue_frame(&camera_p->view, view_port,
                                           dComIfGp_getCameraZoomForcus(camera_id));
                    }
                }

                mDoGph_gInf_c::getBloom()->draw();

                j3dSys.setViewMtx(camera_p->view.viewMtx);
                GXSetProjection(camera_p->view.projMtx, GX_PERSPECTIVE);
                dComIfGd_drawOpaList3Dlast();

                if (mDoGph_gInf_c::isWideZoom()) {
                    ortho.setOrtho(0.0f, 0.0f, FB_WIDTH_BASE, FB_HEIGHT_BASE, 100000.0f, -100000.0f);
                } else {
                    ortho.setOrtho(mDoGph_gInf_c::getMinXF(), mDoGph_gInf_c::getMinYF(),
                                   mDoGph_gInf_c::getWidthF(), mDoGph_gInf_c::getHeightF(), 100000.0f,
                                   -100000.0f);
                }
                ortho.setPort();

                Mtx trans_mtx;
                MTXTrans(trans_mtx, FB_WIDTH_BASE / 2, FB_HEIGHT_BASE / 2, 0.0f);
                JPADrawInfo draw_info2D(trans_mtx, 0.0f, FB_HEIGHT_BASE, 0.0f, FB_WIDTH_BASE);
                DRAW_PARTICLE(dComIfGp_particle_draw2Dgame(&draw_info2D))

                trimming(&camera_p->view, view_port);

                if (!isDarkOrFadeStage()) {
                    mDoGph_gInf_c::calcFade();
                }
            }
        }
    }

    GXHD_setMirror(false);
    GXSetClipMode(GX_CLIP_ENABLE);
    dDlst_list_c::calcWipe();
    j3dSys.reinitGX();

    ortho.setOrtho(mDoGph_gInf_c::getMinXF(), mDoGph_gInf_c::getMinYF(), mDoGph_gInf_c::getWidthF(),
                   mDoGph_gInf_c::getHeightF(), 100000.0f, -100000.0f);
    ortho.setPort();

    Mtx old_view_mtx;
    cMtx_copy(j3dSys.getViewMtx(), old_view_mtx);
    Mtx trans_mtx;
    MTXTrans(trans_mtx, FB_WIDTH_BASE / 2, FB_HEIGHT_BASE / 2, 0.0f);
    JPADrawInfo draw_info(trans_mtx, 0.0f, FB_HEIGHT_BASE, 0.0f, FB_WIDTH_BASE);

    if (!dComIfGp_isPauseFlag()) {
        DRAW_PARTICLE(dComIfGp_particle_draw2Dback(&draw_info))
    }
    DRAW_PARTICLE(dComIfGp_particle_draw2DmenuBack(&draw_info))

    ortho.setPort();
    DRAW_PARTICLE(dComIfGd_draw2DOpa())
    drawItem3D();
    ortho.setPort();

    if (g_isOneBuffer) {
        GXHD_copyDepth();
        GXHD_drawCopy();
    }

    DRAW_PARTICLE(dComIfGd_draw2DOpaTop())
    DRAW_LIST(dComIfGd_draw2DXlu())

    if (!dComIfGp_isPauseFlag()) {
        DRAW_PARTICLE(dComIfGp_particle_draw2Dfore(&draw_info))
    }

    j3dSys.setViewMtx(trans_mtx);
    DRAW_PARTICLE(dComIfGd_drawListCursor())

    if (isDarkOrFadeStage()) {
        mDoGph_gInf_c::calcFade();
    }

    DRAW_PARTICLE(dComIfGp_particle_draw2DmenuFore(&draw_info))
    j3dSys.setViewMtx(old_view_mtx);
    func_02005EA4();

    // HD: the GamePad's screen
    if (is_error) {
        if (func_02BDE9B0()) {
            mDoHdErrorViewer_c::sInstance->drawPad();
        } else {
            mDoHdErrorViewer_c::sInstance->drawTV();
        }
    }

    {
        mDoGph_fetchState_c state;
        GXHD_setDrawScreen(1);
        ortho.setOrtho(mDoGph_gInf_c::getMinXF(), mDoGph_gInf_c::getMinYF(), mDoGph_gInf_c::getWidthF(),
                       mDoGph_gInf_c::getHeightF(), -1.0f, 1.0f);
        ortho.setPort();
        if (g_padScreen != NULL) {
            g_padScreen->draw();
        }
        func_02005EDC();
        if (is_error && !func_02BDE9B0()) {
            mDoHdErrorViewer_c::sInstance->drawPad();
        }
        GXHD_setDrawScreen(0);
    }

    func_0200DB84();
    mDoGph_gInf_c::endRender();
    mDoGph_gInf_c::offWideZoom();
    return 1;
}

// HD: only the system's error, on both screens
int mDoGph_PainterError() {
    // the original does not set is_error when there is no viewer
    bool is_error = false;
    mDoHdErrorViewer_c* viewer = mDoHdErrorViewer_c::sInstance;
    if (viewer != NULL) {
        viewer->move();
        is_error = viewer->isShown();
    }

    if (func_02BDE9B0() || func_02BDE9BC()) {
        GXHD_setDrawScreen(!func_02BDE9B0());
        if (is_error) {
            mDoHdErrorViewer_c::sInstance->drawTV();
        }
        GXHD_copyScreen();
        if (func_02BDE9B0()) {
            GX2ClearColor(GXHD_getColorBuffer(), 0.0f, 0.0f, 0.0f, 0.0f);
        }
        GXHD_setDrawScreen(0);
    }

    if (is_error) {
        if (func_02BDE9B0()) {
            mDoHdErrorViewer_c::sInstance->drawPad();
        } else {
            mDoHdErrorViewer_c::sInstance->drawTV();
        }
    }

    mDoGph_setInt_c option(GXHD_fetchOption, 0);
    GXHD_setDrawScreen(1);
    if (is_error && !func_02BDE9B0()) {
        mDoHdErrorViewer_c::sInstance->drawPad();
    }
    GXHD_setDrawScreen(0);
    return 1;
}

#if DEBUG
mDoGph_HIO_c mDoGph_HIO;
#endif

static void dummy() {
    OS_REPORT("mDoGph_Create():Initial of Graphic \n");
}

int mDoGph_Create() {
    JKRSolidHeap* heap = mDoExt_createSolidHeapToCurrent(0, NULL, 0);
    mDoGph_gInf_c::create();
    dComIfGd_init();
    u32 var_r30 = mDoExt_adjustSolidHeap(heap);
    mDoExt_restoreCurrentHeap();

    OS_REPORT("mDoGph_Create 使用ヒープサイズ=%08x\n", var_r30);
    #if PLATFORM_SHIELD
    mDoGph_gInf_c::setHeap(heap);
    #endif

    #if DEBUG
    mDoGph_HIO.entryHIO();
    #endif
    return 1;
}
