/* dactyl_followers.c: the two Dactyls that carry the followers. In the air they keep their places beside the
   leader's, with a new course every four frames; on the ground they stand with it. */
#include <stdlib.h>

#include "data/world_figures_tables.h"
#include "world/world_map.h"
#include "world/world_people.h"

enum { ANY_WAY = 0xFF };                /* old_way: another than any, so that the picture is chosen anew */
enum { PICTURE_FIRST_FLAPPING = 0x6F, PICTURE_SECOND_FLAPPING = 0x74 };

typedef enum WingState { WING_BEGINS, WING_STANDS, WING_TAKES_OFF, WING_TURNS, WING_FLIES, WING_LANDS } WingState;

WorldExactPlace world_wings_exact[PARTY - 1];

/*
 * @routine C2:5605 WorldWingDactylNotePlace
 *
 * WHAT IT DOES: Notes where a follower's Dactyl is, for its shadow and for when the world opens again.
 */
static void note_place(const WorldObject *wing)
{
    unsigned n = world_which(wing) - 1;

    game.travel.wings[n] = world_spot_of(wing);
    world_wings_exact[n] = (WorldExactPlace){ wing->x, wing->y };
}

/*
 * @routine C2:5470 WorldWingDactylShowWay
 *
 * WHAT IT DOES: A follower's Dactyl gets the picture for the way it looks, if it has turned.
 */
static void show_way(WorldObject *wing)
{
    if (wing->walk.way != wing->walk.old_way) {
        WorldSetPicture(wing, world_wing_pictures[world_which(wing) - 1][wing->walk.way]);
    }
}

static void show_flapping(WorldObject *wing)
{
    WorldSetPicture(wing, world_which(wing) == 1 ? PICTURE_FIRST_FLAPPING : PICTURE_SECOND_FLAPPING);
}

/* How far an object is from its target, 16.16 dots, the short way round the world. */
static s32 left_across(const WorldObject *object)
{
    return world_way_across(world_whole(object->x), object->walk.target_x) * WORLD_DOT - (object->x & (WORLD_DOT - 1));
}

static s32 left_down(const WorldObject *object)
{
    return world_way_down(world_whole(object->y), object->walk.target_y) * WORLD_DOT - (object->y & (WORLD_DOT - 1));
}

/*
 * @routine C2:53D3 WorldObjectSpeedFor48Frames
 * @routine C2:5361 WorldWingDactylTargetLeader
 *
 * WHAT IT DOES: Gives an object a target and the speed that brings it there in 48 frames, from any distance.
 */
void WorldObjectSpeedFor48Frames(WorldObject *object, Spot to)
{
    enum { FRAMES = 48 };

    object->walk.target_x = (s16)to.x;
    object->walk.target_y = (s16)to.y;
    object->x_speed = left_across(object) / FRAMES;
    object->y_speed = left_down(object) / FRAMES;
}

/*
 * @routine C2:531D WorldWingDactylTarget
 *
 * WHAT IT DOES: The target of a follower's Dactyl is its place behind and beside the leader's, by the way the party
 * looks, on a whole tile.
 */
static void target_beside_leader(WorldObject *wing)
{
    enum { WAY = 3, TILE = 8 };
    const WorldPace *beside = &world_wing_places[game.arrival.facing & WAY][world_which(wing) - 1];

    wing->walk.target_x = (s16)(world_wrap_x(game.travel.dactyl.x + beside->x) / TILE * TILE);
    wing->walk.target_y = (s16)(world_wrap_y(game.travel.dactyl.y + beside->y) / TILE * TILE);
}

/*
 * @routine C2:5374 WorldWingDactylCourse
 * @routine C2:545C WorldWingDactylLookAlong
 *
 * WHAT IT DOES: Gives a follower's Dactyl a speed of two dots a frame straight to its target, and the look for it.
 * Within a few dots of it there is no course: it hovers, and looks the way the party does.
 */
static void take_course(WorldObject *wing)
{
    enum { AS_GOOD_AS_THERE = 4, WAY = 3 };
    enum { TWO_DOTS = WORLD_DOT * 2 / 128 };    /* a sine of 1 is 128 */
    Spot here = world_spot_of(wing), target = { (u16)wing->walk.target_x, (u16)wing->walk.target_y };
    u8 angle;

    wing->walk.old_way = wing->walk.way;
    if (abs(world_way_across(here.x, target.x)) < AS_GOOD_AS_THERE
        && abs(world_way_down(here.y, target.y)) < AS_GOOD_AS_THERE) {
        world_walker_stops(wing);
        wing->walk.way = game.arrival.facing & WAY;
        return;
    }
    angle = WorldDirectionBetween(here, target);
    wing->x_speed = WorldCosine(angle) * TWO_DOTS;
    wing->y_speed = WorldSine(angle) * TWO_DOTS;
    wing->walk.way = world_facing_of_angle[angle];
}

/* A speed that is no more than the distance left, whose sign does not count. */
static s32 held(s32 speed, s32 distance)
{
    s32 most = abs(distance);

    return speed > most ? most : speed < -most ? -most : speed;
}

/*
 * @routine C2:528A WorldWingDactylHoldSpeed
 *
 * WHAT IT DOES: Keeps a follower's Dactyl from flying past its target.
 */
static void hold_speed(WorldObject *wing)
{
    wing->x_speed = held(wing->x_speed, left_across(wing));
    wing->y_speed = held(wing->y_speed, left_down(wing));
}

static void move_and_note(WorldObject *wing)
{
    WorldMoveObject(wing);
    WorldWrapPlace(wing);
    note_place(wing);
    WorldPictureScript(wing);
}

/* A frame of a course. */
static bool wing_flies_on(WorldObject *wing)
{
    hold_speed(wing);
    move_and_note(wing);
    return false;
}

/*
 * @routine C2:51A5 WorldWingDactylHead
 *
 * WHAT IT DOES: A follower's Dactyl takes a new course: to its place beside the leader's, or, when that comes down,
 * to the ground beside it, looking down, where it is in 48 frames.
 */
static bool wing_turns(WorldObject *wing)
{
    if ((game.travel.dactyl_status & DACTYLS_COME_DOWN) != 0) {
        wing->y -= DACTYL_HEIGHT * WORLD_DOT;
        WorldObjectSpeedFor48Frames(wing, game.travel.dactyl);
        wing->frames = 0;
        wing->walk.old_way = wing->walk.way;
        wing->walk.way = WAY_DOWN;
        show_flapping(wing);
        WorldPictureScript(wing);
        wing->state = WING_LANDS;
        return false;
    }
    target_beside_leader(wing);
    take_course(wing);
    show_way(wing);
    wing->frames = 0;
    wing->state = WING_FLIES;
    return wing_flies_on(wing);
}

/*
 * @routine C2:5227 WorldWingDactylFly
 *
 * WHAT IT DOES: A follower's Dactyl flies its course for four frames, then takes a new one.
 */
static bool wing_flies(WorldObject *wing)
{
    enum { COURSE_FRAMES = 4 };

    return wing->frames < COURSE_FRAMES ? wing_flies_on(wing) : wing_turns(wing);
}

/*
 * @routine C2:514C WorldWingDactylTakeOff
 *
 * WHAT IT DOES: A follower's Dactyl rises for 48 frames and then takes its place beside the leader's.
 *
 * HOW: After 8 frames it is drawn over what stands on the ground. When it is up its pictures have the height in them,
 * and its place goes down by as much.
 */
static bool wing_takes_off(WorldObject *wing)
{
    enum { ABOVE_OTHERS = 8 };

    if (wing->frames == ABOVE_OTHERS) {
        wing->depth = DEPTH_IN_AIR;
    }
    if (wing->frames < DACTYL_RISE_FRAMES) {
        move_and_note(wing);
        return false;
    }
    wing->y += DACTYL_HEIGHT * WORLD_DOT;
    WorldWrapPlace(wing);
    world_walker_stops(wing);
    wing->walk.old_way = ANY_WAY;
    show_way(wing);
    return wing_turns(wing);
}

/*
 * @routine C2:5110 WorldWingDactylStand
 *
 * WHAT IT DOES: A follower's Dactyl stands, unseen beside the leader's, until the party is up; then it takes off: up
 * by a dot a frame, and by half a dot to the right the first, to the left the second.
 */
static bool wing_stands(WorldObject *wing)
{
    if (game.travel.by != BY_DACTYLS) {
        return false;
    }
    wing->x_speed = world_which(wing) == 1 ? WORLD_DOT / 2 : -WORLD_DOT / 2;
    wing->y_speed = -WORLD_DOT;
    wing->frames = 0;
    show_flapping(wing);
    wing->state = WING_TAKES_OFF;
    return wing_takes_off(wing);
}

/*
 * @routine C2:5249 WorldWingDactylLand
 *
 * WHAT IT DOES: A follower's Dactyl comes down where the leader's stands, and stands there too.
 */
static bool wing_lands(WorldObject *wing)
{
    if (wing->frames < DACTYL_SINK_FRAMES) {
        move_and_note(wing);
        return false;
    }
    world_walker_stops(wing);
    world_put_object(wing, wing->walk.target_x, wing->walk.target_y);
    wing->depth = DEPTH_ON_GROUND;
    WorldPictureScript(wing);
    wing->state = WING_STANDS;
    return false;
}

/*
 * @routine C2:50AC WorldWingDactylStart
 *
 * WHAT IT DOES: Puts a follower's Dactyl on the map as it was left: standing with the leader's, or in the air, where it
 * leaves the leader's for its place beside it.
 */
static bool wing_begins(WorldObject *wing)
{
    enum { LEADER_PALETTE = 4 };
    bool in_air = (game.travel.dactyl_status & DACTYLS_UNDER_WAY) != 0;

    WorldWalkerLook(wing, in_air ? DEPTH_IN_AIR : DEPTH_ON_GROUND, (u8)(LEADER_PALETTE + world_which(wing)), 0);
    world_put_object(wing, game.travel.dactyl.x, game.travel.dactyl.y);
    wing->walk.way = WAY_DOWN;
    if (!in_air) {
        WorldSetPicture(wing, PICTURE_DACTYL_ON_GROUND);
        wing->state = WING_STANDS;
        return false;
    }
    wing->walk.old_way = ANY_WAY;
    show_way(wing);
    note_place(wing);
    WorldPictureScript(wing);
    wing->state = WING_TURNS;
    return false;
}

/*
 * @routine C2:5097 WorldWingDactylRun
 *
 * WHAT IT DOES: A frame of a follower's Dactyl.
 */
bool WorldWingDactylRun(WorldObject *wing)
{
    switch ((WingState)wing->state) {
    case WING_BEGINS:
        return wing_begins(wing);
    case WING_STANDS:
        return wing_stands(wing);
    case WING_TAKES_OFF:
        return wing_takes_off(wing);
    case WING_TURNS:
        return wing_turns(wing);
    case WING_FLIES:
        return wing_flies(wing);
    case WING_LANDS:
        return wing_lands(wing);
    }
    return false;
}
