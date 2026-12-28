/* tilted_ground.c: the first world from the air, tilted and turned, for one of its scenes. */
#include <math.h>

#include "data/world_figures_tables.h"
#include "world/world_craft.h"
#include "world/world_map.h"
#include "world/world_scripts.h"

WorldTiltedGround world_tilted_ground;

/* A dot of the small picture that scripts reckon in is so many of the plane's, and this one was the world's first. */
enum { DOTS_ACROSS = 16, DOTS_DOWN = 8, FIRST_COLUMN = 16, FIRST_ROW = 48 };

/* How far on in the small picture a column and a line of the screen are. */
typedef struct TiltedStep { float across_x, across_y, down_x, down_y; } TiltedStep;

/* `further`: how much further away it is there than at the middle of the screen. */
static TiltedStep step_at(const WorldTiltedGround *ground, float further)
{
    const float reach = 255.0f / 256, nearest = 1;
    float turn = (float)(ground->angle % FINE_TURN) * (2.0f * (float)M_PI / FINE_TURN);
    float size = (float)(u8)ground->size;
    float along = reach * size * cosf(turn), aside = reach * size * sinf(turn);
    float near = fmaxf(ground->near + further, nearest), far = fmaxf(ground->far + further, nearest);

    return (TiltedStep){
        .across_x = along / near, .across_y = -aside / far, .down_x = aside / near, .down_y = along / far
    };
}

/*
 * @routine C6:E9F5 WorldTiltedGroundDraw
 * @routine C6:EB3B WorldTiltedGroundQuarter1
 * @routine C6:EB96 WorldTiltedGroundQuarter2
 * @routine C6:EC09 WorldTiltedGroundQuarter4
 * @routine C6:EC7C WorldTiltedGroundQuarter3
 * @routine C6:ED04 WorldTiltedGroundScroll
 * @routine C6:EDE1 WorldTiltedGroundLine
 *
 * WHAT IT DOES: Lays the ground as it is to be seen now.
 *
 * HOW: The further down a line is, the further away is what it shows, by the tilt: by that its size is divided. All
 * lines there can be are worked out, for a window that changes its shape before the script draws again.
 */
void WorldTiltedGroundDraw(WorldObject *object, s32 given)
{
    enum { MIDDLE_COLUMN = SCREEN_WIDTH / 2, LINES_TO_FOOT = 224, HALF_TO_MIDDLE = 56 };
    const WorldTiltedGround *ground = &world_tilted_ground;
    float tilt = world_ground_tilts[ground->tilt % GROUND_TILTS] / 256.0f;
    TiltedStep middle = step_at(ground, 0);
    float x = ground->x + middle.across_x * ground->ahead_x + middle.down_x * ground->ahead_y;
    float y = ground->y + middle.across_y * ground->ahead_x + middle.down_y * ground->ahead_y;
    GroundEdge *edges;

    (void)object;
    (void)given;
    if (!ground->on) {
        return;
    }
    edges = picture_ground(&world_plane_tiles, &world_plane_map, LINES_FIRST, LINES_LAST + 1);
    picture.ground.layer = LAYER_1;
    picture.ground.outside = GROUND_ENDS;
    for (int row = LINES_FIRST; row <= LINES_LAST + 1; row++) {
        TiltedStep step = step_at(ground, tilt * ((float)row / 2 - HALF_TO_MIDDLE));
        float down = (float)(row + 1 - LINES_TO_FOOT);
        float left_x = x - step.across_x * MIDDLE_COLUMN + step.down_x * down;
        float left_y = y - step.across_y * MIDDLE_COLUMN + step.down_y * down;

        edges[row] = (GroundEdge){
            .x = (left_x - FIRST_COLUMN) * DOTS_ACROSS, .y = (left_y - FIRST_ROW) * DOTS_DOWN,
            .across_x = step.across_x * DOTS_ACROSS, .across_y = step.across_y * DOTS_DOWN
        };
    }
}

/*
 * @routine C6:E90F WorldTiltedGroundStart
 *
 * WHAT IT DOES: The ground takes the place of the world's layers, seen from where the scene begins. The script has
 * asked for the ground's mode before, which leaves the picture layer 1 and the sprites alone.
 */
void WorldTiltedGroundStart(WorldObject *object, s32 given)
{
    world_tilted_ground = (WorldTiltedGround){
        .on = true, .size = 0x80, .near = 0xA0, .far = 0x60, .x = 0x40, .y = 0x70, .ahead_y = 0x70
    };
    WorldTiltedGroundDraw(object, given);
}

/*
 * @routine C6:EE23 WorldAddToOwnWord
 *
 * WHAT IT DOES: Turns the ground; it is seen when it is drawn next.
 */
void WorldTiltedGroundTurn(WorldObject *object, s32 given)
{
    (void)object;
    world_tilted_ground.angle = (s16)(world_tilted_ground.angle + given);
}
