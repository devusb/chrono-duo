/*
 * turning_picture.c: a burning thing that turns and falls through the stars, toward the edge of a planet.
 *
 * The planet's edge was drawn for the screen's lower left corner. It is a circle, and data/scene_turning_tables.h has
 * more of it for what a wide or a tall window shows beside and below the corner.
 */
#include <string.h>

#include "data/scene_turning_tables.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"

enum { EDGE_LINE = 0x70, LARGE = 16 };

/*
 * @routine 7E:53BB SceneTurningPictureSetUp
 * @routine 7E:54EA SceneSendByTileList
 * WHAT IT DOES: Sets up the scene: pictures, map, colours, object scripts, stars and the screen's layers.
 */
void SceneTurningPictureSetUp(void)
{
    enum { FIRST_SPRITE_COLOUR = 128 };

    tiles_write(&scene_plane_tiles, 0, turning_tiles, turning_tile_count);
    SceneMapPut(&scene_plane_map, 0, 0, TURNING_COLUMNS, TURNING_ROWS, turning_map);
    tiles_write(&scene_sprite_tiles, 0, turning_sprite_tiles, turning_sprite_tile_count);
    memcpy(shown_colours, turning_colours, TURNING_COLOURS * sizeof *turning_colours);
    memcpy(&shown_colours[FIRST_SPRITE_COLOUR], turning_sprite_colours,
           TURNING_SPRITE_COLOURS * sizeof *turning_sprite_colours);
    shown_colours[0] = 0;

    SceneScriptStart(VIEW_OBJECT, SCRIPT_TURNING);
    SceneScriptStart(MOVING_OBJECT, SCRIPT_TURNING_STARS);
    picture.main = SHOW_SPRITES;
    SceneScriptRun(VIEW_OBJECT);
    SceneStarsScatter();

    ScenePlaneShows(GROUND_ENDS);
    picture.math_with_sub = true;
    picture.wide = true;
    picture.tall = true;
    scene_fade_frames = scene_fade_left = 6;
}

/*
 * @routine 7E:55F9 SceneStarsQuicken
 * WHAT IT DOES: A frame task: the way the stars fly turns faster.
 */
void SceneStarsQuicken(void)
{
    scene_moving.stars.angle = (s16)(scene_moving.stars.angle + 2);
}

/*
 * @routine 7E:5640 ScenePictureNextScript
 * WHAT IT DOES: Called by the stars' script: starts the picture's next script, and puts all stars behind it.
 */
void ScenePictureNextScript(void)
{
    SceneStarsBehind();
    SceneScriptStart(VIEW_OBJECT, SCRIPT_TURNING_NEXT);
}

/*
 * @routine 7E:564D ScenePictureLastScript
 * WHAT IT DOES: Called by the stars' script: the picture goes away from us.
 */
void ScenePictureLastScript(void)
{
    SceneScriptStart(VIEW_OBJECT, SCRIPT_TURNING_LAST);
}

/*
 * @routine 7E:5654 ScenePictureShow
 * WHAT IT DOES: A blank task: shows the picture as it is turned now.
 */
void ScenePictureShow(void)
{
    const SceneEye eye = { scene_view.centre_x, scene_view.centre_y, scene_view.scroll_x, scene_view.scroll_y };

    SceneGroundTurned(&scene_plane_tiles, &scene_plane_map, &eye, scene_view.angle, (u16)scene_view.size);
}

/*
 * @routine 7E:56A9 ScenePictureTurn
 * WHAT IT DOES: A frame task: turns the picture on.
 */
void ScenePictureTurn(void)
{
    enum { STEP = 22 };

    scene_view.angle = (s16)(scene_view.angle + STEP);
}

static bool seen(const ScenePart *part)
{
    int y = part->y + EDGE_LINE;

    return part->x + LARGE > picture_first_column() && part->x <= picture_last_column()
        && y + LARGE > picture_first_line() && y <= picture_last_line();
}

/*
 * @routine 7E:56EB ScenePictureSprites
 * WHAT IT DOES: A frame task: draws the planet's edge, before the stars.
 * HOW: The stars have been drawn already in this frame, so that the list is begun again.
 */
void ScenePictureSprites(void)
{
    SceneSpritesClear();
    SceneDrawParts((ScenePartList){ turning_edge, TURNING_EDGE_PARTS }, 0, EDGE_LINE);
    for (unsigned i = 0; i < turning_edge_beyond_count; i++) {
        const ScenePart *part = &turning_edge_beyond[i];

        if ((view.margin > 0 || view.margin_rows > 0) && seen(part)) {
            SceneSpriteAdd((Sprite){
                .x = part->x, .y = (s16)(part->y + EDGE_LINE), .tile = part->tile, .large = true
            });
        }
    }
    SceneStarsDraw();
}

/*
 * @routine 7E:5855 SceneStarsSteer
 * WHAT IT DOES: A frame task: turns the way the stars fly into their speeds inward and across.
 */
void SceneStarsSteer(void)
{
    scene_moving.stars.across = (s16)(SceneSine(scene_moving.stars.angle) >> 5);
    scene_moving.stars.depth = (s16)(SceneCosine(scene_moving.stars.angle) >> 5);
}
