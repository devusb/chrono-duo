/* field_screen_tables.h: what the field draws over a place: the dialogue window, the credits' letters, the flight through the
   tunnel. */
#ifndef CT_FIELD_SCREEN_TABLES_H
#define CT_FIELD_SCREEN_TABLES_H

#include "data/data.h"
#include "video/picture.h"

enum { WINDOW_DESIGNS = 8, FRAME_TILES = 20, DESIGN_COLOURS = 8, POINTER_TILES = 4, SMALL_SPRITE_TILES = 8, CREDITS_TILES = 64 };

extern const Tile (*window_frame_tiles)[FRAME_TILES];   /* by design: 16 for FIELD_FRAME_TILES, 4 for FIELD_FRAME_TILES_MORE */
extern const u16 (*window_design_colours)[DESIGN_COLOURS];      /* 1 to 8 of palette 0 */
extern const Tile *window_pointer_tiles;                /* POINTER_TILES */
extern const Tile *small_sprite_tiles;                  /* two of each: upper and lower half of the first, then of the second */
extern const Tile *credits_tiles;                       /* CREDITS_TILES: blank, A to Z from 1 on, the full stop at 0x1B */
extern BlockSet credits_texts;                          /* in ASCII; a slash ends a line */

/* The flight through the tunnel (tunnel_scene.c). */
enum { TUNNEL_WINDOW_STEPS = 31, TUNNEL_FLICKERS = 32, TUNNEL_GROUND_COLOURS = 64,
       TUNNEL_STAR_BLUES = 16, TUNNEL_TINTS = 32 };
extern const u8 *tunnel_window_sizes;                   /* the round window's radius in each frame while it grows */
extern const u8 *tunnel_flicker_levels;                 /* the brightness that the flickering flight goes round */
extern const u16 *tunnel_ground_reds, *tunnel_ground_blues;     /* added up, the ground's colours */
extern const u16 *tunnel_star_blues, *tunnel_tint_shades;

void data_bind_field_screen(void);

#endif
