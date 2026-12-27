#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/J3DGraphBase/J3DPacket.h"
#include "JSystem/J3DGraphAnimator/J3DModel.h"
#include "JSystem/J3DGraphBase/J3DDrawBuffer.h"
#include "JSystem/J3DGraphBase/J3DMaterial.h"
#include "JSystem/J3DGraphBase/J3DShapeMtx.h"
#include "JSystem/JKernel/JKRHeap.h"
#include <os.h>
#include <cstring>
#include "global.h"
#include "JSystem/J3DGraphAnimator/J3DCluster.h"
#include <RVL_Wrap/GXHD.h>

void mDoGph_beginEffectBuffer();
void mDoGph_beginMainBuffer(int);

/*
 * HD: the same shape of several models is drawn at once when only the matrix, the ambient colour, the TEV registers
 * and the fog are different. The names of these functions are ours.
 */

/* what each instance needs of its own (GXHD_InstanceFlag), 0: the material cannot be drawn like that */
static u32 getInstanceFlags(J3DMaterial* i_material) {
    u32 flags = GXHD_INSTANCE_MATRIX | GXHD_INSTANCE_FOG;
    for (u32 i = 0; i < i_material->getColorBlock()->getColorChanNum(); i++) {
        J3DColorChan* chan = i_material->getColorBlock()->getColorChan(i);
        if (chan->getEnable() && !chan->getAmbSrc()) {
            /* only the first channel */
            if (i & 1) {
                return 0;
            }
            flags |= GXHD_INSTANCE_AMBIENT;
        }
    }
    /* the registers that a stage reads */
    for (u32 i = 0; i < i_material->getTevBlock()->getTevStageNum(); i++) {
        J3DTevStage* stage = i_material->getTevBlock()->getTevStage(i);
        u32 colorIn[4] = {
            (u32)stage->mTevColorAB >> 4, stage->mTevColorAB & 0xFu,
            (u32)stage->mTevColorCD >> 4, stage->mTevColorCD & 0xFu,
        };
        for (int j = 0; j < 4; j++) {
            if (colorIn[j] <= GX_CC_A2) {
                flags |= GXHD_INSTANCE_TEV_PREV << (colorIn[j] >> 1);
            }
        }
        u32 alphaIn[4] = {
            (u32)stage->mTevAlphaAB >> 5, stage->mTevAlphaAB >> 2 & 7u,
            (stage->mTevAlphaAB << 1 & 6u) | stage->mTevSwapModeInfo >> 7, stage->mTevSwapModeInfo >> 4 & 7u,
        };
        for (int j = 0; j < 4; j++) {
            if (alphaIn[j] <= GX_CA_A2) {
                flags |= GXHD_INSTANCE_TEV_PREV << alphaIn[j];
            }
        }
    }
    return flags;
}

static u32 getInstanceSize(u32 i_flags) {
    u32 size = sizeof(Mtx);
    if (i_flags & GXHD_INSTANCE_AMBIENT) {
        size += sizeof(GXColor);
    }
    if (i_flags & GXHD_INSTANCE_TEV_PREV) {
        size += sizeof(GXColorS10);
    }
    if (i_flags & GXHD_INSTANCE_TEV_REG0) {
        size += sizeof(GXColorS10);
    }
    if (i_flags & GXHD_INSTANCE_TEV_REG1) {
        size += sizeof(GXColorS10);
    }
    if (i_flags & GXHD_INSTANCE_TEV_REG2) {
        size += sizeof(GXColorS10);
    }
    if (i_flags & GXHD_INSTANCE_FOG) {
        size += sizeof(GXColor) + 4 * sizeof(f32);
    }
    return size;
}

/* the numbers that the hardware calculates the fog with; a fourth is left as it is */
static f32* makeFogParam(f32* o_param, const J3DFogInfo* i_fog) {
    f32 a = 0.0f, b = 0.0f, c = 0.0f;
    if (i_fog->mEndZ > i_fog->mStartZ) {
        if (i_fog->mType & 8) {
            a = (i_fog->mFarZ - i_fog->mNearZ) / (i_fog->mEndZ - i_fog->mStartZ);
            c = (i_fog->mStartZ - i_fog->mNearZ) / (i_fog->mEndZ - i_fog->mStartZ);
        } else if (i_fog->mFarZ > i_fog->mNearZ) {
            a = i_fog->mFarZ * i_fog->mNearZ /
                ((i_fog->mFarZ - i_fog->mNearZ) * (i_fog->mEndZ - i_fog->mStartZ));
            b = i_fog->mFarZ / (i_fog->mFarZ - i_fog->mNearZ);
            c = i_fog->mStartZ / (i_fog->mEndZ - i_fog->mStartZ);
        }
    }
    o_param[0] = a;
    o_param[1] = b;
    o_param[2] = c;
    return o_param;
}

template <typename T>
static inline void writeInstance(u8*& io_data, const T& i_value) {
    *(T*)io_data = i_value;
    io_data += sizeof(T);
}

J3DError J3DDisplayListObj::newDisplayList(u32 maxSize) {
    mMaxSize = ALIGN_NEXT(maxSize, 0x20);
    mpDisplayList[0] = new (0x20) char[mMaxSize];
    mpDisplayList[1] = new (0x20) char[mMaxSize];
    mSize = 0;


    return kJ3DError_Success;
}

J3DError J3DDisplayListObj::newSingleDisplayList(u32 maxSize) {
    mMaxSize = ALIGN_NEXT(maxSize, 0x20);
    mpDisplayList[0] = new (0x20) char[mMaxSize];
    mpDisplayList[1] = mpDisplayList[0];
    mSize = 0;


    return kJ3DError_Success;
}

int J3DDisplayListObj::single_To_Double() {
    if (mpDisplayList[0] == mpDisplayList[1]) {
        mpDisplayList[1] = new (0x20) char[mMaxSize];


        memcpy(mpDisplayList[1], mpDisplayList[0], mMaxSize);
        DCStoreRange(mpDisplayList[1], mMaxSize);
    }

    return kJ3DError_Success;
}

void J3DDisplayListObj::setSingleDisplayList(void* pDLData, u32 size) {
    J3D_ASSERT_NULLPTR(148, pDLData != NULL);

    mMaxSize = ALIGN_NEXT(size, 0x20);
    mpDisplayList[0] = pDLData;
    mpDisplayList[1] = mpDisplayList[0];
    mSize = size;
}

void J3DDisplayListObj::swapBuffer() {
    void* pTmp = mpDisplayList[0];
    mpDisplayList[0] = mpDisplayList[1];
    mpDisplayList[1] = pTmp;
}

void J3DDisplayListObj::callDL() const {
    GXCallDisplayList(mpDisplayList[0], mSize);
}

GDLObj J3DDisplayListObj::sGDLObj;

s32 J3DDisplayListObj::sInterruptFlag;

void J3DDisplayListObj::beginDL() {
    swapBuffer();
    GDInitGDLObj(&sGDLObj, (u8*)mpDisplayList[0], mMaxSize);
    GDSetCurrent(&sGDLObj);
}

u32 J3DDisplayListObj::endDL() {
    GDPadCurr32();
    mSize = GDGetGDLObjOffset(&sGDLObj);
    GDFlushCurrToMem();
    GDSetCurrent(NULL);
    return mSize;
}

void J3DDisplayListObj::beginPatch() {
    beginDL();
}

u32 J3DDisplayListObj::endPatch() {
    GDSetCurrent(NULL);
    return mSize;
}

int J3DPacket::entry(J3DDrawBuffer* pBuffer) {
    J3D_ASSERT_NULLPTR(290, pBuffer != NULL);
    return 1;
}

void J3DPacket::addChildPacket(J3DPacket* pPacket) {
    J3D_ASSERT_NULLPTR(304, pPacket != NULL);

    if (mpFirstChild == NULL) {
        mpFirstChild = pPacket;
    } else {
        pPacket->setNextPacket(mpFirstChild);
        mpFirstChild = pPacket;
    }
}

static u32 sDifferedRegister[8] = {
    J3DDiffFlag_AmbColor,
    J3DDiffFlag_MatColor,
    J3DDiffFlag_ColorChan,
    J3DDiffFlag_TevReg,
    J3DDiffFlag_Fog,
    J3DDiffFlag_Blend,
    J3DDiffFlag_KonstColor,
    J3DDiffFlag_TevStageIndirect,
};

static s32 sSizeOfDiffered[8] = {
    13,
    13,
    21,
    120,
    55,
    15,
    19,
    45,
};

J3DDrawPacket::J3DDrawPacket() {
    mFlags = 0;
    mpDisplayListObj = NULL;
    mpTexMtxObj = NULL;
}

J3DDrawPacket::~J3DDrawPacket() {}

J3DError J3DDrawPacket::newDisplayList(u32 size) {
    mpDisplayListObj = new J3DDisplayListObj();
    if (mpDisplayListObj == NULL) {
        return kJ3DError_Alloc;
    }

    J3DError ret = mpDisplayListObj->newDisplayList(size);
    if (ret != kJ3DError_Success)
        return ret;

    return kJ3DError_Success;
}

J3DError J3DDrawPacket::newSingleDisplayList(u32 size) {
    mpDisplayListObj = new J3DDisplayListObj();
    if (mpDisplayListObj == NULL) {
        return kJ3DError_Alloc;
    }

    J3DError ret = mpDisplayListObj->newSingleDisplayList(size);
    if (ret != kJ3DError_Success)
        return ret;

    return kJ3DError_Success;
}

void J3DDrawPacket::draw() {
    callDL();
}

J3DMatPacket::J3DMatPacket() {
    mpInitShapePacket = NULL;
    mpShapePacket = NULL;
    mpMaterial = NULL;
    mDiffFlag = 0xFFFFFFFF;
    mpTexture = NULL;
    mpMaterialAnm = NULL;
}

J3DMatPacket::~J3DMatPacket() {}

void J3DMatPacket::addShapePacket(J3DShapePacket* pShape) {
    if (mpShapePacket == NULL) {
        mpShapePacket = pShape;
    } else {
        pShape->setNextPacket(mpShapePacket);
        mpShapePacket = pShape;
    }
}

void J3DMatPacket::beginDiff() {
    mpInitShapePacket->beginDL();
}

void J3DMatPacket::endDiff() {
    mpInitShapePacket->endDL();
}

bool J3DMatPacket::isSame(J3DMatPacket* pOther) const {
    J3D_ASSERT_NULLPTR(521, pOther != NULL);
    return mDiffFlag == pOther->mDiffFlag && (mDiffFlag >> 31) == 0;
}

/* HD: how all materials are drawn at the moment (J3DSys::mDrawMode) */
enum {
    DRAW_MODE_DEPTH_FIRST = 8,  // only the depth of the materials that ask for it
    DRAW_MODE_NO_MATERIAL = 16,  // the shapes of the materials that ask for it, everything else is set already
};
/* the same in J3DMaterial::mMaterialMode */
enum { MATERIAL_MODE_DEPTH_FIRST = 8, MATERIAL_MODE_NO_MATERIAL = 16 };

/* only these parts may differ from model to model (J3DDiffFlag) */
enum { INSTANCE_DIFF_FLAG = 0x11000084 };

static inline bool isBlendWithScreen(int i_factor) { return (i_factor & 2) != 0; }

void J3DMatPacket::draw() {
    bool isEffect = false;
    if (j3dSys.mDrawMode == DRAW_MODE_DEPTH_FIRST) {
        if (!(mpMaterial->getMaterialMode() & MATERIAL_MODE_DEPTH_FIRST)) {
            return;
        }
        for (J3DShapePacket* packet = getShapePacket(); packet != NULL;
             packet = (J3DShapePacket*)packet->getNextPacket()) {
            packet->drawDepth();
        }
        return;
    }
    if (j3dSys.mDrawMode == DRAW_MODE_NO_MATERIAL) {
        if (!(mpMaterial->getMaterialMode() & MATERIAL_MODE_NO_MATERIAL)) {
            return;
        }
    } else {
        /* what is drawn already counts for the blending: that needs the other buffer */
        J3DBlend* blend = mpMaterial->getPEBlock()->getBlend();
        if (GXHD_getOption(2) && blend != NULL && blend->mType == GX_BM_BLEND &&
            (isBlendWithScreen(blend->mSrcFactor) || isBlendWithScreen(blend->mDstFactor)))
        {
            mDoGph_beginEffectBuffer();
            isEffect = true;
        }
        mpMaterial->load();
        callDL();
    }

    J3DShapePacket* packet = getShapePacket();
    packet->getShape()->loadPreDrawSetting();

    /* the depth is there already */
    if (mpMaterial->getMaterialMode() & MATERIAL_MODE_DEPTH_FIRST) {
        J3DZMode* zMode = mpMaterial->getPEBlock()->getZMode();
        GXSetZMode(zMode->getCompareEnable(), (GXCompare)zMode->getFunc(), GX_FALSE);
    }
    const J3DPolygonOffset* offset = mpMaterial->getPEBlock()->getPolygonOffset();
    GXHD_setPolygonOffsetEnable(offset->field_0x00 != 0.0f && offset->field_0x04 != 0.0f,
                                offset->field_0x08 != 0.0f && offset->field_0x0c != 0.0f);
    GX2SetPolygonOffset(offset->field_0x00, offset->field_0x04, offset->field_0x08, offset->field_0x0c,
                        offset->field_0x10);

    u32 flags = 0;
    if (packet->getNextPacket() != NULL && packet->getModel()->getDiffFlag() == INSTANCE_DIFF_FLAG &&
        !packet->getShape()->hasPNMTXIdx())
    {
        flags = getInstanceFlags(mpMaterial);
    }
    if (flags != 0) {
        u32 stride = getInstanceSize(flags);
        u32 num = 0;
        for (J3DPacket* p = packet; p != NULL; p = p->getNextPacket()) {
            num++;
        }
        getShapePacket()->prepareDraw();
        u32 size = stride * num;
        void* instances = GXHD_allocFrame(size, 0x40);
        u8* data = (u8*)instances;
        for (; packet != NULL; packet = (J3DShapePacket*)packet->getNextPacket()) {
            MTXConcat(*packet->getBaseMtxPtr(), packet->getModel()->getMtxBuffer()->getUserAnmMtx(0), *(Mtx*)data);
            data += sizeof(Mtx);
            J3DMaterial* material = packet->getShape()->getMaterial();
            if (flags & GXHD_INSTANCE_AMBIENT) {
                writeInstance<GXColor>(data, *material->getColorBlock()->getAmbColor(0));
            }
            if (flags & GXHD_INSTANCE_TEV_PREV) {
                writeInstance<GXColorS10>(data, *material->getTevBlock()->getTevColor(3));
            }
            if (flags & GXHD_INSTANCE_TEV_REG0) {
                writeInstance<GXColorS10>(data, *material->getTevBlock()->getTevColor(0));
            }
            if (flags & GXHD_INSTANCE_TEV_REG1) {
                writeInstance<GXColorS10>(data, *material->getTevBlock()->getTevColor(1));
            }
            if (flags & GXHD_INSTANCE_TEV_REG2) {
                writeInstance<GXColorS10>(data, *material->getTevBlock()->getTevColor(2));
            }
            if (flags & GXHD_INSTANCE_FOG) {
                J3DFog* fog = material->getPEBlock()->getFog();
                writeInstance<GXColor>(data, material->getPEBlock()->getFog()->mColor);
                data = (u8*)(makeFogParam((f32*)data, fog) + 4);
            }
        }
        GX2Invalidate(0x41, instances, size);
        GXHD_setInstanceArray(instances, stride);
        GXHD_setInstancing(flags, num);
        getShapePacket()->getShape()->draw();
        GXHD_setInstancing(0, 1);
        GXHD_setInstanceArray(NULL, 0);
    } else {
        while (packet != NULL) {
            if (packet->getDisplayListObj() != NULL) {
                packet->getDisplayListObj()->callDL();
            }
            packet->drawFast();
            packet = (J3DShapePacket*)packet->getNextPacket();
        }
    }

    if (mpMaterial->getMaterialMode() & MATERIAL_MODE_DEPTH_FIRST) {
        J3DZMode* zMode = mpMaterial->getPEBlock()->getZMode();
        GXSetZMode(zMode->getCompareEnable(), (GXCompare)zMode->getFunc(), zMode->getUpdateEnable());
    }
    if (isEffect) {
        mDoGph_beginMainBuffer(0);
    }
    J3DShape::resetVcdVatCache();
}

/* HD: only the shape, for its depth */
void J3DShapePacket::drawDepth() {
    J3DMtxBuffer* mtxBuffer = mpModel->getMtxBuffer();
    mpShape->setCurrentViewNoPtr(mtxBuffer->getCurrentViewNoPtr());
    mpShape->setScaleFlagArray(mtxBuffer->getScaleFlagArray());
    mpShape->setDrawMtx(mtxBuffer->getDrawMtxPtrPtr());
    if (!mpShape->getNBTFlag()) {
        mpShape->setNrmMtx(mtxBuffer->getNrmMtxPtrPtr());
    } else {
        mpShape->setNrmMtx(mtxBuffer->mpBumpMtxArr[1][mpShape->getBumpMtxOffset()]);
    }
    j3dSys.setModel(mpModel);
    j3dSys.setShapePacket(this);
    mpShape->simpleDrawCache();
}

J3DShapePacket::J3DShapePacket() {
    mpShape = NULL;
    mpMtxBuffer = NULL;
    mpBaseMtxPtr = NULL;
    mDiffFlag = 0;
    mpModel = NULL;
}

J3DShapePacket::~J3DShapePacket() {}

u32 J3DShapePacket::calcDifferedBufferSize(u32 diffFlags) {
    u32 bufferSize = 0;

    for (u32 i = 0; i < 8; i++) {
        if ((diffFlags & sDifferedRegister[i]) != 0) {
            bufferSize += sSizeOfDiffered[i];
        }
    }

    u32 lightObjNum = getDiffFlag_LightObjNum(diffFlags);
    bufferSize += lightObjNum * 0x48;

    u32 texGenNum = getDiffFlag_TexGenNum(diffFlags);
    if (texGenNum != 0) {
        u32 mat_texGenNum = mpShape->getMaterial()->getTexGenNum();
        u32 sp30 = texGenNum > mat_texGenNum ? texGenNum : mat_texGenNum;

        if (diffFlags & J3DDiffFlag_TexGen) {
            bufferSize += calcDifferedBufferSize_TexGenSize(sp30);
        } else {
            bufferSize += calcDifferedBufferSize_TexMtxSize(sp30);
        }
    }

    u32 texNoNum = getDiffFlag_TexNoNum(diffFlags);
    if (texNoNum != 0) {
        u8 sp9;
        if (mpShape->getMaterial()->getTevStageNum() > 8) {
            sp9 = 8;
        } else {
            sp9 = mpShape->getMaterial()->getTevStageNum();
        }

        u32 mat_texNoNum = sp9;
        u32 sp24 = texNoNum > mat_texNoNum ? texNoNum : mat_texNoNum;

        if (diffFlags & J3DDiffFlag_TexCoordScale) {
            bufferSize += calcDifferedBufferSize_TexNoAndTexCoordScaleSize(sp24);
        } else {
            bufferSize += calcDifferedBufferSize_TexNoSize(sp24);
        }
    }

    u32 tevStageNum = getDiffFlag_TevStageNum(diffFlags);
    if (tevStageNum != 0) {
        u8 sp8;
        if (mpShape->getMaterial()->getTevStageNum() > 8) {
            sp8 = 8;
        } else {
            sp8 = mpShape->getMaterial()->getTevStageNum();
        }

        u32 mat_tevStageNum = sp8;
        u32 sp18 = tevStageNum > mat_tevStageNum ? tevStageNum : mat_tevStageNum;

        bufferSize += calcDifferedBufferSize_TevStageSize(sp18);
        if (diffFlags & J3DDiffFlag_TevStageIndirect) {
            bufferSize += calcDifferedBufferSize_TevStageDirectSize(sp18);
        }
    }

    return OSRoundUp32B(bufferSize);
}

int J3DShapePacket::newDifferedDisplayList(u32 diffFlags) {
    mDiffFlag = diffFlags;

    u32 bufSize = calcDifferedBufferSize(diffFlags);
    int ret = newDisplayList(bufSize);
    if (ret != kJ3DError_Success) {
        return ret;
    }

    J3DDisplayListObj* dlobj = getDisplayListObj();
    setDisplayListObj(dlobj);
    return kJ3DError_Success;
}

void J3DShapePacket::prepareDraw() const {
    mpModel->getVertexBuffer()->setArray();
    j3dSys.setModel(mpModel);
    j3dSys.setShapePacket((J3DShapePacket*)this);

    J3DShapeMtx::setLODFlag(mpModel->checkFlag(J3DMdlFlag_EnableLOD) != 0);

    if (mpModel->checkFlag(J3DMdlFlag_SkinPosCpu)) {
        mpShape->onFlag(J3DShpFlag_SkinPosCpu);
    } else {
        mpShape->offFlag(J3DShpFlag_SkinPosCpu);
    }

    if (mpModel->checkFlag(J3DMdlFlag_SkinNrmCpu) &&
        mpShape->checkFlag(J3DShpFlag_EnableLod) == false)
    {
        mpShape->onFlag(J3DShpFlag_SkinNrmCpu);
    } else {
        mpShape->offFlag(J3DShpFlag_SkinNrmCpu);
    }

    mpShape->setCurrentViewNoPtr(mpMtxBuffer->getCurrentViewNoPtr());
    mpShape->setScaleFlagArray(mpMtxBuffer->getScaleFlagArray());
    mpShape->setDrawMtx(mpMtxBuffer->getDrawMtxPtrPtr());

    if (!mpShape->getNBTFlag()) {
        mpShape->setNrmMtx(mpMtxBuffer->getNrmMtxPtrPtr());
    } else {
        mpShape->setNrmMtx(mpMtxBuffer->mpBumpMtxArr[1][mpShape->getBumpMtxOffset()]);
    }

    // HD: a bent model needs its vertices in the order of the meshes
    if (mpModel->getDeformData() != NULL) {
        mpModel->getDeformData()->makeMeshVtx(mpModel, mpShape);
    }

    mpModel->getModelData()->syncJ3DSysFlags();
}

void J3DShapePacket::draw() {
    if (!checkFlag(J3DShpFlag_Hidden) && mpShape != NULL) {
        prepareDraw();

        if (mpTexMtxObj != NULL) {
            J3DDifferedTexMtx::sTexGenBlock = mpShape->getMaterial()->getTexGenBlock();
            J3DDifferedTexMtx::sTexMtxObj = getTexMtxObj();
        } else {
            J3DDifferedTexMtx::sTexGenBlock = NULL;
        }

        if (mpDisplayListObj != NULL) {
            mpDisplayListObj->callDL();
        }

        mpShape->draw();
    }
}

void J3DShapePacket::drawFast() {
    if (!checkFlag(J3DShpFlag_Hidden) && mpShape != NULL) {
        prepareDraw();

        if (mpTexMtxObj != NULL) {
            J3DDifferedTexMtx::sTexGenBlock = mpShape->getMaterial()->getTexGenBlock();
            J3DDifferedTexMtx::sTexMtxObj = getTexMtxObj();
        } else {
            J3DDifferedTexMtx::sTexGenBlock = NULL;
        }

        mpShape->drawFast();
    }
}

void J3DPacket::draw() {}

int J3DMatPacket::entry(J3DDrawBuffer* pBuffer) {
    J3DDrawBuffer::sortFunc func = J3DDrawBuffer::sortFuncTable[pBuffer->getSortMode()];
    return (pBuffer->*func)(this);
}
