/* screen_fade.c: a world's picture gets dark and light again, and goes into blocks and out of them. A script starts an
   object for each. */
#include "world/world_effects.h"
#include "world/world_scripts.h"

/* What the command gives the object: frames a step, and layers for the blocks. */
enum { NUMBER_FRAMES, NUMBER_LAYERS };
enum { BRIGHTEST = 15, LARGEST_BLOCKS = 16 };
enum { AT_WORK = 1 };                   /* an object's state from its first frame on */

/* ---- the commands ---- */

static WorldScriptGoes start(WorldObjectKind kind, const WorldStep *step)
{
    WorldObject *object = WorldStartObject(kind);

    object->numbers[NUMBER_FRAMES] = (u8)step->x;
    object->numbers[NUMBER_LAYERS] = step->what;
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:158B WorldScriptFadeOut
 *
 * WHAT IT DOES: Starts to make the picture dark.
 */
WorldScriptGoes WorldStepFadeOut(WorldObject *object, const WorldStep *step)
{
    (void)object;
    return start(OBJECT_FADE_OUT, step);
}

/*
 * @routine C2:1599 WorldScriptFadeIn
 *
 * WHAT IT DOES: Starts to make the picture light.
 */
WorldScriptGoes WorldStepFadeIn(WorldObject *object, const WorldStep *step)
{
    (void)object;
    return start(OBJECT_FADE_IN, step);
}

/*
 * @routine C2:15A7 WorldScriptIntoBlocks
 *
 * WHAT IT DOES: Starts to dissolve layers into blocks.
 */
WorldScriptGoes WorldStepIntoBlocks(WorldObject *object, const WorldStep *step)
{
    (void)object;
    return start(OBJECT_INTO_BLOCKS, step);
}

/*
 * @routine C2:15B5 WorldScriptFromBlocks
 *
 * WHAT IT DOES: Starts to make layers clear again.
 */
WorldScriptGoes WorldStepFromBlocks(WorldObject *object, const WorldStep *step)
{
    (void)object;
    return start(OBJECT_FROM_BLOCKS, step);
}

/* ---- dark and light ---- */

/* Whether an object of a kind, other than this one, has begun its work. */
static bool another_works(const WorldObject *object, WorldObjectKind kind)
{
    for (unsigned n = 0; n < WORLD_OBJECTS; n++) {
        const WorldObject *other = &world_objects[n];

        if (other != object && other->kind == kind && other->state == AT_WORK) {
            return true;
        }
    }
    return false;
}

/* Whether the frames of a step are over. */
static bool step_is_due(WorldObject *object)
{
    if (object->frames < object->numbers[NUMBER_FRAMES]) {
        return false;
    }
    object->frames = 0;
    return true;
}

/*
 * @routine C2:20A2 WorldFadeOutRun
 * @routine C2:20AF WorldFadeOutStart
 * @routine C2:20DF WorldFadeOutStep
 *
 * WHAT IT DOES: The object that makes the picture darker step by step, or dark at once. There is one at a time.
 */
bool WorldFadeOutRun(WorldObject *object)
{
    if (object->state == 0) {
        if (another_works(object, OBJECT_FADE_OUT)) {
            return true;
        }
        object->state = AT_WORK;
    }
    if (object->numbers[NUMBER_FRAMES] == 0) {
        picture.brightness = 0;
        return true;
    }
    if (step_is_due(object) && picture.brightness != 0) {
        picture.brightness--;
        return picture.brightness == 0;
    }
    return picture.brightness == 0;
}

/*
 * @routine C2:2105 WorldFadeInRun
 * @routine C2:2116 WorldFadeInStart
 * @routine C2:2152 WorldFadeInScreenOn
 * @routine C2:216F WorldFadeInStep
 * @routine C2:218D WorldFadeInEnd
 *
 * WHAT IT DOES: The object that makes the picture lighter step by step, or light at once. It does nothing when the
 * picture is getting lighter or darker already, and gives up when it begins to get darker.
 */
bool WorldFadeInRun(WorldObject *object)
{
    if (another_works(object, OBJECT_FADE_OUT)) {
        return true;
    }
    if (object->state == 0) {
        if (another_works(object, OBJECT_FADE_IN)) {
            return true;
        }
        object->state = AT_WORK;
    }
    if (object->numbers[NUMBER_FRAMES] == 0) {
        picture.brightness = BRIGHTEST;
        return true;
    }
    if (step_is_due(object) && picture.brightness < BRIGHTEST) {
        picture.brightness++;
    }
    return picture.brightness == BRIGHTEST;
}

/* ---- blocks ---- */

/* The layers that are in blocks all have them of one size, 1 to LARGEST_BLOCKS dots. The object's join them. */
static unsigned size_of_blocks(void)
{
    unsigned size = 1;

    for (unsigned layer = 0; layer < LAYERS; layer++) {
        if (picture.layer[layer].mosaic > size) {
            size = picture.layer[layer].mosaic;
        }
    }
    return size;
}

static void set_blocks(const WorldObject *object, unsigned size)
{
    for (unsigned layer = 0; layer < LAYERS; layer++) {
        if (picture.layer[layer].mosaic != 0 || (object->numbers[NUMBER_LAYERS] >> layer & 1) != 0) {
            picture.layer[layer].mosaic = (u8)size;
        }
    }
}

/*
 * @routine C2:21F8 WorldIntoBlocksRun
 * @routine C2:2209 WorldIntoBlocksStart
 * @routine C2:2238 WorldIntoBlocksStep
 *
 * WHAT IT DOES: The object that makes the blocks larger by a dot a step, or as large as they get at once.
 */
bool WorldIntoBlocksRun(WorldObject *object)
{
    unsigned size = size_of_blocks();

    object->state = AT_WORK;
    if (object->numbers[NUMBER_FRAMES] == 0) {
        size = LARGEST_BLOCKS;
    } else if (step_is_due(object) && size < LARGEST_BLOCKS) {
        size++;
    }
    set_blocks(object, size);
    return size == LARGEST_BLOCKS;
}

/*
 * @routine C2:2194 WorldFromBlocksRun
 * @routine C2:21A7 WorldFromBlocksStart
 * @routine C2:21D6 WorldFromBlocksStep
 *
 * WHAT IT DOES: The object that makes the blocks smaller by a dot a step, or takes them away at once.
 */
bool WorldFromBlocksRun(WorldObject *object)
{
    unsigned size = size_of_blocks();

    object->state = AT_WORK;
    if (object->numbers[NUMBER_FRAMES] == 0) {
        size = 1;
    } else if (step_is_due(object) && size > 1) {
        size--;
    }
    set_blocks(object, size);
    return size == 1;
}
