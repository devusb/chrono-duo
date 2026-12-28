/* epoch_flight.c: the Epoch on a world: it stands, takes off, hovers over a tile, flies to the next and lands. */
#include "data/world_figures_tables.h"
#include "input/pads.h"
#include "sound/sound.h"
#include "world/world_craft.h"
#include "world/world_effects.h"
#include "world/world_map.h"
#include "world/world_people.h"

enum { ON_GROUND_WITH_WINGS = 0x18, TAKING_OFF = 0x19, LANDING = 0x1A };
enum { RISE_FRAMES = 48, SINK_FRAMES = 49, HEIGHT = 24, WAY_BITS = 3 };

static bool can_fly(void)
{
    return (game.travel.epoch_status & EPOCH_CAN_FLY) != 0;
}

static void party_looks_along(const WorldObject *epoch)
{
    game.arrival.facing = (u8)((game.arrival.facing & ~WAY_BITS) | epoch->walk.way);
}

/* A half dot a frame, up or down. */
static void rise(WorldObject *epoch, s32 speed)
{
    epoch->x_speed = 0;
    epoch->y_speed = speed;
    epoch->frames = 0;
}

static void go_up_or_down(WorldObject *epoch)
{
    WorldMoveObject(epoch);
    WorldWrapPlace(epoch);
    WorldPictureScript(epoch);
}

/*
 * @routine C2:42F8 WorldEpochStart
 *
 * WHAT IT DOES: The Epoch appears: standing where it was left, in the air when the party comes back to it there, or on
 * its way in from another time.
 */
static void begin(WorldObject *epoch)
{
    world_put_object(epoch, game.travel.epoch.x, game.travel.epoch.y);
    world_epoch_part = (Spot){ 0, 0 };
    if ((game.travel.epoch_status & EPOCH_UNDER_WAY) == 0) {
        epoch->state = EPOCH_STANDS;
        world_craft_look(epoch, true, DEPTH_ON_GROUND);
        epoch->walk.way = epoch->walk.old_way = WAY_DOWN;
        world_map.epoch_is_up = false;
        WorldSetPicture(epoch, can_fly() ? ON_GROUND_WITH_WINGS : PICTURE_EPOCH_ON_GROUND_PLAIN);
        WorldPictureScript(epoch);
        return;
    }
    world_craft_look(epoch, true, DEPTH_IN_AIR);
    epoch->walk.way = epoch->walk.old_way = game.arrival.facing & WAY_BITS;
    world_map.epoch_is_up = true;
    game.travel.epoch_status &= (u8)~(EPOCH_PLACE_BELOW | EPOCH_VISIT_ASKED);
    if ((game.travel.epoch_status & EPOCH_IN_TIME) == 0) {
        epoch->state = EPOCH_HOVERS;
        WorldEpochShowPicture(epoch);
        WorldPictureScript(epoch);
        return;
    }
    SoundRequest(SOUND_TEMPO, 0, 0, 0);
    epoch->state = EPOCH_COMES;
    epoch->step = world_engine_scripts[SCRIPT_EPOCH_ARRIVES];
    epoch->wait = 0;
    epoch->command_state = 0;
}

/*
 * @routine C2:45C7 WorldEpochAskTimeTravel
 *
 * WHAT IT DOES: Opens the dial of time.
 */
static void ask_time(WorldObject *epoch)
{
    game.travel.epoch_status |= EPOCH_IN_TIME;
    game.travel.chosen_time = NO_TIME_CHOSEN;
    world_map.main_state = WORLD_OPENS_DIAL;
    epoch->state = EPOCH_GOES_IN_TIME;
}

/*
 * @routine C2:4675 WorldEpochFly
 *
 * WHAT IT DOES: A frame of flight: the picture goes along, up to the next tile.
 */
static void fly(WorldObject *epoch)
{
    int across = world_whole(epoch->x_speed), down = world_whole(epoch->y_speed);

    WorldMoveObject(epoch);
    WorldWrapPlace(epoch);
    WorldScrollBoth(across, down);
    world_map.moved_x = (s16)across;
    world_map.moved_y = (s16)down;
    WorldPictureScript(epoch);
    WorldEpochNotePlace(epoch);
    if (WorldAtTarget(epoch)) {
        epoch->state = EPOCH_HOVERS;
    }
}

/*
 * @routine C2:45E3 WorldEpochFlyUp
 * @routine C2:45F2 WorldEpochFlyDown
 * @routine C2:4601 WorldEpochFlyLeft
 * @routine C2:4610 WorldEpochFlyRight
 * @routine C2:461D WorldEpochSetOut
 *
 * WHAT IT DOES: Sets out for the next tile, and flies the first frame of the way.
 */
static void set_out(WorldObject *epoch, WorldWay way)
{
    epoch->walk.old_way = epoch->walk.way;
    epoch->walk.way = (u8)way;
    epoch->x_speed = world_epoch_speeds[way].x * WORLD_DOT;
    epoch->y_speed = world_epoch_speeds[way].y * WORLD_DOT;
    if (epoch->walk.way != epoch->walk.old_way) {
        party_looks_along(epoch);
        WorldEpochShowPicture(epoch);
    }
    WorldTargetNextTile(epoch);
    world_map.frames_still = 0;
    epoch->state = EPOCH_FLIES;
    fly(epoch);
}

/*
 * @routine C2:4510 WorldEpochLandOrVisit
 *
 * WHAT IT DOES: The button to act in the air: goes to the place in the air when it is just below, or lands. False:
 * there is nothing it could do here, and the other buttons count.
 */
static bool land_or_visit(WorldObject *epoch)
{
    if ((game.travel.epoch_status & EPOCH_PLACE_BELOW) != 0) {
        if ((game.travel.epoch_status & EPOCH_VISIT_ASKED) == 0) {
            world_map.main_state = WORLD_SCENE;
            game.travel.epoch_status |= EPOCH_VISIT_ASKED;
            WorldStartEngineScript(SCRIPT_EPOCH_VISIT);
        }
        return true;
    }
    if (!WorldEpochCanLand()) {
        return false;
    }
    rise(epoch, WORLD_DOT / 2);
    epoch->y -= HEIGHT * WORLD_DOT;
    WorldWrapPlace(epoch);
    epoch->walk.way = WAY_DOWN;
    party_looks_along(epoch);
    WorldSetPicture(epoch, LANDING);
    world_map.epoch_is_up = false;
    WorldOrderPictureSong();
    epoch->state = EPOCH_LANDS;
    return true;
}

/*
 * @routine C2:44B7 WorldEpochHover
 * @routine C2:44CC WorldEpochOrders
 * @routine C2:4509 WorldEpochDrawOnly
 * @routine C2:45B3 WorldEpochAskWorldPicture
 * @routine C2:45BD WorldEpochAskMenu
 *
 * WHAT IT DOES: The Epoch hovers over a tile and goes by the buttons: it lands, opens the dial, the menu or the era's
 * map, or flies one way.
 */
static void hover(WorldObject *epoch)
{
    static const struct { Buttons button; u8 way; } ways[WAYS] = {
        { BUTTON_UP, WAY_UP }, { BUTTON_DOWN, WAY_DOWN }, { BUTTON_LEFT, WAY_LEFT }, { BUTTON_RIGHT, WAY_RIGHT }
    };
    bool answers = world_map.main_state == WORLD_WALKS;

    if (answers && (buttons.held & BUTTON_A) != 0 && land_or_visit(epoch)) {
        answers = false;
    }
    if (answers && (buttons.held & BUTTON_Y) != 0) {
        ask_time(epoch);
    } else if (answers && (buttons.held & BUTTON_X) != 0) {
        world_map.main_state = WORLD_OPENS_MENU;
    } else if (answers && (buttons.held & BUTTON_SELECT) != 0) {
        world_map.main_state = WORLD_OPENS_ERA_MAP;
    } else if (answers) {
        for (unsigned n = 0; n < WAYS; n++) {
            if ((buttons.held & ways[n].button) != 0) {
                set_out(epoch, (WorldWay)ways[n].way);
                return;
            }
        }
    }
    WorldPictureScript(epoch);
}

/*
 * @routine C2:443C WorldEpochTakeOff
 *
 * WHAT IT DOES: The Epoch rises for 48 frames and then hovers. At one point of the story it does not get that far: a
 * scene takes it to its own place.
 */
static void take_off(WorldObject *epoch)
{
    enum { IN_FRONT_FROM = 8, STORY_GOES_TO_ITS_PLACE = 0xD3 };

    if (epoch->frames == IN_FRONT_FROM) {
        world_craft_look(epoch, true, DEPTH_IN_AIR);
    }
    if (epoch->frames < RISE_FRAMES) {
        go_up_or_down(epoch);
        return;
    }
    if (game.story[STORY_PROGRESS] == STORY_GOES_TO_ITS_PLACE) {
        if (world_map.main_state == WORLD_WALKS) {
            world_map.main_state = WORLD_SCENE;
            WorldStartEngineScript(SCRIPT_EPOCH_TO_ITS_PLACE);
            WorldPictureScript(epoch);
        }
        return;
    }
    epoch->state = EPOCH_HOVERS;
    WorldEpochShowPicture(epoch);
    WorldEpochMusic();
    world_map.epoch_is_up = true;
    epoch->y += HEIGHT * WORLD_DOT;
    WorldWrapPlace(epoch);
    WorldEpochStill(epoch);
    party_looks_along(epoch);
    hover(epoch);
}

/*
 * @routine C2:43CB WorldEpochStand
 *
 * WHAT IT DOES: The Epoch stands until all are aboard. Then it takes off, or while it has no wings yet opens the dial.
 */
static void stand(WorldObject *epoch)
{
    if (game.travel.by != BY_EPOCH) {
        WorldPictureScript(epoch);
        return;
    }
    game.travel.epoch_status |= EPOCH_UNDER_WAY;
    if (!can_fly()) {
        ask_time(epoch);
        WorldPictureScript(epoch);
        return;
    }
    epoch->state = EPOCH_TAKES_OFF;
    WorldEpochMusic();
    rise(epoch, -WORLD_DOT / 2);
    WorldSetPicture(epoch, TAKING_OFF);
    take_off(epoch);
}

/*
 * @routine C2:46E2 WorldEpochLand
 *
 * WHAT IT DOES: The Epoch comes down for 49 frames, and then the party can get off.
 */
static void land(WorldObject *epoch)
{
    enum { NEAR_GROUND = 32 };

    if (epoch->frames == NEAR_GROUND) {
        world_craft_look(epoch, true, DEPTH_ON_GROUND);
    }
    if (epoch->frames < SINK_FRAMES) {
        go_up_or_down(epoch);
        return;
    }
    game.travel.epoch_status &= (u8)~EPOCH_UNDER_WAY;
    epoch->state = EPOCH_BEGINS;
    WorldSetPicture(epoch, ON_GROUND_WITH_WINGS);
    WorldEpochStill(epoch);
    WorldPictureScript(epoch);
}

/*
 * @routine C2:42DD WorldEpochRun
 *
 * WHAT IT DOES: A frame of the Epoch, by what it is doing.
 */
bool WorldEpochRun(WorldObject *epoch)
{
    switch (epoch->state) {
    case EPOCH_BEGINS:
        begin(epoch);
        return false;
    case EPOCH_STANDS:
        stand(epoch);
        return false;
    case EPOCH_TAKES_OFF:
        take_off(epoch);
        return false;
    case EPOCH_HOVERS:
        hover(epoch);
        return false;
    case EPOCH_FLIES:
        fly(epoch);
        return false;
    case EPOCH_LANDS:
        land(epoch);
        return false;
    case EPOCH_GOES_IN_TIME:
        return WorldEpochLeaveInTime(epoch);
    case EPOCH_COMES:
        return WorldEpochFollowScript(epoch);
    default:
        return WorldEpochWaitExit(epoch);
    }
}
