/* btlgfx_figures_tables.c: numbers that the figures of a battle go by, bound to their sections. */
#include "data/btlgfx_figures_tables.h"

const StateLook *state_looks;
const MarkSprite (*state_marks)[4];
const u8 *state_mark_frames;
const u16 (*glow_colours)[GLOW_STEPS];
const u16 *state_figure_colours;
const u16 *pointer_colours;
const u16 (*mark_colours)[3];
const u16 (*number_colours)[4];
const u16 *panel_colours;
const HopStep (*hop_ways)[HOP_STEPS];
const s8 (*number_bounces)[BOUNCE_STEPS];
const u8 (*fallen_pictures)[4];
const PathTurn *path_turns;
const PathLook *path_looks;
const u8 *strikes_from_near;
const EnemyMove *enemy_moves;
const SpeedStep *speed_steps;
const u8 (*walk_pauses)[4];
const u8 (*shake_frames)[8];
const u8 (*shake_layers)[4];
const DissolveFade *dissolve_fade;
const u8 *dissolve_steps;
const FlashTime (*flash_times)[2];
const u8 (*flash_steps)[2];
const SpecialEnemyWish *special_enemies;
const u8 *enemy_names_hidden;

void data_bind_btlgfx_figures(void)
{
    DATA_BIND(state_looks, "state_looks", STATE_LOOK_ROWS);
    DATA_BIND(state_marks, "state_marks", STATE_MARKS);
    DATA_BIND(state_mark_frames, "state_mark_frames", 7);
    DATA_BIND(glow_colours, "glow_colours", GLOWS);
    DATA_BIND(state_figure_colours, "state_figure_colours", 2);
    DATA_BIND(pointer_colours, "pointer_colours", GLOW_STEPS);
    DATA_BIND(mark_colours, "mark_colours", 2);
    DATA_BIND(number_colours, "number_colours", 2);
    DATA_BIND(panel_colours, "panel_colours", 3);
    DATA_BIND(hop_ways, "hop_ways", HOPS);
    DATA_BIND(number_bounces, "number_bounces", 2);
    DATA_BIND(fallen_pictures, "fallen_pictures", 7);
    DATA_BIND(path_turns, "path_turns", HOPS);
    DATA_BIND(path_looks, "path_looks", 4);
    DATA_BIND(strikes_from_near, "strikes_from_near", 7);
    DATA_BIND(enemy_moves, "enemy_moves", 26);
    DATA_BIND(speed_steps, "speed_steps", 8);
    DATA_BIND(walk_pauses, "walk_pauses", 4);
    DATA_BIND(shake_frames, "shake_frames", 2);
    DATA_BIND(shake_layers, "shake_layers", 2);
    DATA_BIND(dissolve_fade, "dissolve_fade", 1);
    DATA_BIND(dissolve_steps, "dissolve_steps", 8);
    DATA_BIND(flash_times, "flash_times", 8);
    DATA_BIND(flash_steps, "flash_steps", 8);
    DATA_BIND(special_enemies, "special_enemies", SPECIAL_ENEMIES);
    DATA_BIND(enemy_names_hidden, "enemy_names_hidden", 251);
}
