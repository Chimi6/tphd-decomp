#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_msg_unit.h"
#include "d/d_com_inf_game.h"
#include <cstdio>
#include <cstring>
#include "d/d_kankyo.h"
#include "d/d_meter2_info.h"

// HD: the language is chosen at run time, so both kinds of entries are here
typedef struct dMsgUnit_inf1_entry {
    u32 dat1EntryOffset;
    u16 startFrame;
    u16 endFrame;
} dMsgUnit_inf1_entry;

// Japanese: the reading of the unit after 0, 1 .. 9 and 10
typedef struct dMsgUnit_inf1_entryJpn {
    u32 dat1EntryOffset;
    u16 rubyOffset[11];
} dMsgUnit_inf1_entryJpn;

typedef struct dMsgUnit_inf1_section_t {
    /* 0x00 */ u32 msgType;   // sectionType
    /* 0x04 */ u32 size;    // total size of the section
    /* 0x08 */ u16 entryCount;
    /* 0x0A */ u16 entryLength;
    /* 0x0C */ u16 msgArchiveId;
    /* 0x10 */ union {
        dMsgUnit_inf1_entry entries[1];
        dMsgUnit_inf1_entryJpn entriesJpn[1];
    };
} dMsgUnit_inf1_section_t;

enum {
    LANGUAGE_JAPANESE_e = 0,
    LANGUAGE_FRENCH_e = 2,
};

dMsgUnit_c::dMsgUnit_c() {}

dMsgUnit_c::~dMsgUnit_c() {}

void dMsgUnit_c::setTag(int i_type, int i_value, char* o_buffer, bool param_4) {
    *o_buffer = 0;
    bool isNoText = false;
    bool isNumberDone = false;
    int value = i_value;

    if (i_type == 0x10000) {
        sprintf(o_buffer, "%d", i_value);
        return;
    }

    if (i_type == 0x10001) {
        sprintf(o_buffer, "%d-%d", i_value / 10, i_value % 10);
        return;
    }

    if (dComIfGp_getLanguage() == LANGUAGE_JAPANESE_e) {
        if ((i_type == 4 && param_4) || (i_type == 5 && !param_4)) {
            int seconds = i_value / 1000;
            int minutes = seconds / 60;
            seconds -= minutes * 60;
            if (minutes > 99) {
                minutes = 99;
                seconds = 59;
            }

            if (minutes == 0 && seconds == 0 && strcmp(dComIfGp_getStartStageName(), "F_SP00") == 0) {
                return;
            }

            if (i_type == 4) {
                i_value = minutes;
                if (minutes == 0) {
                    isNoText = true;
                }
            }

            if (i_type == 5) {
                if (seconds == 0 && minutes != 0) {
                    return;
                }
                i_value = seconds;
            }
        }

        if ((i_type == 3 && param_4) || (i_type == 4 && !param_4)) {
            f32 dayTime = g_env_light.getDaytime();
            f32 hour = dayTime / 15.0f;
            f32 rest = ((s32)(1000000.0f * dayTime) % 15000000) / 1000000.0f;
            f32 minute = 60.0f * (rest / 15.0f);

            if (i_type == 3) {
                i_value = (s32)hour;
            }
            if (i_type == 4) {
                i_value = (s32)minute;
            }
        }
    } else {
        if (i_type == 4 && param_4) {
            int seconds = i_value / 1000;
            int minutes = seconds / 60;
            seconds -= minutes * 60;
            if (minutes > 99) {
                minutes = 99;
                seconds = 59;
            }
            if (minutes != 0 || seconds != 0) {
                sprintf(o_buffer, "%d:%02d", minutes, seconds);
            }
            return;
        }

        if (i_type == 3 && param_4) {
            f32 dayTime = g_env_light.getDaytime();
            f32 hour = dayTime / 15.0f;
            f32 rest = ((s32)(1000000.0f * dayTime) % 15000000) / 1000000.0f;
            f32 minute = 60.0f * (rest / 15.0f);
            sprintf(o_buffer, "%d:%02d", (s32)hour, (s32)minute);
            return;
        }
    }

    if (i_type == 9 && param_4) {
        sprintf(o_buffer, "%d", i_value);
        isNumberDone = true;
    }

    if (!isNoText) {
        bmg_header_t* pHeader = (bmg_header_t*)dMeter2Info_getMsgUnitResource();
        dMsgUnit_inf1_section_t* pInfoBlock = NULL;
        const void* pMsgDataBlock = NULL;
        str1_section_t* pStrAttributeBlock = NULL;
        u32 filepos = sizeof(bmg_header_t);
        u32 filesize = pHeader->size;
        u8* pSection = ((u8*)pHeader) + filepos;

        while (filepos < filesize) {
            switch (((bmg_section_t*)pSection)->magic) {
            case 'FLW1':
                break;
            case 'FLI1':
                break;
            case 'INF1':
                pInfoBlock = (dMsgUnit_inf1_section_t*)pSection;
                break;
            case 'DAT1':
                pMsgDataBlock = pSection;
                break;
            case 'STR1':
                pStrAttributeBlock = (str1_section_t*)pSection;
                break;
            }
            pSection += ((bmg_section_t*)pSection)->size;
            filepos += ((bmg_section_t*)pSection)->size;
        }

        if (dComIfGp_getLanguage() == LANGUAGE_JAPANESE_e) {
            u16 vals[11];
            for (int i = 0; i < 11; i++) {
                vals[i] = pInfoBlock->entriesJpn[i_type].rubyOffset[i];
            }
            const char* unit = (const char*)pMsgDataBlock + 8 + pInfoBlock->entriesJpn[i_type].dat1EntryOffset;

            const char* ruby;
            if (i_value == 0) {
                ruby = pStrAttributeBlock->entries->str + vals[0];
            } else if (i_value % 10 == 0) {
                ruby = pStrAttributeBlock->entries->str + vals[10];
            } else {
                ruby = pStrAttributeBlock->entries->str + vals[i_value % 10];
            }

            int ruby_len = strlen(ruby);
            if (ruby_len == 0) {
                if (isNumberDone) {
                    strcat(o_buffer, unit);
                } else {
                    sprintf(o_buffer, "%d%s", i_value, unit);
                }
            } else {
                // the control code that puts the reading above the unit
                char code[7];
                code[0] = 26;
                code[1] = ruby_len + 6;
                code[2] = -1;
                code[3] = -1;
                code[4] = 2;
                code[5] = strlen(unit) / 2;
                code[6] = 0;

                if (isNumberDone) {
                    strcat(o_buffer, code);
                    strcat(o_buffer, ruby);
                    strcat(o_buffer, unit);
                } else {
                    sprintf(o_buffer, "%d%s%s%s", i_value, code, ruby, unit);
                }
            }
        } else {
            const char* unit;
            if (i_value == 1 || (dComIfGp_getLanguage() == LANGUAGE_FRENCH_e && i_value == 0)) {
                unit = pStrAttributeBlock->entries->str + pInfoBlock->entries[i_type].startFrame;
            } else {
                unit = pStrAttributeBlock->entries->str + pInfoBlock->entries[i_type].endFrame;
            }

            if (strcmp(unit, "") == 0) {
                sprintf(o_buffer, "%d%s", i_value, unit);
            } else {
                sprintf(o_buffer, "%d %s", i_value, unit);
            }
        }
    }

    if (i_type == 3 && param_4) {
        char buffer[20];
        setTag(4, 0, buffer, false);
        strcat(o_buffer, buffer);
    }

    if (i_type == 4 && param_4) {
        char buffer[20];
        setTag(5, value, buffer, false);
        strcat(o_buffer, buffer);
    }
}

dMsgUnit_c g_msg_unit;
