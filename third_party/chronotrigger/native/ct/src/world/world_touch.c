/* world_touch.c: what the touch controls have to know of the world maps, the dial and the era's map
   (input/touch_game.h). */
#include "world/world.h"
#include "world/world_craft.h"
#include "world/world_map.h"
#include "world/world_people.h"

/* A scene, or something that is over in a moment. */
static TouchGame say_watch(void)
{
    return (TouchGame){ .layout = TOUCH_WATCH, .may_pass = true, .leader = game.march[0] & 7, .era = world_map.number };
}

/* The dial: each era where its sign is, in the needle's order. */
static TouchGame say_dial(void)
{
    enum { SIGN_SIDE = 24 };
    TouchGame say = { .layout = TOUCH_DIAL, .leader = game.march[0] & 7, .spots = SPOT_BIT(SPOT_BACK) };

    say.era = WorldEpochFindEra();
    say.chosen = world_dial.goes_to;
    say.target_count = ERAS;
    for (unsigned era = 0; era < ERAS; era++) {
        say.targets[era] = (TouchTarget){
            (s16)(dial_signs[era].x - SIGN_SIDE / 2), (s16)(dial_signs[era].y - SIGN_SIDE / 2), SIGN_SIDE, SIGN_SIDE
        };
    }
    if (world_dial.era == world_dial.goes_to && world_dial.angle == world_dial.goal
        && !world_is(WorldEpochEraPlace(world_dial.era))) {
        say.deed = DEED_GO;
        say.spots |= SPOT_BIT(SPOT_HAND);
    }
    return say;
}

/* The prompt at a place of the world: above it, or under it. */
static void prompt_at(TouchGame *say, Spot place, int above)
{
    say->prompt = (TouchPrompt){
        .x = (s16)WorldOnScreenX(place.x), .y = (s16)(WorldOnScreenY(place.y) - above), .hangs = above == 0
    };
    say->prompt_shown = true;
}

/* Over a craft, and over the leader when it stands behind that. */
static void prompt_over_craft(TouchGame *say, Spot craft, int height)
{
    enum { LEADER_HEIGHT = 20 };
    int above_leader = WorldOnScreenY(craft.y) - WorldOnScreenY(game.travel.walkers[0].y) + LEADER_HEIGHT;

    prompt_at(say, craft, height > above_leader ? height : above_leader);
}

/* What the button to act does on foot. The leader stands on the exit, so that the prompt hangs under the feet. */
static void say_deed_on_foot(TouchGame *say)
{
    enum { EPOCH_WITH_WINGS = 20, EPOCH_WITHOUT_WINGS = 44, DACTYLS_HEIGHT = 30 };

    if (world_map.exit_found != NOTHING_FOUND) {
        say->deed = DEED_ENTER;
        prompt_at(say, game.travel.walkers[0], 0);
    } else if (WorldEpochInReach()) {
        say->deed = DEED_BOARD_EPOCH;
        prompt_over_craft(say, game.travel.epoch, (game.travel.epoch_status & EPOCH_CAN_FLY) != 0
                          ? EPOCH_WITH_WINGS : EPOCH_WITHOUT_WINGS);
    } else if (WorldDactylsInReach()) {
        say->deed = DEED_BOARD_DACTYLS;
        prompt_over_craft(say, game.travel.dactyl, DACTYLS_HEIGHT);
    }
}

/* And in the air. */
static void say_deed_in_epoch(TouchGame *say)
{
    enum { EPOCH_HEIGHT = 20 };

    if (!world_map.epoch_is_up) {
        return;
    }
    if ((game.travel.epoch_status & EPOCH_PLACE_BELOW) != 0) {
        say->deed = DEED_ENTER;
        prompt_at(say, game.travel.epoch, EPOCH_HEIGHT);
    } else if (WorldEpochCanLand()) {
        say->deed = DEED_LAND;
    }
}

/* The party goes about, on foot or in the air. */
static TouchGame say_walk(void)
{
    enum { PARTY_CAN_BE_CHANGED = 0x49 };       /* from this point of the story on */
    TouchGame say = {
        .layout = TOUCH_WALK, .leader = game.march[0] & 7, .era = world_map.number,
        .spots = SPOT_BIT(SPOT_MENU) | SPOT_BIT(SPOT_MAP)
    };

    switch (game.travel.by) {
    case BY_EPOCH:
        say.spots |= SPOT_BIT(SPOT_TIME);
        say_deed_in_epoch(&say);
        break;
    case BY_DACTYLS:
        if (world_map.dactyl_is_up && WorldDactylsCanLand()) {
            say.deed = DEED_LAND;
        }
        break;
    default:
        if (game.story[STORY_PROGRESS] >= PARTY_CAN_BE_CHANGED) {
            say.spots |= SPOT_BIT(SPOT_PARTY);
        }
        say_deed_on_foot(&say);
        break;
    }
    if (say.deed != DEED_NONE) {
        say.spots |= SPOT_BIT(SPOT_HAND);
    }
    return say;
}

TouchGame WorldTouchGame(void)
{
    u8 by = game.travel.by;

    if (world_shown == SHOWS_DIAL && world_map.main_state == WORLD_OPENS_DIAL) {
        return say_dial();
    }
    if (world_shown == SHOWS_ERA_MAP && world_map.main_state == WORLD_OPENS_ERA_MAP) {
        return (TouchGame){ .layout = TOUCH_LOOK, .leader = game.march[0] & 7, .era = world_map.number };
    }
    if (world_shown != SHOWS_WORLD || world_map.main_state != WORLD_WALKS || game.travel.guidance != LED_BY_PAD
        || by == BY_GETTING_ON || by == BY_GETTING_OFF
        || (by == BY_EPOCH && (game.travel.epoch_status & EPOCH_IN_TIME) != 0)) {
        return say_watch();
    }
    return say_walk();
}
