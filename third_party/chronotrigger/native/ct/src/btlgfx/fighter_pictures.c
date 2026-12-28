/* fighter_pictures.c: a figure's picture: the tiles and the sprites of one pose. */
#include "btlgfx/btlgfx_figures.h"

/* One tile of a pose into the figure's room; number 0 is an empty one. */
static void put_tile(u32 place, Bytes art, u16 wanted)
{
    enum { DOTS = 8 };
    const Tile *tiles = (const Tile *)(const void *)art.at;
    unsigned number = wanted & POSE_TILE;
    Tile *to = tile_at(&battle_sprite_tiles, place);

    if (number == 0 || number >= art.size / sizeof(Tile)) {
        *to = (Tile){ 0 };
        return;
    }
    *to = tiles[number];
    for (unsigned row = 0; row < DOTS && (wanted & POSE_TILE_FLIPPED) != 0; row++) {
        for (unsigned column = 0; column < DOTS; column++) {
            to->dots[row][column] = tiles[number].dots[row][DOTS - 1 - column];
        }
    }
}

/*
 * @routine C1:1C4A BattleGfxBuildPicture, C1:1C55 BattleGfxBuildPictureNow
 * WHAT IT DOES: Gives a figure the picture of one pose, unless it has that already.
 * HOW: A pose is a list of large sprites, 4 to 24 by the figure's size, each with a place beside the figure's and four
 *   tiles, some of them mirrored. The tiles go into a room of the figure's own, which holds the largest pose there is:
 *   the one that is not being shown, as the list of sprites still has the picture before.
 *   The largest enemies keep the picture that they start with for the whole battle, whatever is asked for. That is kept
 *   from the original: their fights were made and seen so.
 */
void BattleGfxBuildPicture(unsigned figure, u8 picture)
{
    BattleFigure *own = &figures[figure];
    unsigned count = look_sprites(own->look.size);
    const PoseSprite *pose;
    Bytes art = block(&figure_tiles, own->look.figure);

    if (own->look.size == LOOK_HUGE) {
        picture = own->first_picture;
    }
    if (own->picture == picture || picture >= block(&figure_poses, own->look.poses).size / (count * sizeof *pose)) {
        return;
    }
    pose = figure_pose(&own->look, picture);
    own->picture = picture;
    own->room = own->room_listed == 0 ? 1 : 0;
    own->sprite_count = (u8)count;
    for (unsigned n = 0; n < count; n++) {
        u16 tile = figure_tile(figure, own->room, n);

        put_tile(tile, art, pose[n].tiles[0]);
        put_tile(tile + 1u, art, pose[n].tiles[1]);
        put_tile(tile + 16u, art, pose[n].tiles[2]);
        put_tile(tile + 17u, art, pose[n].tiles[3]);
        own->sprites[n] = (Sprite){ .x = pose[n].dx, .y = pose[n].dy, .tile = tile, .large = true, .shown = true };
    }
    tiles_changed(&battle_sprite_tiles, figure_tile(figure, own->room, 0), FIGURE_ROOM);
}
