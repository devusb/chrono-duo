/* chance_places.c: what the world scripts run for the places of their objects: put them somewhere by chance, or ask
   whether they show. */
#include "data/world_figures_tables.h"
#include "video/picture.h"
#include "world/world_map.h"
#include "world/world_scripts.h"

enum { TILE_DOTS = 8 };

/* So far below the last line that nothing of the object shows yet. */
static int below_screen(void)
{
    enum { OUT_OF_SIGHT = 33 };

    return world_map.layers[1].y / TILE_DOTS * TILE_DOTS + picture_last_line() + OUT_OF_SIGHT;
}

static void put(WorldObject *object, int x, int y)
{
    world_put_object(object, world_wrap_x(x), world_wrap_y(y));
}

/*
 * @routine C2:754D WorldPlaceBelowScreen
 *
 * WHAT IT DOES: Puts the object just under the screen, somewhere in the middle half of it.
 */
void WorldPlaceBelowScreen(WorldObject *object, s32 given)
{
    enum { FROM = 64, WIDE = 128 };

    (void)given;
    put(object, world_map.layers[1].x / TILE_DOTS * TILE_DOTS + FROM + WorldChanceNumber() % WIDE, below_screen());
}

/*
 * @routine C2:7575 WorldPlaceBelowAtSpot
 *
 * WHAT IT DOES: Puts the object just under the screen, by chance within 256 dots of one fixed column of the world.
 */
void WorldPlaceBelowAtSpot(WorldObject *object, s32 given)
{
    enum { COLUMN = 47 };

    (void)given;
    put(object, COLUMN * TILE_DOTS + WorldChanceNumber(), below_screen());
}

/*
 * @routine C2:7598 WorldPickSpeed
 *
 * WHAT IT DOES: Gives the object one of 16 speeds by chance.
 */
void WorldPickSpeed(WorldObject *object, s32 given)
{
    enum { SPEEDS = 16 };
    const WorldSpeed *speed = &world_chance_speeds[WorldChanceNumber() % SPEEDS];

    (void)given;
    object->x_speed = speed->x;
    object->y_speed = speed->y;
}

/*
 * @routine C2:78A1 WorldIsOnScreen
 *
 * WHAT IT DOES: Tells a script whether the object is on the screen or not far from it: 16 dots, 32 below.
 */
void WorldIsOnScreen(WorldObject *object, s32 given)
{
    enum { NEAR = 16, NEAR_BELOW = 32 };
    int x = WorldOnScreenX(world_whole(object->x)), y = WorldOnScreenY(world_whole(object->y));

    (void)given;
    world_map.answer = x >= picture_first_column() - NEAR && x <= picture_last_column() + NEAR
        && y >= picture_first_line() - NEAR && y <= picture_last_line() + NEAR_BELOW;
}

/*
 * @routine C2:79C8 WorldSpeedUpDown
 *
 * WHAT IT DOES: Makes the object faster downwards, by an eighth of a dot a frame.
 */
void WorldSpeedUpDown(WorldObject *object, s32 given)
{
    (void)given;
    object->y_speed += WORLD_DOT / 8;
}

/*
 * @routine C2:79E0 WorldNudgeRight
 *
 * WHAT IT DOES: Moves the object 0 to 48 dots to the right by chance.
 */
void WorldNudgeRight(WorldObject *object, s32 given)
{
    enum { FARTHEST = 48, CHANCES = 256 };
    int dots = (WorldChanceNumber() * FARTHEST + CHANCES / 2) / CHANCES;

    (void)given;
    object->x += dots * WORLD_DOT;
}

/* A square as large as the console's screen, over which the burning needles fall. */
enum { SQUARE = 256 };

/* A number that shows nothing of the one it is made from. */
static u32 scattered(u32 number)
{
    number = (number + 1) * 0x9E3779B1u;
    number = (number ^ number >> 15) * 0x85EBCA77u;
    number = (number ^ number >> 13) * 0xC2B2AE3Du;
    return number ^ number >> 16;
}

/*
 * Beside the screen they fall as thickly: one more in each square there that a wide window shows. The script goes on by
 * starting the needle that it has just found a place for, and these are the same. Their places are not from the chance
 * numbers, so that all else goes on as it does in a narrow window.
 */
static void start_beside(WorldObject *object, int x, int y)
{
    const WorldStep *next = &world_steps[object->step + 1];
    int left = object->x, up = object->y;

    for (int turn = -1; turn <= 1 && next->command == STEP_START_SCRIPT && view.margin > 0; turn += 2) {
        u32 place = scattered(object->numbers[0] * 2u + (turn > 0));

        put(object, x + turn * SQUARE + (int)(place % SQUARE), y + (int)(place / SQUARE % SQUARE));
        WorldStartScript(next->to);
    }
    object->x = left;
    object->y = up;
}

/* Up to 255 dots from a corner, both ways. */
static void put_in_square(WorldObject *object, int x, int y)
{
    int across = WorldChanceNumber();
    int down = WorldChanceNumber();

    put(object, x + across, y + down);
    start_beside(object, x, y);
}

/*
 * @routine C2:7A0C WorldPlaceInFirstSquare
 *
 * WHAT IT DOES: Puts the object somewhere by chance in a square of the world 256 dots wide.
 */
void WorldPlaceInFirstSquare(WorldObject *object, s32 given)
{
    (void)given;
    put_in_square(object, 544, 56);
}

/*
 * @routine C2:7A31 WorldPlaceInSecondSquare
 *
 * WHAT IT DOES: Puts the object somewhere by chance in another square, which reaches over the world's top.
 */
void WorldPlaceInSecondSquare(WorldObject *object, s32 given)
{
    (void)given;
    put_in_square(object, 224, -72);
}
