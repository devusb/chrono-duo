/*
 * walk_walls.c: the leader against the walls and objects: whether the step of the frame can be made, whether the leader
 * slides around a corner instead, and which half of a slanting step is left.
 *
 * The leader's place is the middle of its feet. Its body goes from there seven dots to each side and seven up, and it
 * is the corners of that square that are tested, each where the step would bring it.
 */
#include "field/field_objects.h"

enum {
    BODY = 7 * STEP_DOT,
    MIDDLE = 4 * STEP_DOT,              /* from the feet up to where objects are looked for beside the leader */
    SLIDE = STEP_DOT                    /* sliding around a corner */
};

typedef enum SpotTest {
    SPOT_OPEN,
    SPOT_CLOSED,
    SPOT_CHEST                          /* closed by a chest, around which nobody slides */
} SpotTest;

/*
 * @routine C0:8A9E MapTestSpot
 * WHAT IT DOES: Tells whether the leader may stand at a spot of the map.
 * HOW: A chest's tile stops the leader for good. On any other tile the shape of its walls and its height are looked up
 *   for the exact spot. On a ladder the step up or down becomes one dot, never two.
 */
static SpotTest test_spot(int x, int y)
{
    Place spot = { (u16)x, (u16)y };
    TileSpot tile = MapInside(spot.x >> 8, spot.y >> 8);
    SpotGround ground;

    if (MapChestOn(tile)) {
        return SPOT_CHEST;
    }
    ground = MapGroundAtSpot(tile, spot);
    if (ground.ladder && walk_step.y != 0) {
        walk_step.y = walk_step.y < 0 ? -STEP_DOT : STEP_DOT;
    }
    return MapHeightCloses(ground.level) ? SPOT_CLOSED : SPOT_OPEN;
}

static bool closed(int x, int y) { return test_spot(x, y) != SPOT_OPEN; }

static bool object_blocks(int x, int y) { return MapObjectBlocksStep((Place){ (u16)x, (u16)y }); }

static void stop(void) { walk_step.x = walk_step.y = 0; }

/*
 * WHAT IT DOES: A step to the side of which one of the two corners is closed: a dot up or down goes with it, away from
 *   that corner. If the corner is closed there too, only the slide is left, and if there is no room for that, nothing.
 * `side` is the row of corners that leads, with the step and `still` without it; the others are the rows of the closed
 * corner and of the open one.
 */
static void slide_up_or_down(Place at, int side, int still, int closed_row, int open_row, int slide)
{
    walk_step.y = (s16)slide;
    if (closed(side, closed_row + slide)) {
        walk_step.x = 0;
        if (closed(still, open_row + slide)) {
            walk_step.y = 0;
            return;
        }
    } else if (closed(side, open_row + slide)) {
        stop();
        return;
    }
    MapStepTaken(at);
}

/* The same for a step up or down: a dot to the side goes with it. */
static void slide_aside(Place at, int side, int still, int closed_column, int open_column, int slide)
{
    walk_step.x = (s16)slide;
    if (closed(closed_column + slide, side)) {
        walk_step.y = 0;
        if (closed(open_column + slide, still)) {
            walk_step.x = 0;
            return;
        }
    } else if (closed(open_column + slide, side)) {
        stop();
        return;
    }
    MapStepTaken(at);
}

/*
 * @routine C0:8AB5 MapStepRight, C0:8BC4 MapStepLeft, C0:8AE4 MapStepSideways
 * WHAT IT DOES: A step to the right or left: goes, stops, or slides around a corner that is in the way.
 * HOW: A solid object ahead stops it. Then the two corners of the side that leads are tested. Both open: the leader
 *   goes; both closed: it stops. One closed: it slides past it. A chest in the way stops the step without a slide, but
 *   only where the lower corner meets it; and down past an upper corner the lower one has to be open first of all.
 */
static void step_sideways(Place at)
{
    int still = at.x + (walk_step.x < 0 ? -BODY : BODY);
    int side = still + walk_step.x;
    int foot = at.y, top = at.y - BODY;
    SpotTest lower;
    bool upper_closed;

    if (object_blocks(side, at.y - MIDDLE)) {
        walk_step.x = 0;
        return;
    }
    lower = test_spot(side, foot);
    if (lower == SPOT_CHEST) {
        walk_step.x = 0;
        return;
    }
    upper_closed = closed(side, top);
    if (lower == SPOT_CLOSED) {
        if (upper_closed) {
            walk_step.x = 0;
        } else {
            slide_up_or_down(at, side, still, foot, top, -SLIDE);
        }
    } else if (!upper_closed) {
        MapStepTaken(at);
    } else if (closed(side, foot + SLIDE)) {
        stop();
    } else {
        slide_up_or_down(at, side, still, top, foot, SLIDE);
    }
}

/*
 * @routine C0:8BF9 MapStepUp, C0:8D11 MapStepDown
 * WHAT IT DOES: A step up or down: goes, stops, or slides around a corner that is in the way.
 * HOW: As a step to the side, with the two upper corners or the two at the feet. A chest at either of them stops the
 *   step without a slide.
 */
static void step_up_or_down(Place at)
{
    int still = walk_step.y < 0 ? at.y - BODY : at.y;
    int side = still + walk_step.y;
    int left = at.x - BODY, right = at.x + BODY;
    SpotTest left_test, right_test;

    if (object_blocks(at.x, side)) {
        walk_step.y = 0;
        return;
    }
    left_test = test_spot(left, side);
    if (left_test == SPOT_CHEST) {
        walk_step.y = 0;
        return;
    }
    right_test = test_spot(right, side);
    if (right_test == SPOT_CHEST || (left_test == SPOT_CLOSED && right_test == SPOT_CLOSED)) {
        walk_step.y = 0;
    } else if (left_test == SPOT_CLOSED) {
        slide_aside(at, side, still, left, right, SLIDE);
    } else if (right_test == SPOT_CLOSED) {
        slide_aside(at, side, still, right, left, -SLIDE);
    } else {
        MapStepTaken(at);
    }
}

/*
 * @routine C0:8E21 MapStepUpRight, C0:8EF1 MapStepUpLeft, C0:8FC1 MapStepDownLeft, C0:909C MapStepDownRight
 * WHAT IT DOES: A slanting step: goes whole, goes in one of the two directions, or stops.
 * HOW: A solid object ahead stops it. Then the corner that leads is tested and the two beside it, each where the step
 *   would bring it. The one that leads only up or down closed: only the way to the side is left, if the one that leads
 *   to the side is open. That one closed: only the way up or down. Those go on as the straight steps do, with their
 *   sliding. Only the corner that leads closed: the leader stops.
 */
static void step_slanting(Place at)
{
    bool goes_up = walk_step.y < 0;
    int body = walk_step.x < 0 ? -BODY : BODY;
    int lead_x = at.x + body + walk_step.x;
    int lead_y = at.y - (goes_up ? BODY : 0) + walk_step.y;
    int behind = at.y - (goes_up ? 0 : BODY);
    bool corner_closed;

    if (object_blocks(lead_x, lead_y)) {
        stop();
        return;
    }
    corner_closed = closed(lead_x, lead_y);
    if (closed(at.x - body + walk_step.x, lead_y)) {
        if (closed(lead_x, behind + walk_step.y)) {
            stop();
            return;
        }
        walk_step.y = 0;
        step_sideways(at);
        return;
    }
    if (closed(lead_x, behind + walk_step.y)) {
        walk_step.x = 0;
        step_up_or_down(at);
        return;
    }
    if (corner_closed) {
        stop();
        return;
    }
    MapStepTaken(at);
}

/*
 * @routine C0:8A6D MapStepAgainstWalls
 * WHAT IT DOES: Tests the frame's step against the map and the objects, by the way it goes. What is left of it is the
 *   step.
 */
void MapStepAgainstWalls(void)
{
    const FieldObject *leader = party_object(0);
    Place at;

    if (leader == NULL) {
        return;
    }
    at = (Place){ leader->x, leader->y };
    if (walk_step.x != 0 && walk_step.y != 0) {
        step_slanting(at);
    } else if (walk_step.x != 0) {
        step_sideways(at);
    } else if (walk_step.y != 0) {
        step_up_or_down(at);
    }
}
