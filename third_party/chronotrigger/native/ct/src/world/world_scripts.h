/*
 * world_scripts.h: the scripts of the world maps, which the objects run. The commands, the values and the routines a
 * script can name are the enums of data/world_script_tables.h.
 */
#ifndef CT_WORLD_SCRIPTS_H
#define CT_WORLD_SCRIPTS_H

#include "world/world_objects.h"

/* A frame of the object's script: its commands until one has to wait. True: the script is over. */
bool WorldRunScript(WorldObject *object);

/* What a command says. */
typedef enum WorldScriptGoes {
    SCRIPT_GOES_ON,                     /* the next step at once */
    SCRIPT_WAITS,                       /* this step again in the next frame */
    SCRIPT_JUMPED,                      /* object->step is set already: that one at once */
    SCRIPT_OVER
} WorldScriptGoes;
typedef WorldScriptGoes WorldCommandRun(WorldObject *object, const WorldStep *step);

/* The commands, by their files. script_run.c has END, START_SCRIPT, START_SCRIPT_KEPT, START_OBJECT, GO_TO, CALL,
   RETURN, RUN and the table of all. */
/* script_places.c */
WorldCommandRun WorldStepSet, WorldStepAdd, WorldStepSetBits, WorldStepClearBits, WorldStepCopy;
/* script_branches.c */
WorldCommandRun WorldStepLoop, WorldStepIf, WorldStepIfNot, WorldStepIfBits, WorldStepIfNoBits, WorldStepIfBelow,
    WorldStepIfFrom;
/* script_motion.c */
WorldCommandRun WorldStepReset, WorldStepSetPalette, WorldStepSetDepth, WorldStepSetPlace, WorldStepSpeedAcross,
    WorldStepSpeedDown, WorldStepSetPicture, WorldStepMove, WorldStepShow, WorldStepWait, WorldStepGoAcross,
    WorldStepGoDown, WorldStepScrollMap, WorldStepScrollLayer;
/* script_map.c */
WorldCommandRun WorldStepOpenMap, WorldStepSetTile, WorldStepCopyTiles, WorldStepTakeOver, WorldStepDrawLayer,
    WorldStepPlaceOn, WorldStepPlaceOff;
/* tile_upload.c */
WorldCommandRun WorldStepPutTiles;
/* palette_fade.c, screen_fade.c, music.c */
WorldCommandRun WorldStepColours, WorldStepFadeOut, WorldStepFadeIn, WorldStepIntoBlocks, WorldStepFromBlocks,
    WorldStepSound, WorldStepSong;

/* Every value a script can name (script_places.c). One that is a byte in the record stays one: 255 and one more is 0.
   */
s32 WorldValueGet(const WorldObject *object, WorldValue value);
void WorldValueSet(WorldObject *object, WorldValue value, s32 to);

/* What STEP_RUN calls; `given` is the step's x. An answer goes into world_map.answer. */
typedef void WorldRoutineRun(WorldObject *object, s32 given);
extern WorldRoutineRun *const world_routines[WORLD_ROUTINES];   /* script_run.c */

/* Two of an object's numbers as one, the first the lower half; and four of them. */
static inline s16 world_number_pair(const WorldObject *object, unsigned n)
{
    return (s16)(object->numbers[n] | object->numbers[n + 1] << 8);
}
static inline void world_number_pair_set(WorldObject *object, unsigned n, int value)
{
    object->numbers[n] = (u8)value;
    object->numbers[n + 1] = (u8)(value >> 8);
}

/* ---- the routines, by their files ---- */

/* script_loads.c and native_loads.c */
WorldRoutineRun WorldAskTiles, WorldAskLayer3, WorldAskSprites, WorldAskColours, WorldMakeBlockPattern, WorldKeepParty,
    WorldSetFieldFlagA, WorldSetFieldFlagB, WorldAskFieldFlag, WorldSetFieldByteA, WorldSetFieldByteB,
    WorldSetStoryByte, WorldAskStoryNumber, WorldSetSongPlaying, WorldKeepSongInBattle, WorldChangeSongInBattle,
    WorldNoteLeftPlace, WorldDrawWorldSmall;
/* music.c */
WorldRoutineRun WorldStartRegionSong;
/* chance_places.c and native_places.c */
WorldRoutineRun WorldPlaceBelowScreen, WorldPlaceBelowAtSpot, WorldPickSpeed, WorldIsOnScreen, WorldSpeedUpDown,
    WorldNudgeRight, WorldPlaceInFirstSquare, WorldPlaceInSecondSquare, WorldPlaceByChanceInView, WorldSpeedUpBySlot,
    WorldLayer3DriftFaster;
/* native_shapes.c */
WorldRoutineRun WorldPlaceOnRim, WorldCircleDraw, WorldSecondCircleDraw, WorldFlatCircleWindow1, WorldFlatCircleWindow2,
    WorldLongCircleWindow1, WorldLongCircleWindow2;
/* script_lines.c and native_lines.c */
WorldRoutineRun WorldStartWindow1, WorldStartWindow2, WorldNoiseStart, WorldNoiseMove, WorldNoiseShow, WorldNoiseRest,
    WorldSwayStart, WorldSwayMove, WorldHeaveStart, WorldHeaveMove, WorldLightListStart, WorldLightListMove,
    WorldGroundLightStart, WorldGroundLightMove, WorldLineWipeStart, WorldLineWipeStep, WorldLayer1HeaveStart,
    WorldLayer1HeaveMove;
/* tilted_ground.c */
WorldRoutineRun WorldTiltedGroundStart, WorldTiltedGroundDraw, WorldTiltedGroundTurn;
/* era_map.c: for the first world's ground script, which shows the small world too */
WorldRoutineRun WorldSetEraBackdrop, WorldSendEraTileMap;
/* epoch_travel.c */
WorldRoutineRun WorldEpochShowWay, WorldEpochLeapAhead;

#endif
