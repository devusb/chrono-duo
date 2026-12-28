/* field_screen.c: what the field draws over a place (src/data/field_screen_tables.h): the dialogue window's frames and
 * colours, the hand at its answers, two small sprites, the letters of the credits over a map with their text, and the flight
 * through the tunnel (field_screen.py). */
#include "take.h"

enum { DESIGNS = 8, FRAME_BYTES = 640 };
enum { CREDITS_SENT = 1024 };

/* Texts end with 0x80, and the last of them with 0xFF. A slash ends a line. */
static void credits(const Rom *rom, Pack *pack)
{
    Blocks texts = { 0 };
    u32 place = 0xFDA000, end;

    for (;; place = end + 1) {
        for (end = place; !(rom_u8(rom, end) & 0x80); end++) {
        }
        block_add(&texts, rom_bytes(rom, place, end - place), end - place);
        if (rom_u8(rom, end) == 0xFF) {
            break;
        }
    }
    pack_blocks(pack, "credits_texts", &texts);
}

void build_field_screen(const Rom *rom, Pack *pack)
{
    static const char *const same[] = {
        "window_frame_tiles", "window_design_colours", "window_pointer_tiles", "small_sprite_tiles", "credits_tiles",
        "tunnel_window_sizes", "tunnel_flicker_levels", "tunnel_ground_reds", "tunnel_ground_blues", "tunnel_star_blues",
        "tunnel_tint_shades",
    };
    Bytes frames = { 0 }, letters = rom_unpack(rom, 0xFD0000, NULL), credits_tiles = { 0 };
    int i;

    share_all(same, COUNT(same));
    for (i = 0; i < DESIGNS; i++) {
        u32 place = 0xFF0000 | (u32)rom_u16(rom, 0xC06EA0 + 2 * (u32)i);

        put_tiles(&frames, rom_bytes(rom, place, FRAME_BYTES), FRAME_BYTES, 4);
    }
    pack_bytes(pack, "window_frame_tiles", &frames, FRAME_BYTES * 2);
    take(rom, pack, "window_design_colours", 0xFFB212, DESIGNS, 16);
    take_tiles(rom, pack, "window_pointer_tiles", 0xFF9260, 4, 2, 1);
    take_tiles(rom, pack, "small_sprite_tiles", 0xFF9CF0, 8, 4, 1);
    put_tiles(&credits_tiles, letters.p, MIN(letters.n, CREDITS_SENT), 2);
    pack_bytes(pack, "credits_tiles", &credits_tiles, 64);
    credits(rom, pack);

    take(rom, pack, "tunnel_window_sizes", 0xFDDD96, 31, 1);
    take(rom, pack, "tunnel_flicker_levels", 0xFDDDF5, 32, 1);
    take(rom, pack, "tunnel_ground_reds", 0xFDF001, 64, 2);
    take(rom, pack, "tunnel_ground_blues", 0xFDF081, 64, 2);
    take(rom, pack, "tunnel_star_blues", 0xFDF101, 16, 2);
    take(rom, pack, "tunnel_tint_shades", 0xFDF181, 32, 2);
}
