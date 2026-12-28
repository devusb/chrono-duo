/*
 * flight_lamps.c: the lamps of the villages that the ending flight passes over at night, as far as they are far away.
 *
 * On the land a lamp is one dot. The original's far ground left most dots out, but a lamp that it did not leave out had
 * a whole dot of the screen, so that lamps glimmered up to the horizon and in the dark before it. Land that is drawn
 * evenly makes them ever smaller and so fainter instead. Here a lamp that would be less than a dot is one, and the
 * farther away, the fewer of them there are: as many as the original had.
 */
#include <math.h>

#include "data/scene_flight_tables.h"
#include "scene/scene_own.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"
#include "system/state.h"

enum { LAND_DOTS = FLIGHT_DAY_CELLS * 8, LAMPS_MOST = 4096, SHOWN_MOST = 1023, NOT_A_LAMP = 0xFF };

typedef struct Lamp {
    u16 x, y;                           /* on the land */
    u8 kind;
    float rank;                         /* from 0 to 1: it is seen while so large a part of the lamps is, or a larger */
} Lamp;

static const u8 lamp_colours[] = { 16, 17, 18, 20, 21, 32, 48, 64, 80 };
static TileSet lamp_tiles = TILES(256, COUNT(lamp_colours));    /* a tile that is full of it for each colour */
static Lamp lamps[LAMPS_MOST];
static u32 lamp_count;
static bool lamps_are_found;

static Figure shown[SHOWN_MOST + 1];    /* and the flyer, over them */
STATE_LINKS(shown, tiles);

static u8 kind_of(u8 colour)
{
    for (unsigned kind = 0; kind < COUNT(lamp_colours); kind++) {
        if (lamp_colours[kind] == colour) {
            return (u8)kind;
        }
    }
    return NOT_A_LAMP;
}

static void find_in_tile(const Tile *tile, u32 column, u32 row)
{
    for (u32 y = 0; y < 8; y++) {
        for (u32 x = 0; x < 8; x++) {
            u8 kind = kind_of(tile->dots[y][x]);

            if (kind != NOT_A_LAMP && lamp_count < LAMPS_MOST) {
                Lamp *lamp = &lamps[lamp_count++];
                u32 mixed;

                lamp->x = (u16)(8 * column + x);
                lamp->y = (u16)(8 * row + y);
                lamp->kind = kind;
                mixed = (lamp->x * 0x9E3779B1u ^ lamp->y * 0x85EBCA77u) * 0xC2B2AE3Du;
                lamp->rank = (float)(mixed >> 16) / 65536.0f;
            }
        }
    }
}

static void find_lamps(void)
{
    for (unsigned kind = 0; kind < COUNT(lamp_colours); kind++) {
        for (unsigned dot = 0; dot < 64; dot++) {
            tile_at(&lamp_tiles, kind)->dots[dot / 8][dot % 8] = lamp_colours[kind];
        }
    }
    tiles_changed(&lamp_tiles, 0, lamp_tiles.count);
    for (u32 row = 0; row < FLIGHT_DAY_CELLS; row++) {
        for (u32 column = 0; column < FLIGHT_DAY_CELLS; column++) {
            find_in_tile(tile_at(&scene_plane_tiles, flight_day_map[row * FLIGHT_DAY_CELLS + column]), column, row);
        }
    }
    lamps_are_found = true;
}

/* The ground as numbers: a place on the screen, from the point the view turns about, times these over the nearness of
   its row is the way to the place on the land. */
typedef struct Sight { float along, aside, square, centre_x, centre_y, turning_row, nearness; int first, end; } Sight;

/* Where a place on the land is seen, if it is, and how many dots of the land are one of the screen there. */
static bool place_on_screen(const Sight *sight, float to_x, float to_y, float *x, float *y, float *dots)
{
    float across = (sight->along * to_x - sight->aside * to_y) / sight->square;
    float down = (sight->aside * to_x + sight->along * to_y) / sight->square;
    float row, near;

    if (down >= 1.0f) {
        return false;
    }
    row = (sight->turning_row + down * (sight->nearness - (float)sight->first)) / (1.0f - down);
    near = sight->nearness + row - (float)sight->first;
    if (near < SCENE_NEARNESS_LEAST || row < (float)sight->first || row >= (float)sight->end) {
        return false;
    }
    *x = across * near + SCREEN_WIDTH / 2.0f;
    *y = row;
    *dots = sight->square / (near * near) * (near + sight->turning_row - row) / near;
    return *x > (float)picture_first_column() && *x < (float)picture_last_column() + 1.0f;
}

/* The way from the view to the nearest of the places a lamp has on a land that comes round again. */
static float nearest_way(float lamp, float from)
{
    return remainderf(lamp + 0.5f - from, LAND_DOTS);
}

/*
 * WHAT IT DOES: Shows the far lamps of a ground that is seen in depth, under the flyer if there is one.
 */
void FlightLampsShow(const SceneEye *eye, const SceneGround *ground)
{
    Sight sight = {
        .along = SceneCosineFine(ground->angle) * ground->length,
        .aside = SceneSineFine(ground->angle) * ground->length,
        .square = ground->length * ground->length, .centre_x = eye->centre_x, .centre_y = eye->centre_y,
        .turning_row = eye->centre_y - eye->scroll_y - 1.0f, .nearness = ground->nearness, .first = ground->first,
        .end = ground->end
    };
    float middle, from_x, from_y;
    u32 count = 0;

    if (!lamps_are_found) {
        find_lamps();
    }
    if (sight.square == 0.0f) {
        return;
    }
    /* the lamps are looked for round the middle of the land that is seen: halfway to the horizon */
    middle = -(sight.turning_row - (float)sight.first) / sight.nearness / 2.0f;
    from_x = sight.centre_x + sight.aside * middle;
    from_y = sight.centre_y + sight.along * middle;
    for (u32 n = 0; n < lamp_count && count < SHOWN_MOST; n++) {
        const Lamp *lamp = &lamps[n];
        float to_x = from_x + nearest_way(lamp->x, from_x) - sight.centre_x;
        float to_y = from_y + nearest_way(lamp->y, from_y) - sight.centre_y;
        float x, y, dots;

        if (place_on_screen(&sight, to_x, to_y, &x, &y, &dots) && dots > 1.0f && lamp->rank * dots < 1.0f) {
            float left = x - 0.5f, top = y - 0.5f;

            shown[count++] = (Figure){
                .tiles = &lamp_tiles, .tile = lamp->kind, .wide = 1, .high = 1, .layer = LAYER_1,
                .corner = { { left, top }, { left + 1, top }, { left, top + 1 }, { left + 1, top + 1 } }
            };
        }
    }
    if (picture.figure_count > 0) {
        shown[count++] = picture.figures[0];
    }
    picture.figures = shown;
    picture.figure_count = count;
}
