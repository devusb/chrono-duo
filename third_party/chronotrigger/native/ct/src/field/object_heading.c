/* object_heading.c: objects that walk in a direction of 256 to a full turn: the direction from one tile to another, and
   the step it makes with the object's speed. 0 is right, 0x40 down, 0x80 left and 0xC0 up. */
#include "data/field_numbers_tables.h"
#include "field/field_objects.h"

enum { QUARTER = 0x40, HALF_TURN = 0x80 };

typedef struct Step { s8 x, y; } Step;

/*
 * @routine C0:ABA2 ObjectDirectionTo
 * WHAT IT DOES: Works out the direction from one tile to another.
 * HOW: The two distances find the angle within a quarter in a table that goes up to 31; larger ones are halved, both
 *   together, until they fit. In the second and the fourth quarter they change places. A tile left of the map or above
 *   it has a number below 0.
 */
u8 ObjectDirectionTo(TileSpot from, TileSpot to)
{
    int across = (s8)to.column - (s8)from.column, down = (s8)to.row - (s8)from.row;
    bool left = across < 0, up = down < 0;

    across = left ? -across : across;
    down = up ? -down : down;
    while (across >= QUARTER_STEPS || down >= QUARTER_STEPS) {
        across >>= 1;
        down >>= 1;
    }
    if (left == up) {
        return (u8)((up ? HALF_TURN : 0) + quarter_directions[down][across]);
    }
    return (u8)((up ? HALF_TURN + QUARTER : QUARTER) + quarter_directions[across][down]);
}

/* The sine of a direction times a speed. */
static s8 sine_times_speed(u8 direction, u8 speed)
{
    int sine = sine_table[direction];

    return (s8)(sine < 0 ? -(-sine * speed >> 8) : sine * speed >> 8);
}

static Step step_of(u8 direction, u8 speed)
{
    return (Step){ .x = sine_times_speed((u8)(direction + QUARTER), speed), .y = sine_times_speed(direction, speed) };
}

/*
 * @routine C0:AC69 ObjectStepByDirection
 * WHAT IT DOES: Makes an object's step from a direction and its speed.
 */
void ObjectStepByDirection(FieldObject *object, u8 direction)
{
    Step step = step_of(direction, object->speed);

    object->step_x = step.x;
    object->step_y = step.y;
}

/* The next of the numbers that the game takes for random ones. */
u8 FieldRandom(void)
{
    field_random_index++;
    return random_numbers[field_random_index];
}

/* The ground of the tile an object comes to with a step. */
static const MapGround *ground_ahead(const FieldObject *object, Step step)
{
    return MapGroundOf(MapInside((u16)(object->x + step.x) >> 8, (u16)(object->y + step.y) >> 8));
}

/*
 * @routine C0:ACFD ObjectStepOnGround, C0:AE97 ObjectStepSecondTry
 * WHAT IT DOES: Makes an object's step from a direction and its speed, and lets it walk only where the ground is open
 *   to it.
 * HOW: If the tile it leads to is closed to objects and this one is to keep off, a random direction is tried once; if
 *   that leads to a closed one too, it stands this frame. Its sprites' priorities follow the ground it comes to,
 *   unless a script has set them.
 */
void ObjectStepOnGround(FieldObject *object, u8 direction)
{
    enum { BEHIND_HIGH_TILES = 2, BEFORE_HIGH_TILES = 3 };
    Step step = step_of(direction, object->speed);
    const MapGround *ground = ground_ahead(object, step);

    if ((step.x != 0 || step.y != 0) && object->keeps_off_closed && ground->closed_to_objects) {
        step = step_of(FieldRandom(), object->speed);
        ground = ground_ahead(object, step);
        if (ground->closed_to_objects) {
            step = (Step){ 0, 0 };
        }
    }
    object->step_x = step.x;
    object->step_y = step.y;
    if ((step.x != 0 || step.y != 0) && object->depth_by_ground) {
        object->upper_priority = ground->upper_in_front ? BEFORE_HIGH_TILES : BEHIND_HIGH_TILES;
        object->lower_priority = ground->lower_in_front ? BEFORE_HIGH_TILES : BEHIND_HIGH_TILES;
    }
}
