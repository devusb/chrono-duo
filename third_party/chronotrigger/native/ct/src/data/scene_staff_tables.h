/* scene_staff_tables.h: the staff roll, the short pages of names, the stars behind them and the last words. */
#ifndef CT_SCENE_STAFF_TABLES_H
#define CT_SCENE_STAFF_TABLES_H

#include "data/scene_core_tables.h"
#include "video/picture.h"

enum {
    ROLL_LETTERS = 32,                  /* tiles; the first is empty */
    ROLL_COLUMNS = 32,
    PAGE_LETTERS = 48,                  /* tiles: the small letters of the pages' duties, from the 16th on */
    STAFF_PAGES = 5,
    STAR_TILES = 16,
    LAST_WORDS_TILES = 80,
    LAST_WORDS_FIRST_TILE = 0x100,      /* in the lists of what is drawn with them, the falling star's too */
    LAST_WORDS_COLUMNS = 32, LAST_WORDS_ROWS = 8,
    LAST_WORDS_PARTS = 16
};

/* A letter of a page: a map's cell, or a sprite's place. */
typedef struct PageLetter { u8 x, y, tile, rest; } PageLetter;

/* A roll's text: ROLL_COLUMNS tiles for each line. */
typedef struct RollText { const u8 (*lines)[ROLL_COLUMNS]; u32 count; } RollText;

extern const Tile *roll_letters, *page_letters;
extern RollText roll_short, roll_long;  /* over the stars; and the longer one of the ending flight */
extern const PageLetter *page_names, *page_duties;
extern const u16 *page_names_starts, *page_duties_starts;
extern const Tile *star_tiles;
extern const u16 *star_colours;
extern const Tile *last_words_tiles;
extern const Cell *last_words_map;
extern const u16 *last_words_colours;
extern const ScenePart *last_words_parts;

#endif
