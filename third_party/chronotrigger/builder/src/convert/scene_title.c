/* scene_title.c: the title: its pendulum, the word that slides in over the waves, and what is made of sprites. */
#include "scene_program.h"

/* packed pieces, by their places in the table */
static const Piece sprites = { 0x48, 0x48 }, picture = { 0x45, 0x45 }, pendulum = { 0x4B, 0x4B }, word = { 0x4E, 0x4E },
    colours = { 0x51, 0x51 };

/* enum TitleParts of data/scene_title_tables.h: the upper half, the lower one, the line, the foot, the rest of it */
static const int lists_at[] = { 0x603F, 0x60BC, 0x61B4, 0x6186, 0x61A7 };
enum { LISTS = COUNT(lists_at), LATE_LINE = 0x61D9, GROUPS = 0x5D5D, GROUP_SPEEDS = 0x5D67, GROUP_COUNT = 5 };

void build_scene_title(const Rom *rom, Pack *pack)
{
    Program program = program_open(rom);
    Parts lists[LISTS + 1 + GROUP_COUNT] = { 0 };
    Bytes piece, dots;
    int n;

    piece = program_piece(&program, sprites);
    dots = scene_dots(piece.p, piece.n, 4);
    pack_bytes(pack, "title_sprite_tiles", &dots, 64);
    piece = program_piece(&program, picture);
    dots = scene_dots(piece.p, piece.n, 4);
    pack_bytes(pack, "title_picture_tiles", &dots, 64);
    dots = scene_map_cells(program_piece(&program, pendulum));
    pack_bytes(pack, "title_pendulum", &dots, 6);
    dots = scene_map_cells(program_piece(&program, word));
    pack_bytes(pack, "title_word", &dots, 6);
    scene_pack_words(pack, "title_colours", program_piece(&program, colours));
    for (n = 0; n < LISTS; n++) {
        lists[n] = program_parts(&program, lists_at[n], PART_SIGNED);
    }
    if (!rom->jp) {                             /* a line about the licence, which only the American version has */
        lists[LISTS] = program_parts(&program, LATE_LINE, PART_LARGE);
    }
    for (n = 0; n < GROUP_COUNT; n++) {
        lists[LISTS + 1 + n] = program_parts(&program, program_own(&program, program_u16(&program, GROUPS + 2 * n)), PART_SIGNED);
    }
    scene_pack_part_lists(pack, "title_parts", lists, COUNT(lists));
    program_pack_u16(&program, pack, "title_group_speeds", GROUP_SPEEDS, GROUP_COUNT);
}
