/* tile_graphics_load.c: the pictures a place is made of, from the data into the sets of field_video.h: the ground's
   tiles, layer 3's, the frame of the dialogue window, and a few small sprites. */
#include "data/field_places_tables.h"
#include "data/field_screen_tables.h"
#include "field/field_map.h"

/* A sheet of tiles into a set, no more than there is room for. */
static void write_sheet(TileSet *set, u32 first, Bytes sheet, u32 room)
{
    u32 count = (u32)(sheet.size / sizeof(Tile));

    tiles_write(set, first, (const Tile *)(const void *)sheet.at, count < room ? count : room);
}

/*
 * @routine C0:0960 FieldLoadTileGraphics, C0:6D2F MapLoadTiles
 * WHAT IT DOES: Loads the tiles that the first two layers are drawn with: up to six sheets, one after the other. A
 *   place without a set keeps those that are there.
 */
void FieldLoadTileGraphics(void)
{
    enum { SHEETS = 6, FIRST = 0x100, SHEET_TILES = 0x80, LAST_SHEET_TILES = 0x7C };
    unsigned set = place_record->tile_set;

    if (set == PLACE_HAS_NONE) {
        return;
    }
    for (unsigned n = 0; n < SHEETS; n++) {
        u8 sheet = ground_sheet_sets[set][n];

        if (sheet != PLACE_HAS_NONE) {
            write_sheet(&field_ground_tiles, FIRST + n * SHEET_TILES, block(&ground_sheets, sheet),
                        n == SHEETS - 1 ? LAST_SHEET_TILES : SHEET_TILES);
        }
    }
}

/*
 * @routine C0:6DCF MapLoadLayer3Tiles
 * WHAT IT DOES: Loads layer 3's tiles. A place that has none gives the layer up.
 */
void MapLoadLayer3Tiles(void)
{
    u8 sheet = place_record->over_set;

    if (sheet == PLACE_HAS_NONE) {
        field_map.layer_3_given_up = true;
        return;
    }
    write_sheet(&field_over_tiles, 0, block(&over_sheets, sheet), OVER_SET_TILES);
}

/*
 * @routine C0:6E27 MapLoadOtherLayer3Tiles
 * WHAT IT DOES: Puts the letters of the credits in place of layer 3's first tiles.
 */
void MapLoadOtherLayer3Tiles(void)
{
    tiles_write(&field_over_tiles, 0, credits_tiles, CREDITS_TILES);
}

/*
 * @routine C0:6E5C WindowLoadFrameTiles
 * WHAT IT DOES: Loads the tiles of the dialogue window's frame, in the design the player has chosen.
 */
void WindowLoadFrameTiles(void)
{
    enum { FRAME = 16, MORE = 4 };
    const Tile *design = window_frame_tiles[game.settings.window_design & 7];

    tiles_write(&field_ground_tiles, FIELD_FRAME_TILES, design, FRAME);
    tiles_write(&field_ground_tiles, FIELD_FRAME_TILES_MORE, design + FRAME, MORE);
}

/*
 * @routine C0:6F0C FieldLoadSmallSprites
 * WHAT IT DOES: Loads the tiles of the two small sprites that the field always needs, 16 dots high and wide each, the
 *   upper half of one 16 tiles in front of its lower half.
 */
void FieldLoadSmallSprites(void)
{
    static const u16 places[] = { 0x00, 0x10, 0x03, 0x13 };

    for (unsigned half = 0; half < 4; half++) {
        tiles_write(&field_sprite_tiles, places[half], small_sprite_tiles + half * 2, 2);
    }
}

/*
 * @routine C0:6F5E WindowLoadPointerTiles
 * WHAT IT DOES: Loads the four tiles of the hand that points at an answer.
 */
void WindowLoadPointerTiles(void)
{
    tiles_write(&field_over_tiles, FIELD_OVER_POINTER, window_pointer_tiles, 4);
}

/*
 * @routine C0:20B2 FieldClearLetters, C0:6EB0 WindowSendTiles, C0:6EF1 WindowSendOtherTiles
 * WHAT IT DOES: Empties the tiles that the letters of the dialogue window are written into, all four lines of them.
 */
void WindowClearLetters(void)
{
    enum { LETTER_TILES = 4 * 64 };

    tiles_clear(&field_over_tiles, FIELD_OVER_LETTERS, LETTER_TILES);
}
