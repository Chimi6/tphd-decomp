//
// d_msg_string_base
//

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_msg_string_base.h"
#include "d/d_msg_class.h"
#include "d/d_com_inf_game.h"
#include "d/d_meter2_info.h"
#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "d/d_map_gx.h"
#include "m_Do/m_Do_ext.h"
#include <cstdio>
#include <cstring>

dMsgStringBase_c::dMsgStringBase_c() {
    field_0x1c = 0;
    getResource();
    mpResCont = new JMessage::TResourceContainer();
    JUT_ASSERT(33, mpResCont != NULL);
    mpCtrl = new jmessage_string_tControl();
    JUT_ASSERT(36, mpCtrl != NULL);
    mpRefer = new jmessage_string_tReference();
    JUT_ASSERT(39, mpRefer != NULL);
    mpSeqProc = new jmessage_string_tSequenceProcessor(mpRefer, mpCtrl);
    JUT_ASSERT(42, mpSeqProc != NULL);
    mpRenProc = new jmessage_string_tRenderingProcessor(mpRefer);
    JUT_ASSERT(45, mpRenProc != NULL);
    mpParse = new JMessage::TParse(mpResCont);
    JUT_ASSERT(48, mpParse != NULL);
    mpRefer->setResourceContainer(mpResCont);
    mpCtrl->setSequenceProcessor(mpSeqProc);
    mpCtrl->setRenderingProcessor(mpRenProc);
    mpParse->parse(field_0x18, 0);
    mpCtrl->reset();
    mpCtrl->resetResourceCache();
}

dMsgStringBase_c::~dMsgStringBase_c() {
    mpResCont->destroyResource_all();
    delete mpResCont;
    mpResCont = NULL;
    delete mpCtrl;
    mpCtrl = NULL;
    delete mpRefer;
    mpRefer = NULL;
    delete mpSeqProc;
    mpSeqProc = NULL;
    delete mpRenProc;
    mpRenProc = NULL;
    delete mpParse;
    mpParse = NULL;
   
    void* iVar1 = dMeter2Info_getMsgResource();
    if (iVar1 == NULL) {
        dComIfGp_getMsgDtArchive(0)->removeResourceAll();
    }
}

void dMsgStringBase_c::getResource() {
    field_0x18 = dMeter2Info_getMsgResource();
    if (field_0x18 == NULL) {
        field_0x18 = JKRGetTypeResource('ROOT', "zel_00.bmg", dComIfGp_getMsgDtArchive(0));
    }
}

// HD: new; a text can name another one for the mirrored world of the Wii version (tag 3)
u32 dMsgStringBase_c::getMirrorMessageID(u32 msgID) {
    JMSMesgInfo_c* pMsg = (JMSMesgInfo_c*)((char*)field_0x18 + 0x20);
    int count = *(u16*)((char*)field_0x18 + 0x28);

    for (int i = 0; i < count; i++) {
        if (pMsg->entries[i].message_id == msgID) {
            u8* ptr = (u8*)pMsg + pMsg->header.size + pMsg->entries[i].string_offset + 8;
            if (ptr[0] == 26 && ptr[2] == 3 &&
                (ptr[4] == 0x15 || (ptr[4] == 0 && !g_mapNotMirrored)))
            {
                return pMsg->entries[*(int*)(ptr + 5)].message_id;
            }
            break;
        }
    }

    return msgID;
}

f32 dMsgStringBase_c::getStringLocal(u32 param_1, J2DTextBox* param_2, J2DTextBox* param_3,
                                          JUTFont* param_4, COutFont_c* param_5, u8 param_6) {
    if (dMeter2Info_getMsgResource() != NULL) {
        if (param_1 > 5000) {
            if (field_0x18 != dMeter2Info_getStageMsgResource()) {
                field_0x18 = dMeter2Info_getStageMsgResource();
                mpParse->parse(field_0x18, 0x80);
            }
        } else {
            if (field_0x18 != dMeter2Info_getMsgResource()) {
                field_0x18 = dMeter2Info_getMsgResource();
                mpParse->parse(field_0x18, 0x80);
            }
        }
    }
    mpRefer->init(param_2, param_3, param_4, param_5, param_6);
    mpRefer->setColor(param_2->getCharColor(), param_2->getGradColor());
    mpCtrl->setMessageID(getMirrorMessageID(param_1), 0, NULL);
    mpCtrl->update();
    mpCtrl->render();
    f32 lineLength = mpRefer->getLineLength(0);
    mpCtrl->reset();
    mpCtrl->resetResourceCache();
    return lineLength;
}

f32 dMsgStringBase_c::getStringPageLocal(u32 param_1, u8 param_2, u8 param_3,
                                              J2DTextBox* param_4, J2DTextBox* param_5,
                                              JUTFont* param_6, COutFont_c* param_7, u8 param_8) {
    if (dMeter2Info_getMsgResource() != NULL) {
        if (param_1 > 5000) {
            if (field_0x18 != dMeter2Info_getStageMsgResource()) {
                field_0x18 = dMeter2Info_getStageMsgResource();
                mpParse->parse(field_0x18, 0x80);
            }
        } else {
            if (field_0x18 != dMeter2Info_getMsgResource()) {
                field_0x18 = dMeter2Info_getMsgResource();
                mpParse->parse(field_0x18, 0x80);
            }
        }
    }
    mpRefer->init(param_4, param_5, param_6, param_7, param_8);
    mpRefer->setNowPage(param_2);
    mpRefer->setLineMax(param_3);
    mpRefer->setColor(param_4->getCharColor(), param_4->getGradColor());
    mpCtrl->setMessageID(getMirrorMessageID(param_1), 0, NULL);
    mpCtrl->update();
    mpCtrl->render();
    mpCtrl->reset();
    mpCtrl->resetResourceCache();
    return 0.0f;
}

u8 dMsgStringBase_c::getPageMax(int param_0) {
    s16 lineCount = mpRefer->getLineCount();
    u8 pageMax = (lineCount / param_0) & 0xff;
    if (lineCount % param_0 != 0) {
        return pageMax + 1;
    }
    return pageMax;
}

f32 dMsgStringBase_c::getMessageLocal(u32 param_1, char* param_2) {
    if (dMeter2Info_getMsgResource() != NULL) {
        if (param_1 > 5000) {
            if (field_0x18 != dMeter2Info_getStageMsgResource()) {
                field_0x18 = dMeter2Info_getStageMsgResource();
                mpParse->parse(field_0x18, 0x80);
            }
        } else {
            if (field_0x18 != dMeter2Info_getMsgResource()) {
                field_0x18 = dMeter2Info_getMsgResource();
                mpParse->parse(field_0x18, 0x80);
            }
        }
    }
    mpRefer->init(NULL, NULL, NULL, NULL, 0);
    mpCtrl->setMessageID(getMirrorMessageID(param_1), 0, NULL);
    mpCtrl->update();
    mpCtrl->render();
    mpCtrl->reset();
    mpCtrl->resetResourceCache();
    strcpy(param_2, mpRenProc->getString());
    return 0.0f;
}

void dMsgStringBase_c::drawFontLocal(J2DTextBox* param_0, u8 param_1, f32 param_2, f32 param_3,
                                     f32 param_4, f32 param_5, u32 param_6, u8 param_7) {
}

f32 dMsgStringBase_c::getString(u32 param_0, J2DTextBox* param_1, J2DTextBox* param_2,
                                     JUTFont* param_3, COutFont_c* param_4, u8 param_5) {
    return getStringLocal(param_0, param_1, param_2, param_3, param_4, param_5);
}

f32 dMsgStringBase_c::getStringPage(u32 param_0, u8 param_1, u8 param_2, J2DTextBox* param_3,
                                         J2DTextBox* param_4, JUTFont* param_5, COutFont_c* param_6,
                                         u8 param_7) {
    return getStringPageLocal(param_0, param_1, param_2, param_3, param_4, param_5, param_6, param_7);
}

f32 dMsgStringBase_c::getMessage(u32 param_0, char* param_1) {
    return getMessageLocal(param_0, param_1);
}

void dMsgStringBase_c::resetStringLocal(J2DTextBox* param_0) {
}

void dMsgStringBase_c::drawOutFontLocal(J2DTextBox* param_0, f32 param_1) {
}

// HD: puts the picture of a button at a place of the text and its room into the string
f32 dMsgStringBase_c::setOutFontChar(J2DTextBox* i_textbox, char* o_text, int i_size, u8 i_tag,
                                     f32 i_posX, f32 i_posY) {
    static const u8 l_buttonIcon[] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
    };

    u8 type;
    switch (i_tag) {
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
        type = l_buttonIcon[i_tag - 10];
        break;
    case 39:
        type = 0;
        break;
    case 42:
        type = 24;
        break;
    case 57:
        type = 27;
        break;
    case 58:
        type = 28;
        break;
    }

    JUTFont* font = mDoExt_getMesgFont();
    JUTFont* cellFont = mDoExt_getMesgFont();
    f32 scale = (f32)font->getWidth() / (f32)cellFont->getCellWidth();
    J2DTextBox::TFontSize fontSize;
    i_textbox->getFontSize(fontSize);
    drawFontLocal(i_textbox, type, i_posX, i_posY, fontSize.mSizeX * scale,
                  fontSize.mSizeY * scale, i_textbox->getCharColor(), 255);

    f32 length = fontSize.mSizeX + i_textbox->getCharSpace();
    snprintf(o_text, i_size, "\x1B" "CR[%d]", (int)length);
    return length;
}
