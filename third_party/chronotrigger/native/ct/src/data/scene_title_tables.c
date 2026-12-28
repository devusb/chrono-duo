/* scene_title_tables.c: the title's pictures and sprites, bound to their sections. */
#include "data/scene_title_tables.h"

const Tile *title_sprite_tiles;
u32 title_sprite_tile_count;
const Tile *title_picture_tiles;
const Cell *title_pendulum, *title_word;
const u16 *title_colours;
const ScenePart *title_parts;
const u16 *title_parts_starts;
const u16 *title_group_speeds;

void data_bind_scene_title(void)
{
    title_sprite_tiles = data_section("title_sprite_tiles", sizeof(Tile), 0, &title_sprite_tile_count);
    DATA_BIND(title_picture_tiles, "title_picture_tiles", TITLE_PICTURE_TILES);
    DATA_BIND(title_pendulum, "title_pendulum", TITLE_PENDULUM_CELLS * TITLE_PENDULUM_CELLS);
    DATA_BIND(title_word, "title_word", TITLE_WORD_COLUMNS * TITLE_WORD_ROWS);
    DATA_BIND(title_colours, "title_colours", TITLE_COLOURS);
    title_parts = data_section("title_parts", sizeof(ScenePart), 0, NULL);
    DATA_BIND(title_parts_starts, "title_parts_starts", TITLE_PART_LISTS + 1);
    DATA_BIND(title_group_speeds, "title_group_speeds", TITLE_GROUPS);
}
