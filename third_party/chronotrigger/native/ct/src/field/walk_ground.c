/* walk_ground.c: what the map says about a spot that somebody steps on: objects near it, chests, the shape of its
   walls, its height, the exits and doors, and the push of moving ground. */
#include <stdlib.h>

#include "data/field_numbers_tables.h"
#include "field/field_frame.h"
#include "field/field_objects.h"

enum { MIDDLE_OF_TILE = 0x80 };

/*
 * @routine C0:9923 MapObjectBlocksStep
 * WHAT IT DOES: Looks for an object that the leader would run into at the spot stepped to: true if it is a solid one.
 *   It is remembered as the one touched, solid or not.
 * HOW: Goes through the objects from the last down to the second; the first that is closer than 14 dots both across and
 *   down is it. Left out are those not on the original's screen, those out of play and the three of the party.
 */
bool MapObjectBlocksStep(Place spot)
{
    enum { NEAR = 14 * STEP_DOT };

    field_party.talk = NO_OBJECT;
    for (int number = object_count - 1; number > 0; number--) {
        const FieldObject *object = &field_objects[number];

        if (!object->on_screen || object->out_of_play || number == field_party.members[0]
            || number == field_party.members[1] || number == field_party.members[2]) {
            continue;
        }
        if (abs((s16)(object->y - spot.y)) < NEAR && abs((s16)(object->x - spot.x)) < NEAR) {
            field_party.talk = (u8)number;
            return object->solid;
        }
    }
    return false;
}

/*
 * @routine C0:9AA1 MapTreasureOrGround
 * WHAT IT DOES: Tells whether a tile holds a chest, which nobody walks over.
 */
bool MapChestOn(TileSpot tile)
{
    return field_map.chests[tile.row][tile.column] != NO_CHEST;
}

/* Whether a spot lies on the side of a slanting line where the second ground is. The tile is 64 quarters of a dot
   high. */
static bool beyond_slope(const GroundSlope *slope, u8 across, u8 down)
{
    u8 way = across >> slope->shift;
    u8 height;

    if (slope->from_right) {
        way = (u8)~way;
    }
    height = (u8)(slope->beginning + way - (down >> 2));
    return ((height & 0x80) != 0) != slope->second_beyond;
}

/* Whether a spot is on the tile's second ground. */
static bool on_second_ground(u8 shape, u8 across, u8 down)
{
    bool left = across < MIDDLE_OF_TILE, upper = down < MIDDLE_OF_TILE;

    if (shape >= GROUND_SLOPE && shape < GROUND_SLOPE + GROUND_SLOPES) {
        return beyond_slope(&ground_slopes[shape - GROUND_SLOPE], across, down);
    }
    switch (shape) {
    case GROUND_SECOND:
        return true;
    case GROUND_LEFT_HALF:
        return left;
    case GROUND_UPPER_HALF:
        return upper;
    case GROUND_LOWER_LEFT:
        return left && !upper;
    case GROUND_LOWER_RIGHT:
        return !left && !upper;
    case GROUND_UPPER_RIGHT:
        return !left && upper;
    case GROUND_UPPER_LEFT:
        return left && upper;
    default:
        return false;
    }
}

/*
 * @routine C0:9AD3 MapGroundAtSpot, C0:9AB2 MapTakeGround, C0:9AC8 MapGroundAt
 * WHAT IT DOES: Works out what the ground is at one exact spot of a tile: its height, whether it lies apart from the
 *   heights, how a sprite that stands there is hidden by the map, and whether it is a ladder.
 * HOW: A tile has two grounds and a shape that says where each is: all of it one, a slanting line between them, a half
 *   or a quarter.
 */
SpotGround MapGroundAtSpot(TileSpot tile, Place spot)
{
    const MapGround *ground = MapGroundOf(tile);
    bool second = on_second_ground(ground->shape, (u8)spot.x, (u8)spot.y);

    return (SpotGround){
        .level = ground->levels[second ? 1 : 0], .upper_depth = ground->upper_in_front ? 3 : 2,
        .lower_depth = ground->lower_in_front ? 3 : 2, .ladder = ground->shape == GROUND_LADDER
    };
}

/*
 * @routine C0:9C37 MapHeightCloses
 * WHAT IT DOES: Tells whether the height of the ground at a spot keeps the leader from it: HEIGHT_CLOSED is closed to
 *   all, HEIGHT_ANY open to all, the others only to a leader who is on the same height or on HEIGHT_ANY. Ground that
 *   lies apart is open to a leader on any height but HEIGHT_ANY.
 */
bool MapHeightCloses(GroundLevel level)
{
    if (level.apart) {
        return walk_step.leader_height == HEIGHT_ANY;
    }
    if (level.height == HEIGHT_CLOSED) {
        return true;
    }
    return level.height != HEIGHT_ANY && level.height != walk_step.leader_height
           && walk_step.leader_height != HEIGHT_ANY;
}

/* The exit whose number is on the leader's tile is taken, if the leader really is in its column or its row. */
static void take_exit(u8 number, u8 column, u8 row)
{
    unsigned count;
    const PlaceExit *exits = exits_of(game.arrival.place % PLACES, &count);
    const PlaceExit *exit = &exits[number];

    if (number >= count || (exit->column != column && exit->row != row)) {
        return;
    }
    exit_taken = (Arrival){
        .place = exit->place, .x = exit->to_column, .y = exit->to_row, .facing = exit->facing
    };
    field_requests.leave = true;
}

/* The push of the ground the leader has come to. */
static void take_push(const MapGround *ground)
{
    s8 step = (s8)ground->push_step;

    walk_step.push_x = walk_step.push_y = 0;
    walk_step.is_pushed = step != 0;
    switch ((PushWay)ground->push_way) {
    case PUSH_UP:
        walk_step.push_y = (s8)-step;
        break;
    case PUSH_DOWN:
        walk_step.push_y = step;
        break;
    case PUSH_LEFT:
        walk_step.push_x = (s8)-step;
        break;
    case PUSH_RIGHT:
        walk_step.push_x = step;
        break;
    }
}

/*
 * @routine C0:9C5C MapStepTaken
 * WHAT IT DOES: The step is made: looks at the ground the leader comes to, for exits, doors, height and push.
 * HOW: The step is given up after all if the ground at the spot itself is closed. Then the exit on the tile is taken,
 *   unless one is waiting already. The door is looked for one tile below, or above when the leader goes up. The height
 *   and the priority of the leader's sprites are those of the ground, unless it lies apart.
 */
void MapStepTaken(Place leader)
{
    Place spot = { (u16)(leader.x + walk_step.x), (u16)(leader.y + walk_step.y) };
    u8 column = (u8)(spot.x >> 8), row = (u8)(spot.y >> 8);
    TileSpot tile = MapInside(column, row), door = MapInside(column, walk_step.y < 0 ? row - 1 : row + 1);
    SpotGround ground = MapGroundAtSpot(tile, spot);
    FieldObject *object = party_object(0);
    u8 exit = field_map.exits[tile.row][tile.column];

    if (ground.ladder && walk_step.y != 0) {
        walk_step.y = walk_step.y < 0 ? -STEP_DOT : STEP_DOT;
    }
    if (MapHeightCloses(ground.level)) {
        walk_step.x = walk_step.y = 0;
        return;
    }
    if (!field_requests.leave && exit != NO_EXIT) {
        take_exit(exit, column, row);
    }
    if (MapGroundOf(door)->door) {
        field_doors.asked = door;
        field_requests.door = true;
    }
    if (!ground.level.apart) {
        walk_step.leader_height = ground.level.height;
        if (object != NULL) {
            object->upper_priority = ground.upper_depth;
            object->lower_priority = ground.lower_depth;
        }
    }
    walk_step.on_ladder = ground.ladder;
    take_push(MapGroundOf(tile));
}
