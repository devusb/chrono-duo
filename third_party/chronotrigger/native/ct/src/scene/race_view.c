/*
 * race_view.c: how the bike race is seen: the view that is turned and moved, the land in depth, the sky, the mountains
 * and the city on the horizon, and the bikes.
 *
 * The middle between the two bikes is what the view looks at. It turns about a point behind that, which is at the foot
 * of the screen. Every place is worked out in fractions, for the land and for the bikes alike, so that these stand on
 * the road.
 */
#include <math.h>

#include "data/scene_race_tables.h"
#include "scene/race.h"
#include "scene/scene_routines.h"
#include "scene/scene_video.h"
#include "system/state.h"

enum {
    MIDDLE_COLUMN = 0x7F,               /* the point that the view turns about, on the screen */
    CITY_FIGURES = (SCREEN_WIDTH + 2 * MARGIN_MOST) / (RACE_CITY_WIDE * 8) + 2, FIGURES = CITY_FIGURES + 2
};

static Figure figures[FIGURES];
STATE_LINKS(figures, tiles);

/* ---- the player's say in it ---- */

/* Which eighth of a turn the view faces. */
static unsigned view_faces(int more)
{
    return (unsigned)(((scene_view.angle + TURN / RACE_WAYS / 2) >> 7) + more) % RACE_WAYS;
}

Buttons RaceSteerButton(RaceSteer steer)
{
    unsigned way = race.view_moves ? view_faces(0) : 0;

    return race_steer_buttons[(steer == STEERS_UP ? RACE_WAYS : 0) + way];
}

void RaceViewStands(void)
{
    race.view_moves = false;
    race.size_part = race.reach_part = race.horizon_part = 0.0f;
    SceneRemoveFrameTask(RUN_RACE_LOOK_AROUND);
}

/*
 * @routine 7E:43B8 SceneRaceSwingRight
 * @routine 7E:43D5 SceneRaceSwingLeft
 * WHAT IT DOES: Builds up the turn of the view while a button is held, and lets it die away after.
 */
static u8 swing(u8 force, bool held)
{
    enum { MOST = 12 };

    if (held) {
        return force < MOST ? force + 1 : MOST;
    }
    return force != 0 ? force - 1 : 0;
}

/*
 * @routine 7E:4339 SceneRaceLookAround
 * WHAT IT DOES: A frame task: turns and lifts the view by the buttons.
 * HOW: In the race's other form L and R turn it, each with a swing that builds up; a quarter of that is the angle a
 * frame, of which the original left out the fractions. X and A take the view's length, distance and horizon a step up
 * or down in every second frame, between two limits; in the frame between they are half a step on.
 */
void SceneRaceLookAround(void)
{
    enum { LONGEST = 0x7F, SHORTEST = 0x60, QUARTERS = 4 };
    int step = 0, turn;

    race.view_moves = true;
    if (race.other_form) {
        race.swing_right = swing(race.swing_right, (scene_buttons & BUTTON_R) != 0);
        race.swing_left = swing(race.swing_left, (scene_buttons & BUTTON_L) != 0);
        turn = scene_view.angle * QUARTERS + race.quarters + race.swing_right - race.swing_left;
        race.quarters = (u8)(turn & (QUARTERS - 1));
        scene_view.angle = (s16)((turn - race.quarters) / QUARTERS);
    }
    if (scene_buttons & BUTTON_X) {
        step = scene_view.size < LONGEST;
    } else if (scene_buttons & BUTTON_A) {
        step = -(scene_view.size >= SHORTEST);
    }
    if (scene_frame & 1) {
        scene_view.scroll_y += step;
        scene_view.size += step;
        scene_view.horizon += step;
        step = 0;
    }
    race.size_part = race.reach_part = race.horizon_part = (float)step / 2;
}

/* Two steps in four frames toward a goal: half a step in each. */
static void settle(s16 *number, float *part, s16 goal)
{
    *part = 0.0f;
    if (*number == goal) {
        return;
    }
    if (scene_frame & 1) {
        *number += *number < goal ? 1 : -1;
    } else {
        *part = *number < goal ? 0.5f : -0.5f;
    }
}

/*
 * @routine 7E:416D SceneRaceSettleView
 * WHAT IT DOES: A frame task: takes the view back to its usual length, horizon and distance.
 */
void SceneRaceSettleView(void)
{
    settle(&scene_view.size, &race.size_part, 0xA0);
    settle(&scene_view.horizon, &race.horizon_part, 0x38);
    settle(&scene_view.scroll_y, &race.reach_part, 0x90);
}

/*
 * @routine 7E:428B SceneRaceScrollRoad
 * WHAT IT DOES: A frame task: moves the road on under the view by the script's speed, where nobody rides.
 */
void SceneRaceScrollRoad(void)
{
    enum { ROUND = RACE_LAND_CELLS * 8 };
    float part = race.road_part + race.road_speed_part;
    s16 whole = (s16)part;

    if (race.watched || race.lost) {
        race.road_part = part - (float)whole;
        scene_view.scroll_x = (s16)((scene_view.scroll_x + scene_view.road_speed + whole) & (ROUND - 1));
    }
    if (race.lost) {
        race.passed += (float)scene_view.road_speed + race.road_speed_part;
    }
}

/* ---- where everything is seen ---- */

typedef struct RaceView {
    SceneEye eye;
    SceneGround ground;
    float reach, horizon, nearness;     /* nearness: that of the horizon's row */
} RaceView;

static RaceView look(void)
{
    RaceView now;

    now.reach = (float)scene_view.scroll_y + race.reach_part;
    now.horizon = fmaxf((float)scene_view.horizon + race.horizon_part, 1.0f);
    now.nearness = scene_view.nearness;
    now.ground = (SceneGround){
        .first = (s16)ceilf(now.horizon), .end = (s16)(picture_last_line() + 1),
        .angle = (float)scene_view.angle + (float)race.quarters / 4.0f,
        .length = (float)(scene_view.size & 0xFF) + race.size_part, .step = 1.0f
    };
    now.ground.nearness = now.nearness + (float)now.ground.first - now.horizon;
    now.eye.scroll_x = (float)scene_view.scroll_x + race.road_part + now.reach * SceneSineFine(now.ground.angle);
    now.eye.scroll_y = (float)scene_moving.road.road_y + now.reach * SceneCosineFine(now.ground.angle);
    now.eye.centre_x = now.eye.scroll_x + MIDDLE_COLUMN;
    now.eye.centre_y = now.eye.scroll_y + SCREEN_LINES;
    return now;
}

/*
 * @routine 7E:4D4E SceneRaceTurnPlayer
 * @routine 7E:4DA5 SceneRaceTurnRival
 * @routine 7E:4E06 SceneRaceShowPlayer
 * @routine 7E:4E7D SceneRaceShowRival
 * @routine 7E:4EEB SceneRaceFindLine
 * WHAT IT DOES: Where a bike stands on the picture, and how large it is there. False: it is beside or behind the eye.
 * HOW: `along` the road and `across` it are its places from the middle that the view looks at, in dots. They are turned
 * as the land is, and the row is the one that shows the land in that depth. A dot of a bike's picture is as large as a
 * dot of the land there. The original looked the row up by whole depths, had no bike more than twice its size, and
 * could reckon only with places up to 128 dots away, for which it left both bikes out when the player was further
 * ahead.
 */
static bool bike_stands(const RaceView *now, float along, float across, float *x, float *foot, float *size)
{
    enum { MIDDLE = 128 };
    float sine = SceneSineFine(now->ground.angle), cosine = SceneCosineFine(now->ground.angle);
    float whole = sine * sine + cosine * cosine, length = now->ground.length;
    float aside = (cosine * along - sine * across) / whole;
    float depth = (sine * along + cosine * across) / whole - now->reach;
    float above = now->horizon - now->nearness;         /* the row that is without end far away */
    float down;

    if (length <= 0.0f || depth >= length * 0.9f) {
        return false;
    }
    down = ((float)(SCREEN_LINES - 1) - above) * length / (length - depth);
    *foot = above + down + 1.0f;
    *size = down / length;
    *x = MIDDLE + aside * *size;
    return true;
}

/* Its picture, whose foot is after 24 of its 32 lines. */
static Figure bike(unsigned picture, unsigned palette, float x, float foot, float size)
{
    enum { A_ROW = 4, BELOW_MIDDLE = 8 };
    unsigned tile = RACE_BIKE_TILES_FIRST + picture / A_ROW * RACE_BIKE_SIDE * 16 + picture % A_ROW * RACE_BIKE_SIDE;

    return picture_figure(&scene_tiles, tile, RACE_BIKE_SIDE, RACE_BIKE_SIDE, palette,
                          x, foot - BELOW_MIDDLE * size, size, 0.0f);
}

/*
 * @routine 7E:4D0D SceneRaceProjectBikes
 * @routine 7E:4FAD SceneRaceDrawPlayer
 * @routine 7E:5047 SceneRaceDrawRival
 * WHAT IT DOES: Draws both bikes, the nearer one over the other.
 * HOW: The way the view faces, the way the player steers, and the phase of the wheels pick the picture. The player is
 * as far ahead of the middle as the rival is behind it.
 */
static u32 draw_bikes(const RaceView *now, Figure *to)
{
    enum { PLAYER_PALETTE = 0, RIVAL_PALETTE = 5 };
    const float lead = (float)(race.player.place - race.rival.place) / (2 * PLACE_PARTS), kept = (float)race.kept_lead;
    bool over = race.step != RACE_RUNS;
    unsigned way = view_faces(scene_view.turn_added);
    float x, foot, size, player_foot = 0.0f;
    u32 count = 0;

    race.rival_nearer = false;
    if (bike_stands(now, over ? kept : lead, (float)(ROAD_MIDDLE - race.player.side) / SIDE_PARTS, &x, &foot, &size)) {
        to[count++] = bike(race_player_pictures[(race.steers * RACE_PHASES + race.phase) * RACE_WAYS + way],
                           PLAYER_PALETTE, x, foot, size);
        player_foot = foot;
    }
    if (!race.rival_gone && bike_stands(now, -(over && race.other_form ? kept : lead),
                                        (float)(ROAD_MIDDLE - race.rival.side) / SIDE_PARTS, &x, &foot, &size)) {
        to[count] = bike(race_rival_pictures[(race.phase ^ 1) * RACE_WAYS + way], RIVAL_PALETTE, x, foot, size);
        race.rival_nearer = foot > player_foot;
        if (count != 0 && foot < player_foot) {
            Figure nearer = to[0];

            to[0] = to[1];
            to[1] = nearer;
        }
        count++;
    }
    return count;
}

/* The city, piece by piece, from edge to edge of the picture: it is part of the layer that the bikes are in. */
static u32 draw_city(TileSet *tiles, float scroll, float horizon, Figure *to)
{
    enum { WIDE = RACE_CITY_WIDE * 8, HIGH = RACE_CITY_HIGH * 8 };
    int first = (int)floorf(((float)picture_first_column() + scroll) / WIDE);
    int last = (int)floorf(((float)picture_last_column() + scroll) / WIDE);
    u32 count = 0;

    for (int piece = first; piece <= last && count < CITY_FIGURES; piece++) {
        unsigned tile = (unsigned)piece % RACE_CITY_BLOCKS * RACE_CITY_WIDE * RACE_CITY_HIGH;

        to[count] = picture_figure(tiles, tile, RACE_CITY_WIDE, RACE_CITY_HIGH, 0,
                                   (float)(piece * WIDE + WIDE / 2) - scroll, horizon - HIGH / 2.0f, 1.0f, 0.0f);
        to[count++].first_colour = 0;
    }
    return count;
}

static void set_scroll(unsigned layer, float x, float y)
{
    float left = floorf(x), top = floorf(y);

    picture.layer[layer].scroll_x = (s16)(s32)left;
    picture.layer[layer].scroll_y = (s16)(s32)top;
    picture.layer[layer].scroll_x_part = (u8)((x - left) * 256.0f);
    picture.layer[layer].scroll_y_part = (u8)((y - top) * 256.0f);
}

/*
 * @routine 7E:44FE SceneRaceSplitScreen
 * WHAT IT DOES: What is different above the horizon and below it: above, the mountains shine through the sky; below
 * there is the land alone, and the land far away lies in a grey that is taken from it, less with each line.
 */
static void split_lines(int horizon)
{
    enum { FOG_LINES = 30, DARKEST = 14 };
    s32 *fixed = picture_lines_tall(NSHVC_LINE_FIXED), *subtract = picture_lines_tall(NSHVC_LINE_SUBTRACT);
    s32 *layers = picture_lines_tall(NSHVC_LINE_BLEND_LAYERS), *half = picture_lines_tall(NSHVC_LINE_HALF);
    s32 *use_fixed = picture_lines_tall(NSHVC_LINE_USE_FIXED);

    for (int row = picture_first_line(); row <= picture_last_line(); row++) {
        int into = row - horizon;
        bool sky = into < 0, fog = !sky && into < FOG_LINES;
        int grey = fog ? DARKEST - into / 2 : 0;

        fixed[row] = grey | grey << 5 | grey << 10;
        subtract[row] = fog;
        half[row] = sky;
        use_fixed[row] = !sky;
        layers[row] = sky ? SHOW_2 : fog ? SHOW_1 | SHOW_SPRITES : 0;
        picture_line_set_tall(LINE_SET_MAIN, row, SHOW_1 | SHOW_SPRITES | (sky ? SHOW_2 | SHOW_3 : 0));
        picture_line_set_tall(LINE_SET_SUB, row, sky ? SHOW_3 : 0);
    }
}

/*
 * @routine 7E:43F2 SceneRaceShowScroll
 * @routine 7E:42CE SceneRaceKeepGround
 * @routine 7E:4309 SceneRaceForgetLines
 * @routine 7E:4447 SceneRacePlaceView
 * @routine 7E:449C SceneRaceScrollBackdrop
 * @routine 7E:45B0 SceneRaceRoadStart
 * WHAT IT DOES: A blank task: puts the race on the picture: the land in depth, the layers on the horizon, and the
 * bikes.
 * HOW: The layers go round with the view: the city as fast as it turns, the mountains at half of that and the sky at a
 * quarter. After a loss, when the road runs on by itself, they go by with it as well.
 */
void SceneRaceShowScroll(void)
{
    enum { CITY_DOWN = 0x17, MOUNTAINS_DOWN = CITY_DOWN - 2 };
    RaceView now = look();
    float scroll = -now.ground.angle - race.passed / 2.0f;
    u32 count;

    RaceLand land = RaceLandForWindow();

    SceneGroundDeep(land.tiles, land.map, &now.eye, &now.ground);
    split_lines(now.ground.first);
    set_scroll(LAYER_2, -now.ground.angle / 4.0f - race.passed / 8.0f, 0.0f);
    set_scroll(LAYER_3, -now.ground.angle / 2.0f - race.passed * 3.0f / 16.0f, MOUNTAINS_DOWN - now.horizon);
    count = draw_city(RaceShowHorizon(), scroll, now.horizon, figures);
    count += draw_bikes(&now, &figures[count]);
    picture.figures = figures;
    picture.figure_count = count;
    RaceGaugeShow();
}
