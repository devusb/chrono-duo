/*
 * object_shown.c: which of the objects are on the screen: they are taken in when they come near its edges and let go
 * when they leave, with their colours, their poses and their places in the drawing order.
 *
 * There are two measures. on_screen is by the original's screen, and all rules go by it. in_picture is whoever can be
 * seen in the window as it is; everybody who is on_screen is that too.
 */
#include "field/field_frame.h"
#include "field/field_objects.h"

/* How far above the view an object is taken in, in units of 8 dots. */
enum { ROWS_ABOVE = 2, NO_ROWS_ABOVE = 0 };

static bool can_be_drawn(const FieldObject *object)
{
    return !object->out_of_play && object->drawing_state > 0;
}

/* Whether an object's tile is on the original's screen or near it: a margin of 4 units of 8 dots at the sides and 5
   below. */
static bool near_screen(const FieldObject *object, int above)
{
    enum { ASIDE = 4, BELOW = 5 };
    int left = field_map.layers[LAYER_1].x >> 3, top = field_map.layers[LAYER_1].y >> 3;
    int column = object_column(object) * 2, row = object_row(object) * 2;

    return column >= left - ASIDE && column < left + VIEW_COLUMNS + ASIDE && row >= top - above
           && row < top + VIEW_ROWS + BELOW;
}

/* Whether something of an object can be in the picture, wide or tall as it is. One that a script has not yet put
   anywhere is nowhere, and so is one that it has put away: on tile FF, FF, which no original screen reaches, but which
   lies right before the map's upper left corner where the picture shows more than the map. */
static bool in_sight(const FieldObject *object)
{
    enum { REACH = 144,                 /* no sprite of a figure goes further from the spot it stands on */
           AWAY = 0xFF };

    if (object_column(object) == AWAY && object_row(object) == AWAY) {
        return false;
    }
    return FieldInPicture(object->screen_x - REACH, object->screen_y - REACH, 2 * REACH, 2 * REACH);
}

static void begin_animation(FieldObject *object)
{
    object->animation_step = 0;
    object->pose_ticks = 0;
}

/* An animation that is played a number of times does not get done while the object is off the original's screen: the
   script that waits for its end sees it when the object is there. */
static void hold_counted(FieldObject *object)
{
    enum { TURNS_LAST = 2 };

    if (!object->on_screen && object->animation_turns != 0) {
        object->animation_turns = TURNS_LAST;
    }
}

/* An object goes off the original's screen: its palette number is free, and if it was speaking and the script has
   asked for no place of the window, the window rolls up. */
static void leave_screen(FieldObject *object)
{
    object->on_screen = false;
    ObjectReleasePalette(object);
    if (object->text_shown && dialogue.speaker == object - field_objects && dialogue.step != DIALOGUE_NONE
        && dialogue.place_wanted == DIALOGUE_BY_GAME) {
        dialogue.step = DIALOGUE_ROLLS_UP;
    }
}

void ObjectLetGo(u8 number)
{
    FieldObject *object = &field_objects[number];

    if (object->on_screen) {
        leave_screen(object);
    }
    ObjectRowLeave(object);
    object->in_picture = false;
    object->has_sprites = false;
}

/*
 * @routine C0:A88D ObjectShownCheck, C0:B127 ObjectTakeInAtStart
 * WHAT IT DOES: Tells whether an object is to be drawn, and does what goes with its coming and going. Its place on the
 *   screen is worked out before.
 * HOW: Only an object in play whose drawing is switched on can be there. One that comes in has its picture from the
 *   beginning and its colours; a palette number, by which scripts mean it, it has only on the original's screen.
 *   `above` is the margin above the view.
 */
static bool shown_check(FieldObject *object, int above)
{
    bool on = can_be_drawn(object) && near_screen(object, above);
    bool was_seen = object->in_picture;

    if (!on && !(can_be_drawn(object) && in_sight(object))) {
        ObjectLetGo((u8)(object - field_objects));
        hold_counted(object);
        return false;
    }
    if (!was_seen) {
        object->in_picture = true;
        object->has_sprites = false;
        object->pose = NO_POSE;
        begin_animation(object);
    }
    if (!on) {
        if (object->on_screen) {
            leave_screen(object);
        }
        if (!was_seen) {
            ObjectLoadColours(object);
        }
    } else if (!object->on_screen || !was_seen) {
        object->on_screen = true;
        if (object->animation_kind == ANIMATE_COUNTED) {
            begin_animation(object);
        }
        ObjectTakePalette(object);
    }
    return true;
}

/*
 * @routine C0:A947 ObjectFixedShownCheck
 * WHAT IT DOES: Marks somebody who is only a script or a spot as on the screen or not; there is nothing to see of them.
 */
static void bare_check(FieldObject *object)
{
    object->on_screen = near_screen(object, NO_ROWS_ABOVE);
}

/* The second member and then the leader go to the head of their rows' lists, so that they are drawn over the others
   there. */
static void bring_party_forward(void)
{
    for (int member = 1; member >= 0; member--) {
        FieldObject *object = party_object((unsigned)member);

        if (object != NULL && object->in_picture) {
            ObjectRowLeave(object);
            ObjectRowEnter(object);
        }
    }
}

/*
 * @routine C0:A810 ObjectsMoveAndShow
 * WHAT IT DOES: The objects' frame: moves each, sees whether it is to be seen, and brings its animation and its place
 *   in the drawing order up to date.
 */
void ObjectsMoveAndShow(void)
{
    for (unsigned number = 0; number < object_count; number++) {
        FieldObject *object = &field_objects[number];

        if (!object->out_of_play && object->type == OBJECT_FREE) {
            continue;
        }
        if (!object->out_of_play && object->type == OBJECT_BARE) {
            ObjectScreenPlace(object);
            bare_check(object);
            continue;
        }
        ObjectMove(object);
        ObjectScreenPlace(object);
        if (shown_check(object, ROWS_ABOVE)) {
            object->seen_y = object->screen_y;
            ObjectAnimationTick(object);
            hold_counted(object);
            ObjectRowLeave(object);
            ObjectRowEnter(object);
        }
    }
    bring_party_forward();
}

/*
 * @routine C0:B0E6 ObjectsShowAtStart
 * WHAT IT DOES: Shows the objects that are to be seen when a place begins or comes back, before its first picture:
 *   each has its place, its row, its colours and its whole pose at once, so that nobody is missing from that picture.
 */
void ObjectsShowAtStart(void)
{
    FieldPictureStart();                /* a menu's picture may still be there, which is not as wide as a place's */
    FieldViewFit();
    for (unsigned number = 0; number < object_count; number++) {
        FieldObject *object = &field_objects[number];

        if (object->out_of_play || object->type == OBJECT_BARE || object->type == OBJECT_FREE) {
            continue;
        }
        ObjectScreenPlace(object);
        if (shown_check(object, NO_ROWS_ABOVE)) {
            object->seen_y = object->screen_y;
            hold_counted(object);
            ObjectRowEnter(object);
            ObjectPoseMake(object);
        }
    }
    bring_party_forward();
    SpriteListBuild();
}

/*
 * @routine C0:A7E9 ObjectStatesClear
 * WHAT IT DOES: Begins a map with no object on the screen.
 */
void ObjectStatesClear(void)
{
    for (unsigned number = 0; number < FIELD_OBJECTS; number++) {
        FieldObject *object = &field_objects[number];

        object->on_screen = object->in_picture = false;
        object->pose_waits = false;
        object->pose = NO_POSE;
    }
}

/*
 * @routine C0:B192 ObjectSpritesClear
 * WHAT IT DOES: Marks every object as having no sprites yet.
 */
void ObjectSpritesClear(void)
{
    for (unsigned number = 0; number < FIELD_OBJECTS; number++) {
        field_objects[number].has_sprites = false;
    }
}
