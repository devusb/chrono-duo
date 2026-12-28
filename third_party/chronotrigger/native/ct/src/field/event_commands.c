/* event_commands.c: which command of the event scripts is which routine. What the routines are given and hand back is in
   field_events.h. */
#include "field/field_events.h"

/*
 * @routine C0:5F6E EventUnusedCommand
 * WHAT IT DOES: A number that is no command: the object stays there for good, and its turn is over. No script has one;
 *   the original stopped with its error screen.
 */
static EventNext unused(u16 at)
{
    return event_stop(at);
}

EventCommand *const event_commands[256] = {
    /* 00 */ EventReturn, unused, EventCall, EventCallWaitStart,
    /* 04 */ EventCallWaitEnd, EventCallMember, EventCallMemberWaitStart, EventCallMemberWaitEnd,
    /* 08 */ EventFunctionsOff, EventFunctionsOn, EventRemoveObject, EventScriptOff,
    /* 0C */ EventScriptOn, EventSetMoveSwitches, EventSetArrival, EventFaceUp,
    /* 10 */ EventJumpForward, EventJumpBack, EventIfByte, EventIfWord,
    /* 14 */ EventIfVariableByte, EventIfVariableWord, EventIfFlags, EventFaceDown,
    /* 18 */ EventIfStoryBefore, EventResultFromVariable, EventIfResult, EventFaceLeft,
    /* 1C */ EventResultFromFlags, EventFaceRight, EventFaceOtherUp, EventFaceOtherDown,
    /* 20 */ EventGetLeader, EventGetPlace, EventGetMemberPlace, EventGetFacing,
    /* 24 */ EventGetMemberFacing, EventFaceOtherLeft, EventFaceOtherRight, EventIfShown,
    /* 28 */ EventIfOnScreen, EventBeginCredits, EventClearCreditsUpper, EventClearCreditsLower,
    /* 2C */ EventPlaceThirdLayer, EventIfAnyButton, EventPaletteEffect, EventPlaceCreditsLine,
    /* 30 */ EventIfDashHeld, EventIfConfirmHeld, EventNextCreditsLine, EventObjectPalette,
    /* 34 */ EventIfAHeld, EventIfBHeld, EventIfXHeld, EventIfYHeld,
    /* 38 */ EventIfLHeld, EventIfRHeld, unused, EventIfDashPressed,
    /* 3C */ EventIfConfirmPressed, unused, unused, EventIfAPressed,
    /* 40 */ EventIfBPressed, EventIfXPressed, EventIfYPressed, EventIfLPressed,
    /* 44 */ EventIfRPressed, unused, unused, EventSetSpriteTime,
    /* 48 */ EventReadByte, EventReadWord, EventWriteByte, EventWriteWord,
    /* 4C */ EventWriteVariableByte, EventWriteVariableWord, EventCopyBlock, EventSetByte,
    /* 50 */ EventSetWord, EventCopyByte, EventCopyWord, EventGetFlagByte,
    /* 54 */ EventGetFlagWord, EventGetStory, EventSetFlagByte, EventLoadCharacter0,
    /* 58 */ EventPutFlagByte, EventPutFlagWord, EventSetStory, EventAddNumber,
    /* 5C */ EventLoadCharacter1, EventAddByte, EventAddWord, EventSubtractNumber,
    /* 60 */ EventSubtractWord, EventSubtractByte, EventLoadCharacter2, EventSetBit,
    /* 64 */ EventClearBit, EventSetFlag, EventClearFlag, EventAndNumber,
    /* 68 */ EventLoadCharacter4, EventOrNumber, EventLoadCharacter3, EventXorNumber,
    /* 6C */ EventLoadCharacter5, EventLoadCharacter6, unused, EventShiftRight,
    /* 70 */ unused, EventIncrementByte, EventIncrementWord, EventDecrementByte,
    /* 74 */ unused, EventSetByteToOne, EventSetWordToOne, EventSetByteToZero,
    /* 78 */ unused, unused, EventJumpToTile, EventJumpBySpeed,
    /* 7C */ EventShowOther, EventHideOther, EventHideObject80, EventRandom,
    /* 80 */ EventLoadCharacter, EventLoadCharacterApart, EventLoadPerson, EventLoadEnemy,
    /* 84 */ EventSetSolidity, unused, unused, EventSetScriptSpeed,
    /* 88 */ EventObjectPaletteEffect, EventSetWalkSpeed, EventSetWalkSpeedByVariable, EventPlaceOnTile,
    /* 8C */ EventPlaceOnTileByVariables, EventPlaceExactly, EventSetPriority, EventKeepNearMember,
    /* 90 */ EventShowObject, EventHideObject, EventMoveInDirection, unused,
    /* 94 */ EventWalkToObject, EventWalkToMember, EventWalkToTile, EventWalkToTileByVariables,
    /* 98 */ EventStepToObject, EventStepToMember, EventStepToTile, unused,
    /* 9C */ EventSlideInDirection, EventSlideByVariables, EventSlideToObject, EventSlideToMember,
    /* A0 */ EventSlideToTile, EventSlideToTileByVariables, unused, unused,
    /* A4 */ unused, unused, EventFace, EventFaceByVariable,
    /* A8 */ EventFaceObject, EventFaceMember, EventLoopAnimation, EventPlayAnimation,
    /* AC */ EventShowStillPicture, EventWait, EventResetAnimation, EventControlOnce,
    /* B0 */ EventControl, EventEndTurn, EventStayHere, EventLoopStanding,
    /* B4 */ EventLoopWalking, EventFollowObject, EventFollowMember, EventPlayAnimationTimes,
    /* B8 */ EventSetText, EventWait4, EventWait8, EventShowText,
    /* BC */ EventWait16, EventWait32, unused, unused,
    /* C0 */ EventAsk, EventShowTextTop, EventShowTextBottom, EventAskTop,
    /* C4 */ EventAskBottom, unused, unused, EventAddItemByVariable,
    /* C8 */ EventOpenMenu, EventIfItem, EventAddItem, EventRemoveItem,
    /* CC */ EventIfMoney, EventAddMoney, EventRemoveMoney, EventIfAvailable,
    /* D0 */ EventMakeAvailable, EventMakeUnavailable, EventIfInParty, EventJoinParty,
    /* D4 */ EventLeaveParty, EventEquip, EventDropFromParty, EventCountItem,
    /* D8 */ EventBattle, EventSendParty, EventGatherParty, unused,
    /* DC */ EventSetPlaceAfter, EventSetPlace, EventSetPlaceNoFade, EventGoToPlaceNoFade,
    /* E0 */ EventGoToPlace, EventGoToPlaceAtOnce, EventGoToPlaceByVariables, EventAllowExits,
    /* E4 */ EventCopyMapPiece, EventCopyMapPieceLater, EventScrollLayers, EventScrollTo,
    /* E8 */ EventPlayEffect, unused, EventPlayMusic, EventMusicVolume,
    /* EC */ EventSoundCommand, EventWaitMusicFade, EventWaitMusic, unused,
    /* F0 */ EventScreenBrightness, EventTintScreen, EventWaitBrightness, EventWaitTint,
    /* F4 */ EventShakeScreen, unused, unused, unused,
    /* F8 */ EventRestoreAll, EventRestoreHitPoints, EventRestoreMagicPoints, unused,
    /* FC */ unused, unused, EventDrawPolygon, EventSpecialScene
};

/* Command $FF with a number from $90 on; below that it is a scene (EventSpecialScene). */
EventCommand *const event_special_commands[16] = {
    /* 90 */ EventLightGrows, EventLightShrinks, EventGateFirst, EventGateSecond,
    /* 94 */ EventGateFirstToBlack, EventGateSecondToBlack, EventRestartGame, EventTintGrows,
    /* 98 */ EventTintShrinks, EventStartEffect7, EventStartEffect9, EventStartEffect11,
    /* 9C */ EventEndTint, EventAllowPush, EventRunEffect12, EventMarkSaveMemory
};
