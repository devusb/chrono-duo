/*
 * scene_stars.c: stars that fly past, each a sprite whose picture goes by how far away it is.
 *
 * A star has a place in space: across and down from the middle, and a depth. The original had 128 of them for its
 * screen; a window that is wider has as many more, spread as thinly. The farthest are drawn at half their place, which
 * leaves them in the middle half of the room: a wide window has a room twice as large, so that they fill it too.
 */
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "system/window_shapes.h"

enum {
    STARS = 1024, STARS_MOST = 8192,    /* the first ones have their places from the chance that the game goes by */
    HALF_SCREEN = 128,                  /* the room they fly in, from the middle to each side */
    DEPTHS = 0x80,
    STAR_TILE = 0x60, STAR_PALETTE = 1, STAR_SIDE = 8,
    NEAR_TILES = 8                      /* the nearest half of the pictures: before the rest of the scene */
};

typedef struct Star {
    s16 across, down;                   /* in 256ths of the room's half */
    u8 depth;                           /* 0 the nearest, up to 127 */
} Star;
static Star stars[STARS_MOST];
static bool all_behind;

/* For the stars beyond the first: chance of their own. */
static u16 more_chance(void)
{
    static u32 chance;

    chance = chance * 1103515245u + 12345u;
    return (u16)(chance >> 16);
}

static Star star_somewhere(unsigned number)
{
    Star star;

    if (number >= STARS) {
        star.across = (s16)more_chance();
        star.down = (s16)more_chance();
        star.depth = more_chance() & (DEPTHS - 1);
        return star;
    }
    star.across = (s16)SystemRandomWord();
    star.down = (s16)SystemRandomWord();
    star.depth = SystemRandom() & (DEPTHS - 1);
    return star;
}

/*
 * @routine 7E:5777 SceneStarsScatter
 * WHAT IT DOES: Gives all stars a place in space by chance.
 */
void SceneStarsScatter(void)
{
    all_behind = false;
    for (unsigned i = 0; i < STARS_MOST; i++) {
        stars[i] = star_somewhere(i);
    }
}

void SceneStarsBehind(void)
{
    all_behind = true;
}

/* How far a place is from the middle of the screen, in dots, for a star at a depth, in a room with that half. */
static int seen_at(s16 place, int half, int distance)
{
    int size = scene_size(place) * half / HALF_SCREEN / distance >> 1;

    return place < 0 ? -size : size;
}

static int larger(void)
{
    return view.margin > 0 ? 2 : 1;
}

static int half_wide(void)
{
    return (HALF_SCREEN + view.margin) * larger();
}

static int half_high(void)
{
    int half = SCREEN_LINES / 2 + view.margin_rows;

    return (half > HALF_SCREEN ? half : HALF_SCREEN) * larger();
}

/* As many as there are for this window. */
void SceneStarsDraw(void)
{
    int count = half_wide() * larger();

    count = count < STARS_MOST ? count : STARS_MOST;

    for (int i = 0; i < count; i++) {
        const Star *star = &stars[i];
        int distance = star->depth + DEPTHS;
        unsigned number = distance >> 3 & 15;
        int x = HALF_SCREEN + seen_at(star->across, half_wide(), distance);
        int y = SCREEN_LINES / 2 + seen_at(star->down, half_high(), distance);

        if (view.margin > 0 && (x <= -view.margin - STAR_SIDE || x >= SCREEN_WIDTH + view.margin
                                || y <= picture_first_line() - STAR_SIDE || y > picture_last_line())) {
            continue;
        }
        SceneSpriteAdd((Sprite){
            .x = (s16)x, .y = (s16)y,
            .tile = (u16)(STAR_TILE + number), .palette = STAR_PALETTE,
            .priority = !all_behind && number < NEAR_TILES ? 3 : 0
        });
    }
}

/*
 * @routine 7E:579B SceneStarsMove
 * WHAT IT DOES: A frame task: flies all stars on and draws them.
 * HOW: The moving object holds how fast they move in depth, across and down. One that comes too near or gets too far
 * away has a new place by chance. Across and down are divided by the distance; the nearer the star, the brighter its
 * picture.
 */
void SceneStarsMove(void)
{
    const StarWords *speed = &scene_moving.stars;

    for (unsigned i = 0; i < STARS_MOST; i++) {
        Star *star = &stars[i];
        int depth = star->depth + (s8)speed->depth;

        if (depth < 0 || depth >= DEPTHS - 1) {
            *star = star_somewhere(i);
        } else {
            star->depth = (u8)depth;
        }
        star->across = (s16)(star->across + (s8)speed->across * 256 * HALF_SCREEN / half_wide());
        star->down = (s16)(star->down + (s8)speed->down * 256 * HALF_SCREEN / half_high());
    }
    SceneStarsDraw();
}
