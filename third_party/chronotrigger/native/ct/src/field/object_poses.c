/* object_poses.c: making an object's picture. A pose is a list of sprites, each with four tiles of the figure's set and
   its distance from the spot the figure stands on. The tiles are copied into the object's own room, and object_sprites
   gets the rest. */
#include "field/field_objects.h"

/* Whether an object is one that is drawn: in play, switched on and to be seen. */
static bool is_drawn(const FieldObject *object)
{
    return !object->out_of_play && object->drawing_state > 0 && (object->on_screen || object->in_picture);
}

/*
 * @routine C0:E687 ObjectTileCopy, C0:E534 ObjectTileCopyFlipped
 * WHAT IT DOES: Copies one tile of a figure, as it is or flipped across. A number that the figure has no tile for
 *   gives an empty one.
 */
static void copy_tile(Tile *to, Bytes figure, u16 wanted)
{
    const Tile *tiles = (const Tile *)(const void *)figure.at;
    unsigned number = wanted & POSE_TILE;

    if (number >= figure.size / sizeof *tiles) {
        *to = (Tile){ 0 };
        return;
    }
    if ((wanted & POSE_TILE_FLIPPED) == 0) {
        *to = tiles[number];
        return;
    }
    for (unsigned row = 0; row < 8; row++) {
        for (unsigned column = 0; column < 8; column++) {
            to->dots[row][column] = tiles[number].dots[row][7 - column];
        }
    }
}

/* Whether a sprite belongs to the figure's upper part. That of a small one is what is higher than 24 lines above the
   spot it stands on, or below that spot; of the others it is the first four sprites. */
static bool is_upper(const FigureLook *look, const PoseSprite *sprite, unsigned number)
{
    enum { LOWER_PART = -24 };

    if (look->size == LOOK_SMALL) {
        return sprite->dy < LOWER_PART || sprite->dy >= 0;
    }
    return number < 4;
}

/*
 * @routine C0:CDC8 ObjectPoseRestore4, C0:D124 ObjectPoseRestore8, C0:DD28 ObjectPoseRestore12
 * WHAT IT DOES: Makes the tiles and the sprites of a pose. A pose that the figure does not have changes nothing.
 * HOW: In the room that is not being shown (field_objects.h).
 */
static void make(FieldObject *object, u8 pose)
{
    unsigned number = (unsigned)(object - field_objects);
    const FigureLook *look = &object->look;
    unsigned count = look_sprites(look->size);
    const PoseSprite *sprites = figure_pose(look, pose);
    Bytes figure = block(&figure_tiles, look->figure);

    if ((pose + 1u) * count * sizeof *sprites > block(&figure_poses, look->poses).size) {
        return;
    }
    object_rooms[number].made = object_rooms[number].listed == 0 ? 1 : 0;
    for (unsigned n = 0; n < count; n++) {
        u16 first = object_tile(number, n);

        for (unsigned part = 0; part < 4; part++) {
            copy_tile(tile_at(&field_sprite_tiles, first + part / 2 * 16 + part % 2), figure, sprites[n].tiles[part]);
        }
        object_sprites[number][n] = (ObjectSprite){
            .dx = sprites[n].dx, .dy = sprites[n].dy, .upper = is_upper(look, &sprites[n], n)
        };
    }
    tiles_changed(&field_sprite_tiles, object_tile(number, 0), (count + 7) / 8 * 32);
    object->pose = pose;
    object->has_sprites = true;
}

/*
 * @routine C0:CAD9 ObjectPoseMake, C0:CBDC ObjectPoseMake4, C0:CEF5 ObjectPoseMake8, C0:D28A ObjectPoseMake8First,
 *   C0:D30D ObjectPoseMake8Second, C0:D4F7 ObjectPoseMake12, C0:E12A ObjectPoseMake24
 * WHAT IT DOES: Makes the pose an object is to show now: a fixed one, or the one of its animation's step. One that it
 *   shows already is not made again.
 * HOW: A figure of 24 sprites has a single pose, which is made whether it is seen yet or not.
 */
void ObjectPoseMake(FieldObject *object)
{
    u8 pose;

    object->pose_waits = false;
    if (object->look.size == LOOK_HUGE) {
        pose = 0;
    } else if (!is_drawn(object)) {
        return;
    } else if (object->animation_kind == ANIMATE_STILL) {
        pose = object->fixed_pose;
    } else {
        pose = ObjectPoseLookUp(object);
    }
    if (pose != NO_POSE && (pose != object->pose || !object->has_sprites)) {
        make(object, pose);
    }
}

/*
 * @routine C0:CB0A ObjectPoseRestore
 * WHAT IT DOES: Makes the tiles and sprites of the pose an object has, wherever its animation is.
 */
void ObjectPoseRestore(FieldObject *object)
{
    if (is_drawn(object) && object->pose != NO_POSE) {
        make(object, object->pose);
    }
}
