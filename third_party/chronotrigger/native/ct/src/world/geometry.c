/* geometry.c: sums for the world map: sines, the direction from one place to another, chance numbers, and whether two
   things touch. */
#include <stdlib.h>

#include "data/world_figures_tables.h"
#include "world/world_map.h"
#include "world/world_objects.h"

/*
 * @routine C2:225E WorldSineFine
 *
 * WHAT IT DOES: The sine of an angle, with 1024 steps to a full turn.
 */
s16 WorldSineFine(int angle)
{
    int step = angle & (FINE_TURN - 1);
    s16 sine = world_fine_sines[step];

    return step < FINE_TURN / 2 ? sine : (s16)-sine;
}

/*
 * @routine C2:225A WorldCosineFine
 *
 * WHAT IT DOES: The cosine of an angle, with 1024 steps to a full turn.
 */
s16 WorldCosineFine(int angle)
{
    return WorldSineFine(angle + FINE_TURN / 4);
}

enum { QUARTER_TURN = 0x40, HALF_TURN = 0x80, THREE_QUARTERS = 0xC0, FULL_TURN = 0x100 };

/*
 * @routine C2:2277 WorldSine
 *
 * WHAT IT DOES: The sine of an angle, with 256 steps to a full turn.
 *
 * HOW: The table holds signed bytes. The two ends, 128 and -128, do not both fit in one and are given apart.
 */
s16 WorldSine(u8 angle)
{
    if (angle == QUARTER_TURN) {
        return 128;
    }
    return angle == THREE_QUARTERS ? -128 : world_sines[angle];
}

/*
 * @routine C2:2273 WorldCosine
 *
 * WHAT IT DOES: The cosine of an angle, with 256 steps to a full turn.
 */
s16 WorldCosine(u8 angle)
{
    return WorldSine((u8)(angle + QUARTER_TURN));
}

/*
 * @routine C2:229D WorldDirectionBetween
 *
 * WHAT IT DOES: The direction from one place of the map to another, with 256 steps to a full turn, the short way round
 * the world: 0 is to the right, a quarter is down.
 *
 * HOW: Both distances, a quarter as fine, are the row and the column in a table of angles inside a quarter turn. For
 * places far apart both are halved until they are inside it, which leaves the direction as it is. The signs of the
 * distances then say which quarter it is.
 */
u8 WorldDirectionBetween(Spot from, Spot to)
{
    enum { DOTS_A_STEP = 4, REACH = DIRECTION_STEPS * DOTS_A_STEP };
    int across = world_way_across(to.x, from.x), down = world_way_down(to.y, from.y);
    int wide = abs(across), high = abs(down);
    int angle;

    while (wide >= REACH || high >= REACH) {
        wide /= 2;
        high /= 2;
    }
    angle = world_quarter_directions[high / DOTS_A_STEP][wide / DOTS_A_STEP];
    if ((across < 0) != (down < 0)) {
        angle = (across < 0 ? FULL_TURN : HALF_TURN) - angle;
    } else if (across >= 0) {
        angle += HALF_TURN;
    }
    return (u8)angle;
}

/*
 * @routine C2:232D WorldSeedChance
 *
 * WHAT IT DOES: Sets the world map's chance numbers to their start, so that they are the same after every opening of
 * the map.
 */
void WorldSeedChance(void)
{
    world_map.chance_place = 0;
}

/*
 * @routine C2:2336 WorldChanceNumber
 *
 * WHAT IT DOES: Gives a chance number from 0 to 255: the next of a table of 256, round and round.
 */
u8 WorldChanceNumber(void)
{
    return world_chance_numbers[world_map.chance_place++];
}

/* Two things touch one way when the distance is less than what the two reach towards each other; in line they always
   do. */
static bool touch(int distance, int first_back, int first_forth, int second_back, int second_forth)
{
    if (distance == 0) {
        return true;
    }
    return distance > 0 ? distance < first_forth + second_back : -distance < second_forth + first_back;
}

/*
 * @routine C2:2345 WorldThingsTouch
 * @routine C2:2353 WorldThingsTouchAcross
 * @routine C2:2379 WorldThingsTouchDown
 *
 * WHAT IT DOES: Says whether two things on the map touch, such as the leader and the Epoch.
 *
 * HOW: Each has a place and a box around it: how far it reaches to the left, to the right, up and down. They touch if
 * they do both across and down, also over the world's edge.
 */
bool WorldThingsTouch(Spot first, const WorldBox *first_box, Spot second, const WorldBox *second_box)
{
    return touch(world_way_across(first.x, second.x), first_box->left, first_box->right, second_box->left,
               second_box->right)
        && touch(world_way_down(first.y, second.y), first_box->up, first_box->down, second_box->up, second_box->down);
}
