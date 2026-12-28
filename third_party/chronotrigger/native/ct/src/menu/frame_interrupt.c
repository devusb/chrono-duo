/* frame_interrupt.c: what the menus do at the beginning of every frame, the pad with the player's own buttons, and the
   clock that counts the time played. */
#include "menu/menu_core.h"

Buttons pad_now, pad_new, pad_again;
u8 menu_frame_count;
bool repeat_afresh, leave_button_held;
u8 button_repeat_wait = 1;
static u8 button_repeat_next = 1;       /* what the wait begins with when it begins again */
static u8 repeat_stage = 1;             /* 1 until the first repeat of a button that is held, 0 from then on */

/* The buttons that do each work: by game.settings.buttons, and what stands for them in `buttons`. */
static const u16 works[] = {
    WORK_CONFIRM, WORK_CANCEL, WORK_MENU, WORK_DASH, WORK_MAP, WORK_EXCHANGE, WORK_PAGE_UP, WORK_PAGE_DOWN
};

/* A button of the settings, a bit of eight, as the pad has it. */
static Buttons button_of(u8 setting)
{
    enum { UPPER = 0xF0, LOWER = 0x0F, LOWER_ON_PAD = 12 };

    return (Buttons)((setting & UPPER) | (setting & LOWER) << LOWER_ON_PAD);
}

/*
 * @routine C2:8555 MenuTranslateWord
 * WHAT IT DOES: Turns buttons into the works that a layout gives them. The directions stay as they are.
 */
static Buttons MenuTranslateWord(Buttons held, const u8 *layout)
{
    Buttons done = held & BUTTONS_DIRECTIONS;

    for (unsigned n = 0; n < COUNT(works); n++) {
        Buttons wanted = button_of(layout[n]);

        if (wanted != 0 && (held & wanted) == wanted) {
            done |= works[n];
        }
    }
    return done;
}

/*
 * @routine C2:84EC MenuReadJoypad
 * @routine C2:8545 MenuTranslateButtons
 * WHAT IT DOES: Reads the pad: what is held, what is newly pressed, and what repeats, as the pad is and as the player's
 * works. What the touch controls hold stands for the work that a button has as the game is delivered.
 * HOW: Whenever the wait has run out, all that is held counts again.
 */
static void MenuReadJoypad(void)
{
    Buttons before = pad_now;
    bool again = false;

    pad_now = pad_held(0);
    pad_new = pad_now & (Buttons)~before;
    if ((pad_now & before) == 0) {
        button_repeat_wait = button_repeat_next;
    } else if (--button_repeat_wait == 0) {
        again = true;
        button_repeat_wait = button_repeat_next;
    }
    pad_again = again ? pad_now : pad_new;

    buttons.bare = pad_now;
    buttons.before = buttons.held;
    buttons.held = MenuTranslateWord(pad_buttons(0), game.settings.buttons)
                 | MenuTranslateWord(pad_touched(0), first_layout);
    buttons.pressed = buttons.held & (Buttons)~buttons.before;
    buttons.repeating = again ? buttons.held : buttons.pressed;
}

/*
 * @routine C2:84D2 MenuReadPad
 * WHAT IT DOES: Reads the pad for the field, the battles and the world map, with the buttons the player chose.
 */
void MenuReadPad(void)
{
    MenuReadJoypad();
}

/*
 * @routine C2:8473 MenuFrameInput
 * WHAT IT DOES: Reads the pad for the menus and sees to buttons that repeat while they are held.
 * HOW: The first repeat takes its time, the next ones follow quickly. The button that leads back, held together with
 * Start, closes the whole menu.
 */
static void MenuFrameInput(void)
{
    static const u8 repeat_waits[2] = { 5, 32 };

    if (repeat_afresh) {
        button_repeat_next = 1;
        button_repeat_wait = 1;
    }
    MenuReadJoypad();
    if ((pad_now & (Buttons)~BUTTON_START) == 0) {
        repeat_stage = 1;
    } else if (pad_again != 0) {
        repeat_stage = repeat_stage > 1 ? repeat_stage - 1 : 0;
    }
    button_repeat_next = repeat_waits[repeat_stage];
    repeat_afresh = false;
    if ((pad_now & BUTTON_START) != 0 && (buttons.held & WORK_CANCEL) != 0) {
        leave_button_held = true;
    }
}

/*
 * @routine C2:85AE MenuCountClock
 * WHAT IT DOES: Counts the time played by one frame, from frames up to tens of hours, unless the clock stands. What
 * goes past the last is noted: more than a hundred hours.
 */
void play_time_goes_on(void)
{
    static const u8 limits[] = { 60, 60, 10, 6, 10, 10 };
    PlayTime *time = &game.time;
    u8 *const counters[COUNT(limits)] = {
        &time->frames, &time->seconds, &time->minute_ones, &time->minute_tens, &time->hour_ones, &time->hour_tens
    };

    if (play_time_stopped) {
        return;
    }
    for (unsigned n = 0; n < COUNT(limits); n++) {
        if (++*counters[n] < limits[n]) {
            return;
        }
        *counters[n] = 0;
    }
    time->past_hundred_hours = true;
}

/*
 * @routine C2:840E MenuVerticalBlank
 * WHAT IT DOES: What the menus do before the tasks have their turns: the pad, the clock, and the count that keeps the
 * same sound from beginning twice at once.
 */
void MenuFrameWork(void)
{
    menu_frame_count++;
    MenuFrameInput();
    play_time_goes_on();
    if (effect_pause != 0) {
        effect_pause--;
    }
}
