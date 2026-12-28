/* event_object_animation.c: event commands that choose an object's animation, and the choice the game makes itself
   when an object walks. */
#include "field/field_events.h"

/* FieldObject.animation while a play or a fixed picture stands in the place of the movement: there was no looped
   animation to go back to. */
enum { NO_LOOP = 0xFF };
/* FieldObject.animation_turns */
enum { PLAY_NOT_BEGUN, PLAY_DONE };

static void begin_animation(FieldObject *object)
{
    object->animation_step = 0;
    object->pose_ticks = 0;
}

/*
 * @routine C0:2E74 EventSetAnimationMode, C0:2E6D EventSetLoopedAnimation
 * WHAT IT DOES: Says how an object is animated from now on, and with what, from its beginning. A play that was under
 *   way is forgotten.
 */
static void animate(FieldObject *object, AnimationKind kind, u8 animation)
{
    object->animation = animation;
    object->animation_kind = (u8)kind;
    object->animation_turns = PLAY_NOT_BEGUN;
    begin_animation(object);
}

/*
 * @routine C0:2E67 EventLoopAnimation
 * WHAT IT DOES: Event command $AA: the object goes on repeating an animation.
 */
EventNext EventLoopAnimation(u16 at)
{
    animate(OBJECT_NOW, ANIMATE_LOOP, EventByte((u16)(at + 1)));
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:2E87 EventLoopStanding
 * WHAT IT DOES: Event command $B3: the object goes on repeating its first animation, standing.
 */
EventNext EventLoopStanding(u16 at)
{
    animate(OBJECT_NOW, ANIMATE_LOOP, ANIMATION_STAND);
    return event_go_on((u16)(at + 1));
}

/*
 * @routine C0:2E8B EventLoopWalking
 * WHAT IT DOES: Event command $B4: the object goes on repeating its second animation, walking.
 */
EventNext EventLoopWalking(u16 at)
{
    animate(OBJECT_NOW, ANIMATE_LOOP, ANIMATION_WALK);
    return event_go_on((u16)(at + 1));
}

/*
 * @routine C0:2E8F EventResetAnimation
 * WHAT IT DOES: Event command $AE: the object stands, and its animation follows its movement again.
 */
EventNext EventResetAnimation(u16 at)
{
    animate(OBJECT_NOW, ANIMATE_BY_MOVEMENT, ANIMATION_STAND);
    return event_go_on((u16)(at + 1));
}

/* The play is over: back to the looped animation there was before, or to following the movement. */
static void end_play(FieldObject *object)
{
    if (object->animation != NO_LOOP) {
        animate(object, ANIMATE_LOOP, object->animation);
    } else {
        animate(object, ANIMATE_BY_MOVEMENT, ANIMATION_STAND);
    }
}

/* What an object did by its movement is no looped animation. */
static void leave_movement(FieldObject *object, AnimationKind kind)
{
    if (object->animation_kind == ANIMATE_BY_MOVEMENT) {
        object->animation = NO_LOOP;
    }
    object->animation_kind = (u8)kind;
    begin_animation(object);
}

/* Plays the animation in the command's second byte so many times, over whatever the object did before, and waits for
   its end. If another one is under way, this one is begun afresh. */
static EventNext play(u16 at, u8 times, u16 after)
{
    FieldObject *object = OBJECT_NOW;
    u8 animation = EventByte((u16)(at + 1));

    if (object->animation_turns == PLAY_DONE) {
        end_play(object);
        return event_go_on(after);
    }
    if (object->animation_turns == PLAY_NOT_BEGUN || animation != object->counted_animation) {
        object->counted_animation = animation;
        leave_movement(object, ANIMATE_COUNTED);
        object->animation_turns = (u8)(times + PLAY_DONE);
    }
    return event_stop(at);
}

/*
 * @routine C0:2E9A EventPlayAnimation
 * WHAT IT DOES: Event command $AB: plays an animation once and waits until it is over; then the object goes back to
 *   what it did before.
 */
EventNext EventPlayAnimation(u16 at)
{
    return play(at, 1, (u16)(at + 2));
}

/*
 * @routine C0:2F01 EventPlayAnimationTimes
 * WHAT IT DOES: Event command $B7: the same a number of times, the command's third byte.
 */
EventNext EventPlayAnimationTimes(u16 at)
{
    return play(at, EventByte((u16)(at + 2)), (u16)(at + 3));
}

/*
 * @routine C0:2F71 EventShowStillPicture
 * WHAT IT DOES: Event command $AC: the object stands in one fixed picture. Its turn is over.
 */
EventNext EventShowStillPicture(u16 at)
{
    FieldObject *object = OBJECT_NOW;

    object->fixed_pose = EventByte((u16)(at + 1));
    leave_movement(object, ANIMATE_STILL);
    return event_stop((u16)(at + 2));
}

/* The animation to go with a movement, from its beginning unless the object is already in it. */
static void follow_movement(FieldObject *object, u8 animation)
{
    if (object->animation != animation) {
        object->animation = animation;
        begin_animation(object);
    }
}

static int size_of(s16 speed) { return speed < 0 ? -speed : speed; }

/*
 * @routine C0:5614 ObjectAnimateWalk
 * WHAT IT DOES: Picks the animation that goes with an object's movement: standing, walking or running.
 * HOW: The two speeds are added up; from two dots a frame on, the party's seven run, and all others walk. An object
 *   that a command has given an animation is left alone, except that one in a fixed picture goes back to its looped
 *   animation, or to following its movement if it has none.
 */
void ObjectAnimateWalk(FieldObject *object)
{
    enum { RUNNING_SPEED = 2 * STEP_DOT };
    int speed = size_of(object->step_x) + size_of(object->step_y);

    if (object->animation_kind == ANIMATE_STILL) {
        if (object->animation != NO_LOOP) {
            object->animation_kind = ANIMATE_LOOP;
            return;
        }
        object->animation_kind = ANIMATE_BY_MOVEMENT;
    } else if (object->animation_kind != ANIMATE_BY_MOVEMENT) {
        return;
    }
    if (speed == 0) {
        follow_movement(object, ANIMATION_STAND);
    } else if (speed >= RUNNING_SPEED && object->type <= OBJECT_APART && !object->out_of_play) {
        follow_movement(object, ANIMATION_RUN);
    } else {
        follow_movement(object, ANIMATION_WALK);
    }
}

/*
 * @routine C0:568B ObjectAnimateStand
 * WHAT IT DOES: Lets an object that has arrived stand still, if its animation follows its movement.
 */
void ObjectAnimateStand(FieldObject *object)
{
    if (object->animation_kind == ANIMATE_BY_MOVEMENT) {
        follow_movement(object, ANIMATION_STAND);
    }
}
