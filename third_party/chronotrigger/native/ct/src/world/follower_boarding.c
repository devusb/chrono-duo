/* follower_boarding.c: the followers get on a craft and off again: the walk to where the leader got on, by a planned
   way of two legs, and the step out where the craft stands. */
#include "world/world_map.h"
#include "world/world_people.h"

typedef enum FollowerBoarding { BOARDING_BEGINS, WALKS_THERE, IS_ABOARD } FollowerBoarding;

/*
 * @routine C2:3E17 WorldFollowerBoardAcross
 * @routine C2:3E7B WorldFollowerBoardVertical
 *
 * WHAT IT DOES: A follower walks to the craft. When the way is done and the follower stands where the party does, it is
 * aboard; if not, it plans anew.
 */
static bool walks_there(WorldObject *follower)
{
    if (WorldFollowerWalks(follower)) {
        Spot here = world_spot_of(follower), party = game.travel.walkers[0];

        if (here.x == party.x && here.y == party.y) {
            WorldCraftCountBoarder();
            follower->state = IS_ABOARD;
        } else {
            follower->state = BOARDING_BEGINS;
            WorldFollowerShowStanding(follower);
        }
    }
    WorldPictureScript(follower);
    return false;
}

/*
 * @routine C2:3DE5 WorldFollowerBoardStart
 * @routine C2:3F94 WorldFollowerTargetParty
 *
 * WHAT IT DOES: A follower sets out for the craft: the party's place, on a whole tile, is the target. The first step is
 * done at once.
 */
static bool boarding_begins(WorldObject *follower)
{
    enum { TILE = 8 };

    follower->walk.target_x = (s16)(game.travel.walkers[0].x / TILE * TILE);
    follower->walk.target_y = (s16)(game.travel.walkers[0].y / TILE * TILE);
    WorldFollowerPlan(follower);
    WorldFollowerSetsOut(follower);
    follower->state = WALKS_THERE;
    return walks_there(follower);
}

/*
 * @routine C2:3B6A WorldFollowerBoards
 * @routine C2:3EDF WorldFollowerAboard
 *
 * WHAT IT DOES: A follower on the way to a craft to get on. Aboard, it is not seen.
 */
bool WorldFollowerBoards(WorldObject *follower)
{
    switch ((FollowerBoarding)follower->state) {
    case BOARDING_BEGINS:
        return boarding_begins(follower);
    case WALKS_THERE:
        return walks_there(follower);
    case IS_ABOARD:
        break;
    }
    return false;
}

/*
 * @routine C2:3B7C WorldFollowerLeavesCraft
 * @routine C2:3B8C WorldFollowerLeavesNothing
 * @routine C2:3B8E WorldFollowerLeavesEpoch
 * @routine C2:3BA8 WorldFollowerLeavesDactyl
 *
 * WHAT IT DOES: A follower gets off the craft: it stands where the Epoch does, or the leader's Dactyl, and there is one
 * aboard less.
 */
bool WorldFollowerLeavesCraft(WorldObject *follower)
{
    if (game.travel.craft == BY_EPOCH) {
        world_put_object(follower, game.travel.epoch.x, game.travel.epoch.y);
        game.travel.epoch_status--;
    } else if (game.travel.craft == BY_DACTYLS) {
        world_put_object(follower, game.travel.dactyl.x, game.travel.dactyl.y);
        game.travel.dactyl_status--;
    } else {
        return false;
    }
    follower->state = 0;
    return false;
}
