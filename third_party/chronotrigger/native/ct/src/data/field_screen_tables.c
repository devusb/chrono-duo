/* field_screen_tables.c: what is drawn over a place, bound to its sections. */
#include "data/field_screen_tables.h"

const Tile (*window_frame_tiles)[FRAME_TILES];
const u16 (*window_design_colours)[DESIGN_COLOURS];
const Tile *window_pointer_tiles;
const Tile *small_sprite_tiles;
const Tile *credits_tiles;
BlockSet credits_texts;
const u8 *tunnel_window_sizes;
const u8 *tunnel_flicker_levels;
const u16 *tunnel_ground_reds;
const u16 *tunnel_ground_blues;
const u16 *tunnel_star_blues;
const u16 *tunnel_tint_shades;

void data_bind_field_screen(void)
{
    DATA_BIND(window_frame_tiles, "window_frame_tiles", WINDOW_DESIGNS);
    DATA_BIND(window_design_colours, "window_design_colours", WINDOW_DESIGNS);
    DATA_BIND(window_pointer_tiles, "window_pointer_tiles", POINTER_TILES);
    DATA_BIND(small_sprite_tiles, "small_sprite_tiles", SMALL_SPRITE_TILES);
    DATA_BIND(credits_tiles, "credits_tiles", CREDITS_TILES);
    credits_texts = data_blocks("credits_texts", 0);
    DATA_BIND(tunnel_window_sizes, "tunnel_window_sizes", TUNNEL_WINDOW_STEPS);
    DATA_BIND(tunnel_flicker_levels, "tunnel_flicker_levels", TUNNEL_FLICKERS);
    DATA_BIND(tunnel_ground_reds, "tunnel_ground_reds", TUNNEL_GROUND_COLOURS);
    DATA_BIND(tunnel_ground_blues, "tunnel_ground_blues", TUNNEL_GROUND_COLOURS);
    DATA_BIND(tunnel_star_blues, "tunnel_star_blues", TUNNEL_STAR_BLUES);
    DATA_BIND(tunnel_tint_shades, "tunnel_tint_shades", TUNNEL_TINTS);
}
