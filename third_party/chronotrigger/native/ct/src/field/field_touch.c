/* field_touch.c: what a place says of itself to the controls on a touch screen (input/touch_game.h). */
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"

enum { FULL_BRIGHTNESS = 15 };

/* A dialogue: the arrow while its text waits, or its answers, a line of 16 dots each. Without answers the party goes on
   walking (MapWalkAndScroll), and some places need that: whoever lies on the prison's bridge speaks again at each step
   on them, and is left behind only by walking on while they speak. */
static void say_dialogue(TouchGame *say)
{
    enum { ANSWER_X = 16, ANSWER_WIDTH = 224, LINE_HEIGHT = 16, TOP_WINDOW_Y = 14, BOTTOM_WINDOW_Y = 137,
           BOTTOM_WINDOW_TOP = 131 };
    int y = (dialogue.place == DIALOGUE_BOTTOM ? BOTTOM_WINDOW_Y : TOP_WINDOW_Y) + dialogue.first_line * LINE_HEIGHT;

    say->layout = TOUCH_TALK;
    say->walks = dialogue.choice == CHOICE_NONE && field_party.player_control && party_object(0) != NULL;
    say->eight_ways = say->walks;
    if (say->walks && dialogue.place == DIALOGUE_BOTTOM) {
        say->free_to = BOTTOM_WINDOW_TOP;
    }
    if (dialogue_is_open()) {
        say->spots |= SPOT_BIT(SPOT_MOVE);
    }
    if (dialogue.choice == CHOICE_OPEN) {
        say->target_count = (u8)(dialogue.last_line - dialogue.first_line + 1);
        say->chosen = (u8)(dialogue.hand_line - dialogue.first_line);
        for (int n = 0; n < say->target_count && n < TOUCH_TARGETS; n++) {
            say->targets[n] = touch_line_target(ANSWER_X, y, ANSWER_WIDTH, LINE_HEIGHT, n);
        }
    } else if (dialogue.step == DIALOGUE_WAITS && dialogue.wait == FOR_THE_BUTTON) {
        say->spots |= SPOT_BIT(SPOT_NEXT);
    }
}

/* Over something whose foot is at that spot of the screen; under it, where the leader stands above it. */
static void prompt_at(TouchGame *say, int x, int foot, int height)
{
    bool hangs = party_object(0)->facing == FACE_DOWN;

    say->prompt = (TouchPrompt){
        .x = (s16)(x + field_slide_x), .y = (s16)((hangs ? foot : foot - height) + field_slide_y), .hangs = hangs
    };
    say->prompt_shown = true;
}

/* Whom the leader could talk to: somebody whose script has something for it. */
static const FieldObject *who_answers(void)
{
    u8 number = field_party.talk != NO_OBJECT ? field_party.talk : FieldTalkPartner();
    const FieldObject *object;

    if (number == NO_OBJECT) {
        return NULL;
    }
    object = &field_objects[number];
    if (object->functions_off || object->out_of_play || object->script_off
        || EventByte(EventFunction(number, 1)) == 0) {
        return NULL;
    }
    return object;
}

/* What the button for talking would do. */
static void say_deed(TouchGame *say)
{
    enum { FIGURE_HEIGHT = 34, SPOT_HEIGHT = 18 };
    const FieldObject *object = who_answers();
    const PlaceChest *chest = FieldChestAhead();

    if (touch_script_deed() != DEED_NONE) {
        say->deed = touch_script_deed();
        prompt_at(say, party_object(0)->screen_x, party_object(0)->screen_y, FIGURE_HEIGHT);
    } else if (chest != NULL && !MapChestTaken(chest->number)) {
        say->deed = DEED_OPEN;
        prompt_at(say, chest->column * TILE_DOTS + TILE_DOTS / 2 - (int)field_map.layers[LAYER_1].x,
                  (chest->row + 1) * TILE_DOTS - (int)field_map.layers[LAYER_1].y, SPOT_HEIGHT);
    } else if (object != NULL) {
        bool somebody = object->type < OBJECT_BARE && object->drawing_state > 0;

        say->deed = somebody ? DEED_TALK : DEED_LOOK;
        prompt_at(say, object->screen_x, object->screen_y, somebody ? FIGURE_HEIGHT : SPOT_HEIGHT);
    }
    if (say->deed != DEED_NONE) {
        say->spots |= SPOT_BIT(SPOT_HAND);
    }
}

/* The two consoles that want a code, as long as the power for them is on. */
static bool console_wants_code(void)
{
    enum { CONSOLES_PLACE = 0x0D8, CONSOLE_1 = 8, CONSOLE_2 = 9, STORY_POWER = 0x0EC, POWER_IS_ON = 0x40 };
    u8 partner;

    if (game.arrival.place != CONSOLES_PLACE || (game.story[STORY_POWER] & POWER_IS_ON) == 0) {
        return false;
    }
    partner = field_party.talk != NO_OBJECT ? field_party.talk : FieldTalkPartner();
    return partner == CONSOLE_1 || partner == CONSOLE_2;
}

TouchGame FieldTouchGame(void)
{
    enum { PARTY_CAN_BE_CHANGED = 0x49 };       /* from this point of the story on */
    TouchGame say = { .layout = TOUCH_WATCH, .leader = game.march[0] & 7, .spots = touch_asked_spots() };

    if (dialogue.step != DIALOGUE_NONE) {
        say_dialogue(&say);
        return say;
    }
    if (field_leaves.way != WAY_NONE || field_screen.brightness < FULL_BRIGHTNESS || party_object(0) == NULL
        || !field_party.player_control) {
        say.may_pass = true;
        return say;
    }
    say.layout = TOUCH_WALK;
    say.eight_ways = true;
    say.spots |= SPOT_BIT(SPOT_DASH);
    if (!menu_forbidden) {
        say.spots |= SPOT_BIT(SPOT_MENU);
        if (game.story[STORY_PROGRESS] >= PARTY_CAN_BE_CHANGED) {
            say.spots |= SPOT_BIT(SPOT_PARTY);
        }
    }
    say_deed(&say);
    if (console_wants_code()) {
        say.spots |= SPOT_BIT(SPOT_CODE);
    }
    return say;
}
