/* epoch_shadow.c: the Epoch's shadow, and the watch for the place in the air. */
#include "world/world_craft.h"
#include "world/world_map.h"
#include "world/world_people.h"

/*
 * @routine C2:495E WorldEpochShadowRun
 * @routine C2:496B WorldEpochShadowStart
 * @routine C2:498C WorldEpochShadowFollow
 *
 * WHAT IT DOES: The Epoch's shadow goes along under it, small and far below while it flies. A world where the Epoch is
 * not has none.
 */
bool WorldEpochShadowRun(WorldObject *shadow)
{
    enum { ON_GROUND = 0x4E, IN_AIR = 0x1F, HEIGHT = 24 };
    bool flies = (game.travel.epoch_status & EPOCH_CAN_FLY) != 0 && world_map.epoch_is_up;

    if (shadow->state == 0) {
        if (!world_is(game.travel.world_of_epoch)) {
            return true;
        }
        shadow->state = 1;
        world_craft_look(shadow, true, DEPTH_IN_AIR);
    }
    world_put_object(shadow, game.travel.epoch.x, game.travel.epoch.y + (flies ? HEIGHT : -HEIGHT));
    shadow->x += world_epoch_part.x;
    shadow->y += world_epoch_part.y;
    WorldSetPicture(shadow, flies ? IN_AIR : ON_GROUND);
    WorldPictureScript(shadow);
    return false;
}

/*
 * @routine C2:49CF WorldEpochPlaceWatch
 *
 * WHAT IT DOES: Watches whether the Epoch hovers over the place that is only reached through the air, and then has its
 * name shown.
 */
bool WorldEpochPlaceWatch(WorldObject *object)
{
    enum { NAME_OF_PLACE_IN_AIR = 0x4C };

    (void)object;
    if (game.travel.by != BY_EPOCH || (game.travel.epoch_status & EPOCH_IN_TIME) != 0) {
        return false;
    }
    if (WorldThingsTouch(game.travel.epoch, &world_craft_box, game.travel.air_place, &world_craft_box)) {
        game.travel.epoch_status |= EPOCH_PLACE_BELOW;
        world_map.place_name = NAME_OF_PLACE_IN_AIR;
        game.travel.place_signs |= SIGN_ON_MARK;
    } else {
        game.travel.epoch_status &= (u8)~EPOCH_PLACE_BELOW;
        world_map.place_name = 0;
        game.travel.place_signs &= (u8)~SIGN_ON_MARK;
    }
    return false;
}
