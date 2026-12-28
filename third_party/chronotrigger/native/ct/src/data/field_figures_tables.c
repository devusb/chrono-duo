/* field_figures_tables.c: the figures' data, bound to its sections. */
#include "data/field_figures_tables.h"

BlockSet figure_tiles;
BlockSet figure_poses;
const FigureAnimations *figure_animations;
const u8 *figure_animation_poses;
const u8 *figure_animation_times;
const u16 (*figure_colours)[FIGURE_COLOURS];
const FigureLook *character_looks;
const FigureLook *person_looks;
const FigureLook *enemy_looks;
const EnemyBody *enemy_bodies;

void data_bind_field_figures(void)
{
    figure_tiles = data_blocks("figure_tiles", FIGURES);
    figure_poses = data_blocks("figure_poses", 0);
    DATA_BIND(figure_animations, "figure_animations", FIGURE_ANIMATIONS);
    DATA_BIND(figure_animation_poses, "figure_animation_poses", 0);
    DATA_BIND(figure_animation_times, "figure_animation_times", 0);
    DATA_BIND(figure_colours, "figure_colours", FIGURE_COLOUR_ROWS);
    DATA_BIND(character_looks, "character_looks", CHARACTER_LOOKS);
    DATA_BIND(person_looks, "person_looks", PERSON_LOOKS);
    DATA_BIND(enemy_looks, "enemy_looks", ENEMY_LOOKS);
    DATA_BIND(enemy_bodies, "enemy_bodies", ENEMY_LOOKS);
}
