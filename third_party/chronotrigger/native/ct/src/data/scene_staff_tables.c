/* scene_staff_tables.c: the staff roll and what goes with it, bound to its sections. */
#include "data/scene_staff_tables.h"

const Tile *roll_letters, *page_letters;
RollText roll_short, roll_long;
const PageLetter *page_names, *page_duties;
const u16 *page_names_starts, *page_duties_starts;
const Tile *star_tiles;
const u16 *star_colours;
const Tile *last_words_tiles;
const Cell *last_words_map;
const u16 *last_words_colours;
const ScenePart *last_words_parts;

static RollText roll_text(const char *name)
{
    RollText text;

    text.lines = data_section(name, 1, 0, &text.count);
    text.count /= ROLL_COLUMNS;
    return text;
}

void data_bind_scene_staff(void)
{
    enum { COLOURS = 16 };

    DATA_BIND(roll_letters, "roll_letters", ROLL_LETTERS);
    DATA_BIND(page_letters, "page_letters", PAGE_LETTERS);
    roll_short = roll_text("roll_short");
    roll_long = roll_text("roll_long");
    page_names = data_section("page_names", sizeof(PageLetter), 0, NULL);
    DATA_BIND(page_names_starts, "page_names_starts", STAFF_PAGES + 1);
    page_duties = data_section("page_duties", sizeof(PageLetter), 0, NULL);
    DATA_BIND(page_duties_starts, "page_duties_starts", STAFF_PAGES + 1);
    DATA_BIND(star_tiles, "star_tiles", STAR_TILES);
    DATA_BIND(star_colours, "star_colours", COLOURS);
    DATA_BIND(last_words_tiles, "last_words_tiles", LAST_WORDS_TILES);
    DATA_BIND(last_words_map, "last_words_map", LAST_WORDS_COLUMNS * LAST_WORDS_ROWS);
    DATA_BIND(last_words_colours, "last_words_colours", COLOURS);
    DATA_BIND(last_words_parts, "last_words_parts", LAST_WORDS_PARTS);
}
