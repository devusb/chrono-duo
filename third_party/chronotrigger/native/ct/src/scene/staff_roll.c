/*
 * staff_roll.c: the staff roll: over drifting stars, slow or as fast as it will go, and the longer one at the end of
 * the ending flight, before the planet.
 *
 * The whole text lies on one map, and the map goes up. It comes out of the dark at the picture's foot and goes into it
 * at the head, wherever those are in the window. In a tall one it has further to go and is as much faster, so that it
 * goes with the music as it did.
 */
#include <math.h>
#include <string.h>

#include "data/scene_staff_tables.h"
#include "scene/scene_own.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"
#include "sound/sound.h"
#include "system/window_shapes.h"

enum {
    ROLL_WIDTH = 128, ROLL_HEIGHT = 512,        /* cells: more than there are lines, so that none is seen twice */
    LINE_DOTS = 8,
    FRAMES_A_LINE = 16,
    DUSK = 31
};

typedef struct Roll {
    u8 layer;
    bool in_flight;
    bool fast;                          /* a line with each frame */
    bool over;
    u16 lines;
    u16 frame, frames;                  /* how many have gone by, and all of them */
    u16 drift_frames[3];                /* until the stars go another way: across, down, near */
} Roll;
static Roll roll;
static TileMap roll_map = MAP(ROLL_WIDTH, ROLL_HEIGHT);

/* ---- the text ---- */

void RollBegin(bool in_flight)
{
    const RollText *text = in_flight ? &roll_long : &roll_short;
    TileSet *tiles = in_flight ? &scene_tiles : &scene_over_tiles;

    roll.layer = in_flight ? LAYER_2 : LAYER_3;
    roll.in_flight = in_flight;
    roll.over = false;
    roll.fast = roll.fast && !in_flight;
    roll.lines = (u16)text->count;
    roll.frame = 0;
    roll.frames = (u16)(text->count * (roll.fast ? 1 : FRAMES_A_LINE));
    tiles_write(tiles, 0, roll_letters, ROLL_LETTERS);
    map_fill(&roll_map, 0, 0, ROLL_WIDTH, ROLL_HEIGHT, (Cell){ 0 });
    for (u32 line = 0; line < text->count; line++) {
        for (u32 column = 0; column < ROLL_COLUMNS; column++) {
            map_put(&roll_map, column, line, (Cell){ .tile = text->lines[line][column], .priority = 1 });
        }
    }
    picture.layer[roll.layer].tiles = tiles;
    picture.layer[roll.layer].map = &roll_map;
    picture.layer[roll.layer].scroll_x = 0;
    picture.math_with_sub = false;
    picture.math_subtract = true;
    picture.math_layers = (u8)(1 << roll.layer);
}

/* How dark the letters are on a line: at both ends of the picture they come out of the dark and go back into it. */
static int dusk(int line)
{
    enum { DARK_LINES = 8, HEAD_DUSK = 16, FOOT_DUSK = 17 };
    int from_head = line - picture_first_line(), from_foot = picture_last_line() - line;
    int level = 0;

    if (from_head < DARK_LINES || from_foot < DARK_LINES) {
        return DUSK;
    }
    if (from_head < DARK_LINES + HEAD_DUSK) {
        level = DUSK - 2 * (from_head - DARK_LINES);
    } else if (from_foot < DARK_LINES + FOOT_DUSK) {
        level = 2 * (DARK_LINES + FOOT_DUSK - 1 - from_foot);
    }
    return level < DUSK ? level : DUSK;
}

/*
 * @routine 7E:9EFC SceneRollUploadLine
 * WHAT IT DOES: A blank task: shows the staff roll as far up as it has come.
 * HOW: What is left standing after the roll over the stars stands where it did; the one in the flight goes out of the
 * picture.
 */
void SceneRollUploadLine(void)
{
    enum { PARTS = 256, ENTERS = 256 };
    s32 *dark = picture_lines_tall(NSHVC_LINE_FIXED);
    float gone = roll.frames != 0 ? (float)roll.frame / (float)roll.frames : 0.0f;
    float further = (float)(picture_rows_below() + (roll.in_flight ? picture_rows_above() : 0));
    float up = gone * ((float)(roll.lines * LINE_DOTS) + further) - (float)picture_rows_below() - ENTERS;
    float whole = floorf(up);

    picture.layer[roll.layer].scroll_y = (s16)whole;
    picture.layer[roll.layer].scroll_y_part = (u8)((up - whole) * PARTS);
    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        int level = dusk(line);

        dark[line] = level | level << 5 | level << 10;
    }
}

/*
 * @routine 7E:9E7B SceneRollStep
 * WHAT IT DOES: A frame task: moves the staff roll up. At the end of the text the script is told, and the task ends
 * itself.
 * HOW: Half a dot a frame; the fast one 8.
 */
void SceneRollStep(void)
{
    if (++roll.frame >= roll.frames) {
        roll.frame = roll.frames;
        roll.over = true;
        SceneEndTask();
    }
}

/*
 * @routine 7E:996F SceneRollWaitForEnd
 * WHAT IT DOES: Called by the script: once the text is at its end, it goes on with what comes after the staff roll.
 */
void SceneRollWaitForEnd(void)
{
    if (roll.over) {
        SceneScriptStart(VIEW_OBJECT, SCRIPT_ROLL_OVER);
    }
}

/* ---- over the stars ---- */

/* The last words, for after the roll. */
static void lay_last_words(void)
{
    enum { TILE = 0x100, COLUMN = 32, ROW = 32, WIDE = 17, HIGH = 3 };     /* the rest of what was drawn is empty */

    tiles_write(&scene_tiles, TILE, last_words_tiles, LAST_WORDS_TILES);
    for (u32 row = 0; row < HIGH; row++) {
        for (u32 column = 0; column < WIDE; column++) {
            Cell cell = last_words_map[row * LAST_WORDS_COLUMNS + column];

            cell.tile += TILE;
            map_put(&scene_maps[LAYER_1], COLUMN + column, ROW + row, cell);
        }
    }
    SceneLayerShows(LAYER_1, &scene_tiles);
    picture.layer[LAYER_1].scroll_x = 0x90;
    picture.layer[LAYER_1].scroll_y = 0x48;
}

/*
 * @routine 7E:8EBE SceneRollStart
 * WHAT IT DOES: Sets up the staff roll over the stars: stars, letters, colours, script and music.
 */
static void start(void)
{
    enum { STAR_TILE = 0x60, WORDS_COLOURS_FIRST = 16, STAR_COLOURS_FIRST = 144, COLOURS = 16, SONG = 0x1B };
    static const u16 text_colours[] = { 0x0000, 0x77BD, 0x4631, 0x1CE7 };

    SceneStarsScatter();
    SceneStarsBehind();
    tiles_write(&scene_sprite_tiles, STAR_TILE, star_tiles, STAR_TILES);
    memcpy(&screen_colours[WORDS_COLOURS_FIRST], last_words_colours, COLOURS * sizeof *last_words_colours);
    memcpy(&screen_colours[STAR_COLOURS_FIRST], star_colours, COLOURS * sizeof *star_colours);
    memcpy(screen_colours, text_colours, sizeof text_colours);
    SceneCopyColours();
    lay_last_words();

    picture.mode = 1;
    picture.sprite_tiles = &scene_sprite_tiles;
    picture.main = SHOW_SPRITES | SHOW_3;
    picture.wide = true;
    picture.tall = true;
    RollBegin(false);
    SceneRollUploadLine();
    SceneScriptStart(VIEW_OBJECT, SCRIPT_ROLL);
    SceneScriptRun(VIEW_OBJECT);
    SceneStartMusic(SONG);
}

/*
 * @routine 7E:8E95 SceneRollStartSlow
 * WHAT IT DOES: Begins the staff roll over stars that drift slowly.
 */
void SceneRollStartSlow(void)
{
    roll.fast = false;
    scene_moving.stars.depth = -2;
    start();
}

/*
 * @routine 7E:8EA8 SceneRollStartFast
 * WHAT IT DOES: Begins the staff roll that runs a line with each frame over fast stars, its music as fast as it will
 * go.
 */
void SceneRollStartFast(void)
{
    SoundSendDirect(SOUND_FAST, 1, 0, 0);
    roll.fast = true;
    scene_moving.stars.depth = -7;
    start();
}

/*
 * @routine 7E:98E3 SceneRollRandomDrift
 * WHAT IT DOES: Throws a speed from -4 to 3; gives a time from 1 to 1024 frames.
 */
static u16 throw_drift(s16 *speed)
{
    *speed = (s16)((SystemRandomWord() & 7) - 4);
    return (u16)((SystemRandomWord() & 0x3FF) + 1);
}

/*
 * @routine 7E:9897 SceneRollStartDrift
 * WHAT IT DOES: A frame task for once: gives the drift of the stars its first times, one for each direction, and leaves
 * its place to the task that keeps it going.
 */
void SceneRollStartDrift(void)
{
    s16 not_yet;

    for (unsigned way = 0; way < COUNT(roll.drift_frames); way++) {
        roll.drift_frames[way] = throw_drift(&not_yet);
    }
    SceneReplaceTask(RUN_ROLL_DRIFT);
}

/*
 * @routine 7E:98AC SceneRollDrift
 * WHAT IT DOES: A frame task: lets the stars behind the staff roll change their course now and then.
 * HOW: Each direction has a time of its own, after which it gets a new speed and a new time. They never stand still.
 */
void SceneRollDrift(void)
{
    StarWords *stars = &scene_moving.stars;
    s16 *const speeds[] = { &stars->across, &stars->down, &stars->depth };

    for (unsigned way = 0; way < COUNT(speeds); way++) {
        if (--roll.drift_frames[way] == 0) {
            roll.drift_frames[way] = throw_drift(speeds[way]);
        }
    }
    if (stars->across == 0 && stars->down == 0 && stars->depth == 0) {
        stars->depth = 1;
    }
}
