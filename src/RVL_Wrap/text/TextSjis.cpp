#include "RVL_Wrap/TextSjis.h"

struct TextSjis_Pair {
    /* 0x0 */ u16 mUnicode;
    /* 0x2 */ u16 mSjis;
};

static const int TEXT_SJIS_PAIR_NUM = 6945;

// all characters above 0x7F, in the order of their Unicode numbers
extern const TextSjis_Pair TextSjis_pairs[TEXT_SJIS_PAIR_NUM];

static int sBufferNo;

static char sBuffer[4][0x400];

u16 TextSjis_fromUnicode(u16 i_char) {
    if (i_char < 0x80) {
        return i_char;
    }

    int low = 0;
    int high = TEXT_SJIS_PAIR_NUM - 1;
    while (low <= high) {
        int middle = (high + low) >> 1;
        u16 unicode = TextSjis_pairs[middle].mUnicode;
        if (unicode < i_char) {
            low = middle + 1;
        } else if (unicode > i_char) {
            high = middle - 1;
        } else {
            return TextSjis_pairs[middle].mSjis;
        }
    }
    return 0x7F;
}

void TextSjis_convert(char* o_text, const char* i_text, u32 i_size) {
    const u8* text = (const u8*)i_text;

    while (*text != 0) {
        int code = text[0];
        if (code <= 0x7F) {
            text += 1;
        } else if (code >= 0xC0 && code < 0xE0) {
            code = (code & 0x1F) << 6 | (text[1] & 0x3F);
            text += 2;
        } else if (code >= 0xE0 && code < 0xF0) {
            code = (code & 0xF) << 12 | (text[1] & 0x3F) << 6 | (text[2] & 0x3F);
            text += 3;
        } else if (code >= 0xF0 && code < 0xF8) {
            code = (code & 7) << 18 | (text[1] & 0x3F) << 12 | (text[2] & 0x3F) << 6 | (text[3] & 0x3F);
            text += 4;
        } else {
            text += 1;
            continue;
        }

        if (code == 0) {
            continue;
        }

        u16 sjis = TextSjis_fromUnicode(code);
        if (sjis >= 0x100) {
            if (i_size <= 2) {
                break;
            }
            *o_text++ = sjis >> 8;
            *o_text++ = sjis;
            i_size -= 2;
        } else {
            if (i_size <= 1) {
                break;
            }
            *o_text++ = sjis;
            i_size -= 1;
        }
    }

    *o_text = 0;
}

char* TextSjis_get(const char* i_text) {
    char* buffer = sBuffer[sBufferNo];
    TextSjis_convert(buffer, i_text, sizeof(sBuffer[0]));
    sBufferNo = (sBufferNo + 1) % 4;
    return buffer;
}
