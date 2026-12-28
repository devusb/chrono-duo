/* era_map.c: the map of the whole era, seen from high above. */
#include <string.h>

#include "world/world_craft.h"
#include "world/world_map.h"
#include "world/world_scripts.h"

enum { ERA_NAME_TILES = 32, ERA_NAME_COLUMNS = 16 };
TileSet world_era_sprite_tiles = TILES(16, 512);

/* The colours of the sea, which are left out: the backdrop shows there. One world has others. */
static bool is_sea(u8 colour)
{
    enum { WORLD_WITH_OTHERS = 0x1F3 };

    if (world_is(WORLD_WITH_OTHERS)) {
        return colour >= 0x40 && colour < 0x4F;
    }
    return colour == 0x0F || colour == 0x2F || (colour >= 0x24 && colour < 0x2C);
}

/*
 * @routine C2:658E WorldFilterEraColour
 *
 * WHAT IT DOES: The whole world as one plane, without the sea.
 */
static void draw_era(void)
{
    enum { WORLD_WITH_ONE_LAYER = 0x1F5 };

    WorldDrawPlane(world_is(WORLD_WITH_ONE_LAYER) ? PLANE_LAYER_2_ALONE : PLANE_LAYER_1_OVER_2);
    if (world_is(WORLD_WITH_ONE_LAYER)) {
        return;
    }
    for (u32 n = 0; n < world_plane_tiles.count; n++) {
        Tile *tile = tile_at(&world_plane_tiles, n);

        for (unsigned y = 0; y < 8; y++) {
            for (unsigned x = 0; x < 8; x++) {
                if (is_sea(tile->dots[y][x])) {
                    tile->dots[y][x] = 0;
                }
            }
        }
    }
    tiles_changed(&world_plane_tiles, 0, world_plane_tiles.count);
}

/*
 * @routine C2:6965 WorldDrawEraName
 *
 * WHAT IT DOES: Writes the era's name. Two of them the party does not know until the story has come far enough.
 */
void WorldDrawEraName(void)
{
    enum { NAME_OF_FUTURE = 0x6C, NAME_BY_FLAG = 0x6B, NAME_UNKNOWN = 0x6F };
    enum { STORY_KNOWS_FUTURE = 0x36, FLAGS = 6, KNOWN = 1 };
    u8 name = era_map_names[world_map.number];
    TextWriter *writer = &world_name_writer;

    if ((name == NAME_OF_FUTURE && game.story[STORY_PROGRESS] < STORY_KNOWS_FUTURE)
        || (name == NAME_BY_FLAG && (world_event_flags()[FLAGS] & KNOWN) == 0)) {
        name = NAME_UNKNOWN;
    }
    writer->canvas = (TextCanvas){
        .tiles = &world_era_sprite_tiles, .first = ERA_NAME_TILES, .row_apart = ERA_NAME_COLUMNS,
        .columns = ERA_NAME_COLUMNS
    };
    writer->margin = TEXT_MARGIN_NONE;
    writer->letters_a_step = ERA_NAME_COLUMNS;
    TextCanvasClear(&writer->canvas);
    TextStart(writer, &world_place_names, name);
    do {
        TextStep(writer);
    } while (writer->stop == TEXT_STEP_DONE);
}

/*
 * @routine C2:68F4 WorldSetEraBackdrop
 *
 * WHAT IT DOES: The backdrop: blue that grows brighter from the picture's first line to its last. In a high picture the
 * first shade and the last one go on above and below.
 */
void WorldShowEraBackdrop(void)
{
    enum { LINES_A_SHADE = 7, SHADES = 32 };
    s32 *lines = picture_lines_tall(NSHVC_LINE_FIXED);

    for (int line = LINES_FIRST; line <= LINES_LAST; line++) {
        int shade = line < 0 ? 0 : line / LINES_A_SHADE;

        lines[line] = (shade < SHADES ? shade : SHADES - 1) << 10;
    }
}

void WorldSetEraBackdrop(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    WorldShowEraBackdrop();
}

/* The plane has its map already (WorldDrawPlane). */
void WorldSendEraTileMap(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
}

static void load_era_map(void)
{
    enum { MODE = 3, SMALL = 16, LARGE = 32, MARKS = 2, MARK_TILES = 2, SPRITE_COLOURS = 128, LINE_COLOURS = 16 };

    picture_reset();
    picture.off = false;
    picture.brightness = 0;
    picture.wide = true;
    picture.tall = true;
    picture.mode = MODE;
    picture.sprite_tiles = &world_era_sprite_tiles;
    picture.sprite_small = SMALL;
    picture.sprite_large = LARGE;
    picture.main = SHOW_1 | SHOW_SPRITES;
    picture.math_layers = SHOW_BACKDROP;
    world_shown = SHOWS_ERA_MAP;

    memcpy(picture.colours, world_map.colours, sizeof picture.colours);
    picture.colours[0] = 0;
    memcpy(picture.colours + SPRITE_COLOURS, era_map_colours, LINE_COLOURS * sizeof *era_map_colours);

    draw_era();
    WorldShowEraBackdrop();
    tiles_clear(&world_era_sprite_tiles, 0, ERA_NAME_TILES);
    for (unsigned mark = 0; mark < MARKS; mark++) {
        tiles_write(&world_era_sprite_tiles, MARK_TILES * mark, &era_map_sprite_tiles[mark], 1);
    }
    WorldDrawEraName();
}

/*
 * @routine C2:631F WorldShowEraMap
 *
 * WHAT IT DOES: Shows the map of the era until it is closed.
 */
Flow WorldShowEraMap(void)
{
    enum { BEGIN, IS_THERE, GOES };
    enum { FRAMES = 17 };
    struct { u16 left; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case BEGIN:
        load_era_map();
        WorldStartObject(OBJECT_ERA_TURN);
        WorldStartEngineScript(SCRIPT_ERA_IN);
        step->at = IS_THERE;
        return flow_wait();
    case IS_THERE:
        if (world_map.main_state == WORLD_OPENS_ERA_MAP) {
            return flow_wait();
        }
        k->left = FRAMES;
        step->at = GOES;
        /* fall through */
    case GOES:
        if (flow_wait_frames(&k->left) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        picture_ground_off();
        picture_lines_off(NSHVC_LINE_FIXED);
    }
    return flow_done();
}
