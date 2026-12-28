/* epoch_signs.c: the signs of the eras on the dial. */
#include "world/world_craft.h"

typedef enum SignState { SIGN_BEGINS, SIGN_DARK, SIGN_LIGHTING, SIGN_LIT, SIGN_DARKENING } SignState;

/*
 * @routine C2:7143 WorldEpochSign
 * @routine C2:7156 WorldEpochSignStart
 * @routine C2:7181 WorldEpochSignDark
 * @routine C2:719F WorldEpochSignLighting
 * @routine C2:71AE WorldEpochSignLit
 * @routine C2:71CC WorldEpochSignDarkening
 *
 * WHAT IT DOES: An era's sign: it grows out of the dial when the needle comes to rest on it, and goes back when the
 * needle has gone elsewhere.
 */
bool WorldEpochSign(WorldObject *object)
{
    enum { DEPTH = 3 };
    u8 era = object->numbers[0];
    const DialSign *sign = &dial_signs[era];

    switch (object->state) {
    case SIGN_BEGINS:
        object->state = SIGN_DARK;
        world_craft_look(object, false, DEPTH);
        world_put_object(object, sign->x, sign->y);
        /* fall through */
    case SIGN_DARK:
        if (world_dial.era != era) {
            return false;
        }
        object->state = SIGN_LIGHTING;
        WorldSetPicture(object, sign->lighting);
        break;
    case SIGN_LIGHTING:
        if (object->picture_left == 0) {
            object->state = SIGN_LIT;
        }
        break;
    case SIGN_LIT:
        if (world_dial.era != era) {
            object->state = SIGN_DARKENING;
            WorldSetPicture(object, sign->darkening);
        }
        break;
    default:
        if (object->picture_left == 0) {
            object->state = SIGN_DARK;
        }
        break;
    }
    WorldPictureScript(object);
    return false;
}
