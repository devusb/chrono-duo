/* script_loads.c: routines that the worlds' scripts call: the blocks they ask for, who is in the party, and what the
   story remembers. */
#include "world/world_map.h"
#include "world/world_scripts.h"

/* Bits and bytes of the story that belong to places of the field. */
enum {
    STORY_FLAG_A = 0x0AA, FLAG_A = 0x01,
    STORY_FLAG_B = 0x19A, FLAG_B = 0x08,
    STORY_ASKED_FLAG = 0x0F7, ASKED_FLAG = 0x02,
    STORY_BYTE_A = 0x0CE, STORY_BYTE_B = 0x0DA
};

static void ask(AskedKind kind, s32 number)
{
    world_map.asked_kind = (u8)kind;
    world_map.asked = (u8)number;
}

/*
 * @routine C2:7AFC WorldUnpackTiles
 *
 * WHAT IT DOES: Asks for one of the worlds' blocks of tiles.
 */
void WorldAskTiles(WorldObject *object, s32 given)
{
    (void)object;
    ask(ASKED_TILES, given);
}

/*
 * @routine C2:7B20 WorldUnpackSecondList
 *
 * WHAT IT DOES: Asks for one of the maps for layer 3.
 */
void WorldAskLayer3(WorldObject *object, s32 given)
{
    (void)object;
    ask(ASKED_LAYER_3, given);
}

/*
 * @routine C2:7B5A WorldUnpackFourthSprites
 * @routine C6:E028 WorldUnpackThirdSprites
 * @routine C6:E64A WorldUnpackFourteenthSprites
 *
 * WHAT IT DOES: Asks for one of the blocks of tiles for sprites.
 */
void WorldAskSprites(WorldObject *object, s32 given)
{
    (void)object;
    ask(ASKED_SPRITES, given);
}

/*
 * @routine C2:7B7F WorldUnpackFourthColours
 * @routine C2:7B9F WorldUnpackNineteenthColours
 * @routine C6:E04D WorldUnpackSecondColours
 * @routine C6:E66F WorldUnpackThirdColours
 *
 * WHAT IT DOES: Asks for one of the blocks of colours. Tiles that were asked for stay so.
 */
void WorldAskColours(WorldObject *object, s32 given)
{
    (void)object;
    world_map.asked_colours = (u8)given;
}

/*
 * @routine C2:7BD8 WorldMakeBlockPattern
 *
 * WHAT IT DOES: Asks for the patterns of dots, from nearly empty to full.
 */
void WorldMakeBlockPattern(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    ask(ASKED_BLOCK_PATTERN, 0);
}

/*
 * @routine C2:786F WorldKeepParty
 *
 * WHAT IT DOES: Notes who is in the party.
 */
void WorldKeepParty(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    for (unsigned member = 0; member < PARTY; member++) {
        world_map.party_kept[member] = game.march[member];
    }
}

/*
 * @routine C2:7B44 WorldSetFieldFlagA
 *
 * WHAT IT DOES: Sets a flag of the story.
 */
void WorldSetFieldFlagA(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    game.story[STORY_FLAG_A] |= FLAG_A;
}

/*
 * @routine C2:7B4F WorldSetFieldFlagB
 *
 * WHAT IT DOES: Sets another flag of the story.
 */
void WorldSetFieldFlagB(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    game.story[STORY_FLAG_B] |= FLAG_B;
}

/*
 * @routine C2:7BC4 WorldAskFieldFlag
 *
 * WHAT IT DOES: Answers whether a flag of the story is set: 1 or 0.
 */
void WorldAskFieldFlag(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    world_map.answer = (game.story[STORY_ASKED_FLAG] & ASKED_FLAG) != 0;
}

/*
 * @routine C2:7BD1 WorldSetSharedByte
 *
 * WHAT IT DOES: Notes which song plays.
 */
void WorldSetSongPlaying(WorldObject *object, s32 given)
{
    (void)object;
    game.song = (u8)given;
}

/*
 * @routine C2:7C48 WorldSetFieldByteA
 *
 * WHAT IT DOES: Sets a number that the story keeps.
 */
void WorldSetFieldByteA(WorldObject *object, s32 given)
{
    (void)object;
    game.story[STORY_BYTE_A] = (u8)given;
}

/*
 * @routine C2:7C4F WorldSetFieldByteB
 *
 * WHAT IT DOES: Sets another number that the story keeps.
 */
void WorldSetFieldByteB(WorldObject *object, s32 given)
{
    (void)object;
    game.story[STORY_BYTE_B] = (u8)given;
}
