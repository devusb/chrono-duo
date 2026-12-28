/* second_hand.c: tasks that keep a second hand, a hand at each character or the arrows of a long list on the screen
   beside what the screens do. */
#include "menu/menu_core.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

u8 second_hand_row, second_hand_scroll, second_hand_list_scroll, second_hand_speed = 3;
s16 second_hand_shift;
u8 scroll_bar_column, scroll_bar_line, scroll_bar_end, scroll_bar_position;
u16 scroll_bar_step;
bool scroll_bar_off;

/* What blinks: frames until each hand turns, and a bit for each that is hidden. The first one is also the count of the
   hand that is alone. */
static u8 hand_clocks[PARTY];
static u8 hands_hidden;
static bool second_hand_mirrored;       /* as the hand was when the second one was left */

/* A picture 2 dots to the right of a place of the table, and a line higher. */
static void mark_at(unsigned sprite, u8 place, int lines_down, u16 tile, u8 look)
{
    const HandPlace *at = &hand_places[place % MENU_HANDS];

    MenuSpriteShow(sprite, at->x + 2, at->y - 1 + lines_down, tile, look);
}

static void hand_at(unsigned sprite, u8 place, int lines_down, u8 look)
{
    mark_at(sprite, place, lines_down, SPRITE_TILE_HAND, look);
}

static u8 second_look(void)
{
    return LOOK_IN_FRONT | (second_hand_mirrored ? LOOK_HFLIP : 0);
}

/* A count of frames runs down; when it is over the hand appears or disappears, and it begins again. */
static void count_down(unsigned hand, u8 frames)
{
    if (hand_clocks[hand] == 0) {
        hands_hidden ^= (u8)(1u << hand);
        hand_clocks[hand] = frames;
    } else {
        hand_clocks[hand]--;
    }
}

/*
 * @routine C2:8B70 MenuBlinkCount
 * @routine C2:8B6E MenuBlink
 * @routine C2:8B69 MenuBlinkAtSpeed
 * WHAT IT DOES: Counts for the blinking of the second hand and says whether it is seen now.
 */
static bool MenuBlinkCount(u8 frames)
{
    count_down(0, frames);
    return (hands_hidden & 1) == 0;
}
enum { BLINK_FRAMES = 3 };              /* less one */

/*
 * @routine C2:89E4 MenuStartBagHand
 * WHAT IT DOES: Leaves a blinking hand at the first of two things that are to change places in the bag.
 */
void MenuStartBagHand(void)
{
    second_hand_shift = 0;
    MenuTaskStart(SLOT_SECOND_HAND, TASK_BAG_HAND);
}

/*
 * @routine C2:89F2 MenuBagHandTask
 * @routine C2:89FA MenuDrawBagHand
 * WHAT IT DOES: The task that keeps the hand at the first thing, wherever the list has taken its row, as long as that
 * is on the screen.
 */
Flow MenuBagHandTask(void)
{
    int row = (second_hand_scroll - bag_scroll) * bag_places_a_row() + second_hand_row;

    if (MenuBlinkCount(BLINK_FRAMES) && row >= 0 && row < BAG_ROWS_IN_SIGHT * bag_places_a_row()) {
        hand_at(SPRITE_SECOND_HAND, (u8)row, second_hand_shift, 0);
    }
    return FLOW_WAITS;
}

/*
 * @routine C2:8A31 MenuStartOrderHand
 * WHAT IT DOES: Leaves a blinking hand at the first of two characters who are to change places. It is turned as the
 * hand was.
 */
void MenuStartOrderHand(void)
{
    second_hand_mirrored = picture.sprites[SPRITE_HAND].hflip;
    MenuTaskStart(SLOT_SECOND_HAND, TASK_ORDER_HAND);
}

/*
 * @routine C2:8A45 MenuOrderHandTask
 * WHAT IT DOES: The task that keeps the hand at the first character. The active ones stand still; the others move with
 * their list, and when that has taken the row off the screen there is no hand.
 */
Flow MenuOrderHandTask(void)
{
    enum { ROW_LINES = 48, HAND_LINES = 16 };

    if (MenuBlinkCount(BLINK_FRAMES)) {
        int moved = 0;

        if (second_hand_row >= PARTY) {
            int top;

            moved = (second_hand_list_scroll - order_list_scroll) * ROW_LINES;
            top = hand_places[second_hand_row % MENU_HANDS].y + moved;
            if (top <= -HAND_LINES || top >= SCREEN_LINES) {
                return FLOW_WAITS;
            }
            moved += second_hand_shift;
        }
        hand_at(SPRITE_SECOND_HAND, second_hand_row, moved, second_look());
    }
    return FLOW_WAITS;
}

/*
 * @routine C2:8A98 MenuStartShopHand
 * WHAT IT DOES: Leaves a blinking mark at the shop's choice.
 */
void MenuStartShopHand(void)
{
    second_hand_speed = BLINK_FRAMES;
    MenuTaskStart(SLOT_SECOND_HAND, TASK_SHOP_HAND);
}

/*
 * @routine C2:8AB2 MenuShopHandTask
 * @routine C2:8ABA MenuDrawShopHand
 * WHAT IT DOES: The task that keeps the mark at the shop's choice: an arrow that points down, where the hand would be.
 * It blinks as fast as second_hand_speed says.
 */
Flow MenuShopHandTask(void)
{
    if (MenuBlinkCount(second_hand_speed)) {
        mark_at(SPRITE_SECOND_HAND, second_hand_row, 0, SPRITE_TILE_ARROW, LOOK_IN_FRONT | LOOK_VFLIP);
    }
    return FLOW_WAITS;
}

/*
 * @routine C2:8AD5 MenuStartAllHands
 * WHAT IT DOES: Shows a hand at every active character, for something that works on the whole party. They blink one
 * after the other.
 */
void MenuStartAllHands(void)
{
    static const u8 first_clocks[PARTY] = { 3, 1, 2 };

    for (unsigned hand = 0; hand < PARTY; hand++) {
        hand_clocks[hand] = first_clocks[hand];
    }
    hands_hidden = 1u << 1;
    MenuTaskStart(SLOT_SECOND_HAND, TASK_ALL_HANDS);
}

/*
 * @routine C2:8AF5 MenuAllHandsTask
 * @routine C2:8AFD MenuDrawAllHands
 * WHAT IT DOES: The task that keeps a hand at every active character, from second_hand_row on, and none elsewhere.
 */
Flow MenuAllHandsTask(void)
{
    cursor_hidden = true;
    for (unsigned hand = 0; hand < PARTY; hand++) {
        count_down(hand, BLINK_FRAMES);
        if (hand < party_count && (hands_hidden >> hand & 1) == 0) {
            hand_at(SPRITE_SECOND_HAND + hand, (u8)(second_hand_row + hand), 0, LOOK_IN_FRONT);
        }
    }
    return FLOW_WAITS;
}

/* ---- the arrows ---- */

/*
 * @routine C2:8B93 MenuStartScrollBar
 * WHAT IT DOES: Starts the arrows that show how far a long list has gone.
 */
void MenuStartScrollBar(void)
{
    scroll_bar_off = false;
    MenuTaskStart(SLOT_BAR, TASK_SCROLL_BAR);
}

/*
 * @routine C2:8BB8 MenuScrollBarTask
 * WHAT IT DOES: The task that shows with two blinking arrows how far a list has gone and which way it goes on: the
 * upper one while something lies above, the lower one, eight lines further down, while something lies below.
 */
Flow MenuScrollBarTask(void)
{
    enum { BLINK = 8, LINES_APART = 8, WHOLE = 256 };
    static u8 clock;
    static bool seen;
    int line = scroll_bar_line + scroll_bar_position * scroll_bar_step / WHOLE;

    if (clock == 0) {
        clock = BLINK;
        seen = !seen;
    }
    clock--;
    if (seen && !scroll_bar_off && scroll_bar_position != 0) {
        MenuSpriteShow(SPRITE_ARROWS, scroll_bar_column, line, SPRITE_TILE_ARROW, LOOK_IN_FRONT);
    }
    if (seen && !scroll_bar_off && scroll_bar_position < scroll_bar_end) {
        MenuSpriteShow(SPRITE_ARROWS + 1, scroll_bar_column, line + LINES_APART, SPRITE_TILE_ARROW,
                       LOOK_IN_FRONT | LOOK_VFLIP);
    }
    return FLOW_WAITS;
}
