/* race_sprites.c: the bike race's gauges: how far both bikes have come, the boosts that are left, the way to go and the
   points. */
#include <string.h>

#include "data/scene_race_tables.h"
#include "scene/race.h"
#include "scene/scene_routines.h"
#include "scene/scene_video.h"

enum {
    COURSE_RIGHT = 0xB8, COURSE_RIGHT_OTHER = 0xD8,     /* the gauge's end at the start of the course */
    COURSE_LEFT = 0x21
};

/* What is at the screen's foot is at the foot of a tall window too. */
static int foot(void)
{
    return picture_rows_below();
}

/*
 * @routine 7E:50F1 SceneRaceMarkRival
 * @routine 7E:5100 SceneRaceMarkPlayer
 * @routine 7E:510D SceneRaceDrawMarker
 * @routine 7E:50D3 SceneRaceGaugeColumn
 * @routine 7E:50E7 SceneRaceGaugeLine
 * WHAT IT DOES: Draws the marker of a bike on the course gauge.
 * HOW: The course goes from the right end to the left one. The original counted it in 256 steps.
 */
static void draw_marker(unsigned which, const RaceBike *of)
{
    enum { RIGHT_OF_END = 5, FIRST_LINE = 0xC0 };
    int end = race.other_form ? COURSE_RIGHT_OTHER : COURSE_RIGHT;
    float x = (float)(end + RIGHT_OF_END) - (float)(end - COURSE_LEFT) * (float)of->place / COURSE_END;
    float y = (float)(FIRST_LINE + foot()) + (float)of->side / (SIDE_PARTS * 8);
    const ScenePart *part = &race_markers[which];

    SceneSpriteAdd((Sprite){
        .x = (s16)x, .y = (s16)y,
        .x_part = (u8)((x - (float)(s16)x) * 256.0f), .y_part = (u8)((y - (float)(s16)y) * 256.0f),
        .tile = part->tile, .palette = part->palette, .priority = part->priority,
        .hflip = part->hflip, .vflip = part->vflip
    });
}

/* The signs and the title, some of them at other places in the other form, which has no boosts. */
static void draw_signs(void)
{
    enum { MOVED = COURSE_RIGHT_OTHER - COURSE_RIGHT };

    for (unsigned i = 0; i < RACE_LARGE_PARTS; i++) {
        bool start = i >= RACE_PART_START && i < RACE_PART_TITLE;

        if (i != RACE_PART_GAUGE || !race.other_form) {
            SceneDrawPart(&race_large_parts[i], start && race.other_form ? MOVED : 0,
                          i == RACE_PART_TITLE ? 0 : foot());
        }
    }
    if (!race.other_form) {
        SceneDrawParts((ScenePartList){ race_small_parts, RACE_SMALL_PARTS }, 0, foot());
    }
}

/*
 * @routine 7E:5116 SceneRaceDrawNumbers
 * WHAT IT DOES: Draws the boosts that are left, the signs, the way still to go and the points.
 * HOW: The boosts stand side by side from the right; the last one looks different when it is ready. The way that is
 * left is what the player lacks to the end of the course, less a number that itself counts down once in 64 frames; it
 * is 0 when it would be more than 1000, and after the race. Half of the points are shown.
 */
static void draw_numbers(void)
{
    enum {
        BOOST_X = 0xEA, BOOST_Y = 0xD0, BOOST_WIDE = 8, NUMBERS_X = 0x10, WAY_Y = 0x0E, POINTS_Y = 0x18,
        MOST_SHOWN = 1000
    };
    s32 way = 0;

    for (int left = race.boosts; left > 0; left--) {
        bool ready = left == 1 && race.boost_wait == 0;

        SceneDrawPart(&race_boosts[ready ? RACE_BOOST_READY : RACE_BOOST_WAITS],
                      BOOST_X - BOOST_WIDE * (race.boosts - left), BOOST_Y + foot());
    }
    draw_signs();
    if (race.step == RACE_RUNS) {
        way = ((COURSE_END - race.player.place) >> 9) - race.way_less;
    }
    SceneDrawNumber((u16)(way >= 0 && way <= MOST_SHOWN ? way : 0), NUMBERS_X, WAY_Y);
    SceneDrawNumber((u16)(race.points / 2), NUMBERS_X, POINTS_Y);
}

/*
 * @routine 7E:4F54 SceneRaceDraw
 * WHAT IT DOES: A frame task: lets the bikes' wheels turn, and draws the gauges; the race that is only watched has
 * none.
 * HOW: The wheels have two pictures. The original changed them whenever it had got a bike's picture ready in a new
 * size.
 */
void SceneRaceDraw(void)
{
    enum { WHEEL_FRAMES = 4 };
    bool player_near = !race.rival_nearer;

    if (scene_moving.road.bikes_wheel == 0) {
        race.phase = 1;
        race.phase_frames = 0;
    } else if (++race.phase_frames >= WHEEL_FRAMES) {
        race.phase ^= 1;
        race.phase_frames = 0;
    }
    if (race.watched) {
        return;
    }
    if (race.step == RACE_RUNS && !race.lost) {
        draw_marker(player_near ? RACE_MARK_PLAYER : RACE_MARK_RIVAL, player_near ? &race.player : &race.rival);
        draw_marker(player_near ? RACE_MARK_RIVAL : RACE_MARK_PLAYER, player_near ? &race.rival : &race.player);
    }
    draw_numbers();
}

/*
 * @routine 7E:5261 SceneRaceSendGauge
 * WHAT IT DOES: Draws the bar of the boosts into its two tiles, as long as the gauge is full.
 */
void RaceGaugeShow(void)
{
    enum { TILES = 2, FIRST_TILE = 0x118, BAR_LINES = 2, BAR_COLOUR = 8 };
    Tile *bar;

    if (race.gauge == race.gauge_drawn) {
        return;
    }
    race.gauge_drawn = race.gauge;
    bar = tile_at(&scene_sprite_tiles, FIRST_TILE);
    for (unsigned line = 0; line < BAR_LINES; line++) {
        for (unsigned column = 0; column < TILES * 8; column++) {
            bar[column / 8].dots[line][column % 8] = column < race.gauge ? BAR_COLOUR : 0;
        }
    }
    tiles_changed(&scene_sprite_tiles, FIRST_TILE, TILES);
}
