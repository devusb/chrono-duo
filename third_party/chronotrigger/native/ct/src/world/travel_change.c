/* travel_change.c: getting on and off the Epoch and the Dactyls: the object that watches for it and sees who is
   aboard. */
#include "input/pads.h"
#include "world/world_craft.h"
#include "world/world_map.h"
#include "world/world_people.h"
#include "world/world_scripts.h"

/* How far the leader and a craft reach to each side. */
static const WorldBox leader_box = { .left = 8, .right = 8, .up = 8, .down = 8 };
static const WorldBox epoch_box = { .down = 8 };
static const WorldBox dactyls_box = { .down = 8 };

/* The rule for the button, and for the touch controls: the Epoch is in this world and the leader touches it. */
bool WorldEpochInReach(void)
{
    const WorldTravel *travel = &game.travel;

    return (travel->epoch_status & EPOCH_THERE) != 0 && world_is(travel->world_of_epoch)
        && WorldThingsTouch(travel->walkers[0], &leader_box, travel->epoch, &epoch_box);
}

/* The same for the Dactyls, who are in one world only. */
bool WorldDactylsInReach(void)
{
    enum { WORLD_OF_DACTYLS = 0x1F3 };
    const WorldTravel *travel = &game.travel;

    return (travel->dactyl_status & DACTYLS_THERE) != 0 && world_is(WORLD_OF_DACTYLS)
        && WorldThingsTouch(travel->walkers[0], &leader_box, travel->dactyl, &dactyls_box);
}

/* No exit and no place counts any more, and no name is shown. */
static void forget_places(void)
{
    world_map.place_name = 0;
    world_map.place_name_again = false;
    world_map.exit_found = NOTHING_FOUND;
    world_map.event_found = NOTHING_FOUND;
    world_map.mark_found = NOTHING_FOUND;
    game.travel.place_signs = 0;
}

static void get_on(WorldTravelBy craft)
{
    forget_places();
    game.travel.craft = (u8)craft;
    game.travel.by = BY_GETTING_ON;
}

/*
 * @routine C2:30CD WorldTravelOnFoot
 *
 * WHAT IT DOES: On foot: when the button is held beside the Epoch or the Dactyls, the party gets on. At one point of
 * the story, when the party comes to the Epoch, a scene begins instead.
 */
static void on_foot(void)
{
    enum { STORY_EPOCH_SCENE = 0xD2 };

    if ((buttons.held & BUTTON_A) == 0) {
        return;
    }
    if (WorldEpochInReach()) {
        if (game.story[STORY_PROGRESS] == STORY_EPOCH_SCENE) {
            world_map.main_state = WORLD_SCENE;
            WorldStartEngineScript(SCRIPT_EPOCH_FIRST_FOUND);
        } else {
            get_on(BY_EPOCH);
        }
    } else if (WorldDactylsInReach()) {
        get_on(BY_DACTYLS);
    }
}

/* The status of the craft that is got on or off; 0 for none. */
static u8 craft_status(void)
{
    switch (game.travel.craft) {
    case BY_EPOCH:
        return game.travel.epoch_status;
    case BY_DACTYLS:
        return game.travel.dactyl_status;
    default:
        return 0;
    }
}

/*
 * @routine C2:31D0 WorldTravelGettingOn
 * @routine C2:31FA WorldGettingOnNothing
 * @routine C2:31FC WorldGettingOnEpoch
 * @routine C2:320C WorldGettingOnDactyls
 *
 * WHAT IT DOES: While the party gets on: once all its members are aboard, it travels by the craft.
 */
static void getting_on(void)
{
    unsigned members = 0;

    for (unsigned place = 0; place < PARTY; place++) {
        members += member_there(place);
    }
    if (game.travel.craft != 0 && (craft_status() & ABOARD) == members) {
        game.travel.by = game.travel.craft;
    }
}

/*
 * @routine C2:321C WorldTravelGettingOff
 * @routine C2:322C WorldGettingOffNothing
 * @routine C2:322E WorldGettingOffEpoch
 * @routine C2:323D WorldGettingOffDactyls
 *
 * WHAT IT DOES: While the party gets off: once nobody is aboard any more, it is on foot, and no craft is meant.
 */
static void getting_off(void)
{
    if (game.travel.craft != 0 && (craft_status() & ABOARD) == 0) {
        game.travel.by = BY_FOOT;
        game.travel.craft = 0;
    }
}

/*
 * @routine C2:309E WorldTravelRun
 * @routine C2:31B2 WorldTravelNothing
 * @routine C2:31B4 WorldTravelInEpoch
 * @routine C2:31C2 WorldTravelOnDactyls
 *
 * WHAT IT DOES: A frame of the watch for getting on and off. As soon as a craft no longer carries the party everybody
 * gets off.
 *
 * HOW: Only while the party goes about and no script leads it. How it travels is noted, so that the others see in the
 * next frame that it has changed.
 */
bool WorldTravelRun(WorldObject *object)
{
    (void)object;
    if ((world_map.main_state != WORLD_WALKS && world_map.main_state != WORLD_BEGINS)
        || game.travel.guidance != LED_BY_PAD) {
        return false;
    }
    game.travel.by_before = game.travel.by;
    switch ((WorldTravelBy)game.travel.by) {
    case BY_FOOT:
        on_foot();
        break;
    case BY_NOTHING:
        break;
    case BY_EPOCH:
        if ((game.travel.epoch_status & EPOCH_UNDER_WAY) == 0) {
            game.travel.by = BY_GETTING_OFF;
        }
        break;
    case BY_DACTYLS:
        if ((game.travel.dactyl_status & DACTYLS_UNDER_WAY) == 0) {
            game.travel.by = BY_GETTING_OFF;
        }
        break;
    case BY_GETTING_ON:
        getting_on();
        break;
    case BY_GETTING_OFF:
        getting_off();
        break;
    }
    return false;
}
