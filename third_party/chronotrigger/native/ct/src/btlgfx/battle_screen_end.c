/* battle_screen_end.c: the battle's windows open and close, and the battle's end on the screen. */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"
#include "field/field.h"
#include "sound/sound.h"

/*
 * @routine CD:0399 BattleGfxScreenLive
 * WHAT IT DOES: The battle's whole work is done from the next frame on.
 */
void BattleGfxScreenLive(void)
{
    battle_screen.stage = STAGE_WHOLE;
}

/* ---- the windows ---- */

/*
 * @routine CD:04FD BattleGfxOpenWindows
 * WHAT IT DOES: Gives the order to open the battle's windows, with its sound.
 */
void BattleGfxOpenWindows(void)
{
    enum { SOUND_WINDOWS = 8 };

    BattleGfxPlaySound(SOUND_WINDOWS, SOUND_MIDDLE);
    battle_screen.windows_steps = WINDOWS_MOVE_STEPS;
    battle_screen.windows_move = WINDOWS_START;
}

/*
 * @routine CD:0516 BattleGfxCloseWindows
 * WHAT IT DOES: Gives the order to close them.
 */
void BattleGfxCloseWindows(void)
{
    battle_screen.layout = LAYOUT_CLOSING;
    battle_screen.windows_rows = WINDOW_LINES;
    battle_screen.windows_steps = WINDOWS_MOVE_STEPS;
    battle_screen.windows_move = WINDOWS_CLOSE;
}

/*
 * @routine CD:0534 BattleGfxWindowsStandStill
 * WHAT IT DOES: Tells whether they have finished opening or closing.
 */
bool BattleGfxWindowsStandStill(void)
{
    return battle_screen.windows_steps == 0;
}

/*
 * @routine CD:053C BattleGfxOpenWindowsStep
 * WHAT IT DOES: Opens them by a row more above and below. With the last step they are as they stay.
 */
static void BattleGfxOpenWindowsStep(void)
{
    if (battle_screen.windows_steps == 0) {
        battle_screen.windows_move = WINDOWS_STAND;
        return;
    }
    battle_screen.windows_rows += 2;
    if (--battle_screen.windows_steps == 0) {
        battle_screen.layout = LAYOUT_PLAIN;
    }
}

/*
 * @routine CD:0577 BattleGfxCloseWindowsStep
 * WHAT IT DOES: Closes them by a row above and below.
 */
static void BattleGfxCloseWindowsStep(void)
{
    battle_screen.windows_rows -= 2;
    if (--battle_screen.windows_steps == 0) {
        battle_screen.layout = LAYOUT_OPENING;
        battle_screen.windows_move = WINDOWS_STAND;
    }
}

/*
 * @routine CD:05B2 BattleGfxMoveWindows
 * WHAT IT DOES: One step of the windows' opening or closing; the frame's work asks for two in a frame.
 */
void BattleGfxMoveWindows(void)
{
    switch ((WindowsMove)battle_screen.windows_move) {
    case WINDOWS_STAND:
        break;
    case WINDOWS_START:
        battle_screen.layout = LAYOUT_OPENING;
        battle_screen.windows_rows = WINDOWS_ROWS_FIRST;
        battle_screen.windows_move = WINDOWS_OPEN;
        break;
    case WINDOWS_OPEN:
        BattleGfxOpenWindowsStep();
        break;
    case WINDOWS_CLOSE:
        BattleGfxCloseWindowsStep();
        break;
    }
}

/* ---- the end ---- */

/*
 * @routine CD:039E BattleGfxFadeMusic
 * WHAT IT DOES: Lets the battle's music fade out, and 15 frames pass.
 */
static Flow BattleGfxFadeMusic(void)
{
    enum { ORDER, PASSES };
    enum { FADE = 0x10, FRAMES = 15 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case ORDER:
        SoundRequest(SOUND_SONG_VOLUME, FADE, 0, 0);
        step->at = PASSES;
        // fall through
    case PASSES:
        if (BattleGfxWaitFrames(FRAMES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* And on until it is silent. */
static Flow fade_to_silence(void)
{
    enum { FADES, SILENT };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case FADES:
        if (BattleGfxFadeMusic() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SILENT;
        return flow_wait();
    case SILENT:
        if (SoundFadeLeft() != 0) {
            return flow_wait();
        }
    }
    return flow_done();
}

/*
 * @routine CD:0D62 BattleGfxStartEnding
 * WHAT IT DOES: Starts the effect that ends a special battle, with a song of its own at full volume.
 */
static Flow BattleGfxStartEnding(u8 effect)
{
    enum { VOLUME, SONG, LOADS };
    enum { ENDING_SONG = 0x3A };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case VOLUME:
        SoundRequest(SOUND_VOLUME, 0, SOUND_FULL, 0);
        step->at = SONG;
        return flow_wait();
    case SONG:
        SoundRequest(SOUND_SONG, ENDING_SONG, 0, 0);
        step->at = LOADS;
        // fall through
    case LOADS:
        if (BattleGfxLoadScreenEffect(effect) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        screen_effect.running = false;
        BattleGfxStartEffectScripts();
        screen_effect.running = true;
    }
    return flow_done();
}

/*
 * @routine CD:0D93 BattleGfxEndingWithoutEnemy
 * WHAT IT DOES: One of the two special endings: silence, and then an effect plays to its end.
 */
static Flow BattleGfxEndingWithoutEnemy(void)
{
    enum { ENEMY_GOES, SILENCE, EFFECT, PLAYS };
    enum { EFFECT_ENDING = 0x87 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case ENEMY_GOES:
        special_enemy.kind = 0;
        special_enemy.ends = false;
        step->at = SILENCE;
        // fall through
    case SILENCE:
        if (fade_to_silence() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = EFFECT;
        // fall through
    case EFFECT:
        if (BattleGfxStartEnding(EFFECT_ENDING) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = PLAYS;
        return flow_wait();
    case PLAYS:
        if (screen_effect.running) {
            return flow_wait();
        }
    }
    return flow_done();
}

/*
 * @routine CD:0DD8 BattleGfxWaitForScenery
 * WHAT IT DOES: Waits until the living scene, the effect and what it borrowed have come to rest, with the screen's work
 *   in every second frame.
 */
static Flow BattleGfxWaitForScenery(void)
{
    enum { FIRST_FRAME, SECOND_FRAME, WORK };
    enum { AT_REST_BELOW = 2 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case FIRST_FRAME:
        step->at = SECOND_FRAME;
        return flow_wait();
    case SECOND_FRAME:
        step->at = WORK;
        return flow_wait();
    case WORK:
        if (BattleGfxScreenWork() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (living_scene.step >= AT_REST_BELOW || living_scene.moving || screen_effect.layers_to_restore
            || action_show.playing || screen_effect.running) {
            step->at = SECOND_FRAME;
            return flow_wait();
        }
    }
    return flow_done();
}

/*
 * @routine CD:0DB1 BattleGfxEndingWithEnemy
 * WHAT IT DOES: The other one: silence, the living scene comes to rest, and 128 frames later an effect plays.
 */
static Flow BattleGfxEndingWithEnemy(void)
{
    enum { SILENCE, RESTS, PASSES, EFFECT, ENDS };
    enum { EFFECT_ENDING = 0x84, FAST_PACE = 3, LAST_COLOURS = 0x80, FRAMES = 128 };
    struct { u16 left; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case SILENCE:
        if (fade_to_silence() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        living_scene.pace = FAST_PACE;
        living_scene.order = LAST_COLOURS;
        step->at = RESTS;
        // fall through
    case RESTS:
        if (BattleGfxWaitForScenery() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        k->left = FRAMES;
        step->at = PASSES;
        // fall through
    case PASSES:
        if (flow_wait_frames(&k->left) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = EFFECT;
        // fall through
    case EFFECT:
        if (BattleGfxStartEnding(EFFECT_ENDING) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = ENDS;
        // fall through
    case ENDS:
        if (BattleGfxWaitForScenery() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

static bool music_plays_on(void)
{
    return (battle_request.options & BATTLE_MUSIC_PLAYS_ON) != 0;
}

/*
 * @routine CD:03B4 BattleGfxEndBattle
 * WHAT IT DOES: Ends the battle on the screen: the layers that the last effect has are given back, the music fades
 *   unless it plays on, the windows close, a special battle has its ending, and the place alone is there again.
 * HOW: The last battle ends in one of two ways by how it went; another special one has an ending only if it was not
 *   won. The field's music comes back once the battle's is silent.
 */
Flow BattleGfxEndBattle(void)
{
    enum {
        BEGINS, LAYERS_BACK, MUSIC, FADES, WINDOWS, CLOSING, ENDING, WITH_ENEMY, WITHOUT_ENEMY, PLACE, PLACE_ALONE,
        SILENCE, OVER
    };
    FlowStep *step = FLOW_ENTER_PLAIN();
    bool won = game.story[STORY_BATTLE_RESULT] == BATTLE_WON;

    for (;;) {
        switch (step->at) {
        case BEGINS:
            if (battle_request.scene_marks & SCENE_SONG_ENDS) {
                battle_request.options &= (u8)~BATTLE_MUSIC_PLAYS_ON;
            }
            step->at = screen_effect.layers_taken ? LAYERS_BACK : MUSIC;
            break;
        case LAYERS_BACK:
            if (BattleGfxRestoreLayers() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = MUSIC;
            break;
        case MUSIC:
            screen_effect.sound_waits = false;
            step->at = music_plays_on() ? WINDOWS : FADES;
            break;
        case FADES:
            if (BattleGfxFadeMusic() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = WINDOWS;
            break;
        case WINDOWS:
            BattleGfxCloseWindows();
            step->at = CLOSING;
            return flow_wait();
        case CLOSING:
            if (!BattleGfxWindowsStandStill()) {
                return flow_wait();
            }
            battle_screen.layout = LAYOUT_NO_WINDOWS;
            step->at = ENDING;
            return flow_wait();
        case ENDING:
            if (battle_request.scene_marks & SCENE_LIVING) {
                step->at = won ? WITH_ENEMY : WITHOUT_ENEMY;
            } else {
                step->at = (battle_request.scene_marks & SCENE_SPECIAL_END) && !won ? WITHOUT_ENEMY : PLACE;
            }
            break;
        case WITH_ENEMY:
            if (BattleGfxEndingWithEnemy() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = PLACE;
            break;
        case WITHOUT_ENEMY:
            if (BattleGfxEndingWithoutEnemy() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = PLACE;
            break;
        case PLACE:
            battle_screen.layout = LAYOUT_LEAVING;
            step->at = PLACE_ALONE;
            return flow_wait();
        case PLACE_ALONE:
            battle_screen.stage = STAGE_LEAVING;
            step->at = SILENCE;
            return flow_wait();
        case SILENCE:
            if (!music_plays_on() && SoundFadeLeft() != 0) {
                return flow_wait();
            }
            battle_request.scene_marks = 0;
            FieldMusicBack();
            step->at = OVER;
            return flow_wait();
        default:
            return flow_done();
        }
    }
}
