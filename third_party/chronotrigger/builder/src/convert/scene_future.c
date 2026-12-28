/* scene_future.c: the planet of the future that was refused: its picture, the colours it goes through, lights and
 * words. */
#include "scene_program.h"

static const Piece letters_at = { 0x63, 0x66 }, lights = { 0x5D, 0x60 }, tiles = { 0xCF, 0xCF }, map = { 0xB1, 0x54 };
static const Piece colours = { 0x54, 0x57 }, goals[] = { { 0x57, 0x5A }, { 0x5A, 0x5D } }, letter_colours = { 0x60, 0x63 };
enum { LIGHT_PART = 0x6640, TEXT = 0x6644, TEXT_ENDS = 0x40 };

void build_scene_future(const Rom *rom, Pack *pack)
{
    Program program = program_open(rom);
    Bytes piece, dots, both = { 0 };
    Part light;
    int n;

    piece = program_piece(&program, letters_at);        /* of 4 colours */
    dots = scene_dots_of_four(piece.p, piece.n);
    pack_bytes(pack, "scene_letter_pictures", &dots, 64);
    piece = program_piece(&program, lights);
    dots = scene_dots(piece.p, piece.n / 32 * 32, 4);
    pack_bytes(pack, "future_light_tiles", &dots, 64);
    piece = program_piece(&program, tiles);
    dots = scene_dots(piece.p, piece.n, 8);
    pack_bytes(pack, "future_tiles", &dots, 64);
    dots = scene_map_cells(program_piece(&program, map));
    pack_bytes(pack, "future_map", &dots, 6);
    scene_pack_words(pack, "future_colours", program_piece(&program, colours));
    for (n = 0; n < COUNT(goals); n++) {
        piece = program_piece(&program, goals[n]);
        put_bytes(&both, piece.p, piece.n / 2 * 2);
    }
    scene_pack_words(pack, "future_goals", both);
    scene_pack_words(pack, "future_letter_colours", program_piece(&program, letter_colours));
    light = program_part(&program, LIGHT_PART, 0);
    scene_pack_parts(pack, "future_light", &light, 1);
    for (n = 0; program_u8(&program, TEXT + n) != TEXT_ENDS; n++) {
    }
    program_pack_u8(&program, pack, "future_text", TEXT, n + 1);
}
