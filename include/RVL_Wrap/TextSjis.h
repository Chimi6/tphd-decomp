#ifndef RVL_WRAP_TEXTSJIS_H
#define RVL_WRAP_TEXTSJIS_H

#include <types.h>

/*
 * HD: the texts in the program are UTF-8, the fonts are sorted by Shift JIS. The names are ours.
 */

/* one character, 0x7F if Shift JIS doesn't have it */
u16 TextSjis_fromUnicode(u16 i_char);

/* a whole text; it is cut where o_text is full (i_size in bytes, with the 0 at the end) */
void TextSjis_convert(char* o_text, const char* i_text, u32 i_size);

/* the text in one of four buffers of 1 KB that are used in turn */
char* TextSjis_get(const char* i_text);

#endif /* RVL_WRAP_TEXTSJIS_H */
