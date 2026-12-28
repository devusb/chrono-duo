/* object_poses_run.c: when an object needs a new picture: its animation counts down here, and whose has gone a step on
   gets the next pose in the same frame. */
#include "field/field_objects.h"

/*
 * @routine C0:C98A ObjectAnimationTick
 * WHAT IT DOES: One frame of an object's animation. When its pose has stood long enough the animation goes a step on,
 *   and the object waits for the pose of that.
 * HOW: A step's time is in the animation's list; a time of 0 is the end, and the first step's time is taken. Most
 *   animations then begin anew. One that is played a number of times has 2 of its count taken off and begins anew;
 *   with 2 or 1 left it is 1, which is done, and the animation stays at its last step.
 */
void ObjectAnimationTick(FieldObject *object)
{
    enum { TURNS_DONE = 1, TURNS_LAST = 2, JUST_PLACED = 2 };
    const FigureAnimations *all = &figure_animations[object->look.animation];
    u8 animation = object->animation_kind <= ANIMATE_LOOP ? object->animation : object->counted_animation;
    const u8 *times = &figure_animation_times[all->time_first + animation * ANIMATION_STEPS];

    if (object->pose_ticks > 1) {
        object->pose_ticks--;
        return;
    }
    object->pose_ticks = 0;
    if (object->out_of_play) {
        return;
    }
    if ((object->type == OBJECT_SECOND || object->type == OBJECT_THIRD) && field_party.placed == JUST_PLACED) {
        field_party.placed = 0;
    }
    object->pose_waits = true;
    object->animation_step++;           /* ANIMATION_RESTARTS comes to 0 */
    object->pose_ticks = times[object->animation_step];
    if (object->pose_ticks != 0) {
        return;
    }
    object->pose_ticks = times[0];
    if (object->animation_kind == ANIMATE_COUNTED) {
        if (object->animation_turns == TURNS_DONE || object->animation_turns == TURNS_LAST) {
            object->animation_turns = TURNS_DONE;
            object->animation_step--;
            return;
        }
        object->animation_turns = (u8)(object->animation_turns - 2);
    }
    object->animation_step = 0;
}

/*
 * @routine C0:CB3A ObjectPoseLookUp
 * WHAT IT DOES: Finds the pose an object's animation shows at its present step, or NO_POSE: what it shows stays.
 * HOW: Where the list of poses ends, an animation played a number of times has a turn less, and its pose stays; it
 *   does not get done as long as the object is not on the original's screen. In the others the first step's pose is
 *   taken, and the next tick begins with that step.
 */
u8 ObjectPoseLookUp(FieldObject *object)
{
    const FigureAnimations *all = &figure_animations[object->look.animation];
    bool counted = object->animation_kind == ANIMATE_COUNTED;
    unsigned facing = object->facing < FACINGS ? object->facing : FACE_RIGHT;
    unsigned step = object->animation_step == ANIMATION_RESTARTS ? 0 : object->animation_step;
    const u8 *poses = &figure_animation_poses[all->pose_first + facing * all->steps
                                              + (counted ? object->counted_animation : object->animation)
                                              * ANIMATION_STEPS];

    if (poses[step] != ANIMATION_POSE_END) {
        return poses[step];
    }
    if (counted) {
        if (object->animation_turns > 1 && object->on_screen) {
            object->animation_turns--;
        }
        return NO_POSE;
    }
    object->animation_step = ANIMATION_RESTARTS;
    return poses[0];
}

/* Whether a script has made somebody else of an object since its sprites were made. */
static bool looks_new(unsigned number)
{
    static FigureLook looks[FIELD_OBJECTS];
    const FigureLook *now = &field_objects[number].look;
    bool is_new = now->figure != looks[number].figure || now->poses != looks[number].poses
                  || now->size != looks[number].size;

    looks[number] = *now;
    return is_new;
}

/*
 * @routine C0:CA76 ObjectPosesRun
 * WHAT IT DOES: Makes the new poses of all objects that wait for one. Who has got another figure has it at once.
 */
void ObjectPosesRun(void)
{
    for (unsigned number = 0; number < object_count; number++) {
        FieldObject *object = &field_objects[number];

        if (looks_new(number)) {
            object->has_sprites = false;
        }
        if (object->pose_waits) {
            ObjectPoseMake(object);
        }
        if (!object->has_sprites) {
            ObjectPoseRestore(object);
        }
    }
}
