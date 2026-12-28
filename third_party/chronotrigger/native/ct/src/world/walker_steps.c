/* walker_steps.c: what everybody who walks or flies on a world map needs: the trail that the followers walk in, the
   pictures for walking and standing, the small tiles round a place, and the next tile in a direction. */
#include "data/world_figures_tables.h"
#include "world/world_map.h"
#include "world/world_people.h"

enum { TILE_DOTS = 8 };

/* ---- the trail ---- */

/*
 * @routine C2:391C WorldTrailFill
 *
 * WHAT IT DOES: Fills the trail that the followers walk in with the party's place, so that all start out together.
 */
void WorldTrailFill(void)
{
    for (unsigned n = 0; n < TRAIL_PLACES; n++) {
        world_map.trail[n] = game.travel.walkers[0];
    }
    world_map.trail_at = 0;
}

/*
 * @routine C2:3934 WorldTrailAdd
 *
 * WHAT IT DOES: The leader's place goes into the trail; the oldest one is forgotten.
 */
void WorldTrailAdd(const WorldObject *leader)
{
    world_map.trail[world_map.trail_at] = world_spot_of(leader);
    world_map.trail_at = (world_map.trail_at + 1) % TRAIL_PLACES;
}

/* A place on it, so many back from where the next one goes: 1 is the newest, TRAIL_PLACES the oldest. */
Spot WorldTrailPlace(unsigned back)
{
    return world_map.trail[(world_map.trail_at + TRAIL_PLACES - back) % TRAIL_PLACES];
}

/* ---- looks and pictures ---- */

u8 WorldWalkerDepth(void)
{
    enum { WORLD_WALKED_ABOVE = 0x1F5 };

    return world_is(WORLD_WALKED_ABOVE) ? DEPTH_IN_AIR : DEPTH_ON_GROUND;
}

void WorldWalkerLook(WorldObject *object, u8 depth, u8 palette, u16 tile)
{
    object->on_map = true;
    object->in_front = false;
    object->unsorted = false;
    object->stopped = false;
    object->large = false;
    object->depth = depth;
    object->palette = palette;
    object->tile = tile;
}

/* The pictures of the seventh character have the same order, twelve further on. */
static u8 of_character(u8 picture, u8 character)
{
    enum { FURTHER_ON = 12 };

    return character == MAGUS ? (u8)(picture + FURTHER_ON) : picture;
}

/*
 * @routine C2:3953 WorldWalkerShowWalking
 *
 * WHAT IT DOES: Gives the object the picture of a character who walks the way it looks.
 *
 * HOW: There are two for each way, one that begins with the left foot and one with the right. The pictures themselves
 * count the steps.
 */
void WorldWalkerShowWalking(WorldObject *object, u8 character)
{
    unsigned foot = object->numbers[NUMBER_STEPS] & 1;

    object->walk.moves = true;
    WorldSetPicture(object, of_character(world_walking_pictures[object->walk.way][foot], character));
}

/*
 * @routine C2:3987 WorldWalkerShowStanding
 *
 * WHAT IT DOES: Gives the object the picture of a character who stands, the way it looks.
 */
void WorldWalkerShowStanding(WorldObject *object, u8 character)
{
    object->walk.moves = false;
    WorldSetPicture(object, of_character(world_standing_pictures[object->walk.way], character));
}

/* Whoever goes on the same way goes on in the same picture. */
void WorldWalkerTurn(WorldObject *object, u8 way, u8 character)
{
    if (object->walk.moves && object->walk.way == way) {
        return;
    }
    object->walk.way = way;
    WorldWalkerShowWalking(object, character);
}

/* A member stands. After four seconds a picture of waiting comes, which stays. */
void WorldWalkerIdles(WorldObject *object, unsigned member, u8 waiting_picture)
{
    enum { LONG_WAIT = 240 };
    u8 *frames = &world_map.frames_idle[member];

    if (*frames == LONG_WAIT) {
        return;
    }
    WorldWalkerShowStanding(object, game.march[member]);
    if (++*frames == LONG_WAIT) {
        WorldSetPicture(object, waiting_picture);
    }
}

/* ---- the ground ---- */

/*
 * @routine C2:39AE WorldTileIsMarked
 *
 * WHAT IT DOES: Says whether there is an exit, or something that starts, on the ground of a place.
 */
bool WorldGroundIsMarked(WorldGround ground)
{
    return (ground.above_left & ground.above_right & GROUND_MARKED) != 0;
}

/*
 * @routine C2:39C3 WorldTileBlocksWalking
 *
 * WHAT IT DOES: Says whether nobody can stand on the ground of a place. Whoever does has the feet on the upper two of
 * the four tiles.
 */
bool WorldGroundBlocksWalking(WorldGround ground)
{
    return ((ground.above_left | ground.above_right) & GROUND_NO_WALKING) != 0;
}

/*
 * @routine C2:39D5 WorldTilesAtPlace
 *
 * WHAT IT DOES: Looks up what the four small tiles round a place are like: may one walk, land or enter there?
 *
 * HOW: They are those of the column before the place and of its own, in the row above and in its own.
 */
WorldGround WorldGroundRound(int x, int y)
{
    int column = world_wrap_x(x) / TILE_DOTS, row = world_wrap_y(y) / TILE_DOTS;

    return (WorldGround){
        .above_left = WorldReadGround(column - 1, row - 1), .above_right = WorldReadGround(column, row - 1),
        .left = WorldReadGround(column - 1, row), .right = WorldReadGround(column, row)
    };
}

/*
 * @routine C2:4A58 WorldTilesBelowPlace
 *
 * WHAT IT DOES: The same for the two tiles under those: a craft needs more room to land than a walker to walk.
 */
WorldGround WorldGroundBelow(int x, int y)
{
    int column = world_wrap_x(x) / TILE_DOTS, row = world_wrap_y(y) / TILE_DOTS + 1;

    return (WorldGround){
        .above_left = WorldReadGround(column - 1, row), .above_right = WorldReadGround(column, row)
    };
}

/* ---- going ---- */

void WorldWalkerSpeed(WorldObject *object, u8 way)
{
    world_walker_stops(object);
    switch ((WorldWay)way) {
    case WAY_UP:
        object->y_speed = -WORLD_DOT;
        break;
    case WAY_DOWN:
        object->y_speed = WORLD_DOT;
        break;
    case WAY_LEFT:
        object->x_speed = -WORLD_DOT;
        break;
    case WAY_RIGHT:
        object->x_speed = WORLD_DOT;
        break;
    }
}

/* From one tile to the next by a speed's sign; no speed, no change. */
static int step_of(s32 speed)
{
    return speed == 0 ? 0 : speed < 0 ? -TILE_DOTS : TILE_DOTS;
}

/*
 * @routine C2:3A56 WorldTargetNextTile
 * @routine C2:3A8F WorldTargetWrap
 *
 * WHAT IT DOES: The next tile on the object's way becomes its target, round the world.
 */
void WorldTargetNextTile(WorldObject *object)
{
    object->walk.target_x = (s16)world_wrap_x(world_whole(object->x) + step_of(object->x_speed));
    object->walk.target_y = (s16)world_wrap_y(world_whole(object->y) + step_of(object->y_speed));
}

bool WorldAtTarget(const WorldObject *object)
{
    return world_whole(object->x) == object->walk.target_x && world_whole(object->y) == object->walk.target_y;
}

/* What goes along with the picture, such as clouds, is told by how much it moved. */
void WorldPictureGoesAlong(const WorldObject *object)
{
    int across = world_whole(object->x_speed), down = world_whole(object->y_speed);

    WorldScrollBoth(across, down);
    world_map.moved_x = (s16)across;
    world_map.moved_y = (s16)down;
}

/*
 * @routine C2:3ACB WorldPartyTileFromPlace
 *
 * WHAT IT DOES: Notes the tile that the party stands on.
 */
void WorldPartyTileFromPlace(void)
{
    game.arrival.x = (u8)(game.travel.walkers[0].x / TILE_DOTS);
    game.arrival.y = (u8)(game.travel.walkers[0].y / TILE_DOTS);
}
