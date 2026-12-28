/* script_motion.c: the commands of the worlds' scripts that show and move the object that runs them, that wait, and
   that scroll the world. */
#include "world/world_effects.h"
#include "world/world_map.h"
#include "world/world_scripts.h"

enum { PARTS = WORLD_DOT / 256 };       /* 16.16 dots to the 256ths that layers move by */

/* ---- places and speeds ---- */

/*
 * @routine C2:1C84 WorldTurnSpeedAcross
 *
 * WHAT IT DOES: Makes an object that goes left go right, and the other way round.
 */
void WorldTurnSpeedAcross(WorldObject *object)
{
    object->x_speed = -object->x_speed;
}

/*
 * @routine C2:1C9E WorldTurnSpeedDown
 *
 * WHAT IT DOES: Makes an object that goes up go down, and the other way round.
 */
void WorldTurnSpeedDown(WorldObject *object)
{
    object->y_speed = -object->y_speed;
}

/*
 * @routine C2:1CB8 WorldWrapPlace
 *
 * WHAT IT DOES: Keeps an object on the map: past an edge it comes in at the other.
 */
void WorldWrapPlace(WorldObject *object)
{
    object->x = world_wrap_x(world_whole(object->x)) * WORLD_DOT + (object->x & (WORLD_DOT - 1));
    object->y = world_wrap_y(world_whole(object->y)) * WORLD_DOT + (object->y & (WORLD_DOT - 1));
}

/* ---- how the object is ---- */

/*
 * @routine C2:1037 WorldScriptResetObject
 *
 * WHAT IT DOES: Takes away all that the object has from whoever started it: place, speed, picture, look and numbers.
 */
WorldScriptGoes WorldStepReset(WorldObject *object, const WorldStep *step)
{
    WorldObject fresh = {
        .kind = object->kind, .state = object->state, .frames = object->frames, .step = object->step,
        .wait = object->wait, .command_state = object->command_state
    };

    (void)step;
    *object = fresh;
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:1091 WorldScriptSetColours
 *
 * WHAT IT DOES: Picks the object's palette.
 */
WorldScriptGoes WorldStepSetPalette(WorldObject *object, const WorldStep *step)
{
    object->palette = step->what;
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:10A8 WorldScriptSetLayer
 *
 * WHAT IT DOES: Says in front of which layers and of whom the object is, and whether its place is one on the map or one
 * on the screen.
 */
WorldScriptGoes WorldStepSetDepth(WorldObject *object, const WorldStep *step)
{
    object->depth = step->what;
    object->on_map = step->to != 0;
    object->in_front = step->x != 0;
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:15C3 WorldScriptSetPlace
 *
 * WHAT IT DOES: Puts the object at a place.
 */
WorldScriptGoes WorldStepSetPlace(WorldObject *object, const WorldStep *step)
{
    world_put_object(object, step->x, step->y);
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:15E3 WorldScriptSetSpeedAcross
 *
 * WHAT IT DOES: Says how fast the object goes sideways.
 */
WorldScriptGoes WorldStepSpeedAcross(WorldObject *object, const WorldStep *step)
{
    object->x_speed = step->x;
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:15F9 WorldScriptSetSpeedDown
 *
 * WHAT IT DOES: Says how fast the object goes up or down.
 */
WorldScriptGoes WorldStepSpeedDown(WorldObject *object, const WorldStep *step)
{
    object->y_speed = step->x;
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:160F WorldScriptSetPicture
 *
 * WHAT IT DOES: Gives the object another picture script.
 */
WorldScriptGoes WorldStepSetPicture(WorldObject *object, const WorldStep *step)
{
    WorldSetPicture(object, step->what);
    return SCRIPT_GOES_ON;
}

/* ---- for a number of frames ---- */

/* Whether the frames of a command that takes some are over; in its first one they are taken from the step. 0 is for
   ever. */
static bool time_is_over(WorldObject *object, const WorldStep *step)
{
    if (object->wait == 0) {
        object->wait = (u8)step->x;
        return false;
    }
    object->wait--;
    return object->wait == 0;
}

/*
 * @routine C2:161D WorldScriptMoveFrames
 *
 * WHAT IT DOES: The object moves at its speed, with its picture running.
 */
WorldScriptGoes WorldStepMove(WorldObject *object, const WorldStep *step)
{
    if (time_is_over(object, step)) {
        return SCRIPT_GOES_ON;
    }
    WorldMoveObject(object);
    WorldWrapPlace(object);
    WorldPictureScript(object);
    return SCRIPT_WAITS;
}

/*
 * @routine C2:188E WorldScriptShowFrames
 *
 * WHAT IT DOES: The object stays where it is, with its picture running.
 */
WorldScriptGoes WorldStepShow(WorldObject *object, const WorldStep *step)
{
    if (time_is_over(object, step)) {
        return SCRIPT_GOES_ON;
    }
    WorldPictureScript(object);
    return SCRIPT_WAITS;
}

/*
 * @routine C2:186B WorldScriptWait
 *
 * WHAT IT DOES: Nothing happens, and the object is not seen.
 */
WorldScriptGoes WorldStepWait(WorldObject *object, const WorldStep *step)
{
    return time_is_over(object, step) ? SCRIPT_GOES_ON : SCRIPT_WAITS;
}

/* ---- to a place ---- */

/* The first frame of going somewhere: the speed is turned the right way, and the picture is the one for that way. */
static void set_out(WorldObject *object, const WorldStep *step, s32 place, s32 speed, void turn(WorldObject *object))
{
    bool back = step->x < world_whole(place);

    if (object->command_state != 0) {
        return;
    }
    object->command_state = 1;
    object->goal = (s16)step->x;
    if (back != (speed < 0)) {
        turn(object);
    }
    WorldSetPicture(object, back ? step->what : (u8)step->to);
}

/*
 * @routine C2:1959 WorldScriptGoToAcross
 *
 * WHAT IT DOES: The object goes sideways until it is in a given column of dots. Its speed has to be one that meets it.
 */
WorldScriptGoes WorldStepGoAcross(WorldObject *object, const WorldStep *step)
{
    set_out(object, step, object->x, object->x_speed, WorldTurnSpeedAcross);
    if (world_whole(object->x) == object->goal) {
        return SCRIPT_GOES_ON;
    }
    object->x += object->x_speed;
    WorldWrapPlace(object);
    WorldPictureScript(object);
    return SCRIPT_WAITS;
}

/*
 * @routine C2:19C2 WorldScriptGoToDown
 *
 * WHAT IT DOES: The same up or down.
 */
WorldScriptGoes WorldStepGoDown(WorldObject *object, const WorldStep *step)
{
    set_out(object, step, object->y, object->y_speed, WorldTurnSpeedDown);
    if (world_whole(object->y) == object->goal) {
        return SCRIPT_GOES_ON;
    }
    object->y += object->y_speed;
    WorldWrapPlace(object);
    WorldPictureScript(object);
    return SCRIPT_WAITS;
}

/* ---- scrolling ---- */

/* What layers go by in a frame. Those that go back or up by more than a dot and a part of one go by whole dots, the
   part counting as one more: the places where the scripts leave the picture are set by that. */
static s32 scroll_speed(s32 speed)
{
    return speed < -WORLD_DOT ? world_whole(speed) * WORLD_DOT : speed;
}

/* A frame of scrolling some layers, a set of SHOW_ bits. The object's place has what is over the whole dots; at the end
   the layers lose that and stand on a whole dot again. */
static WorldScriptGoes scroll_layers(WorldObject *object, const WorldStep *step, u8 layers)
{
    bool begins = object->wait == 0;
    s32 across, down;
    bool over = time_is_over(object, step);

    if (begins) {
        object->x = 0;
        object->y = 0;
    }
    if (over) {
        across = -object->x;
        down = -object->y;
    } else {
        across = scroll_speed(object->x_speed);
        down = scroll_speed(object->y_speed);
        object->x = (object->x + across) % WORLD_DOT;
        object->y = (object->y + down) % WORLD_DOT;
    }
    for (unsigned layer = 0; layer <= LAYER_3; layer++) {
        if ((layers >> layer & 1) != 0) {
            WorldMoveLayer(layer, across / PARTS, down / PARTS);
        }
    }
    return over ? SCRIPT_GOES_ON : SCRIPT_WAITS;
}

/* In some states of the story layer 3 lies still, whatever moves. */
static bool layer_3_goes_along(void)
{
    enum { FIRST_FLAG = 0x10, FOURTH_FLAG = 0x20, NINTH_FLAG = 0x02 };
    const u8 *flags = world_event_flags();

    return (flags[0] & FIRST_FLAG) == 0 && (flags[3] & FOURTH_FLAG) == 0 && (flags[8] & NINTH_FLAG) == 0;
}

/*
 * @routine C2:164B WorldScriptScrollMap
 * @routine C2:1759 WorldScrollKeepFractions
 * @routine C2:1784 WorldScrollPixelsAcross
 * @routine C2:17AB WorldScrollPixelsDown
 *
 * WHAT IT DOES: Scrolls the whole picture at the object's speed.
 */
WorldScriptGoes WorldStepScrollMap(WorldObject *object, const WorldStep *step)
{
    return scroll_layers(object, step, layer_3_goes_along() ? SHOW_1 | SHOW_2 | SHOW_3 : SHOW_1 | SHOW_2);
}

/*
 * @routine C2:16FA WorldScriptScrollLayer
 *
 * WHAT IT DOES: Scrolls one of the two layers at the object's speed.
 */
WorldScriptGoes WorldStepScrollLayer(WorldObject *object, const WorldStep *step)
{
    return scroll_layers(object, step, (u8)(1u << step->what));
}
