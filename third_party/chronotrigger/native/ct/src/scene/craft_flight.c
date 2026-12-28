/*
 * craft_flight.c: the flight under the ground: through the craft's own window, glowing rock above and below that rushes
 * to the light between them, and from outside, the craft as it is drawn in and flies along a wall of rock.
 *
 * Two pictures take turns. In the cabin's the rock is a ceiling and a floor in depth, with the cabin's front at the
 * picture's foot, also in a tall window. In the other one the rock is a curved wall, and the craft goes across the
 * whole window's width.
 */
#include <math.h>
#include <string.h>

#include "data/scene_craft_tables.h"
#include "scene/scene_own.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"
#include "system/state.h"
#include "system/window_shapes.h"

enum {
    CABIN_LINE = 0xA8,                  /* the cabin's front begins here */
    PLANE_SIDE = 1024,                  /* the plane's own size, after which it comes round */
    FULL_GLOW = 31,
    BEAM_WINDOW = 0
};

CraftState craft;
static Figure side_view;
STATE_LINK(side_view.tiles);

/* The fixed colour, the same in all three parts. */
static u16 grey(int level)
{
    return (u16)(level | level << 5 | level << 10);
}

/* How many lines further down the cabin is than on the console's screen. */
static int lowered(void)
{
    return picture.tall ? picture_rows_below() : 0;
}

/* Where something is across the window that would be at `x` of the console's screen: the craft comes in at the window's
   edge and leaves at the other. */
static float across(float x)
{
    float middle = SCREEN_WIDTH / 2.0f;

    return middle + (x - middle) * (float)(SCREEN_WIDTH + 2 * view.margin) / SCREEN_WIDTH;
}

/*
 * @routine 7E:7A68 SceneCraftMakeTables
 * WHAT IT DOES: Lays out the cabin's front.
 * HOW: Beside it the ledge along its upper edge goes on, and under that there is the dark of its corners.
 */
static void lay_cabin(void)
{
    TileMap *map = &scene_maps[LAYER_1];
    Cell ledge = craft_cabin_map[0], dark = craft_cabin_map[(CRAFT_CABIN_ROWS - 1) * CRAFT_CABIN_COLUMNS];

    for (u32 column = 0; column < SCENE_MAP_WIDTH; column++) {
        for (u32 row = 0; row < CRAFT_CABIN_ROWS; row++) {
            map_put(map, column, row, column < CRAFT_CABIN_COLUMNS ? craft_cabin_map[row * CRAFT_CABIN_COLUMNS + column]
                                                                   : row == 0 ? ledge : dark);
        }
    }
}

/*
 * @routine 7E:78DD SceneCraftStart
 * WHAT IT DOES: Sets up the scene: its art, maps and colours, and the scripts of its two objects.
 */
void SceneCraftStart(void)
{
    tiles_write(&scene_plane_tiles, CRAFT_ROCK_FIRST, craft_rock_tiles, CRAFT_ROCK_TILES);
    for (u32 row = 0; row < SCENE_PLANE_CELLS; row++) {
        for (u32 column = 0; column < SCENE_PLANE_CELLS; column++) {
            map_put(&scene_plane_map, column, row, (Cell){
                .tile = craft_rock_map[row % CRAFT_ROCK_CELLS * CRAFT_ROCK_CELLS + column % CRAFT_ROCK_CELLS]
            });
        }
    }
    tiles_write(&scene_tiles, CRAFT_CABIN_FIRST, craft_cabin_tiles, craft_cabin_tile_count);
    tiles_write(&scene_sprite_tiles, CRAFT_CABIN_FIRST, craft_cabin_tiles, craft_cabin_tile_count);
    for (u32 row = 0; row < CRAFT_SIDE_HIGH; row++) {   /* a figure's rows are 16 tiles apart */
        tiles_write(&scene_sprite_tiles, 16 * row, &craft_side_tiles[row * CRAFT_SIDE_WIDE], CRAFT_SIDE_WIDE);
    }
    tiles_write(&scene_sprite_tiles, CRAFT_TURNS_FIRST, craft_turn_tiles, craft_turn_tile_count);
    lay_cabin();
    memcpy(screen_colours, craft_colours, CRAFT_COLOURS * sizeof *craft_colours);
    SceneCopyColours();

    craft = (CraftState){ .row = CABIN_LINE, .motion_frames = 1, .motion = (u8)(craft_motion_steps - 1) };
    SceneScriptStart(VIEW_OBJECT, SCRIPT_CRAFT_VIEW);
    SceneScriptRun(VIEW_OBJECT);
    SceneScriptStart(MOVING_OBJECT, SCRIPT_CRAFT);

    SceneLayerShows(LAYER_1, &scene_tiles);
    picture.sprite_tiles = &scene_sprite_tiles;
    picture.wide = true;
    picture.tall = true;
}

/* ---- which picture ---- */

/*
 * @routine 7E:79F8 SceneCraftShowGround
 * WHAT IT DOES: A blank task for once: from now on the craft is seen from the outside, before the wall of rock.
 */
void SceneCraftShowGround(void)
{
    craft.outside = true;
    scene_view.size = 0xFF;
    scene_view.scroll_y = 0;
    scene_view.centre_y = 0x70;
    SceneEndTask();
}

/*
 * @routine 7E:7A35 SceneCraftShowSky
 * WHAT IT DOES: A blank task for once: from now on the rock is seen from the cabin.
 */
void SceneCraftShowSky(void)
{
    craft.outside = false;
    scene_view.size = 0x80;
    picture.mode = 1;
    picture.main = SHOW_1 | SHOW_SPRITES;
    picture.sub = 0;
    picture.window_main = 0;
    SceneEndTask();
}

/*
 * @routine 7E:7ED1 SceneCraftTasksGround
 * WHAT IT DOES: Sets the frame's tasks for the picture from the outside.
 */
void SceneCraftTasksGround(void)
{
    static const u8 tasks[] = { RUN_OBJECT_A, RUN_OBJECT_B, RUN_CRAFT_SCROLL_ACROSS, RUN_CRAFT_DRAW_SCALED };

    SceneFrameTasks(tasks, COUNT(tasks));
}

/*
 * @routine 7E:7EE8 SceneCraftTasksSky
 * WHAT IT DOES: Sets the frame's tasks for the picture from the cabin.
 */
void SceneCraftTasksSky(void)
{
    static const u8 tasks[] = { RUN_CRAFT_DRAW_SHAKING, RUN_OBJECT_A, RUN_OBJECT_B, RUN_CRAFT_SCROLL_DOWN };

    SceneFrameTasks(tasks, COUNT(tasks));
}

/* ---- the rock ---- */

/*
 * @routine 7E:7F12 SceneCraftScrollAcross
 * WHAT IT DOES: A frame task: the wall goes by across, as fast as the script says.
 * HOW: The original came in one dot too far when it went round at the left.
 */
void SceneCraftScrollAcross(void)
{
    scene_view.scroll_x = (s16)((scene_view.scroll_x + scene_view.nearness) & (PLANE_SIDE - 1));
    scene_view.centre_x = scene_view.scroll_x + SCREEN_WIDTH / 2;
}

/*
 * @routine 7E:7F35 SceneCraftScrollDown
 * WHAT IT DOES: A frame task: ceiling and floor come nearer, as fast as the script says.
 */
void SceneCraftScrollDown(void)
{
    enum { EYE_BEHIND = 0x81 };

    scene_view.scroll_y = (s16)((scene_view.scroll_y + scene_view.nearness) & (PLANE_SIDE - 1));
    scene_view.centre_y = scene_view.scroll_y - EYE_BEHIND;
}

/*
 * @routine 7E:81F1 SceneCraftDriftScroll
 * WHAT IT DOES: A frame task: the wall sinks three dots a frame.
 */
void SceneCraftDriftScroll(void)
{
    scene_view.scroll_y += 3;
}

static SceneEye eye(void)
{
    return (SceneEye){
        .centre_x = scene_view.centre_x, .centre_y = scene_view.centre_y,
        .scroll_x = scene_view.scroll_x, .scroll_y = scene_view.scroll_y
    };
}

/*
 * @routine 7E:8042 SceneCraftSkyScales
 * WHAT IT DOES: The rock as it is seen from the cabin: a ceiling and a floor that meet in the light far away.
 * HOW: The original did the ceiling in one frame and the floor in the next, and left out the lines between, where the
 * light is. The rock is layer 2 here, because layer 1 is the cabin's front on the rows under it.
 */
static void show_tunnel(void)
{
    enum { FAR = 120, CEILING_NEAR = 0xFF, FLOOR_FROM = 0x80, FLOOR_NEAR = 0x20, STEP = 2 };
    SceneEye from = eye();
    int first = picture_first_line(), end = craft.row + lowered();
    GroundEdge *edges = picture_ground(&scene_plane_tiles, &scene_plane_map, first, end);
    SceneGround rock = { .angle = scene_view.angle, .length = (float)(scene_view.size & 0xFF) };
    s32 *glow = picture_lines_tall(NSHVC_LINE_FIXED);

    rock.first = FAR;
    rock.end = (s16)end;
    rock.nearness = FLOOR_NEAR - STEP * (FLOOR_FROM - FAR);
    rock.step = STEP;
    SceneGroundRows(edges, &from, &rock);
    rock.first = (s16)first;
    rock.end = FAR;
    rock.nearness = (float)(CEILING_NEAR - STEP * first);
    rock.step = -STEP;
    SceneGroundRows(edges, &from, &rock);

    /* the light between them, whose upper edge rises to the head of the picture when it opens, while the lower one
       sinks */
    for (int line = first; line <= picture_last_line(); line++) {
        enum { LIGHT_FROM = 112, LIGHT_TO = 128, SINKS = 39 };
        int above = LIGHT_FROM - 2 * craft.opening - 1 - line;
        int below = line - LIGHT_TO - (craft.opening < SINKS ? craft.opening : SINKS);
        int level = FULL_GLOW;

        if (above > 0) {
            level = above < FULL_GLOW ? FULL_GLOW - above : 0;
        } else if (below > 0) {
            level = below < FULL_GLOW ? FULL_GLOW + 1 - below : 1;
        }
        glow[line] = line < end ? grey(level) : 0;
        picture_line_set_tall(LINE_SET_MAIN, line, line < end ? SHOW_2 | SHOW_SPRITES : SHOW_1 | SHOW_SPRITES);
    }
    picture.ground.layer = LAYER_2;
    picture.math_subtract = false;
    picture.math_with_sub = false;
    picture.math_layers = SHOW_2;
}

/*
 * @routine 7E:801F SceneCraftGroundScales
 * @routine 7E:3662 SceneGroundLineByTable
 * WHAT IT DOES: The rock as it is seen from outside the craft: a wall that is hollow, its middle the furthest away, and
 * dark at the picture's head and foot.
 * HOW: The original made a table of the distances from every third of its sines.
 */
static void show_wall(void)
{
    enum { WALL_FIRST = 26, WALL_END = 198, BRIGHT = WALL_FIRST + 32, BRIGHT_END = 166, NEAREST = 0xFF, SINES = 3 };
    SceneEye from = eye();
    int first = picture_first_line(), end = picture_last_line() + 1;
    GroundEdge *edges = picture_ground(&scene_plane_tiles, &scene_plane_map, first, end);
    s32 *dark = picture_lines_tall(NSHVC_LINE_FIXED), *subtract = picture_lines_tall(NSHVC_LINE_SUBTRACT);
    s32 *fixed = picture_lines_tall(NSHVC_LINE_USE_FIXED), *layers = picture_lines_tall(NSHVC_LINE_BLEND_LAYERS);

    for (int line = first; line <= end; line++) {
        int in = line < WALL_FIRST ? 0 : line > WALL_END ? WALL_END - WALL_FIRST : line - WALL_FIRST;
        float nearness = NEAREST + SceneSineFine((float)(in * SINES)) * NEAREST / 2.0f;

        edges[line] = SceneGroundEdge(&from, line, scene_view.angle, (float)(scene_view.size & 0xFF) / nearness);
    }
    for (int line = first; line < end; line++) {
        bool beam = line >= craft.beam_first && line < craft.beam_end;
        int level = line < BRIGHT ? BRIGHT - line : line >= BRIGHT_END ? line - BRIGHT_END : 0;

        dark[line] = grey(level < FULL_GLOW ? level : FULL_GLOW);
        subtract[line] = !beam;
        fixed[line] = !beam;
        layers[line] = beam ? SHOW_BACKDROP : SHOW_1;
    }
}

/*
 * @routine 7E:81C4 SceneCraftShowScroll
 * @routine 7E:82D1 SceneCraftRefreshView
 * WHAT IT DOES: A blank task: shows the rock as it is seen now, and the craft before it.
 */
void SceneCraftShowScroll(void)
{
    picture_ground_off();
    picture_lines_off(NSHVC_LINE_SUBTRACT);
    picture_lines_off(NSHVC_LINE_USE_FIXED);
    picture_lines_off(NSHVC_LINE_BLEND_LAYERS);
    picture_line_sets_off(LINE_SET_MAIN);
    picture.ground.layer = LAYER_1;
    picture.ground.outside = GROUND_REPEATS;
    if (craft.outside) {
        show_wall();
    } else {
        show_tunnel();
    }
    picture.figures = &side_view;
    picture.figure_count = craft.outside && craft.side_shows ? 1 : 0;
    craft.side_shows = false;
    craft.beam_first = craft.beam_end = 0;
}

/*
 * @routine 7E:7BF2 SceneCraftOpenLines
 * WHAT IT DOES: A frame task: the light between ceiling and floor opens a little further each frame, until it is all
 * there is above the cabin.
 */
void SceneCraftOpenLines(void)
{
    enum { LIGHT_FROM = 112 };

    if (LIGHT_FROM - 2 * craft.opening > picture_first_line()) {
        craft.opening++;
    }
}

/* ---- the cabin ---- */

/*
 * @routine 7E:7F58 SceneCraftSetBand
 * WHAT IT DOES: A blank task: puts the cabin's front where its sprites are.
 */
void SceneCraftSetBand(void)
{
    picture.layer[LAYER_1].scroll_x = (s16)-scene_moving.craft.x;
    picture.layer[LAYER_1].scroll_y = (s16)-(craft.row + lowered() + 1);
}

/*
 * @routine 7E:7F7D SceneCraftDrawShaking
 * WHAT IT DOES: A frame task: draws the cabin's front, which shakes up and down as much as the script allows.
 * HOW: What is fixed to it shakes a dot more by itself. Two glows and two pairs of sparks come before the rest.
 */
void SceneCraftDrawShaking(void)
{
    enum { ABOVE = -0x28, BELOW = 0x12 };
    int x = scene_moving.craft.x + SCREEN_WIDTH / 2, y;
    ScenePartList sparks = scene_part_list(craft_parts, craft_parts_starts, CRAFT_PART_SPARKS);

    craft.row = (s16)((SystemRandom() & craft.sway) + CABIN_LINE);
    y = craft.row + lowered();
    if (craft.sparks_change) {
        SceneDrawParts((ScenePartList){ craft.sparks, COUNT(craft.sparks) }, x, y + ABOVE);
    } else {
        SceneDrawParts(sparks, x, y + ABOVE);
    }
    SceneDrawParts(scene_part_list(craft_parts, craft_parts_starts, CRAFT_PART_BELOW), x,
                   y + BELOW + (int)(SystemRandom() & 1));
    SceneDrawParts(scene_part_list(craft_parts, craft_parts_starts, CRAFT_PART_ABOVE), x, y + ABOVE);
}

/*
 * @routine 7E:80D3 SceneCraftPickSpark
 * WHAT IT DOES: One of the glows, by chance, at the place it has in the list.
 */
static ScenePart glow_at(const ScenePart *place)
{
    ScenePart glow = craft_glows[SystemRandom() % CRAFT_GLOWS];

    glow.x = place->x;
    glow.y = place->y;
    return glow;
}

/*
 * @routine 7E:8079 SceneCraftFlicker
 * @routine 7E:80A6 SceneCraftTwoSparks
 * @routine 7E:80AF SceneCraftOneSpark
 * WHAT IT DOES: A frame task: the glows and the sparks at the cabin's front flicker: each frame others are drawn.
 */
void SceneCraftFlicker(void)
{
    static const s8 sides[2] = { 0x38, -0x40 };
    ScenePartList list = scene_part_list(craft_parts, craft_parts_starts, CRAFT_PART_SPARKS);
    unsigned count = 0;

    craft.sparks[count++] = glow_at(&list.parts[0]);
    craft.sparks[count++] = glow_at(&list.parts[1]);
    for (unsigned side = 0; side < COUNT(sides); side++) {
        unsigned pair = SystemRandom() % (CRAFT_SPARKS / 2);

        for (unsigned one = 0; one < 2; one++) {
            craft.sparks[count] = craft_sparks[2 * pair + one];
            craft.sparks[count++].x += sides[side];
        }
    }
    craft.sparks_change = true;
}

/* ---- the craft from the outside ---- */

/* How large it is drawn: at a distance of 0x80 as large as the art. */
static float side_size(void)
{
    enum { AS_IT_IS = 0x80 };

    return (float)AS_IT_IS / (float)(scene_moving.craft.distance > 0 ? scene_moving.craft.distance : 1);
}

/*
 * @routine 7E:8205 SceneCraftDrawScaled
 * @routine 7E:8278 SceneCraftScale
 * WHAT IT DOES: A frame task: draws the craft from its side, larger the nearer it is.
 */
void SceneCraftDrawScaled(void)
{
    enum { SHOWN_PALETTE = 1, RIGHT = 5, HALF_WIDE = CRAFT_SIDE_WIDE * 4 };
    float size = side_size();

    side_view = picture_figure(&scene_sprite_tiles, 0, CRAFT_SIDE_WIDE, CRAFT_SIDE_HIGH, SHOWN_PALETTE,
                               across((float)scene_moving.craft.x + RIGHT + HALF_WIDE * size), scene_moving.craft.y,
                               size, 0.0f);
    side_view.layer = LAYER_1;
    craft.side_shows = true;
}

/*
 * @routine 7E:7FC4 SceneCraftTakeSize
 * WHAT IT DOES: A frame task: makes the round window as large as the craft is drawn.
 */
void SceneCraftTakeSize(void)
{
    enum { ROUND_IT = 3, HALF_HIGH = CRAFT_SIDE_HIGH * 4 };

    scene_moving.craft.window = (s16)(HALF_HIGH * side_size() + ROUND_IT);
}

/*
 * @routine 7E:7FCB SceneCraftRoundWindow
 * WHAT IT DOES: A frame task: the beam that draws the craft on: a window that is round at the craft and goes on from
 * there to the right edge of the picture. In it the picture is added to the light behind everything.
 */
void SceneCraftRoundWindow(void)
{
    WindowEdge *edges = picture_window_edges(BEAM_WINDOW);
    float radius = scene_moving.craft.window, middle = across((float)scene_moving.craft.x + radius);
    int y = scene_moving.craft.y;

    for (int edge = LINES_FIRST; edge <= LINES_LAST + 1; edge++) {
        float away = (float)(edge - y);

        edges[edge] = (WindowEdge){ 0.0f, 0.0f };
        if (fabsf(away) < radius) {
            edges[edge] = (WindowEdge){
                middle - sqrtf(radius * radius - away * away), (float)(picture_last_column() + 1)
            };
        }
    }
    picture.window_use[LAYER_1] = NSHVC_WIN1;
    picture.window_use[LAYER_SPRITES] = NSHVC_WIN1;
    craft.beam_first = (s16)(y - scene_moving.craft.window);
    craft.beam_end = (s16)(y + scene_moving.craft.window);
}

/*
 * @routine 7E:835B SceneCraftDrawParts
 * WHAT IT DOES: A frame task: draws the craft as it banks to and fro, one picture after the other, over and over.
 */
void SceneCraftDrawParts(void)
{
    if (--craft.motion_frames == 0) {
        craft.motion = (u8)((craft.motion + 1) % craft_motion_steps);
        craft.motion_frames = craft_motion[CRAFT_MOTION_STEP * craft.motion];
    }
    SceneDrawParts(scene_part_list(craft_turns, craft_turns_starts, craft_motion[CRAFT_MOTION_STEP * craft.motion + 1]),
                   (int)lrintf(across(scene_moving.craft.x)), scene_moving.craft.y);
}

/* ---- colours ---- */

/*
 * @routine 7E:82F5 SceneCraftStartFade
 * WHAT IT DOES: Called by the script: the rock's glowing colours come up out of white, and slowly.
 */
void SceneCraftStartFade(void)
{
    scene_colour_fades[0] = (ColourFade){
        .kind = FADE_LIGHT, .first = 0x20, .count = 0x20, .step = 1, .frames = 1, .level = 0xFF, .end = 0
    };
    SceneRunSoundSystem();
}

/*
 * @routine 7E:831F SceneCraftStartTwoFades
 * WHAT IT DOES: Called by the script: the cabin and what is on it go to white.
 */
void SceneCraftStartTwoFades(void)
{
    scene_colour_fades[0] = (ColourFade){
        .kind = FADE_LIGHT, .first = 0x80, .count = 0x40, .step = 8, .frames = 1, .level = 0, .end = 0xFF
    };
    scene_colour_fades[1] = (ColourFade){
        .kind = FADE_LIGHT, .first = 0x50, .count = 0x30, .step = 8, .frames = 1, .level = 0, .end = 0xFF
    };
    SceneRunSoundSystem();
}
