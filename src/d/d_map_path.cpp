/**
 * d_map_path.cpp
 *
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "JSystem/JHostIO/JORFile.h"
#include "JSystem/J2DGraph/J2DGrafContext.h"
#include "JSystem/JHostIO/JORFile.h"
#include "JSystem/JUtility/JUTTexture.h"
#include "d/d_com_inf_game.h"
#include "d/d_map_path.h"
#include "m_Do/m_Do_lib.h"
#include <cstring>

#include "res/Object/Always.h"

void dMpath_n::dTexObjAggregate_c::create() {
    // HD: 19 pictures of the always loaded archive, then 28 out of the archive of the map icons
    static const int ALWAYS_NUMBER = 19;
    static int const data[ALWAYS_NUMBER] = {
        0x4F, 0x50, 0x4D, 0x4E, 0x4C, 0x51, 0x52, 0x73, 0x70, 0x71,
        0x72, 0x74, 0x6A, 0x6E, 0x69, 0x6D, 0x6F, 0x6C, 0x6B,
    };
    static const char* icon[TEX_OBJ_NUMBER - ALWAYS_NUMBER] = {
        "tt_map_icon_penant_ci8_32_00.bti",
        "tt_map_icon_boss_ci8_32_00.bti",
        "im_black_32.bti",
        "im_zelda_map_icon_hikari_ball_03.bti",
        "im_map_icon_iron_ball_ci8_32_00.bti",
        "im_zelda_map_icon_copy_stone_statue_snup_try_00_04.bti",
        "st_yuki_M.bti",
        "st_yuki_W.bti",
        "st_gold_wolf.bti",
        "tt_map_icon_monkey_ci8_32_00.bti",
        "im_map_icon_basha_ci8.bti",
        "tt_map_icon_key_ci8_32_00.bti",
        "ni_obacyan.bti",
        "tt_map_icon_link_ci8_32_00.bti",
        "icon_link.bti",
        "icon_wolf.bti",
        "icon_direction.bti",
        "im_nijumaru_40x40_ind_01.bti",
        "tt_map_icon_box_ci8_32_00.bti",
        "im_map_icon_enter_ci8_02.bti",
        "tt_map_icon_enter_ci8_32_00.bti",
        "im_map_icon_warp_32_ci8_00.bti",
        "icon_grass.bti",
        "icon_game.bti",
        "icon_save.bti",
        "path_dot.bti",
        "tt_map_icon_link_ci8_32_00.bti",
        "tt_map_icon_enter_s_ci8_24_00.bti",
    };

    JKRArchive* archive = dComIfGp_getDmapResArchive();
    for (int lp1 = 0; lp1 < TEX_OBJ_NUMBER; lp1++) {
        mp_texObj[lp1] = new GXTexObj();
        if (lp1 < ALWAYS_NUMBER) {
            ResTIMG* image = (ResTIMG*)dComIfG_getObjectRes("Always", data[lp1]);
            mDoLib_setResTimgObj(image, mp_texObj[lp1], 0, NULL);
        } else {
            ResTIMG* image = (ResTIMG*)archive->getResource('TIMG', icon[lp1 - ALWAYS_NUMBER]);
            if (image->indexTexture) {
                mp_tlutObj[lp1] = new GXTlutObj();
            }
            mDoLib_setResTimgObj(image, mp_texObj[lp1], 0, mp_tlutObj[lp1]);
        }
    }
}

void dMpath_n::dTexObjAggregate_c::remove() {
    for (int i = 0; i < TEX_OBJ_NUMBER; i++) {
        delete mp_texObj[i];
        mp_texObj[i] = NULL;
        delete mp_tlutObj[i];
        mp_tlutObj[i] = NULL;
    }
}

void dMpath_ColorCnv_n::convertRGB5A3_To_GXColor(GXColor& color32, const dMpath_RGB5A3_s& color16) {
    int r, g, b, a;
    u16 color = color16.color;
    if (color & 0x8000) {
        r = color16.color >> 7 & 0xf8;
        r |= r >> 5;
        g = color16.color >> 2 & 0xf8;
        g |= g >> 5;
        b = color16.color << 3 & 0xf8;
        b |= b >> 5;
        a = 255;
    } else {
        r = color16.color >> 4 & 0xf0;
        r |= r >> 4;
        g = color16.color & 0xf0;
        g |= g >> 4;
        b = color16.color << 4 & 0xf0;
        b |= b >> 4;
        a = color16.color >> 7 & 0xe0;
        a |= a >> 3 | a >> 6;
    }

    color32.r = r;
    color32.g = g;
    color32.b = b;
    color32.a = a;
}

void dMpath_RGBA_c::setGXColor(const GXColor& color) {
    mColor = color;
}

void dMpath_RGBA_c::setRGB5A3_palDt(const dMpath_RGB5A3_palDt_s& pal_data) {
    GXColor color;
    dMpath_ColorCnv_n::convertRGB5A3_To_GXColor(color, pal_data.field_0x0);
    setGXColor(color);
}

#if DEBUG
void dMpath_HIO_n::hioList_c::gen(JORMContext* mctx) {
    static const char* number[] = {
        "00", "01", "02", "03", "04", "05", "06", "07",
        "08", "09", "10", "11", "12", "13", "14", "15",
        "16", "17", "18", "19", "20", "21", "22", "23",
        "24", "25", "26", "27", "28", "29", "30", "31",
        "32", "33", "34", "35", "36", "37", "38", "39",
        "40", "41", "42", "43", "44", "45", "46", "47",
        "48", "49", "50", "51", "52", "53", "54", "55",
        "56", "57", "58", "59", "60", "61", "62", "63",
    };
    
    int nodeNum = 0;
    int controlType;
    for (int i = 0; i < entryNum; i++) {
        const listData_s* data = &pdata[i];
        void* srcData = data->pSrcData;
        const char* label = data->label;
        f32 arg0 = data->arg0;
        f32 arg1 = data->arg1;

        controlType = data->type;
        switch (controlType) {
        case 0:
        case 14:
            mctx->genSlider(label, (u8*)srcData, arg0, arg1);
            break;
        case 1:
        case 15:
            mctx->genSlider(label, (s16*)srcData, arg0, arg1);
            break;
        case 2:
        case 16:
            mctx->genSlider(label, (s32*)srcData, arg0, arg1);
            break;
        case 3:
        case 17:
            mctx->genSlider(label, (f32*)srcData, arg0, arg1);
            break;
        case 4:
        case 18:
            mctx->genCheckBox(label, (u8*)srcData, arg0, 0);
            break;
        default:
            JUT_ASSERT(229, FALSE);
            break;
        case 7:
        case 21:
            mctx->genLabel(label, 0);
            break;
        case 8:
            mctx->startNode(label, NULL, 0, 0);
            nodeNum++;
            break;
        case 9:
            mctx->startNode(label, NULL, 0, 0);
            nodeNum++;
            break;
        case 10:
            if (nodeNum > 0) {
                nodeNum--;
                mctx->endNode();
            } else {
                JUT_ASSERT(248, FALSE);
            }
            break;
        case 11:
        case 12: {
            GXColor* colorData = (GXColor*)srcData;
            mctx->genLabel(label, 0);
            mctx->genSlider("R", &colorData->r, 0, 0xFF);
            mctx->genSlider("G", &colorData->g, 0, 0xFF);
            mctx->genSlider("B", &colorData->b, 0, 0xFF);
            mctx->genSlider("A", &colorData->a, 0, 0xFF);
            break;
        }
        case 13:
            mctx->startComboBox(label, (u8*)srcData, 0);
            for (int j = 0; j < 64; j++) {
                mctx->genComboBoxItem(number[j], j);
            }
            mctx->endComboBox();
            break;
        }
    }

    for (int i = 0; i < nodeNum; i++) {
        mctx->endNode();
    }
}

void dMpath_HIO_n::hioList_c::update(JORMContext* mctx) {
    for (int i = 0; i < entryNum; i++) {
        const listData_s* data = &pdata[i];
        int controlType = data->type;
        void* srcData = data->pSrcData;

        switch (controlType) {
        case 0:
        case 14:
            mctx->updateSlider(2, (u8*)srcData, 0, 0, 0);
            break;
        case 1:
        case 15:
            mctx->updateSlider(2, (s16*)srcData, 0, 0, 0);
            break;
        case 2:
        case 16:
            mctx->updateSlider(2, (s32*)srcData, 0, 0, 0);
            break;
        case 3:
        case 17:
            mctx->updateSlider(2, (f32*)srcData, 0, 0, 0);
            break;
        case 4:
        case 18:
            mctx->updateCheckBox(2, (u8*)srcData, 1, 0);
            break;
        default:
            JUT_ASSERT(328, FALSE);
            break;
        case 7:
        case 8:
        case 9:
        case 10:
        case 21:
            break;
        case 11:
        case 12: {
            GXColor* colorData = (GXColor*)srcData;
            mctx->updateSlider(2, &colorData->r, 0, 0, 0);
            mctx->updateSlider(2, &colorData->g, 0, 0, 0);
            mctx->updateSlider(2, &colorData->b, 0, 0, 0);
            mctx->updateSlider(2, &colorData->a, 0, 0, 0);
            break;
        }
        case 13:
            mctx->updateComboBox(2, (u8*)srcData, 0);
            break;
        }
    }
}

u32 dMpath_HIO_n::hioList_c::addString(char* i_buffer, u32 i_offset, u32 param_3) const {
    UNUSED(param_3);
    u32 offset = i_offset;
    int lineNum = 0;

    void* srcData;
    const char* label;
    int controlType;
    for (int i = 0; i < entryNum; i++) {
        const listData_s* data = &pdata[i];
        void* srcData = data->pSrcData;
        label = data->label;

        controlType = data->type;
        switch (controlType) {
        case 0:
            offset += sprintf(i_buffer + offset, "%3d, //%3d %s\r\n", *(u8*)srcData, lineNum, label);
            lineNum++;
            break;
        case 1:
            offset += sprintf(i_buffer + offset, "%5d, //%3d %s\r\n", *(s16*)srcData, lineNum, label);
            lineNum++;
            break;
        case 2:
            offset += sprintf(i_buffer + offset, "%6d, //%3d %s\r\n", *(s32*)srcData, lineNum, label);
            lineNum++;
            break;
        case 3:
            offset += sprintf(i_buffer + offset, "%10.3ff, //%3d %s\r\n", *(f32*)srcData, lineNum, label);
            lineNum++;
            break;
        case 4:
            offset += sprintf(i_buffer + offset, "%d, //%3d %s\r\n", *(u8*)srcData, lineNum, label);
            lineNum++;
            break;
        default:
            OS_REPORT("assert type<%d>\n", controlType);
            JUT_ASSERT(394, FALSE);
            break;
        case 7:
            offset += sprintf(i_buffer + offset, "//%s\r\n", label);
            break;
        case 8:
        case 9:
        case 10:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
            break;
        case 11:
            offset += sprintf(i_buffer + offset, "%3d, %3d, %3d, %3d, //%3d %s\r\n", ((GXColor*)srcData)->r, ((GXColor*)srcData)->g, ((GXColor*)srcData)->b, ((GXColor*)srcData)->a, lineNum, label);
            lineNum++;
            break;
        case 12:
            GXColor colorData = *(GXColor*)srcData;
            dMpath_RGB5A3_c sp38(colorData);
            offset += sprintf(i_buffer + offset, "0x%04x, //%3d [%3d %3d %3d %3d] %s\r\n", sp38.getRGB5A3_U16().color, lineNum, colorData.r, colorData.g, colorData.b, colorData.a, label);
            lineNum++;
            break;
        }
    }

    return offset;
}

u32 dMpath_HIO_n::hioList_c::addStringBinary(char* param_1, u32 param_2, u32 param_3) const {
    // DEBUG NONMATCHING
    return param_2;
}

BOOL dMpath_HIO_file_base_c::writeHostioTextFile(const char* param_1) {
    JORFile file;
    BOOL result = 0;
    const char* r27 = "すべてのファイル(*.*)\0*.*\0";
    if (param_1) {
        r27 = param_1;
    }
    if (file.open(JORFile::EFlags_WRITE | JORFile::EFlags_UNK_0x4, r27, NULL, NULL, NULL)) {
        const u32 bufSize = 4000;
        u32 size = 0;
        char buffer[bufSize];
        memset(buffer, 0, bufSize);
        size = addString(buffer, size, bufSize);
        JUT_ASSERT(732, size < bufSize);
        file.writeData(buffer, s16(size));
        file.close();
        OSReport("write append success!::%6d\n", size);
        result = 1;
    } else {
        OSReport("write append failure!\n");
        result = 0;
    }
    return result;
}

BOOL dMpath_HIO_file_base_c::writeBinaryTextFile(const char* param_1) {
    JORFile file;
    BOOL result = 0;
    const char* r27 = "すべてのファイル(*.*)\0*.*\0";
    if (param_1) {
        r27 = param_1;
    }
    if (file.open(JORFile::EFlags_WRITE | JORFile::EFlags_UNK_0x4, r27, NULL, NULL, NULL)) {
        const u32 bufSize = 10000;
        u32 size = 0;
        char buffer[bufSize];
        memset(buffer, 0, bufSize);
        size = addStringBinary(buffer, size, bufSize);
        JUT_ASSERT(762, size < bufSize);
        file.writeData(buffer, s16(size));
        file.close();
        OSReport("write append success!::%6d\n", size);
        result = 1;
    } else {
        OSReport("write append failure!\n");
        result = 0;
    }
    return result;
}

BOOL dMpath_HIO_file_base_c::writeBinaryFile(const char* param_1) {
    JORFile file;
    BOOL result = 0;
    const char* r27 = "すべてのファイル(*.*)\0*.*\0";
    if (param_1) {
        r27 = param_1;
    }
    if (file.open(JORFile::EFlags_WRITE | JORFile::EFlags_UNK_0x4, r27, NULL, NULL, NULL)) {
        const u32 bufSize = 2000;
        u32 size = 0;
        char buffer[bufSize];
        memset(buffer, 0, bufSize);
        size = addData(buffer, size, bufSize);
        JUT_ASSERT(794, size < bufSize);
        file.writeData(buffer, s16(size));
        file.close();
        OSReport("write append success!::%6d\n", size);
        result = 1;
    } else {
        OSReport("write append failure!\n");
        result = 0;
    }
    return result;
}

void dMpath_HIO_file_base_c::binaryDump(const void* param_1, u32 param_2) {
    int r26 = 0;
    u8* r30 = (u8*)param_1;
    u8* r25 = r30;
    int r28;
    for (int i = 0; i < param_2; i++, r30++) {
        r28 = i % 8;
        if (r28 == 0) {
            OSReport("%04x : ",i);
        }
        OSReport("%02x", u8(*r30));
        if (r28 == 3) {
            OSReport(" - ");
        } else if (r28 == 7) {
            OSReport("\n");
        } else {
            OSReport(" ");
        }
    }
    if (r28 != 7) {
        OSReport("\n");
    }
    OSReport("startAdr<%08x>dataSize<%d><0x%04x>\n", param_1, param_2, param_2);
}

bool dMpath_HIO_file_base_c::readBinaryFile(const char* param_1)  {
    JORFile file;
    bool result = false;
    const char* r26 = "すべてのファイル(*.*)\0*.*\0";
    if (param_1) {
        r26 = param_1;
    }
    if (file.open(JORFile::EFlags_READ, r26, NULL, NULL, NULL)) {
        s32 r28 = file.getFileSize();
        char* buf = new char[r28];
        JUT_ASSERT(855, buf != NULL);
        file.readData(buf, r28);
        copyReadBufToData(buf, r28);
        OSReport("write read success!::%6d\n", r28);
        result = true;
        delete[] buf;
        buf = NULL;
        file.close();
    } else {
        OSReport("write append failure!\n");
        result = false;
    }
    return result;
}
#endif

GXColor dRenderingMap_c::m_palette[2][256];

void dRenderingMap_c::setPalette(int i_palette, int i_start, const u16* i_color, int i_num) {
    GXColor* color = &m_palette[i_palette][i_start];
    for (int i = 0; i < i_num; i++, color++, i_color++) {
        u16 src = *i_color;
        if (src & 0x8000) {
            color->r = (src >> 7) & 0xF8;
            color->g = (src >> 2) & 0xF8;
            color->b = (src << 3) & 0xF8;
            color->a = 0xFF;
        } else {
            color->r = (src >> 4) & 0xF0;
            color->g = src & 0xF0;
            color->b = (src << 4) & 0xF0;
            color->a = (src >> 7) & 0xE0;
        }
    }
}

int dRenderingMap_c::m_drawKind;

void dRenderingMap_c::setDrawKind(int i_kind) {
    m_drawKind = i_kind;
}

cXy dDrawPath_c::m_origin;

void dDrawPath_c::rendering(dDrawPath_c::line_class const* p_line) {
    if (!isDrawType(p_line->field_0x0) || p_line->mDataNum < 2 || p_line->field_0x1 == 2) {
        return;
    }

    int width = getLineWidth(p_line->field_0x1);
    int num = p_line->mDataNum;
    u32 indexNum = num * 2 - 2;
    if (width <= 0 || u32(mVertexNum + num) > VERTEX_MAX ||
        mLineIndexNum[LINE_NORMAL] + indexNum > LINE_INDEX_MAX)
    {
        return;
    }

    const GXColor* color = getLineColor(p_line->field_0x0 & 0x3F, p_line->field_0x1);
    const cXy* pos = (const cXy*)GXHD_array[GX_VA_POS];
    vertex_class* vertex = &mpVertex[mVertexNum];
    for (int i = 0; i < num; i++) {
        const cXy& p = pos[p_line->mpData[i]];
        vertex[i].mPos.x = p.x + m_origin.x;
        vertex[i].mPos.y = m_origin.y - p.y;
        vertex[i].mPos.z = 0.0f;
        vertex[i].mColor = *color;
    }

    u16 first = mVertexNum;
    u16* index = &mpLineIndex[LINE_NORMAL][mLineIndexNum[LINE_NORMAL]];
    for (u32 i = 0; i < indexNum; i += 2) {
        index[i] = first + (int)i / 2;
        index[i + 1] = first + 1 + (int)i / 2;
    }

    mVertexNum += num;
    mLineIndexNum[LINE_NORMAL] += indexNum;
}

void dDrawPath_c::rendering(dDrawPath_c::poly_class const* p_poly) {
    if (!isDrawType(p_poly->field_0x0) || p_poly->mDataNum < 3) {
        return;
    }

    int num = p_poly->mDataNum;
    u32 indexNum = num * 3 - 6;
    if (u32(mVertexNum + num) > VERTEX_MAX || mPolyIndexNum + indexNum > POLY_INDEX_MAX) {
        return;
    }

    const GXColor* color = getColor(p_poly->field_0x0 & 0x3F);
    const cXy* pos = (const cXy*)GXHD_array[GX_VA_POS];
    vertex_class* vertex = &mpVertex[mVertexNum];
    for (int i = 0; i < num; i++) {
        const cXy& p = pos[p_poly->mpData[i]];
        vertex[i].mPos.x = p.x + m_origin.x;
        vertex[i].mPos.y = m_origin.y - p.y;
        vertex[i].mPos.z = 0.0f;
        vertex[i].mColor = *color;
    }

    // the strip becomes single triangles
    u16 first = mVertexNum;
    u16* index = &mpPolyIndex[mPolyIndexNum];
    for (u32 i = 0; i < indexNum; i += 3) {
        u16 last = first + 2 + (int)i / 3;
        if (i & 1) {
            index[i] = last - 1;
            index[i + 1] = last - 2;
        } else {
            index[i] = last - 2;
            index[i + 1] = last - 1;
        }
        index[i + 2] = last;
    }

    mVertexNum += num;
    mPolyIndexNum += indexNum;
}

void dDrawPath_c::rendering(dDrawPath_c::group_class const* p_group) {
    if (isSwitch(p_group)) {
        if (p_group->mPolyNum != 0) {
            beforePolyRendering();
        }

        poly_class* poly = p_group->mpPoly;
        for (int i = 0; i < p_group->mPolyNum; i++) {
            rendering(poly);
            poly++;
        }

        if (p_group->mPolyNum != 0) {
            afterPolyRendering();
        }

        line_class* line = p_group->mpLine;
        for (int i = 0; i < p_group->mLineNum; i++) {
            rendering(line);
            line++;
        }
    }
}

void dDrawPath_c::rendering(dDrawPath_c::floor_class const* p_floor) {
    if (p_floor->mpGroup != NULL) {
        group_class* group = p_floor->mpGroup;

        for (int i = 0; i < p_floor->mGroupNum; i++) {
            rendering(group);
            group++;
        }
    }
}

void dDrawPath_c::rendering(dDrawPath_c::room_class const* room) {
    if (room != NULL) {
        GXSetArray(GX_VA_POS, room->mpFloatData, 8);
        floor_class* floor = room->mpFloor;

        if (floor != NULL) {
            beforeRoomRendering(room);
            for (int i = 0; i < room->mFloorNum; i++) {
                if (isRenderingFloor(floor->mFloorNo)) {
                    rendering(floor);
                }
                floor++;
            }
            afterRoomRendering(room);
        }
    }
}

static void drawIndices(u32 primitive, const u16* index, u32 num) {
    GX2Invalidate(GX2_INVALIDATE_ATTRIB_BUFFER, index, num * sizeof(u16));
    GX2DrawIndexedEx(primitive, num, GX2_INDEX_U16, index, 0, 1);
    GXHD_countDraw(8);
}

void dDrawPath_c::drawPath() {
    mpVertex = (vertex_class*)GXHD_allocFrame(VERTEX_MAX * sizeof(vertex_class), 0x40);
    DCZeroRange(mpVertex, VERTEX_MAX * sizeof(vertex_class));
    mVertexNum = 0;
    mpPolyIndex = (u16*)GXHD_allocFrame(POLY_INDEX_MAX * sizeof(u16), 0x20);
    DCZeroRange(mpPolyIndex, POLY_INDEX_MAX * sizeof(u16));
    mPolyIndexNum = 0;

    const int lineIndexMax[LINE_MAX] = {LINE_INDEX_MAX, BORDER_INDEX_MAX, BORDER_INDEX_MAX};
    for (int i = 0; i < LINE_MAX; i++) {
        u32 size = ALIGN_NEXT(lineIndexMax[i] * sizeof(u16), 0x20);
        mpLineIndex[i] = (u16*)GXHD_allocFrame(size, 0x20);
        DCZeroRange(mpLineIndex[i], size);
        mLineIndexNum[i] = 0;
    }

    room_class* room = getFirstRoomPointer();
    while (room != NULL) {
        rendering(room);
        room = getNextRoomPointer();
    }

    if (mVertexNum == 0) {
        return;
    }

    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    GXLoadPosMtxImm(cMtx_getIdentity(), GX_PNMTX1);
    GXSetCurrentMtx(GX_PNMTX1);
    GXHD_flushState(0, 1, 0, 0, 0);

    u32 size = mVertexNum * sizeof(vertex_class);
    GX2Invalidate(GX2_INVALIDATE_ATTRIB_BUFFER, mpVertex, size);
    GX2SetAttribBuffer(0, size, sizeof(vertex_class), mpVertex);

    if (GXHD_shaderReady && mPolyIndexNum != 0) {
        drawIndices(GX2_PRIM_TRIANGLES, mpPolyIndex, mPolyIndexNum);
    }
    if (GXHD_shaderReady && mLineIndexNum[LINE_NORMAL] != 0) {
        drawIndices(GX2_PRIM_LINES, mpLineIndex[LINE_NORMAL], mLineIndexNum[LINE_NORMAL]);
    }
    if (GXHD_shaderReady && mLineIndexNum[LINE_BORDER_SHADOW] != 0 && mIsWideLine) {
        GX2SetLineWidth(4.0f);
        drawIndices(GX2_PRIM_LINES, mpLineIndex[LINE_BORDER_SHADOW],
                    mLineIndexNum[LINE_BORDER_SHADOW]);
    }
    if (GXHD_shaderReady && mLineIndexNum[LINE_BORDER] != 0) {
        if (mIsWideLine) {
            GX2SetLineWidth(2.0f);
        }
        drawIndices(GX2_PRIM_LINES, mpLineIndex[LINE_BORDER], mLineIndexNum[LINE_BORDER]);
    }
    GX2SetLineWidth(1.0f);

    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetCurrentMtx(GX_PNMTX0);
}

// HD: the picture is drawn in full color, without a palette
void dRenderingMap_c::makeResTIMG(ResTIMG* p_image, u16 width, u16 height, u8* p_data, u8*, u16) {
    p_image->format = GX_TF_RGBA8;
    p_image->alphaEnabled = 2;
    p_image->width = width;
    p_image->height = height;
    p_image->wrapS = GX_CLAMP;
    p_image->wrapT = GX_CLAMP;
    p_image->indexTexture = false;
    p_image->colorFormat = 0;
    p_image->numColors = 0;
    p_image->paletteOffset = 0;
    p_image->mipmapEnabled = false;
    p_image->doEdgeLOD = false;
    p_image->biasClamp = false;
    p_image->maxAnisotropy = 0;
    p_image->minFilter = GX_LINEAR;
    p_image->magFilter = GX_LINEAR;
    p_image->minLOD = 0;
    p_image->maxLOD = 0;
    p_image->mipmapCount = 1;
    p_image->LODBias = 0;
    p_image->imageOffset = p_data - (u8*)p_image;
}

void dRenderingMap_c::renderingMap() {
    preRenderingMap();
    if (isDrawPath()) {
        preDrawPath();
        beforeDrawPath();
        drawPath();
        afterDrawPath();
        postDrawPath();
    }
    postRenderingMap();
}

void dRenderingFDAmap_c::setTevSettingNonTextureDirectColor() const {
    GXSetNumTevStages(1);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
}

void dRenderingFDAmap_c::setTevSettingIntensityTextureToCI() const {
    GXSetNumTevStages(2);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 60);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_TEXC, GX_CC_KONST, GX_CC_C1, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_COMP_R8_GT, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                    GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_TEXC, GX_CC_KONST, GX_CC_C2, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_COMP_R8_GT, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                    GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_TEXA, GX_CA_KONST, GX_CA_A1, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_COMP_A8_GT, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                    GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_TEXA, GX_CA_KONST, GX_CA_A2, GX_CA_APREV);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_COMP_A8_GT, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                    GX_TEVPREV);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0_R);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K0_G);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_K0_R);
    GXSetTevKAlphaSel(GX_TEVSTAGE1, GX_TEV_KASEL_K0_G);
    GXColor border = {0x0F, 0x1F, 0, 0};
    GXSetTevKColor(GX_KCOLOR0, border);
}

// HD: the texture times the color
void dRenderingFDAmap_c::setTevSettingTexture() const {
    GXSetNumTevStages(1);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 60);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
}

void dRenderingFDAmap_c::drawBack() const {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);

    // HD: a dark border around a back that can be seen
    const GXColor* color = getBackColor();
    f32 border = 0.0f;
    if (color->a != 0) {
        GXColor borderColor = {0, 0, 0, 0x5F};
        GXSetTevColor(GX_TEVREG0, borderColor);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(-0.5f * field_0x8, -0.5f * field_0xc, 0.0f);
        GXPosition3f32(0.5f * field_0x8, -0.5f * field_0xc, 0.0f);
        GXPosition3f32(0.5f * field_0x8, 0.5f * field_0xc, 0.0f);
        GXPosition3f32(-0.5f * field_0x8, 0.5f * field_0xc, 0.0f);
        GXHD_end();
        border = mCmPerTexel * 4.0f;
        GXSetScissor(4, 4, mTexWidth - 8, mTexHeight - 8);
    }

    GXSetTevColor(GX_TEVREG0, *color);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(-0.5f * field_0x8 + border, -0.5f * field_0xc + border, 0.0f);
    GXPosition3f32(0.5f * field_0x8 - border, -0.5f * field_0xc + border, 0.0f);
    GXPosition3f32(0.5f * field_0x8 - border, 0.5f * field_0xc - border, 0.0f);
    GXPosition3f32(-0.5f * field_0x8 + border, 0.5f * field_0xc - border, 0.0f);
    GXHD_end();
}

void dRenderingFDAmap_c::preRenderingMap() {
    GXHD_setOption(0, TRUE);
    GXHD_setOption(1, TRUE);
    GXSetViewport(0.0f, 0.0f, mTexWidth, mTexHeight, 0.0f, 1.0f);
    GXSetScissor(0, 0, mTexWidth, mTexHeight);
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_TRUE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, g_clearColor);
    GXSetCullMode(GX_CULL_NONE);
    GXSetDither(GX_FALSE);
    GXSetNumIndStages(0);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetClipMode(GX_CLIP_ENABLE);
    setTevSettingNonTextureDirectColor();

    f32 top = field_0xc * 0.5f;
    f32 right = g_mapNotMirrored ? field_0x8 * 0.5f : field_0x8 * -0.5f;
    Mtx44 matrix;
    C_MTXOrtho(matrix, top, -top, -right, right, 0.0f, 10000.0f);
    GXSetProjection(matrix, GX_ORTHOGRAPHIC);
    GXLoadPosMtxImm(cMtx_getIdentity(), GX_PNMTX0);
    GXSetCurrentMtx(0);
    drawBack();
}

void dRenderingFDAmap_c::postRenderingMap() {
    GXSetCopyFilter(GX_FALSE, NULL, GX_FALSE, NULL);
    GXSetTexCopySrc(0, 0, mTexWidth, mTexHeight);
    GXSetTexCopyDst(mTexWidth, mTexHeight, GX_TF_RGBA8, GX_FALSE);
    GXCopyTex(field_0x4, GX_TRUE);
    GXHD_setOption(0, FALSE);
    GXHD_setOption(1, FALSE);
    GXPixModeSync();
    GXSetClipMode(GX_CLIP_ENABLE);
    GXSetDither(GX_TRUE);
    dComIfGp_getCurrentGrafPort()->setup2D();
    GXSetAlphaUpdate(GX_FALSE);
}

dMpath_n::dTexObjAggregate_c dMpath_n::m_texObjAgg;

const GXColor* dRenderingFDAmap_c::getLineColor(int param_0, int param_1) {
    static const GXColor l_borderColor[3] = {
        {0x00, 0x00, 0x00, 0x7F},
        {0x7F, 0x7F, 0x7F, 0xFF},
        {0xFF, 0xFF, 0xFF, 0xFF},
    };
    static GXColor color;

    if (param_1 != 2) {
        return getColor(6);
    }

    int type = getColorType();
    if (type >= 3) {
        type -= 2;
    }
    color = l_borderColor[type];
    if (mIsHalfAlpha) {
        color.a = 0x7F;
    }
    return &color;
}

const GXColor* dRenderingFDAmap_c::getColor(int param_0) {
    static const GXColor l_color[9][3] = {
        {{0x00, 0x00, 0x00, 0x7F}, {0x2C, 0x58, 0x4B, 0xFF}, {0x58, 0xAF, 0x95, 0xFF}},
        {{0x00, 0x00, 0x00, 0x7F}, {0x16, 0x2C, 0x2C, 0xFF}, {0x2C, 0x58, 0x4B, 0xFF}},
        {{0x00, 0x00, 0x00, 0x7F}, {0x00, 0x00, 0x00, 0xFF}, {0x00, 0x00, 0x00, 0xFF}},
        {{0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}},
        {{0x00, 0x00, 0x00, 0x7F}, {0x20, 0x20, 0x20, 0xFF}, {0x40, 0x40, 0x40, 0xFF}},
        {{0x00, 0x00, 0x00, 0x7F}, {0x00, 0x40, 0x7F, 0xFF}, {0x00, 0x80, 0xFF, 0xFF}},
        {{0x00, 0x00, 0x00, 0x7F}, {0x47, 0x7F, 0x7F, 0xFF}, {0x8F, 0xFF, 0xFF, 0xFF}},
        {{0x00, 0x00, 0x00, 0x7F}, {0x30, 0x00, 0x7F, 0xFF}, {0x60, 0x00, 0xFF, 0xFF}},
        {{0x00, 0x00, 0x00, 0x7F}, {0x30, 0x00, 0x00, 0xFF}, {0x60, 0x00, 0x00, 0xFF}},
    };
    static GXColor color;

    int type = getColorType();
    color = l_color[param_0][type >= 3 ? type - 2 : type];
    if (mIsHalfAlpha) {
        color.a = 0x7F;
    }

    if (param_0 == 6 && type >= 3) {
        // it pulses once a second
        u32 time = VIGetRetraceCount() % 60;
        if (time >= 60 - time) {
            time = 60 - time;
        }
        f32 rate = (f32)time / 30.0f + 1.0f;
        color.r = (f32)color.r / rate;
        color.g = (f32)color.g / rate;
        color.b = (f32)color.b / rate;
    }
    return &color;
}

void dRenderingFDAmap_c::setPolyColor(int param_0) {
    GXSetTevColor(GX_TEVREG0, *getColor(param_0));
}

static f32 getDistance(const cXy& a, const cXy& b) {
    f32 y = b.y - a.y;
    f32 x = b.x - a.x;
    f32 square = x * x + y * y;
    if (square <= 0.0f) {
        return square;
    }
    return sqrtf(square);
}

#define DOT_ROUTE_REGION_MAX 16

// HD: the whole way, then one for each region
static dMpath_dotRoute_s* l_dotRoute[1 + DOT_ROUTE_REGION_MAX];

static inline int getDotRouteIndex(s16 i_regionNo) {
    return i_regionNo < 0 ? 0 : i_regionNo + 1;
}

void dMpath_setDotRoute(dMpath_dotRoute_s* i_route) {
    if (i_route != NULL && i_route->mRegionNo < DOT_ROUTE_REGION_MAX &&
        l_dotRoute[getDotRouteIndex(i_route->mRegionNo)] == NULL)
    {
        l_dotRoute[getDotRouteIndex(i_route->mRegionNo)] = i_route;
    }
}

void dMpath_clearDotRoute(dMpath_dotRoute_s* i_route) {
    if (i_route != NULL && i_route->mRegionNo < DOT_ROUTE_REGION_MAX &&
        l_dotRoute[getDotRouteIndex(i_route->mRegionNo)] == i_route)
    {
        l_dotRoute[getDotRouteIndex(i_route->mRegionNo)] = NULL;
    }
}

dMpath_dotRoute_s* dMpath_getDotRoute(s16 i_regionNo) {
    if (i_regionNo >= DOT_ROUTE_REGION_MAX) {
        return NULL;
    }
    return l_dotRoute[getDotRouteIndex(i_regionNo)];
}

void dRenderingFDAmap_c::renderingDotRoute(int i_no) {
    static const u8 l_dotTex0[8] = {0x00, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00};
    static f32 length[64];

    dMpath_dotRoute_s* route = dMpath_getDotRoute(i_no);
    if (route == NULL || route->mPointNum <= 1) {
        return;
    }

    setTevSettingTexture();
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_U8, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    GXColor color = {0xFF, 0x7F, 0x3F, 0xFF};
    GXSetTevColor(GX_TEVREG0, color);
    GXSetArray(GX_VA_TEX0, (void*)l_dotTex0, 2);

    GXTexObj* dot = dMpath_n::m_texObjAgg.getTexObjPointer(44);
    GXLoadTexObj(dot, GX_TEXMAP0);

    const cXy* point = route->mpPoint;
    f32 width = mCmPerTexel * 0.5f * (f32)GXGetTexObjWidth(dot);
    f32 height = mCmPerTexel * 0.5f * (f32)GXGetTexObjHeight(dot);

    f32 all = 0.0f;
    for (int i = 1; i < route->mPointNum; i++) {
        length[i - 1] = getDistance(point[i - 1], point[i]);
        all += length[i - 1];
    }

    f32 size = height >= width ? height : width;
    u32 num = all / (size * 2.0f) + 0.5f;
    if (num < 1) {
        num = 1;
    }
    f32 step = all / (f32)num;

    GXBegin(GX_QUADS, GX_VTXFMT0, num * 4);
    int no = 0;
    f32 at = 0.0f;
    for (; num != 0; num--) {
        f32 rate = at / length[no];
        if (rate >= 1.0f) {
            rate = 1.0f;
        }
        f32 x = (point[no + 1].x - point[no].x) * rate + point[no].x;
        f32 y = (point[no + 1].y - point[no].y) * rate + point[no].y;
        GXPosition3f32(x - width, y - height, 0.0f);
        GXTexCoord1x8(0);
        GXPosition3f32(x + width, y - height, 0.0f);
        GXTexCoord1x8(1);
        GXPosition3f32(x + width, y + height, 0.0f);
        GXTexCoord1x8(2);
        GXPosition3f32(x - width, y + height, 0.0f);
        GXTexCoord1x8(3);

        at += step;
        while (no + 1 < route->mPointNum && at > length[no]) {
            at -= length[no];
            no++;
        }
    }
    GXHD_end();

    setTevSettingNonTextureDirectColor();
    GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
}

void dRenderingFDAmap_c::beforeRoomRendering(dDrawPath_c::room_class const*) {}

// HD: the walls, drawn over the floors of the whole room: a wide clear line and a thin one on it
void dRenderingFDAmap_c::afterRoomRendering(dDrawPath_c::room_class const* i_room) {
    for (int i = 0; i < i_room->mFloorNum; i++) {
        const floor_class* floor = &i_room->mpFloor[i];
        if (!isRenderingFloor(floor->mFloorNo)) {
            continue;
        }

        for (int j = 0; j < floor->mGroupNum; j++) {
            const group_class* group = &floor->mpGroup[j];
            if (!isSwitch(group)) {
                continue;
            }

            for (int k = 0; k < group->mLineNum; k++) {
                const line_class* line = &group->mpLine[k];
                if (line->mDataNum < 2 || line->field_0x1 != 2 || !isDrawType(line->field_0x0)) {
                    continue;
                }

                int width = getLineWidth(line->field_0x1);
                int num = line->mDataNum;
                u32 indexNum = num * 2 - 2;
                if (width <= 0 || u32(mVertexNum + num * 2) > VERTEX_MAX ||
                    mLineIndexNum[LINE_BORDER_SHADOW] + indexNum > BORDER_INDEX_MAX ||
                    mLineIndexNum[LINE_BORDER] + indexNum > BORDER_INDEX_MAX)
                {
                    continue;
                }

                const cXy* pos = (const cXy*)GXHD_array[GX_VA_POS];
                const GXColor* color = getLineColor(line->field_0x0 & 0x3F, line->field_0x1);
                GXColor shadow = {0, 0, 0, 0};
                shadow.a = color->a;

                vertex_class* vertex = &mpVertex[mVertexNum];
                for (int n = 0; n < num; n++) {
                    const cXy& p = pos[line->mpData[n]];
                    vertex[n].mPos.x = p.x + m_origin.x;
                    vertex[n].mPos.y = m_origin.y - p.y;
                    vertex[n].mPos.z = 0.0f;
                    vertex[n].mColor = shadow;
                    vertex[n + num].mPos.x = p.x + m_origin.x;
                    vertex[n + num].mPos.y = m_origin.y - p.y;
                    vertex[n + num].mPos.z = 0.0f;
                    vertex[n + num].mColor = *color;
                }

                for (int kind = LINE_BORDER_SHADOW; kind < LINE_MAX; kind++) {
                    u16 first = mVertexNum;
                    u16* index = &mpLineIndex[kind][mLineIndexNum[kind]];
                    for (u32 n = 0; n < indexNum; n += 2) {
                        index[n] = first + (int)n / 2;
                        index[n + 1] = first + 1 + (int)n / 2;
                    }
                    correctBorderIndex(group->field_0x1, group->mSwbit, index, indexNum);
                    mVertexNum += num;
                    mLineIndexNum[kind] += indexNum;
                }
            }
        }
    }
}

void dRenderingFDAmap_c::beforePolyRendering() {}

void dRenderingFDAmap_c::afterPolyRendering() {}
