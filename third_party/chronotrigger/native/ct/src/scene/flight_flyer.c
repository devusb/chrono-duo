/*
 * flight_flyer.c: what moves in the ending flight: the flyer, near and far and from every side, the four pictures that
 * are drawn whole (balloons, and who flies with them), and the fireworks.
 *
 * Their courses were made for the console's screen, over whose edges they come and go. In a larger window the same
 * courses go from edge to edge of it.
 */
#include <math.h>

#include "data/scene_flight_tables.h"
#include "scene/scene_own.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"
#include "system/state.h"
#include "system/window_shapes.h"

enum { FIREWORKS = 2 };

static Figure flyer;
STATE_LINK(flyer.tiles);

typedef struct Firework {
    u8 x, y;
    u8 frames_left;
    u16 at, end;                        /* in firework_steps: the next one, and where its motion ends */
    u16 shows;                          /* of firework_parts */
} Firework;
static Firework fireworks[FIREWORKS];

/* ---- the flyer that is scaled ---- */

/* Its picture for the way it is turned: the nearest of those round the circle. */
static void turn_to(int angle)
{
    enum { ANGLE = TURN / FLYER_TURNS };

    flight.turn = (u8)((unsigned)angle / ANGLE % FLYER_TURNS);
}

/*
 * @routine 7E:891B SceneFlyerPickPicture
 * @routine 7E:8921 SceneFlyerSetPicture
 * WHAT IT DOES: A frame task: picks the picture of the flyer that fits the way the view is turned.
 */
void SceneFlyerPickPicture(void)
{
    enum { HALF_A_STEP = TURN / FLYER_TURNS / 2 };

    turn_to(scene_view.angle + HALF_A_STEP);
}

/*
 * @routine 7E:992A SceneFlyerCircle
 * WHAT IT DOES: A frame task: lets the flyer go round in a flat oval, and picks the picture that fits its course.
 * HOW: The oval is half as high as it is wide. The picture's angle runs the other way and starts three quarters on.
 */
void SceneFlyerCircle(void)
{
    enum { MIDDLE_X = 0x80, MIDDLE_Y = 0x70, QUARTERS_ON = 0x301 };
    FlyerWords *words = &scene_moving.flyer;
    float x = MIDDLE_X + (float)words->radius * SceneSineFine(words->angle) / 16.0f;
    float y = MIDDLE_Y + (float)words->radius * SceneCosineFine(words->angle) / 32.0f;

    words->x = (s16)floorf(x);
    words->y = (s16)floorf(y);
    flight.x_part = x - (float)words->x;
    flight.y_part = y - (float)words->y;
    turn_to(-words->angle - QUARTERS_ON);
}

/*
 * @routine 7E:8850 SceneFlyerDraw
 * @routine 7E:8930 SceneFlyerScale
 * @routine 7E:89C0 SceneFlyerUploadScaled
 * WHAT IT DOES: A task: draws the flyer with its middle at its place, larger the nearer it is.
 * HOW: The pictures of one half of the circle are those of the other seen in a mirror. Seen from above it is one
 * picture, twice as high.
 */
void SceneFlyerDraw(void)
{
    enum {
        DISTANCES = 0x1FF, AS_IT_IS = 0x80, SHOWN_PALETTE = 0, A_ROW = 4, ROW_TILES = 2 * 16, HALF = FLYER_TURNS / 2
    };
    int distance = scene_moving.flyer.distance & DISTANCES;
    float size = (float)AS_IT_IS / (float)(distance > 0 ? distance : 1);
    float x = FlightAcross((float)scene_moving.flyer.x + flight.x_part);
    float y = FlightDown((float)scene_moving.flyer.y + flight.y_part);

    if (flight.large) {
        enum { LOWER = 16 };

        flyer = picture_figure(&scene_sprite_tiles, FLIGHT_FLYER_TILE, FLYER_LARGE_SIDE, FLYER_LARGE_SIDE,
                               SHOWN_PALETTE, x, y + LOWER * size, size, 0.0f);
    } else {
        bool mirrored = flight.turn > HALF;
        unsigned picture = mirrored ? FLYER_TURNS - flight.turn : flight.turn;
        unsigned tile = FLIGHT_FLYER_TILE + FLYER_TURNS_FIRST + picture / A_ROW * ROW_TILES
            + picture % A_ROW * FLYER_WIDE;

        flyer = picture_figure(&scene_sprite_tiles, tile, FLYER_WIDE, FLYER_HIGH, SHOWN_PALETTE, x, y, size, 0.0f);
        if (mirrored) {
            figure_flip(&flyer, true, false);
        }
    }
    flyer.layer = LAYER_1;
    picture.figures = &flyer;
    flight.flyer_shows = true;
}

/* ---- the ready pictures ---- */

/*
 * @routine 7E:99B5 SceneFlyerSway
 * WHAT IT DOES: A frame task: lets what flies sway a little, across and up and down.
 * HOW: Up and down goes at half the speed of across, so that it draws an eight. The script sets the strength.
 */
void SceneFlyerSway(void)
{
    enum { ACROSS = 4, DOWN = 2 };

    flight.sway_x = flight.sway * SceneSineFine((float)(ACROSS * scene_frame % TURN));
    flight.sway_y = flight.sway * SceneCosineFine((float)(DOWN * scene_frame % TURN));
}

/* A place that goes round after 256 dots, from its number, which counts the other way. */
static float place_of(float number)
{
    enum { ROUND = 256 };
    float place = fmodf(-number, ROUND);

    return place < 0.0f ? place + ROUND : place;
}

/* A sprite of a list, at a place between the dots. */
static void draw_part(const ScenePart *part, unsigned tile, float x, float y)
{
    enum { PARTS = 256 };
    float whole_x = floorf(x), whole_y = floorf(y);

    SceneSpriteAdd((Sprite){
        .x = (s16)(whole_x + part->x), .y = (s16)(whole_y + part->y), .tile = (u16)tile,
        .x_part = (u8)((x - whole_x) * PARTS), .y_part = (u8)((y - whole_y) * PARTS),
        .palette = part->palette, .priority = part->priority, .hflip = part->hflip, .vflip = part->vflip,
        .large = part->large
    });
}

/*
 * @routine 7E:9C58 SceneFlyerDrawPicture
 * @routine 7E:9CE2 SceneFlyerUploadPicture
 * @routine 7E:A03D SceneDrawLargeSprites
 * @routine 7E:A092 SceneDrawSpritesEnd
 * WHAT IT DOES: A frame task: draws one of the four ready pictures, with the box that keeps it from being added to the
 * ground, and lets a small part of the first one move.
 * HOW: The place is the object's and the sway, both turned round. Every fourth frame the last two sprites of the
 * balloons' list get the next of three pairs of tiles.
 */
void SceneFlyerDrawPicture(void)
{
    enum { FRAMES = 4, STEPS = 3, STEP_TILES = 4, MOVING_PARTS = 2, APART = 256, BALLOONS = 0 };
    unsigned number = flight.ready % READY_PICTURES;
    ReadySize size = ready_sizes[number];
    ScenePartList list = scene_part_list(ready_parts, ready_parts_starts, number);
    float half_wide = size.wide / 2.0f, half_high = size.high / 2.0f;
    float x = FlightAcross(place_of(scene_moving.flyer.x + flight.sway_x) + half_wide) - half_wide;
    float y = FlightDown(place_of(scene_moving.flyer.y + flight.sway_y) + half_high) - half_high;

    if (++flight.ready_frames == FRAMES) {
        flight.ready_frames = 0;
        flight.ready_step = (u8)((flight.ready_step + 1) % STEPS);
    }
    for (u32 i = 0; i < list.count; i++) {
        unsigned tile = list.parts[i].tile - READY_FIRST_TILE + FLIGHT_READY_TILE + APART * number;

        if (number == BALLOONS && i + MOVING_PARTS >= list.count) {
            tile += (unsigned)STEP_TILES * flight.ready_step;
        }
        draw_part(&list.parts[i], tile, x, y);
    }
    flight.box = (FlightBox){ x, y, size.wide, size.high };
    flight.box_shows = (flight.lines & FLIGHT_BOX) != 0;
}

/* ---- the fireworks ---- */

/*
 * @routine 7E:9BD8 SceneCompanionNextMotion
 * WHAT IT DOES: Picks a firework's next motion: one of four by chance, or the last one when the script has asked for
 * the end.
 */
static void next_motion(Firework *firework)
{
    unsigned motion = flight.fireworks_end ? FIREWORK_LAST : SystemRandom() % FIREWORK_CHOICE;

    firework->at = firework_motions[motion];
    firework->end = firework_motions[motion + 1];
    firework->frames_left = 1;
}

/*
 * @routine 7E:9BB8 SceneCompanionStart
 * WHAT IT DOES: Gives the two fireworks their first motions and their places on the screen.
 */
void FlightFireworksStart(void)
{
    fireworks[0] = (Firework){ .x = 0x80, .y = 0x70 };
    fireworks[1] = (Firework){ .x = 0xA0, .y = 0x60 };
    for (unsigned i = 0; i < FIREWORKS; i++) {
        next_motion(&fireworks[i]);
    }
}

/*
 * @routine 7E:9BF9 SceneCompanionDraw
 * WHAT IT DOES: A frame task: takes the two fireworks on and draws them.
 * HOW: When a picture's time is up the next one of the motion comes, and at its end another motion.
 */
void SceneCompanionDraw(void)
{
    for (unsigned i = 0; i < FIREWORKS; i++) {
        Firework *firework = &fireworks[i];

        if (--firework->frames_left == 0) {
            if (firework->at == firework->end) {
                next_motion(firework);
            }
            firework->frames_left = firework_steps[firework->at][0];
            firework->shows = firework_steps[firework->at][1];
            firework->at++;
        }
        SceneDrawParts(scene_part_list(firework_parts, firework_parts_starts, firework->shows),
                       firework->x, firework->y);
    }
}

/* ---- among the stars ---- */

/*
 * @routine 7E:997D SceneFlightStarCourse
 * WHAT IT DOES: A frame task: turns the direction the flight takes among the stars into the stars' speeds.
 */
void SceneFlightStarCourse(void)
{
    scene_moving.stars.down = (s16)(SceneSine(scene_moving.stars.angle) >> 6);
    scene_moving.stars.depth = (s16)(SceneCosine(scene_moving.stars.angle) >> 6);
}

/*
 * @routine 7E:999C SceneFlightMoveStars
 * WHAT IT DOES: A frame task: moves the stars and draws them behind the names that are there already.
 */
void SceneFlightMoveStars(void)
{
    SceneStarsMove();
}
