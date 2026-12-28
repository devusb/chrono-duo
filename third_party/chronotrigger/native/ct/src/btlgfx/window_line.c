/*
 * window_line.c: a window whose edge is a slanting line through the middle of the screen. The line turns about the
 * middle like the hand of a clock and cuts the whole picture in two.
 */
#include <math.h>

#include "btlgfx/btlgfx_screen.h"

/* A place on the line, as an edge: far beyond the picture the numbers are held, so that both edges stay apart. */
static float held(float x)
{
    return fminf(fmaxf(x, PICTURE_LEFT + 1), PICTURE_RIGHT - 1);
}

/*
 * @routine CE:EA82 BattleGfxDrawLineWindow, CE:E885 BattleGfxOpenLineWindow
 * WHAT IT DOES: Makes one window cover all of the picture on one side of slanting_line: the side to the left of whoever
 *   goes along it from the middle of the screen to its point on the border.
 * HOW: While the line points down that is what lies to the right of it on every row, and while it points up what lies
 *   to the left. A line that points straight to the right leaves all above it, one straight to the left all below it.
 */
void BattleGfxDrawLineWindow(unsigned window)
{
    enum { MIDDLE_ACROSS = SCREEN_WIDTH / 2, MIDDLE_DOWN = SCREEN_LINES / 2 };
    /* the border's last dot is as far from the middle as its first */
    int x = slanting_line.border.x == SCREEN_WIDTH - 1 ? SCREEN_WIDTH : slanting_line.border.x;
    int y = slanting_line.border.y == SCREEN_LINES - 1 ? SCREEN_LINES : slanting_line.border.y;
    float slope = BattleGfxSlope((float)(x - MIDDLE_ACROSS), (float)(y - MIDDLE_DOWN));

    if (y == MIDDLE_DOWN) {
        bool above = x > MIDDLE_ACROSS;

        window_rows_fill(window, battle_first_line(), MIDDLE_DOWN, above ? EDGE_WHOLE : EDGE_NOTHING);
        window_rows_fill(window, MIDDLE_DOWN, battle_last_line() + 1, above ? EDGE_NOTHING : EDGE_WHOLE);
        return;
    }
    for (int line = battle_first_line(); line <= battle_last_line(); line++) {
        float upper = held(MIDDLE_ACROSS + (float)(line - MIDDLE_DOWN) * slope);
        float lower = held(MIDDLE_ACROSS + (float)(line + 1 - MIDDLE_DOWN) * slope);

        *window_row(window, line) = y > MIDDLE_DOWN
            ? (WindowRow){ { upper, PICTURE_RIGHT }, { lower, PICTURE_RIGHT } }
            : (WindowRow){ { PICTURE_LEFT, upper }, { PICTURE_LEFT, lower } };
    }
}
