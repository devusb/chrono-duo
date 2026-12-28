/*
 * field_figures_tables.h: what everybody on a map, and in a battle there, looks like: tiles, poses made of them, animations,
 * colours, and who has which. The party's seven, 256 persons and things, and 256 enemies.
 *
 * A figure's looks name a set of tiles and a set of poses. A pose is 4, 8, 12 or 24 sprites of 16 by 16 dots, each of four
 * tiles of the figure's set. An animation is four rows of poses, one for each facing, and how long each of them stands.
 */
#ifndef CT_FIELD_FIGURES_TABLES_H
#define CT_FIELD_FIGURES_TABLES_H

#include "data/data.h"
#include "video/picture.h"

/* How many sprites its poses have: look_sprites. */
typedef enum LookSize { LOOK_SMALL, LOOK_MIDDLE, LOOK_LARGE, LOOK_HUGE, LOOK_SIZES } LookSize;
static inline unsigned look_sprites(unsigned size)
{
    return size == LOOK_HUGE ? 24 : 4 * (size + 1);
}
enum { LOOK_SPRITES_MOST = 24 };

typedef struct FigureLook {
    u8 figure;                          /* whose tiles: figure_tiles */
    u8 colours;                         /* a row of figure_colours */
    u16 poses;                          /* figure_poses */
    u8 animation;                       /* the first of its animations: figure_animations */
    u8 size;                            /* LookSize */
    u8 marks;                           /* of an enemy, for the battle: ENEMY_LOOK_ */
} FigureLook;
_Static_assert(sizeof(FigureLook) == 8, "as the converter writes it");

/* A sprite of a pose: where its upper left corner is from the spot the figure stands on, and its tiles: upper left, upper
   right, lower left, lower right. */
enum { POSE_TILE = 0x7FF, POSE_TILE_FLIPPED = 0x4000 };         /* flipped across */
typedef struct PoseSprite { s8 dx, dy; u16 tiles[4]; } PoseSprite;
_Static_assert(sizeof(PoseSprite) == 10, "as the converter writes it");

/* All the animations of a figure: poses[pose_first + facing * steps + animation * 4 + step], in the order up, down, left,
   right, 0xFF where it ends before its fourth; and frames each of them stands, times[time_first + animation * 4 + step]. */
typedef struct FigureAnimations {
    u16 pose_first;                     /* in figure_animation_poses */
    u16 steps;                          /* of all its animations, for one facing */
    u16 time_first;                     /* in figure_animation_times */
} FigureAnimations;
enum { ANIMATION_STEPS = 4, ANIMATION_POSE_END = 0xFF };

/* For the battle: the middle of an enemy's body from the spot it stands on, the box it takes up, and its own walk. */
typedef struct EnemyBody { s8 x, y; u8 half_width, box_height, speed, delay; } EnemyBody;

enum { CHARACTER_LOOKS = 7, PERSON_LOOKS = 256, ENEMY_LOOKS = 256, FIGURES = 248, FIGURE_ANIMATIONS = 192,
       FIGURE_COLOUR_ROWS = 253, FIGURE_COLOURS = 12 };

extern BlockSet figure_tiles;           /* Tiles */
extern BlockSet figure_poses;           /* PoseSprites, look_sprites(size) to a pose. The first 231 by the cartridge's numbers;
                                           those behind are of a set that is used in two sizes */
extern const FigureAnimations *figure_animations;
extern const u8 *figure_animation_poses, *figure_animation_times;
extern const u16 (*figure_colours)[FIGURE_COLOURS];     /* colours 1 to 12 of a palette */
extern const FigureLook *character_looks, *person_looks, *enemy_looks;
extern const EnemyBody *enemy_bodies;

static inline const PoseSprite *figure_pose(const FigureLook *look, unsigned pose)
{
    return (const PoseSprite *)(const void *)block(&figure_poses, look->poses).at + pose * look_sprites(look->size);
}

void data_bind_field_figures(void);

#endif
