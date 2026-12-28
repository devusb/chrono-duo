/* object_pictures.c: the picture scripts of the objects, and an object's movement. */
#include "world/world_map.h"
#include "world/world_objects.h"
#include "world/world_scripts.h"

/*
 * @routine C2:1CDA WorldSetPicture
 *
 * WHAT IT DOES: Gives an object a picture script by its number, from the start.
 */
void WorldSetPicture(WorldObject *object, u8 number)
{
    object->picture_step = world_picture_scripts[number];
    object->picture_left = 0;
}

/* A frame of a step that takes some. True: it had its last one before. A step of 0 frames stays for good. */
static bool step_is_over(WorldObject *object, const WorldPictureStep *step)
{
    if (object->picture_left == 0) {
        object->picture_left = (u8)step->x;
        return false;
    }
    return --object->picture_left == 0;
}

/*
 * @routine C2:0E1D WorldPictureScript
 * @routine C2:0E5A WorldPictureClearField
 * @routine C2:0E6B WorldPictureCountFieldUp
 * @routine C2:0E7E WorldPictureCountFieldDown
 * @routine C2:0E91 WorldPictureGoTo
 * @routine C2:0EA3 WorldPictureShow
 * @routine C2:0EDC WorldPictureWait
 * @routine C2:0F00 WorldPictureSendTiles
 * @routine C2:0F35 WorldPictureEnd
 *
 * WHAT IT DOES: A frame of an object's picture script: shows the picture it has come to.
 *
 * HOW: Steps are done one after the other up to one that takes time. While the object is stopped its picture stays as
 * it is, and no time passes for it.
 */
void WorldPictureScript(WorldObject *object)
{
    for (;;) {
        const WorldPictureStep *step = &world_picture_steps[object->picture_step];

        switch (step->command) {
        case PICTURE_SHOW:
            if (object->stopped || !step_is_over(object, step)) {
                WorldShowPicture(object, step->to);
                return;
            }
            break;
        case PICTURE_NOTHING:
            if (!step_is_over(object, step)) {
                return;
            }
            break;
        case PICTURE_GO_TO:
            object->picture_step = step->to;
            continue;
        case PICTURE_ADD:
            WorldValueSet(object, (WorldValue)step->to, WorldValueGet(object, (WorldValue)step->to) + (s16)step->x);
            break;
        case PICTURE_CLEAR:
            WorldValueSet(object, (WorldValue)step->to, 0);
            break;
        case PICTURE_PUT_TILES: {
            const Tile *tiles = (const Tile *)(const void *)block(&world_sprite_blocks, BLOCK_MOVING_SPRITES).at;

            tiles_write(&world_sprite_tiles, step->x, tiles + step->to, step->count);
            break;
        }
        default:
            return;
        }
        object->picture_step++;
    }
}

/*
 * @routine C2:0F38 WorldMoveObject
 *
 * WHAT IT DOES: Moves an object by its speed, for a frame.
 */
void WorldMoveObject(WorldObject *object)
{
    object->x += object->x_speed;
    object->y += object->y_speed;
}
