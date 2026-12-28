/* script_run.c: the scripts of the world maps: a frame of one, its jumps, calls and starts, and the tables of all
   commands and routines. */
#include "world/world_scripts.h"

/* ---- starting, calling, ending ---- */

/*
 * @routine C2:1C81 WorldScriptEnd
 *
 * WHAT IT DOES: The script is over, and its object goes.
 */
static WorldScriptGoes step_end(WorldObject *object, const WorldStep *step)
{
    (void)object;
    (void)step;
    return SCRIPT_OVER;
}

/*
 * @routine C2:11F6 WorldScriptStartScript
 *
 * WHAT IT DOES: Starts another script in an object of its own, which takes over this one's place and picture.
 */
static WorldScriptGoes step_start_script(WorldObject *object, const WorldStep *step)
{
    (void)object;
    WorldStartScript(step->to);
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:1A2D WorldScriptStartScriptInKeptSlot
 *
 * WHAT IT DOES: The same in one of the places that run before all others.
 */
static WorldScriptGoes step_start_script_kept(WorldObject *object, const WorldStep *step)
{
    (void)object;
    WorldStartScriptInKeptPlace(step->to);
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:1839 WorldScriptStartObject
 *
 * WHAT IT DOES: Starts an object that the program itself runs: the leader, a follower, the Epoch, clouds and so on.
 */
static WorldScriptGoes step_start_object(WorldObject *object, const WorldStep *step)
{
    (void)object;
    WorldStartObject((WorldObjectKind)step->what);
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:136A WorldScriptGoTo
 *
 * WHAT IT DOES: Goes on at another place of the script.
 */
static WorldScriptGoes step_go_to(WorldObject *object, const WorldStep *step)
{
    object->step = step->to;
    return SCRIPT_JUMPED;
}

/*
 * @routine C2:1848 WorldScriptCall
 *
 * WHAT IT DOES: Runs a piece of script that comes back here. The object keeps one way back, so a piece that was called
 * calls no other.
 */
static WorldScriptGoes step_call(WorldObject *object, const WorldStep *step)
{
    object->back = object->step + 1;
    object->step = step->to;
    return SCRIPT_JUMPED;
}

/*
 * @routine C2:185F WorldScriptReturn
 *
 * WHAT IT DOES: Goes back to where the piece of script was called.
 */
static WorldScriptGoes step_return(WorldObject *object, const WorldStep *step)
{
    (void)step;
    object->step = object->back;
    return SCRIPT_JUMPED;
}

/* ---- the routines ---- */

/* By WorldRoutine. */
WorldRoutineRun *const world_routines[WORLD_ROUTINES] = {
    [ROUTINE_ASK_TILES] = WorldAskTiles,
    [ROUTINE_ASK_LAYER_3] = WorldAskLayer3,
    [ROUTINE_ASK_SPRITES] = WorldAskSprites,
    [ROUTINE_ASK_COLOURS] = WorldAskColours,
    [ROUTINE_MAKE_BLOCK_PATTERN] = WorldMakeBlockPattern,
    [ROUTINE_KEEP_PARTY] = WorldKeepParty,
    [ROUTINE_FLAG_A] = WorldSetFieldFlagA,
    [ROUTINE_FLAG_B] = WorldSetFieldFlagB,
    [ROUTINE_ASK_FLAG] = WorldAskFieldFlag,
    [ROUTINE_BYTE_A] = WorldSetFieldByteA,
    [ROUTINE_BYTE_B] = WorldSetFieldByteB,
    [ROUTINE_STORY_BYTE] = WorldSetStoryByte,
    [ROUTINE_ASK_STORY_NUMBER] = WorldAskStoryNumber,
    [ROUTINE_CLEAR_SHARED] = NULL,              /* a byte that nobody reads */
    [ROUTINE_SONG_PLAYING] = WorldSetSongPlaying,
    [ROUTINE_KEEP_SONG_IN_BATTLE] = WorldKeepSongInBattle,
    [ROUTINE_CHANGE_SONG_IN_BATTLE] = WorldChangeSongInBattle,
    [ROUTINE_NOTE_LEFT_PLACE] = WorldNoteLeftPlace,
    [ROUTINE_REGION_SONG] = WorldStartRegionSong,
    [ROUTINE_DRAW_WORLD_SMALL] = WorldDrawWorldSmall,
    [ROUTINE_ERA_BACKDROP] = WorldSetEraBackdrop,
    [ROUTINE_ERA_TILE_MAP] = WorldSendEraTileMap,

    [ROUTINE_PLACE_BELOW] = WorldPlaceBelowScreen,
    [ROUTINE_PLACE_BELOW_AT_SPOT] = WorldPlaceBelowAtSpot,
    [ROUTINE_PICK_SPEED] = WorldPickSpeed,
    [ROUTINE_IS_ON_SCREEN] = WorldIsOnScreen,
    [ROUTINE_SPEED_UP_DOWN] = WorldSpeedUpDown,
    [ROUTINE_NUDGE_RIGHT] = WorldNudgeRight,
    [ROUTINE_PLACE_IN_FIRST_SQUARE] = WorldPlaceInFirstSquare,
    [ROUTINE_PLACE_IN_SECOND_SQUARE] = WorldPlaceInSecondSquare,
    [ROUTINE_PLACE_IN_VIEW] = WorldPlaceByChanceInView,
    [ROUTINE_SPEED_UP_BY_SLOT] = WorldSpeedUpBySlot,
    [ROUTINE_PLACE_ON_RIM] = WorldPlaceOnRim,
    [ROUTINE_DRIFT_FASTER] = WorldLayer3DriftFaster,

    [ROUTINE_START_WINDOW_1] = WorldStartWindow1,
    [ROUTINE_START_WINDOW_2] = WorldStartWindow2,
    [ROUTINE_CIRCLE] = WorldCircleDraw,
    [ROUTINE_SECOND_CIRCLE] = WorldSecondCircleDraw,
    [ROUTINE_FLAT_CIRCLE_1] = WorldFlatCircleWindow1,
    [ROUTINE_FLAT_CIRCLE_2] = WorldFlatCircleWindow2,
    [ROUTINE_LONG_CIRCLE_1] = WorldLongCircleWindow1,
    [ROUTINE_LONG_CIRCLE_2] = WorldLongCircleWindow2,
    [ROUTINE_NOISE_START] = WorldNoiseStart,
    [ROUTINE_NOISE_MOVE] = WorldNoiseMove,
    [ROUTINE_NOISE_SHOW] = WorldNoiseShow,
    [ROUTINE_NOISE_REST] = WorldNoiseRest,
    [ROUTINE_SWAY_START] = WorldSwayStart,
    [ROUTINE_SWAY_MOVE] = WorldSwayMove,
    [ROUTINE_HEAVE_START] = WorldHeaveStart,
    [ROUTINE_HEAVE_MOVE] = WorldHeaveMove,
    [ROUTINE_LIGHT_START] = WorldLightListStart,
    [ROUTINE_LIGHT_MOVE] = WorldLightListMove,
    [ROUTINE_GROUND_LIGHT_START] = WorldGroundLightStart,
    [ROUTINE_GROUND_LIGHT_MOVE] = WorldGroundLightMove,
    [ROUTINE_WIPE_START] = WorldLineWipeStart,
    [ROUTINE_WIPE_STEP] = WorldLineWipeStep,
    [ROUTINE_LAYER_1_HEAVE_START] = WorldLayer1HeaveStart,
    [ROUTINE_LAYER_1_HEAVE_MOVE] = WorldLayer1HeaveMove,

    [ROUTINE_GROUND_START] = WorldTiltedGroundStart,
    [ROUTINE_GROUND_DRAW] = WorldTiltedGroundDraw,
    [ROUTINE_GROUND_TURN] = WorldTiltedGroundTurn,
    [ROUTINE_EPOCH_SHOW_WAY] = WorldEpochShowWay,
    [ROUTINE_EPOCH_LEAP_AHEAD] = WorldEpochLeapAhead
};

/*
 * @routine C2:1807 WorldScriptRunRoutine
 * @routine C2:1819 WorldCallScriptRoutine
 * @routine C2:181C WorldScriptRunFarRoutine
 * @routine C2:1836 WorldCallFarScriptRoutine
 *
 * WHAT IT DOES: Runs a routine of the program once.
 */
static WorldScriptGoes step_run(WorldObject *object, const WorldStep *step)
{
    WorldRoutineRun *run = world_routines[step->what];

    if (run != NULL) {
        run(object, step->x);
    }
    return SCRIPT_GOES_ON;
}

/* ---- the commands ---- */

static WorldCommandRun *const commands[WORLD_COMMANDS] = {
    [STEP_END] = step_end,
    [STEP_RESET] = WorldStepReset,
    [STEP_SET_PALETTE] = WorldStepSetPalette,
    [STEP_SET_DEPTH] = WorldStepSetDepth,
    [STEP_PUT_TILES] = WorldStepPutTiles,
    [STEP_COLOURS] = WorldStepColours,
    [STEP_OPEN_MAP] = WorldStepOpenMap,
    [STEP_SET_TILE] = WorldStepSetTile,
    [STEP_COPY_TILES] = WorldStepCopyTiles,
    [STEP_TAKE_OVER] = WorldStepTakeOver,
    [STEP_START_SCRIPT] = step_start_script,
    [STEP_START_SCRIPT_KEPT] = step_start_script_kept,
    [STEP_START_OBJECT] = step_start_object,
    [STEP_SET] = WorldStepSet,
    [STEP_ADD] = WorldStepAdd,
    [STEP_SET_BITS] = WorldStepSetBits,
    [STEP_CLEAR_BITS] = WorldStepClearBits,
    [STEP_COPY] = WorldStepCopy,
    [STEP_GO_TO] = step_go_to,
    [STEP_LOOP] = WorldStepLoop,
    [STEP_IF] = WorldStepIf,
    [STEP_IF_NOT] = WorldStepIfNot,
    [STEP_IF_BITS] = WorldStepIfBits,
    [STEP_IF_NO_BITS] = WorldStepIfNoBits,
    [STEP_IF_BELOW] = WorldStepIfBelow,
    [STEP_IF_FROM] = WorldStepIfFrom,
    [STEP_CALL] = step_call,
    [STEP_RETURN] = step_return,
    [STEP_FADE_OUT] = WorldStepFadeOut,
    [STEP_FADE_IN] = WorldStepFadeIn,
    [STEP_INTO_BLOCKS] = WorldStepIntoBlocks,
    [STEP_FROM_BLOCKS] = WorldStepFromBlocks,
    [STEP_SET_PLACE] = WorldStepSetPlace,
    [STEP_SPEED_ACROSS] = WorldStepSpeedAcross,
    [STEP_SPEED_DOWN] = WorldStepSpeedDown,
    [STEP_SET_PICTURE] = WorldStepSetPicture,
    [STEP_MOVE] = WorldStepMove,
    [STEP_SHOW] = WorldStepShow,
    [STEP_WAIT] = WorldStepWait,
    [STEP_GO_ACROSS] = WorldStepGoAcross,
    [STEP_GO_DOWN] = WorldStepGoDown,
    [STEP_SCROLL_MAP] = WorldStepScrollMap,
    [STEP_SCROLL_LAYER] = WorldStepScrollLayer,
    [STEP_DRAW_LAYER] = WorldStepDrawLayer,
    [STEP_RUN] = step_run,
    [STEP_PLACE_ON] = WorldStepPlaceOn,
    [STEP_PLACE_OFF] = WorldStepPlaceOff,
    [STEP_SOUND] = WorldStepSound,
    [STEP_SONG] = WorldStepSong
};

/*
 * @routine C2:0F63 WorldRunScript
 *
 * WHAT IT DOES: A frame of a script: its commands one after the other, until one has to wait.
 *
 * HOW: The command that waits is the first of the next frame again, with what it has kept in the object. Each new one
 * finds that at 0.
 */
bool WorldRunScript(WorldObject *object)
{
    for (;;) {
        const WorldStep *step = &world_steps[object->step];

        switch (commands[step->command](object, step)) {
        case SCRIPT_WAITS:
            return false;
        case SCRIPT_OVER:
            return true;
        case SCRIPT_GOES_ON:
            object->step++;
            break;
        case SCRIPT_JUMPED:
            break;
        }
        object->wait = 0;
        object->command_state = 0;
    }
}
