/*
 * screen_line_waves.c: effects that shift the effect's picture line by line (LAYOUT_LINES), bend the edges of the
 * windows, and two moves of a script's layer.
 *
 * Lines are those of the battle's screen; they go on above and below it as far as the window shows, and so do the
 * waves.
 */
#include "btlgfx/btlgfx_screen.h"

/* ---- the waves ---- */

/* Two lines go together: this one's number among the pairs. */
static int pair_of(int line) { return (line + 1) >> 1; }

/* A wave that has 96 dots at first, less all that has been taken off it frame by frame. */
static u8 shrink_wave(u8 by)
{
    enum { AT_FIRST = 96 };

    wave_count = (u8)(wave_count + by);
    return (u8)(AT_FIRST - wave_count);
}

static Point place_of_layer(void)
{
    const ScreenScript *first = &screen_scripts[0];

    return (Point){ (s16)(first->layer_x + first->moved_x), (s16)(first->layer_y + first->moved_y) };
}

/*
 * @routine D1:EEA5 BattleGfxSmearLines
 * WHAT IT DOES: Smears the effect's picture upwards from a line that rises by one each frame: every line above it shows
 *   that line's row of dots.
 */
void BattleGfxSmearLines(void)
{
    enum { LOWEST = 191 };
    int start = LOWEST - wave_count;

    for (int line = start; line >= battle_first_line(); line--) {
        effect_line_scroll(line)->y = (s16)(start - line);
    }
    wave_count++;
}

/*
 * @routine D1:EEC4 BattleGfxWaveOverLines, D1:EF63 BattleGfxPutLineOver, D1:F0E9 BattleGfxPutLineDown
 * WHAT IT DOES: Waves the effect's picture about the places across that each line has drifted to, while the wave gets
 *   smaller.
 * HOW: The way down goes round twice as fast as the way across and is half as large.
 */
void BattleGfxWaveOverLines(u8 shrink)
{
    u8 size = shrink_wave(shrink), frame = battle_screen.frames;
    Point place = place_of_layer();

    for (int line = battle_first_line(); line <= battle_last_line(); line++) {
        int pair = pair_of(line);

        *effect_line_scroll(line) = (LineScroll){
            .x = (s16)(line_drifts[(2 * pair) & (DRIFT_LINES - 1)]
                       + BattleGfxEffectSineTimes((u8)(2 * frame + pair), size)),
            .y = (s16)(place.y + BattleGfxEffectSineTimes((u8)(4 * frame + pair), size / 2))
        };
    }
}

/*
 * @routine D1:EFED BattleGfxWaveWhole, D1:F07E BattleGfxPutLineAcross
 * WHAT IT DOES: Waves the effect's picture about its own place, as far down as across, from an angle on that the way
 *   down goes through twice as fast.
 */
static void BattleGfxWaveWhole(u8 angle, u8 shrink)
{
    u8 size = shrink_wave(shrink);
    Point place = place_of_layer();

    for (int line = battle_first_line(); line <= battle_last_line(); line++) {
        int pair = pair_of(line);

        *effect_line_scroll(line) = (LineScroll){
            .x = (s16)(place.x + BattleGfxEffectSineTimes((u8)(angle + pair), size)),
            .y = (s16)(place.y + BattleGfxEffectSineTimes((u8)(2 * angle + pair), size))
        };
    }
}

/*
 * @routine D1:EFD0 BattleGfxWaveOwnClock
 * WHAT IT DOES: That wave by a count of its own, so that it begins at the same angle each time the effect is shown.
 */
void BattleGfxWaveOwnClock(u8 shrink)
{
    enum { BEGINS_AT = 168 };
    u8 angle = (u8)((wave_clock + BEGINS_AT) * 2);

    wave_clock++;
    BattleGfxWaveWhole(angle, shrink);
}

/*
 * @routine D1:EFE3 BattleGfxWaveByFrame
 * WHAT IT DOES: The same by the battle's count of frames.
 */
void BattleGfxWaveByFrame(u8 shrink)
{
    BattleGfxWaveWhole((u8)(battle_screen.frames * 2), shrink);
}

/* ---- the windows' edges ---- */

/* An edge that lies at the side of the picture stays there, and where nothing is open nothing opens. */
static WindowEdge bent(WindowEdge edge, int by)
{
    if (window_empty(edge)) {
        return edge;
    }
    if (edge.left > PICTURE_LEFT) {
        edge.left += (float)by;
    }
    if (edge.right < PICTURE_RIGHT) {
        edge.right += (float)by;
    }
    return edge;
}

/*
 * @routine D1:F108 BattleGfxBendWindows
 * WHAT IT DOES: Bends the edges of both windows in the middle of the screen, on 128 lines, with a wave of 64.
 * HOW: The second window's wave is ahead of the first one's by half of it, and by a whole one in every other frame.
 */
void BattleGfxBendWindows(void)
{
    enum { FIRST = 48, END = 176, WAVE = 64, HALF = 32 };
    unsigned ahead = battle_screen.frames & 1 ? WAVE : HALF;

    for (int line = FIRST; line < END; line++) {
        unsigned here = (unsigned)(line - FIRST) % WAVE, next = (here + 1) % WAVE;

        for (unsigned window = 0; window < 2; window++) {
            const s8 *wave = &edge_waves[window * ahead];
            WindowRow *row = window_row(window, line);

            row->upper = bent(row->upper, wave[here]);
            row->lower = bent(row->lower, wave[next]);
        }
    }
}

/* ---- moves of a script's layer ---- */

/*
 * @routine D1:F47C BattleGfxScreenJitter, D1:F474 BattleGfxChance
 * WHAT IT DOES: Puts a script's layer near a place, by chance across and down. `mask` has the bits of the random
 *   numbers that count.
 */
void BattleGfxScreenJitter(ScreenScript *script, Point place, u8 mask)
{
    int across = place.x + (BattleGfxScatteredByte(mask) & mask);
    int down = place.y + (BattleGfxScatteredByte((u8)across) & mask);

    script->layer_x = (s16)-across;
    script->layer_y = (s16)-down;
}

/*
 * @routine D1:F559 BattleGfxScreenSwayDown
 * WHAT IT DOES: A frame of a layer's swaying up and down about the place where it began.
 * HOW: The speed is a part of a dot, in 65536ths. While it grows its way is taken off the place, while it shrinks the
 *   way is added; when it would reach a whole dot, or nothing, it turns round. The second script's layer goes the other
 *   way.
 */
void BattleGfxScreenSwayDown(ScreenScript *script)
{
    enum { PART_BITS = 16, WHOLE_DOT = 1 << PART_BITS };
    int way;

    if (script->swing_grows) {
        int speed = script->swing_speed + script->swing_change;

        if (speed >= WHOLE_DOT) {
            script->swing_grows = false;
        } else {
            script->swing_speed = (u16)speed;
        }
        script->swing_way -= script->swing_speed;
    } else {
        if (script->swing_speed < script->swing_change) {
            script->swing_grows = true;
        } else {
            script->swing_speed = (u16)(script->swing_speed - script->swing_change);
        }
        script->swing_way += script->swing_speed;
    }
    way = script->swing_way >> PART_BITS;
    script->moved_y = (s16)(script->swing_middle + (screen_script_number(script) == 0 ? way : -way));
}
