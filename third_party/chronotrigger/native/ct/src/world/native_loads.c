/* native_loads.c: more routines that the worlds' scripts call: what the story and the battles' music remember, the way
   back, and the whole world small. */
#include "world/world_map.h"
#include "world/world_scripts.h"

/*
 * @routine C6:E237 WorldAskStoryNumber
 *
 * WHAT IT DOES: Answers with a number from 0 to 15 that the third of the worlds' bytes of the story has.
 */
void WorldAskStoryNumber(WorldObject *object, s32 given)
{
    enum { BYTE = 2, FIRST_BIT = 2, HIGHEST = 15 };

    (void)object;
    (void)given;
    world_map.answer = world_event_flags()[BYTE] >> FIRST_BIT & HIGHEST;
}

/*
 * @routine C6:EE31 WorldSetStoryByte
 *
 * WHAT IT DOES: Notes how far the scene has come at the place where the Epoch comes out.
 */
void WorldSetStoryByte(WorldObject *object, s32 given)
{
    (void)object;
    game.story[STORY_EPOCH_SCENE] = (u8)given;
}

/*
 * @routine C6:E63D WorldKeepSongInBattle
 *
 * WHAT IT DOES: Lets the song go on when a battle begins.
 */
void WorldKeepSongInBattle(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    game.story[STORY_BATTLE_SONG_OFF] = 1;
}

/*
 * @routine C6:E644 WorldChangeSongInBattle
 *
 * WHAT IT DOES: Lets battles have their own song again.
 */
void WorldChangeSongInBattle(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    game.story[STORY_BATTLE_SONG_OFF] = 0;
}

/* WHAT IT DOES: Makes the place where the party arrives the one that it goes back to; given 1, the place's number
   alone. */
void WorldNoteLeftPlace(WorldObject *object, s32 given)
{
    (void)object;
    if (given == 1) {
        game.left.place = game.arrival.place;
    } else {
        game.left = game.arrival;
    }
}

/*
 * @routine C6:E7FA WorldDrawWorldSmall
 *
 * WHAT IT DOES: Makes the picture of the whole world that the tilted ground shows.
 */
void WorldDrawWorldSmall(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    WorldDrawPlane(PLANE_LAYER_1_OVER_2);
}
