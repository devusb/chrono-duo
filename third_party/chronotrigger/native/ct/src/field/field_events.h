/*
 * field_events.h: the event scripts of a place, and how the objects run them.
 *
 * The script is script_data: the block of place_scripts (data/field_scripts_tables.h) without its first byte, with the
 * game's own little scripts behind it. A script position is a u16 into it, as the original's was. It begins with
 * EVENT_FUNCTIONS words for each object: where its functions begin. Function 0 is the start-up part, which every object
 * runs as the place is entered, up to its command 0; from behind that the object goes on by itself. Function 1 is run
 * when it is talked to, function 2 when it is touched, and scripts call any.
 *
 * Each command is a routine of the type EventCommand. It is given the position of its own byte, reads its operands
 * behind it with EventByte and EventWord, works for the object at work (OBJECT_NOW), and hands back where the script
 * goes on, and whether at once: event_go_on, or event_stop when the object is done for this frame. A command that waits
 * hands back its own position with event_stop: it is run again at the object's next turn. The object keeps what it has
 * to know meanwhile (command_under_way, wait_turns, text_shown...).
 *
 * No command waits in the middle of the game's frame, so none is a flow. The few that leave the place or stop everything
 * say so in field_leaves (event_leave), and FieldRunPlace takes that way as soon as the frame's scripts are over. No more
 * scripts run in that frame.
 *
 * Operands: an object is its number twice, a member of the party twice 0 to 2 (EventObjectAt, EventMemberAt). A
 * variable is a number of event_variables. An address that lies in the game's memory is an EventMemory
 * (event_memory.c).
 */
#ifndef CT_FIELD_EVENTS_H
#define CT_FIELD_EVENTS_H

#include "data/field_scripts_tables.h"
#include "field/field_objects.h"

/* ---- the script ---- */

enum {
    EVENT_FUNCTIONS = 16,
    EVENT_VARIABLES = 256,
    EVENT_COMMANDS_A_TURN = 5,          /* an object's turn is over after so many: $7E0157 */
    /* the game's own scripts: a follower comes to the leader; a member walks to a tile, one for each of the three;
       what is pushed goes a tile on, to the one written at OWN_SCRIPT_PUSH_TILE */
    OWN_SCRIPT_GATHER = 0x16FF,
    OWN_SCRIPT_WALK = 0x171F, OWN_SCRIPT_WALK_APART = 0x20,
    OWN_SCRIPT_PUSH = 0x177F, OWN_SCRIPT_PUSH_TILE = OWN_SCRIPT_PUSH + 1,
    SCRIPT_BYTES = OWN_SCRIPT_PUSH + OWN_SHORT_BYTES
};
extern u8 script_data[SCRIPT_BYTES];    /* $7F2001 */
/* $7F0200. Two of them are how the party goes, which the game's own scripts count up: 0xFE field_party.sending, 0xFF
   field_party.gathering. event_run.c keeps them the same around each command; everybody else goes by field_party. */
extern u16 event_variables[EVENT_VARIABLES];

static inline u8 EventByte(u16 at) { return at < SCRIPT_BYTES ? script_data[at] : 0; }
static inline u16 EventWord(u16 at) { return (u16)(EventByte(at) | EventByte((u16)(at + 1)) << 8); }
static inline u8 EventObjectAt(u16 at) { return (EventByte(at) >> 1) & (FIELD_OBJECTS - 1); }
static inline FieldObject *EventMemberAt(u16 at) { return party_object((EventByte(at) >> 1) % PARTY); }   /* NULL:
                                                                                                             nobody */
static inline u16 *EventVariableAt(u16 at) { return &event_variables[EventByte(at)]; }
/* A variable's low byte changed, its high one left. */
static inline void event_low_byte(u16 *variable, u8 value) { *variable = (u16)((*variable & 0xFF00) | value); }
static inline u16 EventFunction(u8 object, u8 function)
{
    return EventWord((u16)((object * EVENT_FUNCTIONS + function) * 2));
}

typedef struct EventNext {
    u16 at;
    bool more;                          /* the object's turn goes on */
} EventNext;
typedef EventNext EventCommand(u16 at);
static inline EventNext event_go_on(u16 at) { return (EventNext){ at, true }; }
static inline EventNext event_stop(u16 at) { return (EventNext){ at, false }; }
/* The jump of a command that asks something: the byte at `jump` counts from itself on, and is passed over if what was
   asked is so. */
static inline EventNext event_if(bool holds, u16 jump)
{
    return event_go_on((u16)(jump + (holds ? 1 : EventByte(jump))));
}

/* ---- ways out of the frame ---- */

typedef enum FieldWay {
    WAY_NONE,
    WAY_PLACE,                          /* game.arrival is another place, or the same one anew: $E1, $E2, $DF */
    WAY_SCENE,                          /* command $FF below $90; `number`: a scene, or from 0x80 on a tunnel. The
                                           field does not come back to the script: a scene ends in game.arrival's place */
    WAY_SCENE_AT_ONCE,                  /* the same without the fade: screen effect 11 */
    WAY_MOVIE,                          /* and then the script goes on; `number`: Movie (movie/movie.h) */
    WAY_POWER_ON                        /* $FF $96 */
} FieldWay;
typedef struct FieldLeaves { u8 way, number; } FieldLeaves;     /* FieldWay */
extern FieldLeaves field_leaves;
static inline void event_leave(FieldWay way, u8 number) { field_leaves = (FieldLeaves){ (u8)way, number }; }

Flow EventLeaveForScene(u8 number, bool at_once);       /* event_special_scenes.c: the fade, then the scene or tunnel */

/* ---- event_start.c ---- */

void EventStartPlace(void);             /* all objects anew, and their start-up parts */
void EventLoadScript(void);             /* the place's script, and the game's own behind it */

/* ---- event_run.c ---- */

void EventRunPlaceScript(void);         /* object 0's second function, to its end: the place as the story has it */
void EventRestartObject(u8 object);     /* its start-up part again, and all else forgotten */
void EventQueueObjects(void);
void EventRunQueue(void);
void EventTalkToObject(u8 object);      /* its function 1 */
void EventStartGathering(u8 object);    /* a follower comes to the leader */
/* A function begins in an object that did something else: where it was is kept for the level it was at, and what moved
   it is over. The two above, a call and a touch begin so. */
void EventBeginFunction(u8 object, u8 level, u16 at);

/* ---- event_movies.c ---- */

/* Whether a movie comes before the command at `at`: then it has asked for it, and the turn is over at that command. */
bool EventMovieBefore(u16 at);
void EventMoviesForget(void);           /* a place is entered */

/* ---- event_memory.c: the scripts' way to the game's memory ---- */

u8 EventMemoryGet(EventMemory what, u16 which);
void EventMemorySet(EventMemory what, u16 which, u8 value);

/* ---- event_compare.c ---- */

/* `way` as in the script: 0 equal, 1 not equal, 2 greater, 3 less, 4 at least, 5 at most, 6 the two have
   a bit in common, 7 either has any bit. */
bool EventCompareBytes(u8 way, u8 value, u8 other);
bool EventCompareWords(u8 way, u16 value, u16 other);

/* ---- the commands ----
 *
 * event_commands.c has the table, by their numbers. The file each is in stands before them.
 */
extern EventCommand *const event_commands[256];
extern EventCommand *const event_special_commands[16];  /* $FF $90 to $FF $9F */

/* event_functions.c */
EventCommand EventReturn, EventCall, EventCallWaitStart, EventCallWaitEnd, EventCallMember, EventCallMemberWaitStart,
             EventCallMemberWaitEnd;
/* event_object_switches.c */
EventCommand EventFunctionsOff, EventFunctionsOn, EventRemoveObject, EventScriptOff, EventScriptOn, EventSetMoveSwitches,
             EventSetArrival;
/* event_branches.c */
EventCommand EventJumpForward, EventJumpBack, EventIfByte, EventIfWord, EventIfVariableByte, EventIfVariableWord,
             EventIfFlags, EventIfStoryBefore;
/* event_values.c */
EventCommand EventResultFromVariable, EventResultFromFlags, EventIfResult, EventGetLeader, EventGetPlace,
             EventGetMemberPlace, EventGetFacing, EventGetMemberFacing, EventSetSpriteTime, EventReadByte;
/* event_object_facing.c */
EventCommand EventFaceUp, EventFaceDown, EventFaceLeft, EventFaceRight, EventFaceOtherUp, EventFaceOtherDown,
             EventFaceOtherLeft, EventFaceOtherRight, EventFace, EventFaceByVariable, EventFaceObject, EventFaceMember;
/* event_conditions.c */
EventCommand EventIfShown, EventIfOnScreen, EventIfAnyButton, EventIfDashHeld, EventIfConfirmHeld, EventIfAHeld,
             EventIfBHeld, EventIfXHeld, EventIfYHeld, EventIfLHeld, EventIfRHeld, EventIfDashPressed,
             EventIfConfirmPressed, EventIfAPressed, EventIfBPressed, EventIfXPressed, EventIfYPressed, EventIfLPressed,
             EventIfRPressed;
/* event_memory.c */
EventCommand EventReadWord, EventWriteByte, EventWriteWord, EventWriteVariableByte, EventWriteVariableWord,
             EventCopyBlock;
/* event_variables.c */
EventCommand EventSetByte, EventSetWord, EventCopyByte, EventCopyWord, EventGetFlagByte, EventGetFlagWord, EventGetStory,
             EventSetFlagByte, EventPutFlagByte, EventPutFlagWord, EventSetStory, EventAddNumber, EventAddByte,
             EventAddWord, EventSubtractNumber, EventSubtractWord, EventSubtractByte, EventSetBit, EventClearBit,
             EventSetFlag, EventClearFlag, EventAndNumber, EventOrNumber, EventXorNumber, EventShiftRight,
             EventIncrementByte, EventIncrementWord, EventDecrementByte, EventSetByteToOne, EventSetWordToOne,
             EventSetByteToZero, EventRandom;
/* event_characters.c */
EventCommand EventLoadCharacter0, EventLoadCharacter1, EventLoadCharacter2, EventLoadCharacter3, EventLoadCharacter4,
             EventLoadCharacter5, EventLoadCharacter6, EventLoadCharacter, EventLoadCharacterApart, EventLoadPerson,
             EventLoadEnemy;
/* event_object_jumps.c */
EventCommand EventJumpToTile, EventJumpBySpeed, EventMoveInDirection, EventSlideInDirection, EventSlideByVariables;
/* event_object_place.c */
EventCommand EventShowOther, EventHideOther, EventHideObject80, EventSetSolidity, EventSetScriptSpeed, EventSetWalkSpeed,
             EventSetWalkSpeedByVariable, EventPlaceOnTile, EventPlaceOnTileByVariables, EventPlaceExactly,
             EventSetPriority, EventShowObject, EventHideObject;
/* event_object_walk.c */
EventCommand EventKeepNearMember, EventWalkToObject, EventWalkToMember, EventWalkToTile, EventWalkToTileByVariables,
             EventStepToObject, EventStepToMember, EventStepToTile, EventSlideToObject, EventSlideToMember,
             EventSlideToTile, EventSlideToTileByVariables, EventFollowObject, EventFollowMember;
/* event_object_animation.c */
EventCommand EventLoopAnimation, EventPlayAnimation, EventShowStillPicture, EventResetAnimation, EventLoopStanding,
             EventLoopWalking, EventPlayAnimationTimes;
/* event_waits.c */
EventCommand EventWait, EventWait4, EventWait8, EventWait16, EventWait32, EventEndTurn, EventStayHere;
/* event_player_control.c */
EventCommand EventControlOnce, EventControl;
/* event_dialogue.c */
EventCommand EventSetText, EventShowText, EventShowTextTop, EventShowTextBottom, EventAsk, EventAskTop, EventAskBottom;
/* event_belongings.c */
EventCommand EventOpenMenu, EventIfItem, EventAddItem, EventAddItemByVariable, EventRemoveItem, EventCountItem,
             EventIfMoney, EventAddMoney, EventRemoveMoney, EventRestoreAll, EventRestoreHitPoints,
             EventRestoreMagicPoints, EventMarkSaveMemory;
/* event_party.c, event_party_formation.c */
EventCommand EventIfAvailable, EventMakeAvailable, EventMakeUnavailable, EventIfInParty, EventJoinParty, EventLeaveParty,
             EventDropFromParty, EventEquip, EventSendParty, EventGatherParty;
/* event_map_change.c */
EventCommand EventBattle, EventSetPlaceAfter, EventSetPlace, EventSetPlaceNoFade, EventGoToPlaceNoFade, EventGoToPlace,
             EventGoToPlaceAtOnce, EventGoToPlaceByVariables, EventAllowExits;
/* event_layers.c */
EventCommand EventCopyMapPiece, EventCopyMapPieceLater, EventScrollLayers, EventScrollTo, EventBeginCredits,
             EventClearCreditsUpper, EventClearCreditsLower, EventNextCreditsLine, EventPlaceThirdLayer,
             EventPlaceCreditsLine;
/* event_palettes.c */
EventCommand EventObjectPalette, EventObjectPaletteEffect, EventPaletteEffect;
/* event_sound.c */
EventCommand EventPlayEffect, EventPlayMusic, EventMusicVolume, EventSoundCommand, EventWaitMusicFade, EventWaitMusic;
/* event_screen_colour.c */
EventCommand EventScreenBrightness, EventTintScreen, EventWaitBrightness, EventWaitTint, EventShakeScreen;
/* event_special_scenes.c */
EventCommand EventDrawPolygon, EventSpecialScene, EventLightGrows, EventLightShrinks, EventGateFirst, EventGateSecond,
             EventGateFirstToBlack, EventGateSecondToBlack, EventRestartGame, EventTintGrows, EventTintShrinks,
             EventStartEffect7, EventStartEffect9, EventStartEffect11, EventEndTint, EventAllowPush, EventRunEffect12;

#endif
