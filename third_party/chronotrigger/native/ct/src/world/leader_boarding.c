/* leader_boarding.c: the leader gets on a craft and off again: the walk to the Epoch or the Dactyls, down or up first
   and then across, and the step out of it where it stands. */
#include "world/world_map.h"
#include "world/world_people.h"

typedef enum LeaderBoarding { BOARDING_BEGINS, WALKS_DOWN, WALKS_ACROSS, IS_ABOARD } LeaderBoarding;

/*
 * @routine C2:3AB1 WorldCraftCountBoarder
 * @routine C2:3AC2 WorldCraftCountNone
 * @routine C2:3AC3 WorldEpochCountBoarder
 * @routine C2:3AC7 WorldDactylCountBoarder
 *
 * WHAT IT DOES: One more member of the party is aboard the craft.
 */
void WorldCraftCountBoarder(void)
{
    if (game.travel.craft == BY_EPOCH) {
        game.travel.epoch_status++;
    } else if (game.travel.craft == BY_DACTYLS) {
        game.travel.dactyl_status++;
    }
}

/* Moves, and the party's place and the picture go along. */
static void leader_moves(WorldObject *leader)
{
    WorldMoveObject(leader);
    WorldWrapPlace(leader);
    game.travel.walkers[0] = world_spot_of(leader);
    WorldPartyTileFromPlace();
    WorldPictureGoesAlong(leader);
}

/* The leader turns that way and walks; in line with the craft there is nowhere to go. */
static void leader_heads(WorldObject *leader, int distance, u8 back, u8 forth)
{
    if (distance == 0) {
        world_walker_stops(leader);
    } else {
        leader->walk.way = distance < 0 ? back : forth;
        WorldWalkerSpeed(leader, leader->walk.way);
    }
    WorldWalkerShowWalking(leader, game.march[0]);
}

/*
 * @routine C2:3837 WorldLeaderBoardVertical
 *
 * WHAT IT DOES: The leader walks up or down until level with the craft, and then turns towards it.
 */
static bool walks_down(WorldObject *leader)
{
    leader_moves(leader);
    if (world_whole(leader->y) == leader->walk.target_y) {
        leader->state = WALKS_ACROSS;
        leader_heads(leader, world_way_across(world_whole(leader->x), leader->walk.target_x), WAY_LEFT, WAY_RIGHT);
    }
    WorldPictureScript(leader);
    return false;
}

/*
 * @routine C2:38C5 WorldLeaderBoardAcross
 *
 * WHAT IT DOES: The leader walks across to the craft and gets on.
 */
static bool walks_across(WorldObject *leader)
{
    leader_moves(leader);
    if (world_whole(leader->x) == leader->walk.target_x) {
        leader->state = IS_ABOARD;
        WorldCraftCountBoarder();
    }
    WorldPictureScript(leader);
    return false;
}

/*
 * @routine C2:37BD WorldLeaderBoardStart
 * @routine C2:37D2 WorldLeaderBoardNoCraft
 * @routine C2:37D8 WorldLeaderBoardEpoch
 * @routine C2:37E8 WorldLeaderBoardDactyl
 * @routine C2:37F6 WorldLeaderBoardSetOut
 *
 * WHAT IT DOES: The leader sets out for the craft, up or down first. The first step is done at once.
 */
static bool boarding_begins(WorldObject *leader)
{
    Spot craft = game.travel.craft == BY_EPOCH ? game.travel.epoch : game.travel.dactyl;

    leader->walk.target_x = (s16)craft.x;
    leader->walk.target_y = (s16)craft.y;
    leader->state = WALKS_DOWN;
    leader_heads(leader, world_way_down(world_whole(leader->y), craft.y), WAY_UP, WAY_DOWN);
    return walks_down(leader);
}

/*
 * @routine C2:3489 WorldLeaderBoards
 * @routine C2:391A WorldLeaderAboard
 *
 * WHAT IT DOES: The leader on the way to a craft to get on. Aboard, the leader is not seen and waits for the followers.
 */
bool WorldLeaderBoards(WorldObject *leader)
{
    switch ((LeaderBoarding)leader->state) {
    case BOARDING_BEGINS:
        return boarding_begins(leader);
    case WALKS_DOWN:
        return walks_down(leader);
    case WALKS_ACROSS:
        return walks_across(leader);
    case IS_ABOARD:
        break;
    }
    return false;
}

/*
 * @routine C2:349B WorldLeaderLeavesCraft
 * @routine C2:34AB WorldLeaderLeavesNothing
 * @routine C2:34AD WorldLeaderLeavesEpoch
 * @routine C2:34CD WorldLeaderLeavesDactyl
 * @routine C2:34EB WorldLeaderOnGround
 *
 * WHAT IT DOES: The leader steps out of the craft, right where it stands, looks down and is the party's place again.
 * There is one aboard less.
 */
bool WorldLeaderLeavesCraft(WorldObject *leader)
{
    Spot place;

    if (game.travel.craft == BY_EPOCH) {
        place = game.travel.epoch;
        game.travel.epoch_status--;
    } else if (game.travel.craft == BY_DACTYLS) {
        place = game.travel.dactyl;
        game.travel.dactyl_status--;
    } else {
        return false;
    }
    leader->state = 0;
    world_put_object(leader, place.x, place.y);
    game.travel.walkers[0] = place;
    leader->numbers[NUMBER_STEPS] = 0;
    game.arrival.facing = WAY_DOWN;
    WorldPartyTileFromPlace();
    return false;
}
