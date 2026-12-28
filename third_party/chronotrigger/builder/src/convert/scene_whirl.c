/* scene_whirl.c: how the figures of the whirl move: which of a character's own animations it has there, and which way it
 * looks in each quarter of the circle. */
#include "scene_program.h"

enum { MOTIONS = 0x7642, LOOKS = 0x771D, CHARACTERS = 7, QUARTERS = 4 };

void build_scene_whirl(const Rom *rom, Pack *pack)
{
    Program program = program_open(rom);

    program_pack_u8(&program, pack, "whirl_motions", MOTIONS, CHARACTERS);
    program_pack_u8(&program, pack, "whirl_looks", LOOKS, QUARTERS);
}
