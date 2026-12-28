/* follower_path.c: how a follower gets to a target: a way of one or two straight legs, across first or up and down
   first, over ground that can be walked on. */
#include <stdlib.h>

#include "world/world_map.h"
#include "world/world_people.h"

enum { TILE_DOTS = 8 };

/* Which of the two ways of two legs something stands in. */
typedef struct WaysBlocked { bool across_first, down_first; } WaysBlocked;

/* Small tiles, any: the ground is asked for round the world. */
typedef struct WalkerTile { int column, row; } WalkerTile;

static bool cannot_walk(int column, int row)
{
    return (WorldReadGround(column, row) & GROUND_NO_WALKING) != 0;
}

/*
 * @routine C2:4205 WorldFollowerTryAcross
 *
 * WHAT IT DOES: Tries a leg of so many tiles to the left or right, tile by tile, and says whether it is blocked. The
 * walker's tile goes on with it.
 *
 * HOW: It is the row above the walker's place that has to be free.
 */
static bool blocked_across(WalkerTile *walker, int way)
{
    int step = way < 0 ? -1 : 1;

    for (int left = abs(way); left != 0; left--) {
        walker->column += step;
        if (cannot_walk(walker->column, walker->row - 1)) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C2:425A WorldFollowerTryVertical
 *
 * WHAT IT DOES: The same for a leg up or down, where the column before the walker's own has to be free too.
 */
static bool blocked_down(WalkerTile *walker, int way)
{
    int step = way < 0 ? -1 : 1;

    for (int left = abs(way); left != 0; left--) {
        walker->row += step;
        if (cannot_walk(walker->column - 1, walker->row - 1) || cannot_walk(walker->column, walker->row - 1)) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C2:41B5 WorldFollowerTryWays
 *
 * WHAT IT DOES: Tries both ways of two legs from one place to another, the short way round the world, and says which
 * are blocked.
 */
static WaysBlocked try_ways(Spot from, Spot to)
{
    const WalkerTile start = { from.x / TILE_DOTS, from.y / TILE_DOTS };
    int across = world_way_across(from.x / TILE_DOTS * TILE_DOTS, to.x / TILE_DOTS * TILE_DOTS) / TILE_DOTS;
    int down = world_way_down(from.y / TILE_DOTS * TILE_DOTS, to.y / TILE_DOTS * TILE_DOTS) / TILE_DOTS;
    WaysBlocked blocked;
    WalkerTile walker = start;

    blocked.across_first = blocked_across(&walker, across) || blocked_down(&walker, down);
    walker = start;
    blocked.down_first = blocked_down(&walker, down) || blocked_across(&walker, across);
    return blocked;
}

/*
 * @routine C2:3FF0 WorldFollowerPlanFree
 * @routine C2:3FA7 WorldFollowerDistance
 * @routine C2:4032 WorldFollowerPlanVerticalOnly
 * @routine C2:4037 WorldFollowerPlanAcrossOnly
 * @routine C2:403C WorldFollowerPlanVerticalThenAcross
 * @routine C2:4041 WorldFollowerPlanAcrossThenVertical
 * @routine C2:4044 WorldFollowerPlanKeep
 *
 * WHAT IT DOES: Nothing is in the way: the follower goes the longer leg first. Where the target is straight ahead there
 * is one leg only.
 */
static void plan_free(WorldObject *follower)
{
    WorldWalk *walk = &follower->walk;
    int across = abs(world_way_across(world_whole(follower->x), walk->target_x));
    int down = abs(world_way_down(world_whole(follower->y), walk->target_y));

    walk->legs = across == 0 || down == 0 ? 1 : 2;
    walk->across_first = across > down;
}

/*
 * @routine C2:3FE3 WorldFollowerPlanPick
 * @routine C2:404C WorldFollowerPlanAcrossBlocked
 * @routine C2:4056 WorldFollowerPlanVerticalBlocked
 *
 * WHAT IT DOES: Makes the plan that suits what is blocked, one of the two ways at the most.
 */
static void plan_by(WorldObject *follower, WaysBlocked blocked)
{
    if (!blocked.across_first && !blocked.down_first) {
        plan_free(follower);
        return;
    }
    follower->walk.legs = 2;
    follower->walk.across_first = blocked.down_first;
}

/*
 * @routine C2:4060 WorldFollowerPlanAlongTrail
 *
 * WHAT IT DOES: Both ways to the party are blocked: the follower goes to a place on the leader's trail instead.
 *
 * HOW: From the newest one back, the first that can be reached with two legs becomes the target. If none can, it is the
 * usual place on the trail, and the plan is made as if nothing were in the way.
 */
static void plan_along_trail(WorldObject *follower)
{
    for (unsigned back = 1; back <= TRAIL_PLACES; back++) {
        Spot place = WorldTrailPlace(back);
        WaysBlocked blocked = try_ways(world_spot_of(follower), place);

        if (!blocked.across_first || !blocked.down_first) {
            follower->walk.target_x = (s16)(place.x / TILE_DOTS * TILE_DOTS);
            follower->walk.target_y = (s16)(place.y / TILE_DOTS * TILE_DOTS);
            plan_by(follower, blocked);
            return;
        }
    }
    WorldFollowerTargetTrail(follower);
    plan_free(follower);
}

/*
 * @routine C2:3FBC WorldFollowerPlan
 *
 * WHAT IT DOES: Plans the follower's way to its target.
 *
 * HOW: What is tried is the way to where the party is, though the target may be a place on the trail.
 */
void WorldFollowerPlan(WorldObject *follower)
{
    WaysBlocked blocked = try_ways(world_spot_of(follower), game.travel.walkers[0]);

    if (blocked.across_first && blocked.down_first) {
        plan_along_trail(follower);
    } else {
        plan_by(follower, blocked);
    }
}
