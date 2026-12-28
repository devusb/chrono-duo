/* scene_ground.c: planes that are turned, seen larger or smaller, or seen in depth, from the scenes' angles and
   distances in full precision. */
#include <math.h>

#include "scene/scene_state.h"

/* What a whole sine is in the game's own table, as a part of 1. */
#define WHOLE_SINE (255.0 / 256.0)

float SceneSineFine(float angle)
{
    return (float)-(sin((double)angle * (2.0 * 3.14159265358979323846 / TURN)) * WHOLE_SINE);
}

float SceneCosineFine(float angle)
{
    return SceneSineFine(angle + QUARTER_TURN);
}

/* The edge above a row, for a matrix: `along` from a column to the next on the plane across, `aside` the same down it,
   turned. The game counts the picture's lines from 1. */
static GroundEdge edge_of(const SceneEye *eye, int row, float along, float aside)
{
    float across = eye->scroll_x - eye->centre_x, down = (float)(row + 1) + eye->scroll_y - eye->centre_y;

    return (GroundEdge){
        .x = eye->centre_x + along * across + aside * down, .y = eye->centre_y - aside * across + along * down,
        .across_x = along, .across_y = -aside
    };
}

/*
 * @routine 7E:56B4 ScenePictureMatrix
 * @routine 7E:56D1 ScenePictureScale
 * WHAT IT DOES: Shows a plane that is turned and seen larger or smaller.
 */
void SceneGroundTurned(TileSet *tiles, TileMap *map, const SceneEye *eye, float angle, float size)
{
    int first = picture_first_line(), end = picture_last_line() + 1;
    GroundEdge *edge = picture_ground(tiles, map, first, end);
    float along = SceneCosineFine(angle) * size / 256.0f, aside = SceneSineFine(angle) * size / 256.0f;

    for (int row = first; row <= end; row++) {
        edge[row] = edge_of(eye, row, along, aside);
    }
}

GroundEdge SceneGroundEdge(const SceneEye *eye, int row, float angle, float size)
{
    return edge_of(eye, row, SceneCosineFine(angle) * size, SceneSineFine(angle) * size);
}

GroundEdge SceneGroundEdgeStraight(const SceneEye *eye, int row, float size)
{
    return edge_of(eye, row, size, 0.0f);
}

/*
 * @routine 7E:357B SceneGroundBuild
 * @routine 7E:3608 SceneGroundLine
 * @routine 7E:3636 SceneGroundLineEnd
 * @routine 7E:366C SceneGroundLineDouble
 * WHAT IT DOES: Shows a plane as ground that is seen in depth, for the way the view faces and how far it sees.
 * HOW: Cosine and sine times the length, by the nearness of the row's edge, which grows from row to row. The original
 * had whole 256ths for each line, did a line in two where time was short, and stopped at the screen's foot.
 */
void SceneGroundRows(GroundEdge *edges, const SceneEye *eye, const SceneGround *ground)
{
    float along = SceneCosineFine(ground->angle) * ground->length;
    float aside = SceneSineFine(ground->angle) * ground->length;

    for (int row = ground->first; row <= ground->end; row++) {
        float nearness = ground->nearness + ground->step * (float)(row - ground->first);

        nearness = nearness > SCENE_NEARNESS_LEAST ? nearness : SCENE_NEARNESS_LEAST;
        edges[row] = edge_of(eye, row, along / nearness, aside / nearness);
    }
}

void SceneGroundDeep(TileSet *tiles, TileMap *map, const SceneEye *eye, const SceneGround *ground)
{
    SceneGroundRows(picture_ground(tiles, map, ground->first, ground->end), eye, ground);
}
