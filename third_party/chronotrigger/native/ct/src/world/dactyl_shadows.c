/* dactyl_shadows.c: the shadows of the two Dactyls that carry the followers: above them on the ground, below them in
   the air. */
#include "world/world_map.h"
#include "world/world_people.h"

enum { PICTURE_ON_GROUND = 0x4E, PICTURE_IN_AIR = 0x1F };
/* How far below its Dactyl a shadow is in the air; and how far above the leader's, where all three stand, on the
   ground. */
enum { BELOW = 24, ABOVE = 24 };

typedef enum ShadowState { SHADOW_BEGINS, SHADOW_WAITS, SHADOW_RISES, SHADOW_IN_AIR, SHADOW_SINKS } ShadowState;

static Spot place_on_ground(void)
{
    return world_spot_below(game.travel.dactyl, -ABOVE);
}

static void put_on_ground(WorldObject *shadow)
{
    Spot place = place_on_ground();

    world_put_object(shadow, place.x, place.y);
    WorldSetPicture(shadow, PICTURE_ON_GROUND);
}

/* To its place below its Dactyl, to the fraction of a dot. */
static void go_along(WorldObject *shadow)
{
    const WorldExactPlace *wing = &world_wings_exact[world_which(shadow) - 1];

    shadow->x = wing->x;
    shadow->y = wing->y + BELOW * WORLD_DOT;
    WorldWrapPlace(shadow);
}

/*
 * @routine C2:556D WorldWingShadowFollow
 *
 * WHAT IT DOES: The shadow stays below its Dactyl in the air. When the Dactyls are called down it leaves for the
 * ground, where it is in 48 frames.
 */
static bool shadow_in_air(WorldObject *shadow)
{
    if ((game.travel.dactyl_status & DACTYLS_COME_DOWN) == 0) {
        go_along(shadow);
        WorldPictureScript(shadow);
        return false;
    }
    shadow->y -= (BELOW + ABOVE) * WORLD_DOT;
    WorldObjectSpeedFor48Frames(shadow, place_on_ground());
    shadow->frames = 0;
    WorldSetPicture(shadow, PICTURE_ON_GROUND);
    WorldPictureScript(shadow);
    shadow->state = SHADOW_SINKS;
    return false;
}

/*
 * @routine C2:5542 WorldWingShadowTakeOff
 *
 * WHAT IT DOES: The shadow goes along with its rising Dactyl for 48 frames, and is then below it.
 */
static bool shadow_rises(WorldObject *shadow)
{
    if (shadow->frames < DACTYL_RISE_FRAMES) {
        WorldMoveObject(shadow);
        WorldWrapPlace(shadow);
        WorldPictureScript(shadow);
        return false;
    }
    world_walker_stops(shadow);
    go_along(shadow);
    WorldSetPicture(shadow, PICTURE_IN_AIR);
    shadow->state = SHADOW_IN_AIR;
    return shadow_in_air(shadow);
}

/*
 * @routine C2:550E WorldWingShadowStand
 *
 * WHAT IT DOES: The shadow waits on the ground, unseen, until the party is up on the Dactyls; then it sets out with its
 * own, half a dot a frame up and to that one's side.
 */
static bool shadow_waits(WorldObject *shadow)
{
    if (game.travel.by != BY_DACTYLS) {
        return false;
    }
    shadow->x_speed = world_which(shadow) == 1 ? WORLD_DOT / 2 : -WORLD_DOT / 2;
    shadow->y_speed = -WORLD_DOT / 2;
    shadow->frames = 0;
    shadow->state = SHADOW_RISES;
    return shadow_rises(shadow);
}

/*
 * @routine C2:54A7 WorldWingShadowStart
 *
 * WHAT IT DOES: Puts the shadow on the map: below its Dactyl if that is in the air, else where all three stand.
 */
static bool shadow_begins(WorldObject *shadow)
{
    WorldWalkerLook(shadow, DEPTH_IN_AIR, 0, 0);
    if ((game.travel.dactyl_status & DACTYLS_UNDER_WAY) != 0) {
        go_along(shadow);
        WorldSetPicture(shadow, PICTURE_IN_AIR);
        shadow->state = SHADOW_IN_AIR;
        return false;
    }
    put_on_ground(shadow);
    shadow->state = SHADOW_WAITS;
    return shadow_waits(shadow);
}

/*
 * @routine C2:55D1 WorldWingShadowSink
 *
 * WHAT IT DOES: The shadow goes to its place on the ground, and waits there.
 */
static bool shadow_sinks(WorldObject *shadow)
{
    if (shadow->frames < DACTYL_SINK_FRAMES) {
        WorldMoveObject(shadow);
        WorldWrapPlace(shadow);
    } else {
        world_walker_stops(shadow);
        world_put_object(shadow, shadow->walk.target_x, shadow->walk.target_y);
        shadow->state = SHADOW_WAITS;
    }
    WorldPictureScript(shadow);
    return false;
}

/*
 * @routine C2:5494 WorldWingShadowRun
 *
 * WHAT IT DOES: A frame of the shadow of a follower's Dactyl.
 */
bool WorldWingShadowRun(WorldObject *shadow)
{
    switch ((ShadowState)shadow->state) {
    case SHADOW_BEGINS:
        return shadow_begins(shadow);
    case SHADOW_WAITS:
        return shadow_waits(shadow);
    case SHADOW_RISES:
        return shadow_rises(shadow);
    case SHADOW_IN_AIR:
        return shadow_in_air(shadow);
    case SHADOW_SINKS:
        return shadow_sinks(shadow);
    }
    return false;
}
