/* follower_walk.c: the two followers on a world map. Each walks after the leader along the trail of places where the
   leader has been, in at most two straight legs, and stops when near enough. */
#include <stdlib.h>

#include "world/world_map.h"
#include "world/world_people.h"
#include "world/world_scripts.h"

enum { TILE = 8, PLAN_FRAMES = 8 };

/* The states on foot: by the pad, and led by a script. */
typedef enum FollowerByPad { FOLLOWER_BEGINS, FOLLOWER_WAITS, FOLLOWER_WALKS } FollowerByPad;
typedef enum FollowerByScript { WAITS_FOR_SCRIPT, FOLLOWS_SCRIPT, SCRIPT_IS_OVER } FollowerByScript;

static u8 character_of(const WorldObject *follower)
{
    return game.march[world_which(follower)];
}

/*
 * @routine C2:416C WorldFollowerShowStanding
 *
 * WHAT IT DOES: The follower stands, the way it looks.
 */
void WorldFollowerShowStanding(WorldObject *follower)
{
    WorldWalkerShowStanding(follower, character_of(follower));
}

/* ---- the way to a target ---- */

/*
 * @routine C2:4138 WorldFollowerGoAcross
 * @routine C2:4152 WorldFollowerGoVertical
 * @routine C2:40E4 WorldFollowerTurn
 * @routine C2:4184 WorldFollowerShowWalking
 *
 * WHAT IT DOES: The follower goes one leg of its way, a dot a frame, and looks that way.
 */
static void begin_leg(WorldObject *follower, bool across)
{
    const WorldWalk *walk = &follower->walk;
    u8 way;

    if (across) {
        way = world_way_across(world_whole(follower->x), walk->target_x) < 0 ? WAY_LEFT : WAY_RIGHT;
    } else {
        way = world_way_down(world_whole(follower->y), walk->target_y) < 0 ? WAY_UP : WAY_DOWN;
    }
    world_map.frames_idle[world_which(follower)] = 0;
    WorldWalkerSpeed(follower, way);
    WorldWalkerTurn(follower, way, character_of(follower));
}

/*
 * @routine C2:4125 WorldFollowerFirstLeg
 *
 * WHAT IT DOES: The follower sets out on the first leg of the way that was planned.
 */
void WorldFollowerSetsOut(WorldObject *follower)
{
    begin_leg(follower, follower->walk.across_first);
}

static bool goes_across(const WorldObject *follower)
{
    return follower->x_speed != 0;
}

/*
 * WHAT IT DOES: A frame of the way. At the end of the first leg the follower turns to the second one, if there is one.
 * True: it stands at the end of the last one already.
 */
bool WorldFollowerWalks(WorldObject *follower)
{
    WorldWalk *walk = &follower->walk;
    bool across = goes_across(follower);
    bool there = across ? world_whole(follower->x) == walk->target_x : world_whole(follower->y) == walk->target_y;

    if (!there) {
        WorldMoveObject(follower);
        WorldWrapPlace(follower);
        return false;
    }
    walk->legs--;
    if (walk->legs == 0) {
        return true;
    }
    begin_leg(follower, !across);
    return false;
}

/* ---- after the leader ---- */

/*
 * @routine C2:3EE1 WorldFollowerNearFirst
 * @routine C2:3F27 WorldFollowerNearSecond
 *
 * WHAT IT DOES: Says whether a follower is near enough to the leader to stay where it is: 16 dots on every side for the
 * first, 32 for the second, also across the world's edge.
 */
static bool is_near(const WorldObject *follower)
{
    enum { NEAR = 16 };
    int reach = NEAR * (int)world_which(follower);
    Spot leader = game.travel.walkers[0];

    return abs(world_way_across(world_whole(follower->x), leader.x)) <= reach
        && abs(world_way_down(world_whole(follower->y), leader.y)) <= reach;
}

/*
 * @routine C2:3F6D WorldFollowerTargetTrail
 *
 * WHAT IT DOES: The follower's target becomes a place where the leader has been: the newest one for the first follower,
 * the one before it for the second.
 */
void WorldFollowerTargetTrail(WorldObject *follower)
{
    Spot place = WorldTrailPlace(world_which(follower));

    follower->walk.target_x = (s16)place.x;
    follower->walk.target_y = (s16)place.y;
}

/*
 * @routine C2:3CDA WorldFollowerAcross
 * @routine C2:3D3B WorldFollowerVertical
 *
 * WHAT IT DOES: A frame of the follower on its way. At its end the follower stands.
 */
static bool follower_walks(WorldObject *follower)
{
    if (WorldFollowerWalks(follower)) {
        follower->state = FOLLOWER_WAITS;
        WorldFollowerShowStanding(follower);
    }
    WorldPictureScript(follower);
    return false;
}

/*
 * @routine C2:3C39 WorldFollowerWait
 *
 * WHAT IT DOES: A follower stands and, when the leader has gone too far ahead, sets out after.
 *
 * HOW: Every 8 frames it is looked how far away the leader is. The target is then a place on the trail, the way there
 * is planned, and its first step is done at once.
 */
static bool follower_waits(WorldObject *follower)
{
    enum { FIRST_PICTURE_WAITING = 0xA3 };
    unsigned which = world_which(follower);

    if (follower->frames >= PLAN_FRAMES) {
        follower->frames = 0;
        if (!is_near(follower)) {
            WorldFollowerTargetTrail(follower);
            WorldFollowerPlan(follower);
            WorldFollowerSetsOut(follower);
            follower->state = FOLLOWER_WALKS;
            return follower_walks(follower);
        }
    }
    WorldWalkerIdles(follower, which, (u8)(FIRST_PICTURE_WAITING + which - 1));
    WorldPictureScript(follower);
    return false;
}

/*
 * @routine C2:3BC2 WorldFollowerFootStart
 *
 * WHAT IT DOES: Puts a follower on the map, on foot, at the party's place, with the tiles and colours of its own.
 */
static bool follower_begins(WorldObject *follower)
{
    enum { LEADER_PALETTE = 4, WAY = 3, MEMBER_TILES = 32 };
    unsigned which = world_which(follower);
    Spot place = game.travel.walkers[0];

    WorldWalkerLook(follower, WorldWalkerDepth(), (u8)(LEADER_PALETTE + which), (u16)(MEMBER_TILES * which));
    world_put_object(follower, place.x, place.y);
    world_walker_stops(follower);
    follower->frames = 0;
    follower->walk.way = game.arrival.facing & WAY;
    follower->numbers[NUMBER_STEPS] = 0;
    WorldFollowerShowStanding(follower);
    follower->state = FOLLOWER_WAITS;
    return follower_waits(follower);
}

/* On its way a follower plans anew after 8 frames, as soon as it stands on a whole tile. */
static bool plans_anew(const WorldObject *follower)
{
    int place = world_whole(goes_across(follower) ? follower->x : follower->y);

    return follower->frames >= PLAN_FRAMES && place % TILE == 0;
}

static bool follower_by_pad(WorldObject *follower)
{
    switch ((FollowerByPad)follower->state) {
    case FOLLOWER_BEGINS:
        return follower_begins(follower);
    case FOLLOWER_WAITS:
        return follower_waits(follower);
    case FOLLOWER_WALKS:
        if (plans_anew(follower)) {
            follower->state = FOLLOWER_WAITS;
            return follower_waits(follower);
        }
        return follower_walks(follower);
    }
    return false;
}

/* ---- led by a script ---- */

/*
 * @routine C2:3D9C WorldFollowerScriptStart
 * @routine C2:3DC1 WorldFollowerScriptRun
 * @routine C2:3DE3 WorldFollowerScriptDone
 *
 * WHAT IT DOES: A script leads the party: as soon as it has named the follower's own script, the follower follows that.
 * When it is over the follower waits until the pad leads again.
 */
static bool follower_by_script(WorldObject *follower)
{
    unsigned which = world_which(follower);

    switch ((FollowerByScript)follower->state) {
    case WAITS_FOR_SCRIPT:
        if (world_map.walker_scripts[which] == NO_WORLD_STEP) {
            return false;
        }
        follower->step = world_map.walker_scripts[which];
        follower->wait = 0;
        follower->command_state = 0;
        follower->state = WorldRunScript(follower) ? SCRIPT_IS_OVER : FOLLOWS_SCRIPT;
        break;
    case FOLLOWS_SCRIPT:
        if (WorldRunScript(follower)) {
            follower->state = SCRIPT_IS_OVER;
        }
        game.travel.walkers[which] = world_spot_of(follower);
        break;
    case SCRIPT_IS_OVER:
        break;
    }
    return false;
}

/*
 * @routine C2:3B1B WorldFollowerOnFoot
 *
 * WHAT IT DOES: A follower on foot, behind the leader or led by a script. While the main loop is busy with something
 * else the follower stands.
 */
static bool follower_on_foot(WorldObject *follower)
{
    if (world_map.main_state != WORLD_WALKS && world_map.main_state != WORLD_BEGINS) {
        WorldFollowerShowStanding(follower);
        WorldPictureScript(follower);
        return false;
    }
    return game.travel.guidance == LED_BY_PAD ? follower_by_pad(follower) : follower_by_script(follower);
}

/*
 * @routine C2:3AE2 WorldFollowerRun
 * @routine C2:3B68 WorldFollowerNothing
 *
 * WHAT IT DOES: A frame of a follower: what suits who has the pad now. On a craft there is nothing for it to do.
 */
bool WorldFollowerRun(WorldObject *follower)
{
    const WorldTravel *travel = &game.travel;

    if (!member_there(world_which(follower))) {
        return false;
    }
    if (travel->by != travel->by_before || travel->guidance != travel->guidance_before) {
        follower->state = 0;
    }
    switch ((WorldTravelBy)travel->by) {
    case BY_FOOT:
        return follower_on_foot(follower);
    case BY_NOTHING:
    case BY_EPOCH:
    case BY_DACTYLS:
        break;
    case BY_GETTING_ON:
        return WorldFollowerBoards(follower);
    case BY_GETTING_OFF:
        return WorldFollowerLeavesCraft(follower);
    }
    return false;
}
