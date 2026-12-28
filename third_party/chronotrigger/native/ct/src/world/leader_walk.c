/* leader_walk.c: the party's leader on a world map: walking by the pad, standing still, and led by a script. */
#include "input/pads.h"
#include "world/world_map.h"
#include "world/world_people.h"
#include "world/world_scripts.h"

enum { NO_WAY = 0xFF };

/* The states on foot: by the pad, and led by a script. */
typedef enum LeaderByPad { LEADER_BEGINS, LEADER_STANDS, LEADER_STEPS } LeaderByPad;
typedef enum LeaderByScript { WAITS_FOR_SCRIPT, FOLLOWS_SCRIPT, SCRIPT_IS_OVER } LeaderByScript;

/*
 * @routine C2:36ED WorldLeaderStep
 *
 * WHAT IT DOES: The leader walks towards the next tile, a dot a frame, and the picture goes along. On the tile the
 * place goes into the trail for the followers, and the leader stands again. When the tile is marked, it is to be
 * looked what is there.
 */
static bool leader_steps(WorldObject *leader)
{
    WorldMoveObject(leader);
    WorldWrapPlace(leader);
    WorldPictureGoesAlong(leader);
    WorldPictureScript(leader);
    game.travel.walkers[0] = world_spot_of(leader);
    WorldPartyTileFromPlace();
    if (!WorldAtTarget(leader)) {
        return false;
    }
    WorldTrailAdd(leader);
    leader->state = LEADER_STANDS;
    if (WorldGroundIsMarked(WorldGroundRound(leader->walk.target_x, leader->walk.target_y))) {
        game.travel.place_signs |= SIGN_LOOK | SIGN_ON_MARK;
    } else {
        game.travel.place_signs &= (u8)~SIGN_ON_MARK;
    }
    return false;
}

/* What the pad asks of a leader who stands: the way to walk, or NO_WAY. A button that leads elsewhere changes the main
   loop's state. */
static u8 leader_orders(void)
{
    enum { MEMBERS_CAN_CHANGE = 0x49 };
    Buttons held = buttons.held;

    if ((held & BUTTON_A) != 0 && world_map.exit_found != NOTHING_FOUND) {
        world_map.main_state = WORLD_ENTERS;
        return NO_WAY;
    }
    if ((held & BUTTON_X) != 0) {
        world_map.main_state = WORLD_OPENS_MENU;
        return NO_WAY;
    }
    if ((held & BUTTON_Y) != 0 && game.story[STORY_PROGRESS] >= MEMBERS_CAN_CHANGE) {
        world_map.main_state = WORLD_OPENS_EXCHANGE;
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

/*
 * @routine C2:3567 WorldLeaderStand
 *
 * WHAT IT DOES: The leader stands on a tile and the pad is read: a direction sets out for the next tile, a button
 * enters the place, opens a menu or shows the map of the era.
 *
 * HOW: To enter there has to be an exit underfoot; for changing members the story has to have come far enough. When the
 * next tile is not free the leader only turns that way. A step begins in the same frame.
 */
static bool leader_stands(WorldObject *leader)
{
    enum { PICTURE_WAITING = 0xA2 };
    u8 way;

    if (world_map.main_state != WORLD_WALKS) {
        WorldPictureScript(leader);
        return false;
    }
    way = leader_orders();
    if (way == NO_WAY) {
        WorldWalkerIdles(leader, 0, PICTURE_WAITING);
        WorldPictureScript(leader);
        return false;
    }
    world_map.frames_idle[0] = 0;
    WorldWalkerSpeed(leader, way);
    WorldTargetNextTile(leader);
    if (WorldGroundBlocksWalking(WorldGroundRound(leader->walk.target_x, leader->walk.target_y))) {
        world_walker_stops(leader);
        leader->walk.way = way;
        WorldWalkerShowStanding(leader, game.march[0]);
        WorldPictureScript(leader);
        return false;
    }
    WorldWalkerTurn(leader, way, game.march[0]);
    world_map.frames_still = 0;
    leader->state = LEADER_STEPS;
    return leader_steps(leader);
}

/*
 * @routine C2:34F8 WorldLeaderFootStart
 *
 * WHAT IT DOES: Puts the leader on the map, on foot, at the party's place, standing, with the followers in the same
 * place. On a marked tile it is to be looked what is there.
 */
static bool leader_begins(WorldObject *leader)
{
    enum { PALETTE = 4, WAY = 3 };
    Spot place = game.travel.walkers[0];

    WorldWalkerLook(leader, WorldWalkerDepth(), PALETTE, 0);
    world_put_object(leader, place.x, place.y);
    world_walker_stops(leader);
    WorldPartyTileFromPlace();
    leader->numbers[NUMBER_STEPS] = 0;
    leader->walk.way = game.arrival.facing & WAY;
    WorldTrailFill();
    WorldWalkerShowStanding(leader, game.march[0]);
    if (WorldGroundIsMarked(WorldGroundRound(place.x, place.y))) {
        game.travel.place_signs |= SIGN_LOOK | SIGN_ON_MARK;
    }
    leader->state = LEADER_STANDS;
    return leader_stands(leader);
}

static bool leader_by_pad(WorldObject *leader)
{
    switch ((LeaderByPad)leader->state) {
    case LEADER_BEGINS:
        return leader_begins(leader);
    case LEADER_STANDS:
        return leader_stands(leader);
    case LEADER_STEPS:
        return leader_steps(leader);
    }
    return false;
}

/*
 * @routine C2:3772 WorldLeaderScriptStart
 * @routine C2:37A1 WorldLeaderScriptRun
 * @routine C2:37BB WorldLeaderScriptDone
 *
 * WHAT IT DOES: A script leads the party: as soon as it has named the leader's own script, the leader follows that, and
 * the party's place goes with the leader. When it is over the leader waits until the pad leads again.
 */
static bool leader_by_script(WorldObject *leader)
{
    switch ((LeaderByScript)leader->state) {
    case WAITS_FOR_SCRIPT:
        if (world_map.walker_scripts[0] == NO_WORLD_STEP) {
            return false;
        }
        leader->step = world_map.walker_scripts[0];
        leader->wait = 0;
        leader->command_state = 0;
        leader->state = WorldRunScript(leader) ? SCRIPT_IS_OVER : FOLLOWS_SCRIPT;
        break;
    case FOLLOWS_SCRIPT:
        if (WorldRunScript(leader)) {
            leader->state = SCRIPT_IS_OVER;
        }
        game.travel.walkers[0] = world_spot_of(leader);
        break;
    case SCRIPT_IS_OVER:
        break;
    }
    return false;
}

/*
 * @routine C2:3439 WorldLeaderOnFoot
 *
 * WHAT IT DOES: The leader on foot, by the pad or by a script. While the main loop is busy with something else only the
 * picture goes on.
 */
static bool leader_on_foot(WorldObject *leader)
{
    if (world_map.main_state != WORLD_WALKS && world_map.main_state != WORLD_BEGINS) {
        WorldPictureScript(leader);
        return false;
    }
    return game.travel.guidance == LED_BY_PAD ? leader_by_pad(leader) : leader_by_script(leader);
}

/*
 * @routine C2:3404 WorldLeaderRun
 * @routine C2:346D WorldLeaderInEpoch
 * @routine C2:3479 WorldLeaderNothing
 * @routine C2:347B WorldLeaderOnDactyl
 *
 * WHAT IT DOES: A frame of the leader: what suits who has the pad now, the leader, the Epoch or a Dactyl. On a craft
 * the party's place is that of the craft.
 */
bool WorldLeaderRun(WorldObject *leader)
{
    const WorldTravel *travel = &game.travel;

    if (!member_there(0)) {
        return false;
    }
    if (travel->by != travel->by_before || travel->guidance != travel->guidance_before) {
        leader->state = 0;
    }
    switch ((WorldTravelBy)travel->by) {
    case BY_FOOT:
        return leader_on_foot(leader);
    case BY_NOTHING:
        break;
    case BY_EPOCH:
        game.travel.walkers[0] = travel->epoch;
        break;
    case BY_DACTYLS:
        game.travel.walkers[0] = travel->dactyl;
        break;
    case BY_GETTING_ON:
        return WorldLeaderBoards(leader);
    case BY_GETTING_OFF:
        return WorldLeaderLeavesCraft(leader);
    }
    return false;
}
