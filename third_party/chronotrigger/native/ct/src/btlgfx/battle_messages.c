/* battle_messages.c: the band over the picture and what is said in it: messages of the battle's, which are waited for,
   what enemies say, and explanations. The letters of a text are all there at once. */
#include <string.h>

#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "data/btlgfx_windows_tables.h"
#include "input/pads.h"
#include "sound/sound.h"
#include "world/text.h"

/* The band's letters stand in both sets of tiles that layer 3 can have. */
enum { CANVASES = 2, CANVAS_ROW = MESSAGE_LOWER - MESSAGE_UPPER };
static TextCanvas canvas(unsigned n)
{
    return (TextCanvas){
        .tiles = n == 0 ? &field_over_tiles : &effect_layer_tiles,
        .first = MESSAGE_UPPER, .row_apart = CANVAS_ROW, .columns = MESSAGE_COLUMNS
    };
}

/*
 * @routine CD:0239 BattleGfxClearMessage, CD:0235 BattleGfxClearMessageFar
 * WHAT IT DOES: Clears the tiles that the messages are written into.
 */
void BattleGfxClearMessage(void)
{
    for (unsigned n = 0; n < CANVASES; n++) {
        TextCanvas one = canvas(n);

        TextCanvasClear(&one);
    }
}

/*
 * @routine CD:025E BattleGfxPrepareMessage
 * WHAT IT DOES: Writes a text into the band's tiles, the whole of it.
 */
static void BattleGfxPrepareMessage(const BlockSet *texts, u8 number, const u32 inserts[TEXT_INSERTS], u8 item)
{
    enum { WHOLE_LINE = 64 };

    BattleGfxClearMessage();
    for (unsigned n = 0; n < CANVASES; n++) {
        TextWriter writer = {
            .canvas = canvas(n), .margin = TEXT_MARGIN_WINDOW, .letters_a_step = WHOLE_LINE, .item = item
        };

        memcpy(writer.inserts, inserts, sizeof writer.inserts);
        TextStart(&writer, texts, number);
        do {
            TextStep(&writer);
        } while (writer.stop == TEXT_STEP_DONE);
    }
}

static const u32 no_inserts[TEXT_INSERTS];

/*
 * @routine CD:01A5 BattleGfxMessageTime
 * WHAT IT DOES: How many frames a message stays, by the player's setting.
 */
static u8 BattleGfxMessageTime(void)
{
    return message_times[game.settings.message_speed & 7];
}

/* ---- messages that are waited for ---- */

/* What the band had before is over: a message is read to its end, and nothing is explained meanwhile. */
static void begin_message(u8 number)
{
    const u32 inserts[TEXT_INSERTS] = { message_values.numbers[0], message_values.numbers[1] };
    u8 sound = message_sounds[number];

    if (sound != SOUND_NO_EFFECT) {
        BattleGfxPlaySound(sound, SOUND_MIDDLE);
    }
    message_band = (BattleMessages){ .speech_line = HELP_NONE, .subject = HELP_NONE, .message_shown = true };
    BattleGfxPrepareMessage(&battle_messages, number, inserts, message_values.item);
}

/*
 * @routine CD:01B3 BattleGfxMessage
 * WHAT IT DOES: Shows a message of the battle's, waits until its time is over or the button is pressed, and takes it
 *   away.
 * HOW: Some have a sound. The band comes two frames after the text. Then 16 frames pass in which no button counts, and
 *   the time by the player's setting begins; the one that says that the party has got away always stays for 60 frames.
 *   Another 16 frames pass when the band has gone.
 */
Flow BattleGfxMessage(u8 number)
{
    enum { TEXT, SECOND_FRAME, BAND, FIRST_REST, READ, LAST_REST };
    enum { REST = 16, FLED_FRAMES = 60 };
    struct { u8 left; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case TEXT:
        begin_message(number);
        step->at = SECOND_FRAME;
        return flow_wait();
    case SECOND_FRAME:
        step->at = BAND;
        return flow_wait();
    case BAND:
        battle_screen.band_shown = true;
        k->left = number == MESSAGE_FLED ? FLED_FRAMES : BattleGfxMessageTime();
        step->at = FIRST_REST;
        // fall through
    case FIRST_REST:
        if (BattleGfxWaitFrames(REST) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = READ;
        // fall through
    case READ:
        do {
            if (BattleGfxWaitFrameWithMenus() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->left--;
        } while (k->left != 0 && (number == MESSAGE_FLED || (battle_buttons.held & BUTTON_A) == 0));
        battle_screen.band_shown = false;
        message_band.message_shown = false;
        step->at = LAST_REST;
        // fall through
    case LAST_REST:
        if (BattleGfxWaitFrames(REST) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* ---- what goes by itself ---- */

static void show_for_a_time(void)
{
    message_band.countdown = BattleGfxMessageTime();
    message_band.timed = true;
}

/*
 * @routine CD:0295 BattleGfxEnemySpeech
 * WHAT IT DOES: Shows a line that an enemy says and goes on; explanations stay away meanwhile. The line that is there
 *   already stays as it is.
 */
Flow BattleGfxEnemySpeech(u8 number)
{
    enum { TEXT, SECOND_FRAME, BAND, REST, MENUS };
    enum { REST_FRAMES = 8 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case TEXT:
        message_band.speech_shown = true;
        if (number == message_band.speech_line) {
            break;
        }
        message_band.timed = false;
        message_band.subject = HELP_NONE;
        BattleGfxPrepareMessage(&enemy_speeches, number, no_inserts, 0);
        step->at = SECOND_FRAME;
        return flow_wait();
    case SECOND_FRAME:
        step->at = BAND;
        return flow_wait();
    case BAND:
        battle_screen.band_shown = true;
        step->at = REST;
        // fall through
    case REST:
        if (BattleGfxWaitFrames(REST_FRAMES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        message_band.speech_line = number;
        show_for_a_time();
        step->at = MENUS;
        // fall through
    case MENUS:
        if (BattleGfxWaitFrameWithMenus() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* Something else than before is to be explained, and the band is free for it. */
static bool new_subject(u8 subject)
{
    if (message_band.speech_shown || message_band.message_shown || subject == message_band.subject) {
        return false;
    }
    message_band.subject = subject;
    return subject != HELP_NONE;
}

/*
 * @routine CD:04DF BattleGfxPrintHelpLetter
 * WHAT IT DOES: An explanation is there, with all its letters, and its time begins.
 */
static void BattleGfxPrintHelpLetter(void)
{
    battle_screen.band_shown = true;
    show_for_a_time();
}

/*
 * @routine CD:02E3 BattleGfxHelpMessage
 * WHAT IT DOES: Names the enemy that is pointed at, by one of two messages of the battle's. Nothing while an enemy
 *   speaks or a message is read, nor for the one that was named last.
 */
static void BattleGfxHelpMessage(u8 number, u8 subject)
{
    enum { ENEMIES_FROM = 0xE0 };       /* so that no enemy is taken for the technique explained before */

    if (subject < FIRST_ENEMY || subject >= FIGHTERS) {
        (void)new_subject(HELP_NONE);
        return;
    }
    if (new_subject((u8)(ENEMIES_FROM + subject))) {
        const u32 inserts[TEXT_INSERTS] = {
            enemy_figures[subject - FIRST_ENEMY].kind, fighters[subject].hp, fighters[subject].hp_most
        };

        BattleGfxPrepareMessage(&battle_messages, number, inserts, 0);
        BattleGfxPrintHelpLetter();
    }
}

/*
 * @routine CD:02D8 BattleGfxHelpMessage11
 * WHAT IT DOES: Names the enemy pointed at, with its hit points. HELP_NONE only forgets who was named.
 */
void BattleGfxHelpMessage11(u8 subject)
{
    enum { WITH_LIFE = 11 };

    BattleGfxHelpMessage(WITH_LIFE, subject);
}

/*
 * @routine CD:02CB BattleGfxHelpMessage12
 * WHAT IT DOES: Names the enemy pointed at, without its hit points.
 */
void BattleGfxHelpMessage12(u8 subject)
{
    enum { NAME_ALONE = 12 };

    BattleGfxHelpMessage(NAME_ALONE, subject);
}

/*
 * @routine CD:0310 BattleGfxTechHelp
 * WHAT IT DOES: Explains a technique, unless an enemy speaks or a message is read. The same one again shows nothing;
 *   HELP_NONE only forgets what was explained.
 */
void BattleGfxTechHelp(u8 technique)
{
    if (new_subject(technique)) {
        BattleGfxPrepareMessage(&technique_helps, technique, no_inserts, 0);
        BattleGfxPrintHelpLetter();
    }
}

/* Once a frame: takes a speech or an explanation away when its time is over. */
void BattleGfxMessageTimeStep(void)
{
    if (!message_band.timed || --message_band.countdown != 0) {
        return;
    }
    if (message_band.speech_shown) {
        message_band.speech_line = HELP_NONE;
    }
    message_band.speech_shown = message_band.timed = false;
    battle_screen.band_shown = false;
}
