/* dactyl_leader.c: the Dactyl that the leader rides over a world map: standing, taking off, hovering, flying from
   tile to tile and landing; and its shadow. */
#include "data/world_figures_tables.h"
#include "input/pads.h"
#include "world/world_craft.h"
#include "world/world_map.h"
#include "world/world_people.h"

enum { NO_WAY = 0xFF };
enum { PALETTE = 4 };
enum { PICTURE_FLAPPING = 0x29 };

typedef enum DactylState {
    DACTYL_BEGINS, DACTYL_STANDS, DACTYL_TAKES_OFF, DACTYL_HOVERS, DACTYL_FLIES, DACTYL_LANDS
} DactylState;

/* The party looks the way the Dactyl does. */
static void party_looks_along(const WorldObject *dactyl)
{
    enum { WAY = 3 };

    game.arrival.facing = (u8)((game.arrival.facing & ~WAY) | dactyl->walk.way);
}

static bool goes_on(WorldObject *dactyl)
{
    WorldPictureScript(dactyl);
    return false;
}

/*
 * @routine C2:4F7E WorldDactylFly
 *
 * WHAT IT DOES: The Dactyl flies towards the next tile, and the picture goes along. On the tile it hovers again.
 */
static bool dactyl_flies(WorldObject *dactyl)
{
    WorldMoveObject(dactyl);
    WorldWrapPlace(dactyl);
    WorldPictureGoesAlong(dactyl);
    game.travel.dactyl = world_spot_of(dactyl);
    if (WorldAtTarget(dactyl)) {
        dactyl->state = DACTYL_HOVERS;
    }
    return goes_on(dactyl);
}

/*
 * WHAT IT DOES: The Dactyl comes down, if there is room, and says whether it does: nothing may stand on the ground or
 * be marked there, nor may the Epoch be there, nor may it be the part of the world where no craft lands. It sinks
 * from the height that it hovers at, looking down.
 */
static bool comes_down(WorldObject *dactyl)
{
    Spot place = game.travel.dactyl;

    if (!WorldDactylsCanLand()) {
        return false;
    }
    dactyl->y -= DACTYL_HEIGHT * WORLD_DOT;
    WorldObjectSpeedFor48Frames(dactyl, place);
    dactyl->frames = 0;
    dactyl->walk.way = WAY_DOWN;
    WorldSetPicture(dactyl, PICTURE_FLAPPING);
    party_looks_along(dactyl);
    world_map.dactyl_is_up = false;
    game.travel.dactyl_status |= DACTYLS_COME_DOWN;
    dactyl->state = DACTYL_LANDS;
    return true;
}

/* What the pad asks but for landing: the way to fly, or NO_WAY. A button that leads elsewhere changes the main loop's
   state. */
static u8 dactyl_orders(void)
{
    Buttons held = buttons.held;

    if ((held & BUTTON_X) != 0) {
        world_map.main_state = WORLD_OPENS_MENU;
        return NO_WAY;
    }
    if ((held & BUTTON_SELECT) != 0) {
        world_map.main_state = WORLD_OPENS_ERA_MAP;
        return NO_WAY;
    }
    if ((held & BUTTON_UP) != 0) {
        return WAY_UP;
    }
    if ((held & BUTTON_DOWN) != 0) {
        return WAY_DOWN;
    }
    if ((held & BUTTON_LEFT) != 0) {
        return WAY_LEFT;
    }
    return (held & BUTTON_RIGHT) != 0 ? WAY_RIGHT : NO_WAY;
}

/* Two dots a frame that way; on a turn it gets the picture for it, and the party looks along. */
static void sets_out(WorldObject *dactyl, u8 way)
{
    const WorldPace *pace = &world_dactyl_speeds[way];

    dactyl->x_speed = pace->x * WORLD_DOT;
    dactyl->y_speed = pace->y * WORLD_DOT;
    if (dactyl->walk.way != way) {
        dactyl->walk.way = way;
        party_looks_along(dactyl);
        WorldSetPicture(dactyl, world_dactyl_pictures[way]);
    }
}

/* Over such ground not even a Dactyl can fly. */
static bool closed_to_all(u8 ground)
{
    return (ground & GROUND_NO_WALKING) == GROUND_NO_WALKING;
}

/*
 * @routine C2:4DCF WorldDactylHover
 *
 * WHAT IT DOES: The Dactyl hovers over a tile and the pad is read: land, menu, map of the era, or fly one way.
 *
 * HOW: Where it cannot land the other buttons count. Where the way is closed even for flying it only turns. It flies on
 * in the same frame.
 */
static bool dactyl_hovers(WorldObject *dactyl)
{
    WorldGround ground;
    u8 way;

    if (world_map.main_state != WORLD_WALKS) {
        return goes_on(dactyl);
    }
    if ((buttons.held & BUTTON_A) != 0 && comes_down(dactyl)) {
        return goes_on(dactyl);
    }
    way = dactyl_orders();
    if (way == NO_WAY) {
        return goes_on(dactyl);
    }
    sets_out(dactyl, way);
    WorldTargetNextTile(dactyl);
    ground = WorldGroundRound(dactyl->walk.target_x, dactyl->walk.target_y);
    if (closed_to_all(ground.above_left) || closed_to_all(ground.above_right) || closed_to_all(ground.left)
        || closed_to_all(ground.right)) {
        world_walker_stops(dactyl);
        return goes_on(dactyl);
    }
    world_map.frames_still = 0;
    dactyl->state = DACTYL_FLIES;
    return dactyl_flies(dactyl);
}

/*
 * @routine C2:4D79 WorldDactylTakeOff
 *
 * WHAT IT DOES: The Dactyl rises for 48 frames and then hovers.
 *
 * HOW: After 8 frames it is drawn over what stands on the ground. When it is up its place is that of the tile it hovers
 * over again; its pictures have the height in them from there on.
 */
static bool dactyl_takes_off(WorldObject *dactyl)
{
    enum { ABOVE_OTHERS = 8, PICTURE_IN_AIR = 0x25 };

    if (dactyl->frames == ABOVE_OTHERS) {
        dactyl->depth = DEPTH_IN_AIR;
    }
    if (dactyl->frames < DACTYL_RISE_FRAMES) {
        WorldMoveObject(dactyl);
        WorldWrapPlace(dactyl);
        return goes_on(dactyl);
    }
    world_map.dactyl_is_up = true;
    world_walker_stops(dactyl);
    world_put_object(dactyl, game.travel.dactyl.x, game.travel.dactyl.y);
    dactyl->frames = 0;
    WorldSetPicture(dactyl, PICTURE_IN_AIR);
    party_looks_along(dactyl);
    dactyl->state = DACTYL_HOVERS;
    return dactyl_hovers(dactyl);
}

/*
 * @routine C2:4D37 WorldDactylStand
 *
 * WHAT IT DOES: The Dactyl stands on the ground until the party is up; then it takes off, half a dot a frame.
 */
static bool dactyl_stands(WorldObject *dactyl)
{
    if (game.travel.by != BY_DACTYLS) {
        return goes_on(dactyl);
    }
    game.travel.dactyl_status |= DACTYLS_UNDER_WAY;
    dactyl->x_speed = 0;
    dactyl->y_speed = -WORLD_DOT / 2;
    dactyl->frames = 0;
    WorldSetPicture(dactyl, PICTURE_FLAPPING);
    dactyl->state = DACTYL_TAKES_OFF;
    return dactyl_takes_off(dactyl);
}

/*
 * @routine C2:4FEB WorldDactylLand
 *
 * WHAT IT DOES: The Dactyl sinks to the ground and stands there. Then it is no longer under way, and the call to the
 * other two to come down is taken back.
 *
 * HOW: After 32 frames it is drawn among what stands on the ground.
 */
static bool dactyl_lands(WorldObject *dactyl)
{
    enum { AMONG_OTHERS = 32 };

    if (dactyl->frames == AMONG_OTHERS) {
        dactyl->depth = DEPTH_ON_GROUND;
    }
    if (dactyl->frames < DACTYL_SINK_FRAMES) {
        WorldMoveObject(dactyl);
        WorldWrapPlace(dactyl);
        return goes_on(dactyl);
    }
    game.travel.dactyl_status &= (u8)~(DACTYLS_UNDER_WAY | DACTYLS_COME_DOWN);
    world_walker_stops(dactyl);
    world_put_object(dactyl, game.travel.dactyl.x, game.travel.dactyl.y);
    dactyl->frames = 0;
    WorldSetPicture(dactyl, PICTURE_DACTYL_ON_GROUND);
    dactyl->state = DACTYL_STANDS;
    return goes_on(dactyl);
}

/*
 * @routine C2:4CDA WorldDactylStart
 *
 * WHAT IT DOES: Puts the leader's Dactyl on the map as it was left: standing on the ground, or hovering with the
 * party up.
 */
static bool dactyl_begins(WorldObject *dactyl)
{
    bool in_air = (game.travel.dactyl_status & DACTYLS_UNDER_WAY) != 0;

    WorldWalkerLook(dactyl, in_air ? DEPTH_IN_AIR : DEPTH_ON_GROUND, PALETTE, 0);
    world_put_object(dactyl, game.travel.dactyl.x, game.travel.dactyl.y);
    dactyl->walk.way = WAY_DOWN;
    world_map.dactyl_is_up = in_air;
    dactyl->state = in_air ? DACTYL_HOVERS : DACTYL_STANDS;
    WorldSetPicture(dactyl, in_air ? world_dactyl_pictures[WAY_DOWN] : PICTURE_DACTYL_ON_GROUND);
    return goes_on(dactyl);
}

/*
 * @routine C2:4CC5 WorldDactylRun
 *
 * WHAT IT DOES: A frame of the leader's Dactyl.
 */
bool WorldDactylRun(WorldObject *dactyl)
{
    switch ((DactylState)dactyl->state) {
    case DACTYL_BEGINS:
        return dactyl_begins(dactyl);
    case DACTYL_STANDS:
        return dactyl_stands(dactyl);
    case DACTYL_TAKES_OFF:
        return dactyl_takes_off(dactyl);
    case DACTYL_HOVERS:
        return dactyl_hovers(dactyl);
    case DACTYL_FLIES:
        return dactyl_flies(dactyl);
    case DACTYL_LANDS:
        return dactyl_lands(dactyl);
    }
    return false;
}

/*
 * @routine C2:504B WorldDactylShadowRun
 * @routine C2:5058 WorldDactylShadowStart
 * @routine C2:5068 WorldDactylShadowFollow
 *
 * WHAT IT DOES: A frame of the shadow of the leader's Dactyl, which stays with it: above its place while it is on the
 * ground, below it with another picture while it is in the air.
 */
bool WorldDactylShadowRun(WorldObject *shadow)
{
    const WorldShadow *look = &world_dactyl_shadows[world_map.dactyl_is_up];
    Spot place = world_spot_below(game.travel.dactyl, look->below);

    if (shadow->state == 0) {
        WorldWalkerLook(shadow, DEPTH_IN_AIR, 0, 0);
        shadow->state = 1;
    }
    world_put_object(shadow, place.x, place.y);
    WorldSetPicture(shadow, (u8)look->picture);
    WorldPictureScript(shadow);
    return false;
}
