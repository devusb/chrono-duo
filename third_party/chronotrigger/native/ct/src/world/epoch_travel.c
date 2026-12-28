/* epoch_travel.c: the Epoch between the times, where it and the Dactyls stand, and its song. */
#include "data/world_figures_tables.h"
#include "sound/sound.h"
#include "world/world_craft.h"
#include "world/world_map.h"
#include "world/world_people.h"
#include "world/world_scripts.h"

const WorldBox world_craft_box = { 8, 8, 8, 8 };
Spot world_epoch_part;

static bool can_fly(void)
{
    return (game.travel.epoch_status & EPOCH_CAN_FLY) != 0;
}

/* Where the Epoch is, for all who go by it. */
void WorldEpochNotePlace(const WorldObject *epoch)
{
    game.travel.epoch = world_spot_of(epoch);
    world_epoch_part = (Spot){ (u16)epoch->x, (u16)epoch->y };
}

void WorldEpochStill(WorldObject *epoch)
{
    epoch->x_speed = 0;
    epoch->y_speed = 0;
    epoch->frames = 0;
}

/* Back on the ground without wings, where it can only stand. */
static void stands_again(WorldObject *epoch, EpochState state)
{
    game.travel.epoch_status &= (u8)~EPOCH_UNDER_WAY;
    WorldSetPicture(epoch, PICTURE_EPOCH_ON_GROUND_PLAIN);
    epoch->state = (u8)state;
    WorldEpochStill(epoch);
}

/* Where some times lead to: a place of the field, where in it, and what the story notes of it. */
typedef struct EpochLeadsTo { u16 chosen, place; u8 x, y, story_bits; } EpochLeadsTo;
static const EpochLeadsTo with_wings[] = { { 0x1D9, 0x1D9, 7, 8, 0 }, { 0x1F7, 0x1B0, 7, 24, 0 } };
static const EpochLeadsTo without_wings[] = {
    { 0x1D9, 0x1D9, 7, 8, 0 }, { 0x1F7, 0x1D8, 7, 8, 0 }, { 0x1F2, 0x0F3, 8, 12, 1 }
};

/* Sets out for the chosen time: into a place, or to the same place of another world. */
static void sets_out(WorldObject *epoch)
{
    const EpochLeadsTo *places = can_fly() ? with_wings : without_wings;
    unsigned count = can_fly() ? COUNT(with_wings) : COUNT(without_wings);

    epoch->state = EPOCH_COMES;
    epoch->step = world_engine_scripts[SCRIPT_EPOCH_LEAVES];
    epoch->wait = 0;
    epoch->command_state = 0;
    for (unsigned n = 0; n < count; n++) {
        if (places[n].chosen == game.travel.chosen_time) {
            game.travel.chosen_time = places[n].place;
            game.arrival.x = places[n].x;
            game.arrival.y = places[n].y;
            game.arrival.facing = WAY_DOWN;
            game.story[STORY_EPOCH_SCENE] = 0;
            game.story[STORY_EPOCH_ARRIVAL] |= places[n].story_bits;
            return;
        }
    }
    game.arrival.x = (u8)(world_whole(epoch->x) / 8);
    game.arrival.y = (u8)(world_whole(epoch->y) / 8);
    game.arrival.facing = epoch->walk.way;
}

/*
 * @routine C2:4728 WorldEpochLeaveInTime
 *
 * WHAT IT DOES: Waits for the dial's answer, and then sets out for the time that was chosen there or stays.
 */
bool WorldEpochLeaveInTime(WorldObject *epoch)
{
    if (game.travel.chosen_time == STAY_IN_THIS_TIME) {
        game.travel.epoch_status &= (u8)~EPOCH_IN_TIME;
        if (can_fly()) {
            epoch->state = EPOCH_HOVERS;
        } else {
            stands_again(epoch, EPOCH_WAITS_EXIT);
        }
    } else if (game.travel.chosen_time != NO_TIME_CHOSEN) {
        sets_out(epoch);
    }
    WorldEpochNotePlace(epoch);
    world_map.frames_still = 0;
    WorldPictureScript(epoch);
    return false;
}

/*
 * @routine C2:4823 WorldEpochFollowScript
 *
 * WHAT IT DOES: The Epoch goes by a script, out of this time or into it. Afterwards it hovers, or stands when it has no
 * wings.
 */
bool WorldEpochFollowScript(WorldObject *epoch)
{
    if (WorldRunScript(epoch)) {
        game.travel.epoch_status &= (u8)~EPOCH_IN_TIME;
        if (can_fly()) {
            epoch->state = EPOCH_HOVERS;
        } else {
            stands_again(epoch, EPOCH_BEGINS);
        }
        WorldPictureScript(epoch);
    }
    WorldEpochNotePlace(epoch);
    world_map.frames_still = 0;
    return false;
}

/*
 * @routine C2:4888 WorldEpochWaitExit
 *
 * WHAT IT DOES: The Epoch without wings stands and waits until the party gets off.
 */
bool WorldEpochWaitExit(WorldObject *epoch)
{
    if (game.travel.by == BY_GETTING_OFF) {
        epoch->state = EPOCH_BEGINS;
    }
    WorldPictureScript(epoch);
    return false;
}

/*
 * @routine C2:48A9 WorldEpochShowWay
 *
 * WHAT IT DOES: The Epoch's picture for the way it looks, with its wings or without.
 */
void WorldEpochShowPicture(WorldObject *epoch)
{
    WorldSetPicture(epoch, world_epoch_pictures[can_fly()][epoch->walk.way % WAYS]);
}

void WorldEpochShowWay(WorldObject *object, s32 given)
{
    (void)given;
    WorldEpochShowPicture(object);
}

/*
 * @routine C2:48CD WorldEpochLeapAhead
 *
 * WHAT IT DOES: The Epoch is two screens further on at once, the way it flies.
 */
void WorldEpochLeapAhead(WorldObject *object, s32 given)
{
    enum { LEAP = 512 };

    (void)given;
    object->x += object->x_speed < 0 ? -LEAP * WORLD_DOT : LEAP * WORLD_DOT;
    WorldWrapPlace(object);
}

/*
 * @routine C2:48E8 WorldEpochIsHere
 *
 * WHAT IT DOES: Whether the Epoch is in this world and something at a place touches it.
 */
bool WorldEpochIsHere(Spot place, const WorldBox *box)
{
    return (game.travel.epoch_status & EPOCH_THERE) != 0 && world_is(game.travel.world_of_epoch)
        && WorldThingsTouch(place, box, game.travel.epoch, &world_craft_box);
}

/*
 * @routine C2:4917 WorldDactylsAreHere
 *
 * WHAT IT DOES: The same for the Dactyls, which are in one world alone.
 */
bool WorldDactylsAreHere(Spot place, const WorldBox *box)
{
    enum { WORLD_OF_DACTYLS = 0x1F3 };

    return (game.travel.dactyl_status & DACTYLS_THERE) != 0 && world_is(WORLD_OF_DACTYLS)
        && WorldThingsTouch(place, box, game.travel.dactyl, &world_craft_box);
}

/*
 * WHAT IT DOES: Whether the Epoch can come down where it hovers: on open ground, beside no exit, not on the Dactyls.
 */
bool WorldEpochCanLand(void)
{
    Spot place = game.travel.epoch;
    u8 ground = world_any_ground(WorldGroundRound(place.x, place.y))
        | world_any_ground(WorldGroundBelow(place.x, place.y));

    return (ground & GROUND_NO_LANDING) == 0 && !WorldDactylsAreHere(place, &world_craft_box)
        && !WorldEpochMayNotLand(place);
}

/* And whether the Dactyls can, which need less room. */
bool WorldDactylsCanLand(void)
{
    Spot place = game.travel.dactyl;

    return (world_any_ground(WorldGroundRound(place.x, place.y)) & GROUND_NO_LANDING) == 0
        && !WorldEpochIsHere(place, &world_craft_box) && !WorldEpochMayNotLand(place);
}

/*
 * @routine C2:4A2A WorldEpochMusic
 *
 * WHAT IT DOES: The Epoch's song.
 */
void WorldEpochMusic(void)
{
    enum { SONG_OF_EPOCH = 0x13 };

    SoundRequest(SOUND_SONG, SONG_OF_EPOCH, SOUND_FULL, SOUND_MIDDLE);
    game.travel.song = SONG_OF_EPOCH;
}
