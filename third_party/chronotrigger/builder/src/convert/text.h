/* text.h: reading the cartridge's texts, for every part that has some (text.c).
 *
 *     Blocks help = text_list(rom, VER(rom, 0xCC2EB1, 0xCC2E3F), 120);
 *     pack_blocks(pack, "help_texts", &help);
 *
 * A text is kept as the cartridge has it, codes and all, cut off behind its end code. */
#ifndef CONVERT_TEXT_H
#define CONVERT_TEXT_H

#include "base.h"

enum { GLYPH_ROWS = 12, GLYPH_COLUMNS = 12, GLYPH_DOTS = GLYPH_ROWS * GLYPH_COLUMNS };

/* Whether the code has a byte behind it that belongs to it (CODES_WITH_OPERAND). */
bool text_has_operand(int code);
/* The bytes of the text at a place, with its end code, which is 0, or `other_end` as well (-1: no other). */
size_t text_length(const Rom *rom, u32 place, int other_end);
/* The texts of a list of 16-bit places in the list's own bank. Without a count (-1): as many as there is room for before
 * the first of them. */
Blocks text_list(const Rom *rom, u32 place, int count);
/* Each letter as 12 rows of 12 dots, 0 to 3: GLYPH_DOTS bytes for each of `count` letters. */
u8 *text_glyphs(const Rom *rom, int *count);
/* The words that a text has as one code: their letters, without the number of letters before them. */
Blocks text_common_words(const Rom *rom);

#endif
