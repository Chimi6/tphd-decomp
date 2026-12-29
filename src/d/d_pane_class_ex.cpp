//
// d_pane_class_ex
//

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_pane_class_ex.h"
#include "JSystem/J2DGraph/J2DAnmLoader.h"
#include "JSystem/J2DGraph/J2DPictureEx.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBoxEx.h"
#include "JSystem/J2DGraph/J2DWindowEx.h"
#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRExpHeap.h"

// HD: the whole class is new, the reference has only a stand-in function here
void CPaneMgrEx::setAnimation(J2DAnmBase* i_anm) {
    switch (mAnmType) {
    case ANM_TRANSFORM_KEY_SCREEN:
        if (i_anm != NULL) {
            mpScreen->setAnimation(static_cast<J2DAnmTransform*>(i_anm));
        }
        break;
    case ANM_TRANSFORM_KEY_PANE:
        mPane->setAnimation(static_cast<J2DAnmTransform*>(i_anm));
        break;
    case ANM_TRANSFORM_FULL_SCREEN:
        if (i_anm != NULL) {
            mpScreen->setAnimation(static_cast<J2DAnmTransform*>(i_anm));
        }
        break;
    case ANM_TRANSFORM_FULL_PANE:
        mPane->setAnimation(static_cast<J2DAnmTransform*>(i_anm));
        break;
    case ANM_COLOR_KEY_SCREEN:
        if (i_anm != NULL) {
            mpScreen->setAnimation(static_cast<J2DAnmColor*>(i_anm));
        }
        break;
    case ANM_COLOR_KEY_PANE:
        i_anm->searchUpdateMaterialID(mpScreen);
        mPane->setAnimation(static_cast<J2DAnmColor*>(i_anm));
        break;
    case ANM_COLOR_KEY_MATERIAL:
        i_anm->searchUpdateMaterialID(mpScreen);
        switch (mPane->getKind()) {
        case 'PIC1':
        case 'PIC2':
            static_cast<J2DPicture*>(mPane)->getMaterial()->setAnimation(static_cast<J2DAnmColor*>(i_anm));
            break;
        case 'TBX1':
        case 'TBX2':
            static_cast<J2DTextBox*>(mPane)->getMaterial()->setAnimation(static_cast<J2DAnmColor*>(i_anm));
            break;
        }
        break;
    case ANM_COLOR_FULL_SCREEN:
        if (i_anm != NULL) {
            mpScreen->setAnimation(static_cast<J2DAnmColor*>(i_anm));
        }
        break;
    case ANM_COLOR_FULL_PANE:
        i_anm->searchUpdateMaterialID(mpScreen);
        mPane->setAnimation(static_cast<J2DAnmColor*>(i_anm));
        break;
    case ANM_COLOR_FULL_MATERIAL:
        i_anm->searchUpdateMaterialID(mpScreen);
        switch (mPane->getKind()) {
        case 'PIC1':
        case 'PIC2':
            static_cast<J2DPicture*>(mPane)->getMaterial()->setAnimation(static_cast<J2DAnmColor*>(i_anm));
            break;
        case 'TBX1':
        case 'TBX2':
            static_cast<J2DTextBox*>(mPane)->getMaterial()->setAnimation(static_cast<J2DAnmColor*>(i_anm));
            break;
        }
        break;
    case ANM_TEX_PATTERN_SCREEN:
        if (i_anm != NULL) {
            mpScreen->setAnimation(static_cast<J2DAnmTexPattern*>(i_anm));
        }
        break;
    case ANM_TEX_PATTERN_PANE:
        i_anm->searchUpdateMaterialID(mpScreen);
        switch (mPane->getKind()) {
        case 'PIC1':
        case 'PIC2':
        case 'WIN1':
        case 'WIN2':
            mPane->setAnimation(static_cast<J2DAnmTexPattern*>(i_anm));
            break;
        }
        break;
    case ANM_TEX_PATTERN_MATERIAL:
        i_anm->searchUpdateMaterialID(mpScreen);
        switch (mPane->getKind()) {
        case 'PIC1':
        case 'PIC2':
            static_cast<J2DPicture*>(mPane)->getMaterial()->setAnimation(static_cast<J2DAnmTexPattern*>(i_anm));
            break;
        }
        break;
    case ANM_TEXTURE_SRT_SCREEN:
        if (i_anm != NULL) {
            mpScreen->setAnimation(static_cast<J2DAnmTextureSRTKey*>(i_anm));
        }
        break;
    case ANM_TEXTURE_SRT_PANE:
        i_anm->searchUpdateMaterialID(mpScreen);
        switch (mPane->getKind()) {
        case 'PIC1':
        case 'PIC2':
        case 'WIN1':
        case 'WIN2':
            mPane->setAnimation(static_cast<J2DAnmTextureSRTKey*>(i_anm));
            break;
        }
        break;
    case ANM_TEXTURE_SRT_MATERIAL:
        i_anm->searchUpdateMaterialID(mpScreen);
        switch (mPane->getKind()) {
        case 'PIC1':
        case 'PIC2':
            static_cast<J2DPicture*>(mPane)->getMaterial()->setAnimation(static_cast<J2DAnmTextureSRTKey*>(i_anm));
            break;
        }
        break;
    case ANM_TEV_REG_SCREEN:
        if (i_anm != NULL) {
            mpScreen->setAnimation(static_cast<J2DAnmTevRegKey*>(i_anm));
        }
        break;
    case ANM_TEV_REG_PANE:
        i_anm->searchUpdateMaterialID(mpScreen);
        switch (mPane->getKind()) {
        case 'PIC1':
        case 'PIC2':
        case 'WIN1':
        case 'WIN2':
            mPane->setAnimation(static_cast<J2DAnmTevRegKey*>(i_anm));
            break;
        }
        break;
    case ANM_TEV_REG_MATERIAL:
        i_anm->searchUpdateMaterialID(mpScreen);
        switch (mPane->getKind()) {
        case 'PIC1':
        case 'PIC2':
            static_cast<J2DPicture*>(mPane)->getMaterial()->setAnimation(static_cast<J2DAnmTevRegKey*>(i_anm));
            break;
        }
        break;
    case ANM_VISIBILITY_SCREEN:
        if (i_anm != NULL) {
            mpScreen->setAnimation(static_cast<J2DAnmVisibilityFull*>(i_anm));
        }
        break;
    case ANM_VISIBILITY_PANE:
        switch (mPane->getKind()) {
        case 'PIC1':
        case 'PIC2':
        case 'TBX1':
        case 'TBX2':
        case 'WIN1':
        case 'WIN2':
            mPane->setAnimation(static_cast<J2DAnmVisibilityFull*>(i_anm));
            break;
        }
        break;
    case ANM_VTX_COLOR_KEY_SCREEN:
        if (i_anm != NULL) {
            mpScreen->setAnimation(static_cast<J2DAnmVtxColor*>(i_anm));
        }
        break;
    case ANM_VTX_COLOR_KEY_PANE:
        switch (mPane->getKind()) {
        case 'PIC1':
        case 'PIC2':
        case 'WIN1':
        case 'WIN2':
            mPane->setAnimation(static_cast<J2DAnmVtxColor*>(i_anm));
            break;
        }
        break;
    case ANM_VTX_COLOR_FULL_SCREEN:
        if (i_anm != NULL) {
            mpScreen->setAnimation(static_cast<J2DAnmVtxColor*>(i_anm));
        }
        break;
    case ANM_VTX_COLOR_FULL_PANE:
        switch (mPane->getKind()) {
        case 'PIC1':
        case 'PIC2':
        case 'WIN1':
        case 'WIN2':
            mPane->setAnimation(static_cast<J2DAnmVtxColor*>(i_anm));
            break;
        }
        break;
    }
}

void CPaneMgrEx::initiateAnimation(J2DScreen* i_scrn, void* i_anmData, u8 i_anmType, u8 i_flags) {
    mpScreen = i_scrn;
    mAnmType = i_anmType;
    mAnmSpeed = 1.0f;
    mFlags = i_flags;
    mAnmFrame = 0.0f;
    mpAnm = J2DAnmLoaderDataBase::load(i_anmData);
    setAnimation(mpAnm);
}

static void reportNullPane(u64 i_tag) {
    OSReport("TAG NAME NULL!!!===>%c%c%c%c%c%c%c%c\n", (u8)(i_tag >> 56), (u8)(i_tag >> 48),
             (u8)(i_tag >> 40), (u8)(i_tag >> 32), (u8)(i_tag >> 24), (u8)(i_tag >> 16),
             (u8)(i_tag >> 8), (u8)i_tag);
}

CPaneMgrEx::CPaneMgrEx(J2DScreen* i_scrn, u64 i_tag, void* i_anmData, u8 i_anmType, u8 i_flags,
                       JKRExpHeap* i_heap) {
    J2DPane* pane = i_scrn->search(i_tag);
    if (pane == NULL) {
        reportNullPane(i_tag);
    }
    initiate(pane, i_heap);
    initiateAnimation(i_scrn, i_anmData, i_anmType, i_flags);
}

CPaneMgrEx::CPaneMgrEx(J2DScreen* i_scrn, u64 i_tag, const char* i_anmName, JKRFileLoader* i_loader,
                       u8 i_anmType, u8 i_flags, JKRExpHeap* i_heap) {
    J2DPane* pane = i_scrn->search(i_tag);
    if (pane == NULL) {
        reportNullPane(i_tag);
    }
    void* anmData = JKRFileLoader::getGlbResource(i_anmName, i_loader);
    initiate(pane, i_heap);
    initiateAnimation(i_scrn, anmData, i_anmType, i_flags);
}

CPaneMgrEx::~CPaneMgrEx() {
    if (mpFirstStackSize != NULL) {
        heap->free(mpFirstStackSize);
        mpFirstStackSize = NULL;
    }
    if (mpFirstStackAlpha != NULL) {
        heap->free(mpFirstStackAlpha);
        mpFirstStackAlpha = NULL;
    }
    delete mpAnm;
    mpAnm = NULL;
}

void CPaneMgrEx::clearAnimation(u8 i_anmType) {
    if (i_anmType == ANM_NONE) {
        i_anmType = mAnmType;
    }
    switch (i_anmType) {
    case ANM_TRANSFORM_KEY_SCREEN:
    case ANM_TRANSFORM_KEY_PANE:
    case ANM_TRANSFORM_FULL_SCREEN:
    case ANM_TRANSFORM_FULL_PANE:
        mpScreen->clearAnmTransform();
        break;
    case ANM_COLOR_KEY_SCREEN:
    case ANM_COLOR_KEY_PANE:
    case ANM_COLOR_KEY_MATERIAL:
    case ANM_COLOR_FULL_SCREEN:
    case ANM_COLOR_FULL_PANE:
    case ANM_COLOR_FULL_MATERIAL:
        mpScreen->clearAnmColor();
        break;
    case ANM_TEX_PATTERN_SCREEN:
    case ANM_TEX_PATTERN_PANE:
    case ANM_TEX_PATTERN_MATERIAL:
        mpScreen->clearAnmTexPattern();
        break;
    case ANM_TEXTURE_SRT_SCREEN:
    case ANM_TEXTURE_SRT_PANE:
    case ANM_TEXTURE_SRT_MATERIAL:
        mpScreen->clearAnmTextureSRT();
        break;
    case ANM_TEV_REG_SCREEN:
    case ANM_TEV_REG_PANE:
    case ANM_TEV_REG_MATERIAL:
        mpScreen->clearAnmTevReg();
        break;
    case ANM_VISIBILITY_SCREEN:
    case ANM_VISIBILITY_PANE:
        mpScreen->setAnimation((J2DAnmVisibilityFull*)NULL);
        break;
    case ANM_VTX_COLOR_KEY_SCREEN:
    case ANM_VTX_COLOR_KEY_PANE:
    case ANM_VTX_COLOR_FULL_SCREEN:
    case ANM_VTX_COLOR_FULL_PANE:
        mpScreen->setAnimation((J2DAnmVtxColor*)NULL);
        break;
    }
}
