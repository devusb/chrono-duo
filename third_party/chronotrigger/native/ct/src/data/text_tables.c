/* text_tables.c: the text program's data and the names, bound to their sections. */
#include "data/text_tables.h"

const Glyph *text_glyphs;
u32 text_glyph_count;
const u8 *text_glyph_widths;
BlockSet text_common_words;
const u8 (*item_names)[NAME_ROW];
const u8 (*technique_names)[NAME_ROW];
const u8 (*enemy_names)[NAME_ROW];
const u8 *text_second_nickname;

void data_bind_text(void)
{
    text_glyphs = data_section("text_glyphs", sizeof(Glyph), 0, &text_glyph_count);
    DATA_BIND(text_glyph_widths, "text_glyph_widths", text_glyph_count);
    text_common_words = data_blocks("text_common_words", 0);
    DATA_BIND(item_names, "item_names", ITEM_NAMES);
    DATA_BIND(technique_names, "technique_names", TECHNIQUE_NAMES);
    DATA_BIND(enemy_names, "enemy_names", ENEMY_NAMES);
    DATA_BIND(text_second_nickname, "text_second_nickname", SECOND_NICKNAME_LETTERS);
}
