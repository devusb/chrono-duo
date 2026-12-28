/*
 * scene_script.c: the scripts of a scene's two objects. A script sets the object's sixteen numbers and adds to them,
 * goes round in loops, sets routines to work and stops them, asks for sounds and waits for marks in the music. It runs
 * until one of its commands ends the frame.
 */
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "sound/sound.h"
#include "system/window_shapes.h"

SceneObject scene_objects[SCENE_OBJECTS];

void SceneScriptStart(unsigned object, SceneScript script)
{
    scene_objects[object].at = scene_script_starts[script];
}

/*
 * @routine C3:0C92 SceneScriptLoopCount
 * WHAT IT DOES: One end of a loop: back to its beginning, or on.
 * HOW: The body has run once before the command is reached, so that it runs once more than the count says.
 */
static void loop(SceneObject *object, const SceneCommand *command)
{
    u16 *turns = &object->turns[command->word];

    if (*turns != 0 && *turns >= command->value) {
        *turns = 0;
    } else {
        (*turns)++;
        object->at = command->to;
    }
}

/*
 * @routine C3:0C19 SceneScriptPutByte
 * @routine C3:0C41 SceneScriptPutWord
 * WHAT IT DOES: Sets a number of the scene. The original's commands wrote to any place.
 */
static void put(SceneNumber number, s16 value)
{
    switch (number) {
    case NUMBER_WIPE:
        WindowWipeStart(value == 1 ? WIPE_COVERS : WIPE_UNCOVERS);
        break;
    case NUMBER_SCENE:
        scene_number = (scene_number & 0xFF00) | (u8)value;
        break;
    case NUMBER_MUSIC:
        scene_music = (u8)value;
        break;
    case NUMBER_LIGHT:
        scene_light = (u8)value;
        break;
    case NUMBER_FADE_FRAMES:            /* the frames of a step, and those left of this one: always the same */
        scene_fade_frames = (u8)value;
        scene_fade_left = (u8)value;
        break;
    case NUMBER_CAN_PAUSE:
        scene_can_pause = value != 0;
        break;
    case NUMBER_NO_RESTART:
        scene_no_restart = value != 0;
        break;
    default:
        SceneOwnNumber(number, value);
        break;
    }
}

/*
 * @routine C3:0C5F SceneScriptPutRegister
 * WHAT IT DOES: Changes a setting of the picture.
 */
static void screen(SceneScreen setting, u8 value)
{
    enum { SPRITES_CUT_BY_SECOND = 0x0C, HALF = 0x40 };

    switch (setting) {
    case SCREEN_PLANE_GOES_ON:
        picture.mode7.outside = 0;
        picture.ground.outside = GROUND_REPEATS;
        break;
    case SCREEN_SPRITE_WINDOWS:         /* the one value that is used: outside the second window */
        picture.window_use[LAYER_SPRITES] = value == SPRITES_CUT_BY_SECOND ? NSHVC_WIN2 | NSHVC_WIN2_INVERT : 0;
        break;
    case SCREEN_WINDOW_LEFT:
        picture.window[0].left = value;
        break;
    case SCREEN_WINDOW_RIGHT:
        picture.window[0].right = value;
        break;
    case SCREEN_SHOWN:
        picture.main = value;
        break;
    case SCREEN_SUB:
        picture.sub = value;
        break;
    case SCREEN_CUT:
        picture.window_main = value;
        break;
    case SCREEN_MATHS:
        picture.math_layers = value & 0x3F;
        picture.math_half = (value & HALF) != 0;
        picture.math_subtract = value >> 7;
        break;
    case SCREEN_TWO_PRIORITIES:
        picture.mode7.two_priorities = (value & 0x40) != 0;
        break;
    }
}

/*
 * @routine C3:0AFF SceneScriptRun
 * @routine C3:0B03 SceneScriptNext
 * @routine C3:0B95 SceneScriptEndScene
 * @routine C3:0B9F SceneScriptGoTo
 * @routine C3:0BA6 SceneScriptGoToNextFrame
 * @routine C3:0BAA SceneScriptEndFrame
 * @routine C3:0BAB SceneScriptAddFrameTask
 * @routine C3:0BB1 SceneScriptSkipWord
 * @routine C3:0BB5 SceneScriptSkipByte
 * @routine C3:0BBC SceneScriptRemoveFrameTask
 * @routine C3:0BC4 SceneScriptAddBlankTask
 * @routine C3:0BCC SceneScriptRemoveBlankTask
 * @routine C3:0BD4 SceneScriptSound
 * @routine C3:0C28 SceneScriptSkipByteFar
 * @routine C3:0C2A SceneScriptWaitForMusic
 * @routine C3:0C51 SceneScriptRunRoutine
 * @routine C3:0C7C SceneScriptCall
 * @routine C3:0C85 SceneScriptReturn
 * @routine C3:0C8C SceneScriptLoop
 * WHAT IT DOES: Reads and does the script's commands, one after the other, until one of them ends the frame.
 */
void SceneScriptRun(unsigned number)
{
    SceneObject *object = &scene_objects[number];
    s16 *words = object->of.words;

    for (;;) {
        const SceneCommand *command = &scene_scripts[object->at++];

        switch ((SceneCommandKind)command->does) {
        case SCRIPT_SET:
            words[command->word] = command->value;
            break;
        case SCRIPT_ADD:
            words[command->word] = (s16)(words[command->word] + command->value);
            break;
        case SCRIPT_SET_FROM:
            words[command->word] = words[command->value];
            break;
        case SCRIPT_ADD_FROM:
            words[command->word] = (s16)(words[command->word] + words[command->value]);
            break;
        case SCRIPT_LOOP:
            loop(object, command);
            break;
        case SCRIPT_LOOP_FRAMES:
            loop(object, command);
            return;
        case SCRIPT_RUN:
            SceneRunRoutine((SceneRoutine)command->value);  /* one that sets the script's place takes it there */
            break;
        case SCRIPT_FRAME_TASK:
            SceneAddFrameTask((SceneRoutine)command->value);
            break;
        case SCRIPT_NO_FRAME_TASK:
            SceneRemoveFrameTask((SceneRoutine)command->value);
            break;
        case SCRIPT_BLANK_TASK:
            SceneAddBlankTask((SceneRoutine)command->value);
            break;
        case SCRIPT_NO_BLANK_TASK:
            SceneRemoveBlankTask((SceneRoutine)command->value);
            break;
        case SCRIPT_PUT:
            put((SceneNumber)command->word, command->value);
            break;
        case SCRIPT_OTHER_WORD:
            scene_objects[command->word >> 4].of.words[command->word & 0x0F] = command->value;
            break;
        case SCRIPT_OTHER_SCRIPT:
            scene_objects[command->word].at = command->to;
            break;
        case SCRIPT_SCREEN:
            screen((SceneScreen)command->word, (u8)command->value);
            break;
        case SCRIPT_CALL:
            object->back = object->at;
            object->at = command->to;
            break;
        case SCRIPT_RETURN:
            object->at = object->back;
            break;
        case SCRIPT_WAIT_MARK:
            if (SoundSongMark() < command->value) {
                object->at--;
                return;
            }
            break;
        case SCRIPT_SOUND:
            SceneSound(command->word, (u8)command->value, (u8)(command->value >> 8), (u8)command->to);
            break;
        case SCRIPT_FRAME_ENDS:
            return;
        case SCRIPT_GO_ON_NEXT_FRAME:
            object->at = command->to;
            return;
        case SCRIPT_GO_ON:
            object->at = command->to;
            break;
        case SCRIPT_SCENE_ENDS:
            object->at--;
            scene_over = true;
            return;
        }
    }
}

/*
 * @routine 7E:3749 SceneObjectA
 * WHAT IT DOES: A frame task: runs the first object's script.
 */
void SceneObjectA(void)
{
    SceneScriptRun(VIEW_OBJECT);
}

/*
 * @routine 7E:3754 SceneObjectB
 * WHAT IT DOES: A frame task: runs the second object's script.
 */
void SceneObjectB(void)
{
    SceneScriptRun(MOVING_OBJECT);
}
