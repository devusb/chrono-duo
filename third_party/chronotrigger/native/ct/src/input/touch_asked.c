/* touch_asked.c: the controls for what an event script asks of the player's buttons (touch_game.h). The text of the
   place says there which button does what; on a touch screen each has a control of its own that shows what it does. */
#include "input/touch_game.h"
#include "input/touch.h"

/* The places whose scripts ask for buttons in a play of their own, and all controls of that play. They come together,
   whichever the script has asked for just now: a lock does not say its next letter. */
static const struct { u16 place; Buttons buttons; u64 spots; } plays[] = {
    /* the machine in Lucca's house: a password from the letters */
    { 0x004, BUTTON_A | BUTTON_L | BUTTON_R,
      SPOT_BIT(SPOT_LETTER_A) | SPOT_BIT(SPOT_LETTER_B) | SPOT_BIT(SPOT_LETTER_L) | SPOT_BIT(SPOT_LETTER_R)
      | SPOT_BIT(SPOT_LETTER_X) | SPOT_BIT(SPOT_LETTER_Y) },
    /* Leene's bell: how far away the leader stands is the player's to judge */
    { 0x005, BUTTON_A, SPOT_BIT(SPOT_STOP) },
    /* the dance of old */
    { 0x007, BUTTON_X | BUTTON_Y | BUTTON_L | BUTTON_R,
      SPOT_BIT(SPOT_DANCE_1) | SPOT_BIT(SPOT_DANCE_2) | SPOT_BIT(SPOT_DANCE_3) | SPOT_BIT(SPOT_DANCE_4) },
    /* the feast in Ioka: a dance of one's own for as long as one likes, and the race with soup */
    { 0x118, BUTTON_X | BUTTON_Y | BUTTON_L | BUTTON_R | BUTTON_B,
      SPOT_BIT(SPOT_DANCE_1) | SPOT_BIT(SPOT_DANCE_2) | SPOT_BIT(SPOT_DANCE_3) | SPOT_BIT(SPOT_DANCE_4)
      | SPOT_BIT(SPOT_DANCE_5) | SPOT_BIT(SPOT_STOP) },
    { 0x118, BUTTON_A, SPOT_BIT(SPOT_DRINK) },
    /* the Epoch in the air for the first time: the levers that the others shout for, one and then the other */
    { 0x179, BUTTON_X | BUTTON_Y, SPOT_BIT(SPOT_LETTER_X) | SPOT_BIT(SPOT_LETTER_Y) },
    /* the factory's crane, and the door that wants a name */
    { 0x0E7, BUTTON_A | BUTTON_B | BUTTON_X | BUTTON_Y,
      SPOT_BIT(SPOT_LETTER_A) | SPOT_BIT(SPOT_LETTER_B) | SPOT_BIT(SPOT_LETTER_X) | SPOT_BIT(SPOT_LETTER_Y) },
    { 0x0EB, BUTTON_A | BUTTON_B | BUTTON_X | BUTTON_Y,
      SPOT_BIT(SPOT_LETTER_A) | SPOT_BIT(SPOT_LETTER_B) | SPOT_BIT(SPOT_LETTER_X) | SPOT_BIT(SPOT_LETTER_Y) },
    /* Norstein Bekkler's tent: do as the doll does */
    { 0x1B2, BUTTON_A | BUTTON_Y | BUTTON_L | BUTTON_R,
      SPOT_BIT(SPOT_LEFT_ARM) | SPOT_BIT(SPOT_RIGHT_ARM) | SPOT_BIT(SPOT_LAUGH) | SPOT_BIT(SPOT_STARTLE) },
    /* the contest of drinking */
    { 0x1B7, BUTTON_A, SPOT_BIT(SPOT_DRINK) }
};

/* A script comes to its question again and again, with some frames between: so long the answer's control stays. */
enum { STAYS = 24 };                    /* updates */

static u16 asking_place;
static Buttons asked_for;
static u8 asked_left;                   /* updates */
static TouchDeed confirm_deed;           /* what confirm does by the script, for some moments */
static u8 confirm_left;

void touch_script_asks(u16 place, Buttons button)
{
    if (button == SCRIPT_ASKS_CONFIRM || button == SCRIPT_ASKS_TO_SAVE) {
        confirm_deed = button == SCRIPT_ASKS_TO_SAVE ? DEED_SAVE : DEED_ENTER;
        confirm_left = STAYS;
        return;
    }
    if (button == SCRIPT_ASKS_ANY || button == SCRIPT_ASKS_DASH) {
        return;                         /* a touch on the picture is any button, and the dash has its own */
    }
    if (place != asking_place || asked_left == 0) {
        asked_for = 0;
    }
    asking_place = place;
    asked_for |= button;
    asked_left = STAYS;
}

u64 touch_asked_spots(void)
{
    if (asked_left == 0) {
        return 0;
    }
    for (size_t i = 0; i < COUNT(plays); i++) {
        if (plays[i].place == asking_place && (plays[i].buttons & asked_for) != 0) {
            return plays[i].spots;
        }
    }
    return 0;
}

TouchDeed touch_script_deed(void)
{
    return confirm_left != 0 ? confirm_deed : DEED_NONE;
}

void touch_asked_update(void)
{
    if (asked_left != 0) {
        asked_left--;
    }
    if (confirm_left != 0) {
        confirm_left--;
    }
}
