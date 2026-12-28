/* pause_tables.c: what the pause screen is drawn with, bound to its sections. */
#include "data/pause_tables.h"

const Tile *pause_letters_latin, *pause_letters_kana;
const u16 (*pause_letter_colours)[PAUSE_LETTER_COLOURS];
const Glyph *pause_glyphs_latin, *pause_glyphs_kana;
const u8 *pause_widths_latin;
const Tile (*pause_window_tiles)[PAUSE_WINDOW_TILES];
const u16 (*pause_window_colours)[PAUSE_WINDOW_COLOURS];
const u8 *pause_window_pattern;
const s8 *pause_window_shades;
const Tile *pause_hand;
const u16 *pause_hand_colours;
const Tile (*pause_faces)[PAUSE_FACE_TILES];
const u16 (*pause_face_colours)[PAUSE_FACE_COLOURS];
const u16 (*pause_chapters)[PAUSE_STORY_NAME];
const u8 *pause_chapter_starts;
const u16 (*pause_eras)[PAUSE_STORY_NAME];
const u8 *pause_place_eras;

void data_bind_pause(void)
{
    DATA_BIND(pause_letters_latin, "pause_letters_latin", PAUSE_LETTERS);
    pause_letters_kana = data_section_optional(true, "pause_letters_kana", sizeof *pause_letters_kana, PAUSE_LETTERS);
    if (pause_letters_kana == NULL) {
        pause_letters_kana = pause_letters_latin;
    }
    DATA_BIND(pause_letter_colours, "pause_letter_colours", PAUSE_COLOURS);
    pause_glyphs_latin = data_section_of(false, "text_glyphs", sizeof(Glyph), LATIN_GLYPHS);
    pause_glyphs_kana = data_section_optional(true, "text_glyphs", sizeof(Glyph), KANA_GLYPHS);
    pause_widths_latin = data_section_of(false, "text_glyph_widths", sizeof(u8), LATIN_GLYPHS);
    DATA_BIND(pause_window_tiles, "pause_window_tiles", PAUSE_WINDOW_DESIGNS);
    DATA_BIND(pause_window_colours, "pause_window_colours", PAUSE_WINDOW_DESIGNS);
    DATA_BIND(pause_window_pattern, "pause_window_pattern", PAUSE_WINDOW_PATTERN * PAUSE_WINDOW_PATTERN);
    DATA_BIND(pause_window_shades, "pause_window_shades", PAUSE_WINDOW_SHADES);
    DATA_BIND(pause_hand, "pause_hand", PAUSE_HAND_TILES);
    DATA_BIND(pause_hand_colours, "pause_hand_colours", PAUSE_HAND_COLOURS);
    DATA_BIND(pause_faces, "pause_faces", PAUSE_FACES);
    DATA_BIND(pause_face_colours, "pause_face_colours", PAUSE_FACES);
    DATA_BIND(pause_chapters, "pause_chapters", PAUSE_CHAPTERS);
    DATA_BIND(pause_chapter_starts, "pause_chapter_starts", PAUSE_CHAPTERS);
    DATA_BIND(pause_eras, "pause_eras", PAUSE_ERAS);
    DATA_BIND(pause_place_eras, "pause_place_eras", PAUSE_PLACES);
}
