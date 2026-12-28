/* window_wipe.c: the ragged wipe, whose edge runs over the picture at another speed on each line, and the random
   numbers. */
#include "system/game.h"
#include "system/window_shapes.h"
#include "video/picture.h"

enum {
    STEPS = 32,
    /* The lines that have an edge of their own: the screen's and those of the tallest window (view.h). */
    ROWS_BESIDE = 64, WIPE_LINES = SCREEN_LINES + 2 * ROWS_BESIDE,
    WHOLE_WAY = 0x100                   /* an edge's way over the whole picture, as columns of the original's screen */
};

static struct {
    u8 way;                             /* WipeWay ($0350) */
    u8 steps;                           /* $0351 */
    u16 edges[WIPE_LINES];              /* how far each is, 0 to WHOLE_WAY */
} wipe;

static u16 random_kept;                 /* $0386 */
static u16 random_frames;               /* the original's frame count, which goes on in the menus and on the title too */

void WindowWipeStart(WipeWay way)
{
    wipe.way = way;
    wipe.steps = 0;
    for (unsigned line = 0; line < WIPE_LINES; line++) {
        wipe.edges[line] = way == WIPE_UNCOVERS ? WHOLE_WAY : 0;
    }
}

WipeWay WindowWipeGoing(void)
{
    return (WipeWay)wipe.way;
}

u8 WindowWipeSteps(void)
{
    return wipe.steps;
}

/*
 * @routine C3:01E4 SystemWindowWipe
 * WHAT IT DOES: One frame of the wipe.
 * HOW: Every line's edge goes on by 8 to 11 columns, the same for 3 to 34 lines at a time. After 32 steps the slowest
 * has arrived too, and the wipe rests.
 */
bool WindowWipeStep(void)
{
    unsigned together = 0;
    u16 speed = 0;

    if (wipe.way == WIPE_RESTS) {
        return false;
    }
    wipe.steps++;
    if (wipe.steps >= STEPS) {
        wipe.way = WIPE_RESTS;
        wipe.steps = 0;
        return false;
    }
    for (unsigned line = 0; line < WIPE_LINES; line++) {
        u16 *edge = &wipe.edges[line];

        if (together == 0) {
            together = (SystemRandom() & 0x1F) + 3u;
            speed = (SystemRandom() & 0x03) + 8;
        }
        together--;
        if (wipe.way == WIPE_UNCOVERS) {
            *edge = *edge > speed ? *edge - speed : 0;
        } else {
            *edge = *edge + speed < WHOLE_WAY ? *edge + speed : WHOLE_WAY;
        }
    }
    return true;
}

void WindowWipeDraw(unsigned window)
{
    s32 *left = picture_lines_tall(window == 0 ? NSHVC_LINE_WIN1_LEFT : NSHVC_LINE_WIN2_LEFT);
    s32 *right = picture_lines_tall(window == 0 ? NSHVC_LINE_WIN1_RIGHT : NSHVC_LINE_WIN2_RIGHT);
    int first = picture_first_column();
    int columns = picture_last_column() + 1 - first;

    picture_window_edges_off(window);
    for (int line = LINES_FIRST; line <= LINES_LAST; line++) {
        int kept = line + ROWS_BESIDE < 0 ? 0 : line + ROWS_BESIDE < WIPE_LINES ? line + ROWS_BESIDE : WIPE_LINES - 1;
        int covered = wipe.edges[kept] * columns / WHOLE_WAY;

        left[line] = covered != 0 ? PICTURE_LEFT : 1;
        right[line] = covered != 0 ? first + covered - 1 : 0;
    }
}

void SystemRandomFrame(void)
{
    random_frames++;
}

/*
 * @routine C3:02DD SystemRandom
 * WHAT IT DOES: Gives a random number.
 * HOW: The original stirred the last one with the frame count and the place the beam had reached. Here the last one
 * goes through a round of shifts that comes by every number but 0, and the playing time and the count of frames are
 * stirred in, so that the same scene is not the same each time it is seen.
 */
u16 SystemRandomWord(void)
{
    u16 number = (u16)(random_kept + game.time.frames + (game.time.seconds << 8) + random_frames * 0x0101u + 0x2D51);

    if (number == 0) {
        number = 0x6255;
    }
    number ^= (u16)(number << 7);
    number ^= number >> 9;
    number ^= (u16)(number << 8);
    random_kept = number;
    return number;
}

u8 SystemRandom(void)
{
    u16 number = SystemRandomWord();

    return (u8)(number ^ number >> 8);
}
