/*
 * screen_script_scroll.c: opcodes of the screen's scripts that move the effect's picture, let it and the place wave,
 * and shake them.
 *
 * Each script has a point that its layer is pinned to and a way it has moved since. Both are scroll, which moves the
 * screen and not the picture: so a place is kept negated, and the picture goes up when the way down grows.
 */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

/* Pins a script's layer to a point: the picture's upper left corner stands there. */
static void pin_layer(ScreenScript *own, Point point)
{
    own->layer_x = (s16)-point.x;
    own->layer_y = (s16)-point.y;
}

/* Moves the picture so many dots to the right and down. */
static void move_layer(ScreenScript *own, int right, int down)
{
    own->moved_x = (s16)(own->moved_x - right);
    own->moved_y = (s16)(own->moved_y - down);
}

/* ---- moving ---- */

/*
 * @routine CD:2DD6 BattleGfxScreenMoveLayer, CD:2E89 BattleGfxLayerDownLeft, CD:2E78 BattleGfxLayerDown,
 *   CD:2E5E BattleGfxLayerDownRight, CD:2E4D BattleGfxLayerLeft, CD:2E3C BattleGfxLayerRight,
 *   CD:2E23 BattleGfxLayerUpLeft, CD:2E13 BattleGfxLayerUp, CD:2DFA BattleGfxLayerUpRight
 * WHAT IT DOES: Moves the layer 1 to 32 dots in one of eight directions. Operand: the direction in the upper three
 *   bits, the distance less 1 in the others.
 */
void BattleGfxScreenMoveLayer(ScreenScript *own, const u8 *operands)
{
    static const struct { s8 right, down; } ways[] = {
        { -1, 1 }, { 0, 1 }, { 1, 1 }, { -1, 0 }, { 1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 }
    };
    int distance = (operands[0] & 0x1F) + 1;
    unsigned way = operands[0] >> 5;

    move_layer(own, ways[way].right * distance, ways[way].down * distance);
}

/*
 * @routine CD:1B9F BattleGfxScreenToEnemyHeight
 * WHAT IT DOES: Moves the layer to the height of the first enemy. The effect is drawn for one that stands on line 111.
 */
void BattleGfxScreenToEnemyHeight(ScreenScript *own, const u8 *operands)
{
    enum { DRAWN_FOR = 111 };

    (void)operands;
    move_layer(own, 0, figure_mover(FIRST_ENEMY)->y - DRAWN_FOR);
}

/*
 * @routine CD:19E5 BattleGfxScreenScatter
 * WHAT IT DOES: Rolls six random distances, or moves the layer by two of them.
 * HOW: With the operand's top bit it rolls: from 0 to 31, each number the place in the table that the next one is read
 *   by. Otherwise the operand says which one the layer goes down by, 0 to 2, and to the right by the one three on; bit
 *   6 takes it up and to the left.
 */
void BattleGfxScreenScatter(ScreenScript *own, const u8 *operands)
{
    enum { ROLLS = 0x80, BACK = 0x40, WHICH = 0x03, ACROSS = 3, MOST = 0x1F };
    u8 at = operands[0];
    unsigned which = operands[0] & WHICH;
    int way = operands[0] & BACK ? -1 : 1;

    if (operands[0] & ROLLS) {
        for (unsigned n = 0; n < COUNT(own->scattered); n++) {
            at = own->scattered[n] = BattleGfxScatteredByte(at) & MOST;
        }
        return;
    }
    if (which < ACROSS) {
        move_layer(own, way * own->scattered[which + ACROSS], way * own->scattered[which]);
    }
}

/*
 * @routine CD:1AEB BattleGfxScreenStartSwing
 * WHAT IT DOES: Gets the layer ready to bob up and down about where it is (BattleGfxScreenSwayDown). The operand is how
 *   many steps half a swing has.
 */
void BattleGfxScreenStartSwing(ScreenScript *own, const u8 *operands)
{
    enum { WHOLE_DOT = 0xFFFF };

    own->swing_grows = false;
    own->swing_speed = WHOLE_DOT;
    own->swing_change = (u16)(operands[0] == 0 ? WHOLE_DOT : WHOLE_DOT / operands[0]);
    own->swing_way = WHOLE_DOT;
    own->swing_middle = own->moved_y;
}

/* ---- pinning ---- */

/*
 * @routine CD:1C32 BattleGfxScreenPinToTarget, CD:1C34 BattleGfxPinLayerToTarget
 * WHAT IT DOES: Pins the layer to one of the points of the action.
 * HOW: The first two points are kept in the picture before that.
 */
void BattleGfxScreenPinToTarget(ScreenScript *own, const u8 *operands)
{
    BattleGfxKeepFirstPairOnScreen();
    pin_layer(own, action_show.points[operands[0] % ACTION_POINTS]);
}

/*
 * @routine CD:1FA0 BattleGfxScreenPinToTriangle
 * WHAT IT DOES: Pins the layer to the middle of a triangle.
 */
void BattleGfxScreenPinToTriangle(ScreenScript *own, const u8 *operands)
{
    unsigned triangle = operands[0] & 1;

    BattleGfxTriangleMiddle(triangle);
    pin_layer(own, (Point){ screen_triangles[triangle].x, screen_triangles[triangle].y });
}

/* ---- winding paths ---- */

/* A path is made of two circles, one upon the other: how far each of them reaches. */
typedef struct PathSizes { u8 across, down, more_across, more_down; } PathSizes;

static const PathSizes path_circle_sizes[] = { { 32, 32, 75, 32 }, { 8, 8, 16, 8 } };

/*
 * @routine CD:1CD5 BattleGfxCirclePathStep
 * WHAT IT DOES: Takes the layer one step along a winding path round a point.
 * HOW: Three angles go round at different speeds. The first gives one circle, the other two the second one.
 */
static Point BattleGfxCirclePathStep(ScreenScript *own, Point middle, PathSizes sizes)
{
    enum { SPEED = 2, SPEED_DOWN = 5, SPEED_ACROSS = 6 };
    u8 *angles = own->path_angles;

    angles[0] = (u8)(angles[0] + SPEED);
    angles[1] = (u8)(angles[1] + SPEED_DOWN);
    angles[2] = (u8)(angles[2] + SPEED_ACROSS);
    return (Point){
        .x = (s16)(middle.x + BattleGfxEffectCosineTimes(angles[0], sizes.across)
                   + BattleGfxEffectCosineTimes(angles[2], sizes.more_across)),
        .y = (s16)(middle.y + BattleGfxEffectSineTimes(angles[0], sizes.down)
                   + BattleGfxEffectSineTimes(angles[1], sizes.more_down))
    };
}

/*
 * @routine CD:1C63 BattleGfxScreenCircleTarget, CD:1CBF BattleGfxCirclePathSizes
 * WHAT IT DOES: Lets the layer go round the first point of the action. The operand chooses how far.
 */
void BattleGfxScreenCircleTarget(ScreenScript *own, const u8 *operands)
{
    BattleGfxKeepFirstPairOnScreen();
    pin_layer(own, BattleGfxCirclePathStep(own, action_show.points[0],
                                           path_circle_sizes[operands[0] % COUNT(path_circle_sizes)]));
}

/*
 * @routine CD:1C7B BattleGfxScreenSpiral
 * WHAT IT DOES: Lets the layer wander round the middle of the screen in wider and wider rounds, and on the other side
 *   of it in every other frame.
 * HOW: The rounds grow by a dot every fourth frame. With the operand 0 they are as wide as they get at once.
 */
void BattleGfxScreenSpiral(ScreenScript *own, const u8 *operands)
{
    enum { MIDDLE_X = 128, MIDDLE_Y = 135, OTHER_SIDE = 256 };
    const Point middle = { MIDDLE_X, MIDDLE_Y };
    PathSizes sizes = path_circle_sizes[0];
    Point place;

    if ((battle_screen.frames & 3) == 0) {
        spiral_count++;
    }
    if (operands[0] != 0) {
        sizes = (PathSizes){ spiral_count, spiral_count, (u8)(2 * spiral_count), spiral_count };
    }
    place = BattleGfxCirclePathStep(own, middle, sizes);
    if ((battle_screen.frames & 1) != 0) {
        place = (Point){ (s16)(OTHER_SIDE - place.x), (s16)(OTHER_SIDE - place.y) };
    }
    pin_layer(own, place);
}

/* ---- waves ---- */

/* A wave's height at an angle, up to `strength` dots. */
static s16 wave_height(u8 angle, u8 strength)
{
    int height = battle_sines[angle] * strength >> 8;

    return (s16)(angle >= HALF_TURN ? -height : height);
}

/*
 * @routine CD:253B BattleGfxScreenWave
 * WHAT IT DOES: Lets layers sway from side to side in waves that run along the lines.
 * HOW: Operands: the layers in the upper three bits, the third first, and a mask of the frames in which the wave goes
 *   on; how strong it is; how fast it goes on. The top bit of the speed makes the wave twice as long, over 64 lines,
 *   for layer 3. Layer 1 stands still in a battle with a special enemy of the first kind, who is part of it.
 */
void BattleGfxScreenWave(ScreenScript *own, const u8 *operands)
{
    enum { WAVES_3 = 0x80, WAVES_2 = 0x40, WAVES_1 = 0x20, FRAMES = 0x1F, TALL = 0x80, PART_OF_LAYER_1 = 1 };
    bool tall = (operands[2] & TALL) != 0;
    unsigned lines = tall ? TALL_WAVE_LINES : WAVE_LINES;

    (void)own;
    if ((battle_screen.frames & operands[0] & FRAMES) == 0) {
        wave_angle = (u8)(wave_angle + (operands[2] & ~TALL));
    }
    for (unsigned line = 0; line < lines; line++) {
        line_waves[line] = wave_height((u8)(wave_angle + line * (256 / lines)), operands[1]);
    }
    scroll_way = tall ? SCROLL_TALL_WAVES : SCROLL_WAVES;
    layer_waves[LAYER_3] = (operands[0] & WAVES_3) != 0;
    layer_waves[LAYER_2] = (operands[0] & WAVES_2) != 0;
    layer_waves[LAYER_1] = (operands[0] & WAVES_1) != 0 && special_enemy.kind != PART_OF_LAYER_1;
}

/*
 * @routine CD:187E BattleGfxScreenSplitLines
 * WHAT IT DOES: Draws the lines of the effect's layer apart, 32 of them to the left, the next 32 to the right.
 * HOW: The operand is how much further apart they go. 0xFF leaves them where they are, and others with the top bit put
 *   them back together.
 */
void BattleGfxScreenSplitLines(ScreenScript *own, const u8 *operands)
{
    enum { NOT_FURTHER = 0x80, STAY = 0xFF };
    int distance;

    (void)own;
    scroll_way = SCROLL_TALL_WAVES;
    layer_waves[LAYER_3] = operands[0] != 0;
    if ((operands[0] & NOT_FURTHER) && operands[0] != STAY) {
        line_split_distance = 0;
    }
    distance = line_split_distance + (operands[0] & NOT_FURTHER ? 0 : operands[0]);
    line_split_distance = (u8)distance;
    for (unsigned line = 0; line < TALL_WAVE_LINES; line++) {
        line_waves[line] = (s16)(line < TALL_WAVE_LINES / 2 ? distance : -distance);
    }
}

/*
 * @routine CD:1FC8 BattleGfxScreenRipple, CD:204B BattleGfxRippleAcross, CD:20B1 BattleGfxRippleDown
 * WHAT IT DOES: Lets the effect's picture ripple like something seen through water, in the layout with a scroll for
 *   each line.
 * HOW: Two lines go together. The way across is a sine that begins at the frame's number; the way down is a slower and
 *   flatter one about the layer's own place.
 */
void BattleGfxScreenRipple(ScreenScript *own, const u8 *operands)
{
    enum { ACROSS = 50, DOWN = 15, LOWER = 32 };
    const ScreenScript *first = &screen_scripts[0];
    u8 frame = battle_screen.frames;

    (void)own;
    (void)operands;
    for (int line = battle_first_line(); line <= battle_last_line(); line++) {
        int pair = (line + 1) >> 1;

        *effect_line_scroll(line) = (LineScroll){
            .x = wave_height((u8)(4 * frame + pair), ACROSS),
            .y = (s16)(first->layer_y + first->moved_y + LOWER + wave_height((u8)(frame + pair), DOWN))
        };
    }
}

/* ---- shaking ---- */

static Shake shake_of(u8 strength, u8 goal, u8 fade_period)
{
    return (Shake){
        .on = (strength | goal) != 0, .period = 1, .fade_period = fade_period, .strength = strength, .goal = goal
    };
}

/*
 * @routine CD:1D98 BattleGfxScreenShake
 * WHAT IT DOES: Begins or ends a shaking of the layers.
 * HOW: The first operand ends it with its top bit. Then come, for the way across and for the way down, the strength it
 *   begins with, the one it goes to and the frames between two steps of it, and which layers shake which way.
 */
void BattleGfxScreenShake(ScreenScript *own, const u8 *operands)
{
    enum { ENDS = 0x80 };

    (void)own;
    if (operands[0] & ENDS) {
        screen_shake.across.on = screen_shake.down.on = false;
        screen_shake.layers = 0;
        return;
    }
    screen_shake.across = shake_of(operands[1], operands[2], operands[3]);
    screen_shake.down = shake_of(operands[4], operands[5], operands[6]);
    screen_shake.layers = operands[7];
}
