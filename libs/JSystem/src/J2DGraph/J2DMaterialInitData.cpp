// HD: new. Turns materials back into the tables that J2DMaterialFactory reads. Nothing calls it, the
// file's name is a guess.

#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/J2DGraph/J2DMaterial.h"
#include "JSystem/J2DGraph/J2DMaterialFactory.h"
#include <cstring>

static int getCullModeIndex(u8 i_cullMode) {
    u32 cullModes[3] = {2, 1, 0};

    for (int i = 0; i < 3; i++) {
        if (cullModes[i] == i_cullMode) {
            return i;
        }
    }
    return 0;
}

J2DIndInitData::J2DIndInitData() {
    field_0x1 = 0;
    field_0x0 = 0;
    field_0x2[0] = 0xFF;
    field_0x2[1] = 0xFF;
}

J2DIndInitData::J2DIndInitData(const J2DMaterial& i_material) : J2DIndInitData() {
    field_0x0 = i_material.mIndBlock->getIndTexStageNum() != 0;
    field_0x1 = i_material.mIndBlock->getIndTexStageNum();

    for (int i = 0; i < 4; i++) {
        field_0x4[i].mTexCoordID = i_material.mIndBlock->getIndTexOrder(i)->mInfo.mTexCoordID;
        field_0x4[i].mTexMapID = i_material.mIndBlock->getIndTexOrder(i)->mInfo.mTexMapID;
    }

    for (int i = 0; i < 3; i++) {
        memcpy(field_0xc[i].mMtx, i_material.mIndBlock->getIndTexMtx(i)->mIndTexMtxInfo.mMtx,
               sizeof(Mtx23));
        field_0xc[i].mScaleExp =
            i_material.mIndBlock->getIndTexMtx(i)->mIndTexMtxInfo.mScaleExp;
    }

    for (int i = 0; i < 4; i++) {
        field_0x60[i].mScaleS = i_material.mIndBlock->getIndTexCoordScale(i)->mInfo.mScaleS;
        field_0x60[i].mScaleT = i_material.mIndBlock->getIndTexCoordScale(i)->mInfo.mScaleT;
    }

    for (int i = 0; i < 16; i++) {
        field_0x68[i].mIndStage = i_material.mTevBlock->getIndTevStage(i)->getIndStage();
        field_0x68[i].mIndFormat = i_material.mTevBlock->getIndTevStage(i)->getIndFormat();
        field_0x68[i].mBiasSel = i_material.mTevBlock->getIndTevStage(i)->getBiasSel();
        field_0x68[i].mMtxSel = i_material.mTevBlock->getIndTevStage(i)->getMtxSel();
        field_0x68[i].mWrapS = i_material.mTevBlock->getIndTevStage(i)->getWrapS();
        field_0x68[i].mWrapT = i_material.mTevBlock->getIndTevStage(i)->getWrapT();
        field_0x68[i].mPrev = i_material.mTevBlock->getIndTevStage(i)->getPrev();
        field_0x68[i].mLod = i_material.mTevBlock->getIndTevStage(i)->getLod();
        field_0x68[i].mAlphaSel = i_material.mTevBlock->getIndTevStage(i)->getAlphaSel();
    }
}

J2DMaterialInitData::J2DMaterialInitData(const J2DMaterial& i_material,
                                         const J2DMaterialInitLists& i_lists) {
    const J2DColorBlock& colorBlock = i_material.mColorBlock;
    const J2DTexGenBlock& texGenBlock = i_material.mTexGenBlock;
    const J2DPEBlock& peBlock = i_material.mPEBlock;

    field_0x0 = i_material.field_0x8;
    field_0x1 = getCullModeIndex(colorBlock.mCullMode);
    field_0x2 = i_lists.mColorChanNum.search(colorBlock.mColorChanNum);
    field_0x3 = i_lists.mTexGenNum.search(texGenBlock.mTexGenNum);
    field_0x4 = i_lists.mTevStageNum.search(i_material.mTevBlock->getTevStageNum());
    field_0x5 = peBlock.mDither;
    field_0x6 = i_material.mMaterialAlphaCalc;

    for (int i = 0; i < 2; i++) {
        field_0x8[i] = i_lists.mMatColor.search(colorBlock.mMatColor[i]);
    }

    for (int i = 0; i < 4; i++) {
        if (colorBlock.mColorChan[i].mColorChan != 0xFFFF) {
            field_0xc[i] = i_lists.mColorChan.search(colorBlock.mColorChan[i]);
        } else {
            field_0xc[i] = 0xFFFF;
        }
    }

    for (u32 i = 0; i < 8; i++) {
        if (i < texGenBlock.mTexGenNum) {
            field_0x14[i] = i_lists.mTexCoord.search(texGenBlock.mTexGenCoord[i].mTexCoordInfo);
        } else {
            field_0x14[i] = 0xFFFF;
        }
    }

    for (int i = 0; i < 8; i++) {
        if (texGenBlock.mTexMtx[i] != NULL) {
            field_0x24[i] = i_lists.mTexMtx.search(texGenBlock.mTexMtx[i]->getTexMtxInfo());
        } else {
            field_0x24[i] = 0xFFFF;
        }
    }
    field_0x24[9] = 0xFFFF;
    field_0x24[8] = 0xFFFF;

    for (int i = 0; i < 8; i++) {
        u16 texNo = i_material.mTevBlock->getTexNo(i);
        field_0x38[i] = texNo == 0xFFFF ? 0xFFFF : i_lists.mTexNo.search(texNo);
    }

    u16 fontNo = i_material.mTevBlock->getFontNo();
    field_0x48 = fontNo == 0xFFFF ? 0xFFFF : i_lists.mFontNo.search(fontNo);

    for (int i = 0; i < 4; i++) {
        field_0x4a[i] = i_lists.mTevKColor.search(*i_material.mTevBlock->getTevKColor(i));
    }

    for (int i = 0; i < 16; i++) {
        field_0x52[i] = i_material.mTevBlock->getTevKColorSel(i);
        field_0x62[i] = i_material.mTevBlock->getTevKAlphaSel(i);
    }

    for (int i = 0; i < 16; i++) {
        J2DTevOrder* tevOrder = i_material.mTevBlock->getTevOrder(i);
        if (i < i_material.mTevBlock->getTevStageNum()) {
            field_0x72[i] = i_lists.mTevOrder.search(tevOrder->mTevOrderInfo);
        } else {
            field_0x72[i] = 0xFFFF;
        }
    }

    for (int i = 0; i < 4; i++) {
        field_0x92[i] = i_lists.mTevColor.search(J2DGXColorS10(*i_material.mTevBlock->getTevColor(i)));
    }

    for (int i = 0; i < 16; i++) {
        J2DTevStage* tevStage = i_material.mTevBlock->getTevStage(i);
        if (i < i_material.mTevBlock->getTevStageNum()) {
            field_0x9a[i] = i_lists.mTevStage.search(*tevStage);
        } else {
            field_0x9a[i] = 0xFFFF;
        }
    }

    // the swap modes are part of the stages
    for (int i = 0; i < 16; i++) {
        field_0xba[i] = field_0x9a[i];
    }

    for (int i = 0; i < 4; i++) {
        field_0xda[i] = i_lists.mTevSwapModeTable.search(*i_material.mTevBlock->getTevSwapModeTable(i));
    }

    if (peBlock.mAlphaComp.mAlphaCmp != 0) {
        field_0xe2 = i_lists.mAlphaComp.search(peBlock.mAlphaComp);
    } else {
        field_0xe2 = 0xFFFF;
    }
    field_0xe4 = i_lists.mBlend.search(peBlock.mBlend.mBlendInfo);
}
