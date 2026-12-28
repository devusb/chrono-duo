/*
 * walk_paths.c: walking round what is in the way: the search for a way over the field's squares, and the commands of
 * animation scripts that send a fighter along it, a hop of eight steps from square to square.
 */
#include <string.h>

#include "btlgfx/btlgfx_scripts.h"
#include "btlgfx/btlgfx_ways.h"
#include "data/btlgfx_figures_tables.h"

/* What a search leaves in a square of its map, which is taken_squares otherwise: */
enum {
    SQUARE_FREE = 0x00,
    SQUARE_ON_PATH = 0xE0,              /* and below it the number of the step that leads there */
    SQUARE_GOAL = 0xFF                  /* counts as one on the path */
};

typedef enum Way { WAY_UP, WAY_DOWN, WAY_LEFT, WAY_RIGHT, WAYS } Way;
static const s8 next_squares[WAYS] = { -16, 16, -1, 1 };

/* The way each fighter is on, or was on last. */
static u8 path_maps[FIGHTERS][FIELD_SQUARES];

/* ---- squares ---- */

enum { NO_SQUARE = -1 };

/* The square so far on from another in the map, or NO_SQUARE beside the field. */
static int square_beside(int square, int distance)
{
    enum { ROW = 16 };
    int across = ((distance + ROW / 2) & (ROW - 1)) - ROW / 2;
    int column = square % ROW + across, row = square / ROW + (distance - across) / ROW;

    return column >= 0 && column < ROW && row >= 0 && row < ROW ? row * ROW + column : NO_SQUARE;
}

static u8 look_at(const u8 map[FIELD_SQUARES], int square, int distance)
{
    int there = square_beside(square, distance);

    return there == NO_SQUARE ? SQUARE_WALL : map[there];
}

static bool is_on_path(u8 there)
{
    return (there & SQUARE_ON_PATH) == SQUARE_ON_PATH;
}

/* ---- the search ---- */

/* From every square that was reached with one step less to the free ones beside it. Says whether the goal is there. */
static bool spread(u8 map[FIELD_SQUARES], u8 steps[FIELD_SQUARES], u8 step)
{
    bool found = false;

    for (int square = 0; square < FIELD_SQUARES; square++) {
        if (steps[square] != step - 1) {
            continue;
        }
        for (Way way = WAY_UP; way < WAYS; way++) {
            int next = square_beside(square, next_squares[way]);

            if (next == NO_SQUARE) {
                continue;
            }
            if (map[next] == SQUARE_GOAL) {
                found = true;
            } else if (map[next] == SQUARE_FREE) {
                map[next] = step;
                steps[next] = step;
            }
        }
    }
    return found;
}

/*
 * @routine C1:4A71 BattleGfxFindPath
 * WHAT IT DOES: Finds the shortest way over free squares from one place on the field to another. Says whether there is
 *   one; then its squares are marked in the map.
 * HOW: Every free square beside those that are reached gets the number of steps to it, until the goal is touched or
 *   thirty steps are not enough. Then it goes back from the goal, each time to a square whose number is one less. If
 *   start and goal are one square, the one above it is the goal.
 */
static bool BattleGfxFindPath(Point from, Point to, u8 map[FIELD_SQUARES])
{
    enum { STEPS_MOST = 30, NOT_REACHED = 0xFF, ROW = 16 };
    u8 steps[FIELD_SQUARES];
    int start = (int)square_of(from), goal = (int)square_of(to);
    int square;
    u8 step = 1;

    if (goal == start) {
        goal = start >= ROW ? start - ROW : start + ROW;
    }
    memcpy(map, taken_squares, FIELD_SQUARES);
    memset(steps, NOT_REACHED, sizeof(steps));
    map[start] = SQUARE_WALL;           /* nobody comes back to it */
    steps[start] = 0;
    map[goal] = SQUARE_GOAL;
    while (!spread(map, steps, step)) {
        if (++step > STEPS_MOST) {
            return false;
        }
    }
    square = goal;
    while (step-- > 0) {
        for (Way way = WAY_UP; way < WAYS; way++) {
            int next = square_beside(square, next_squares[way]);

            if (next != NO_SQUARE && steps[next] == step) {
                square = next;
                break;
            }
        }
        map[square] = SQUARE_ON_PATH | step;
    }
    return true;
}

/*
 * @routine C1:49FF BattleGfxAimAttacker
 * WHAT IT DOES: Turns the attacker to the target and finds out whether he can walk up to it, which decides how the
 *   attack is shown: attack_reach is 1 if he can, 0 if he strikes from where he stands.
 * HOW: The characters who strike with what they hold look for a way in any case; the others only if the target is no
 *   more than 40 dots away.
 */
void BattleGfxAimAttacker(void)
{
    enum { CLOSE = 40 };
    u8 actor = action_show.actor, target = action_show.targets[0];
    u8 map[FIELD_SQUARES];
    Point from, to;

    action_show.attack_reach = 0;
    if (actor >= MEMBERS || target >= FIGHTERS) {
        return;
    }
    from = mover_place(figure_mover(actor));
    to = mover_place(figure_mover(target));
    figure_mover(actor)->facing = BattleGfxFacingOf(BattleGfxAngleBetween(from, to));
    if (strikes_from_near[member_figures[actor].character] != 0 || BattleGfxIsWithin(actor, target, CLOSE)) {
        action_show.attack_reach = BattleGfxFindPath(from, to, map) ? 1 : 0;
    }
}

/* ---- the walk ---- */

/* The way the path goes on: not back the way he came. */
static Way next_way(const u8 map[FIELD_SQUARES], int square, u8 way_back)
{
    for (Way way = WAY_UP; way < WAY_RIGHT; way++) {
        if (way != way_back && is_on_path(look_at(map, square, next_squares[way]))) {
            return way;
        }
    }
    return WAY_RIGHT;
}

/*
 * Looks two squares on, to see whether he goes straight on or can cut a corner, and sets out on the hop for it. False
 * when the goal comes next.
 */
static bool next_hop(unsigned number)
{
    enum { HOPS_A_WAY = 8, STRAIGHT = 0, TO_SIDE = 1, TO_OTHER_SIDE = 2, ROUND_CORNER = 2 };
    BattleFigure *figure = &figures[number];
    const u8 *map = path_maps[number];
    int square = figure->path.square;
    Way way = next_way(map, square, figure->path.way_back);
    const PathLook *look = &path_looks[way];
    int distance = next_squares[way];
    unsigned hop = STRAIGHT;
    int next;
    u8 ahead = look_at(map, square, look->ahead), side = look_at(map, square, look->side);

    if (look_at(map, square, distance) == SQUARE_GOAL || ahead == SQUARE_GOAL) {
        return false;
    }
    if (!is_on_path(ahead)) {
        bool to_side = is_on_path(side);
        int corner = to_side ? look->corner_side : look->corner_other_side;

        if (side == SQUARE_GOAL || (!to_side && look_at(map, square, look->other_side) == SQUARE_GOAL)) {
            return false;
        }
        distance = to_side ? look->side : look->other_side;
        hop = to_side ? TO_SIDE : TO_OTHER_SIDE;
        if ((look_at(map, square, corner) & SQUARE_ON_PATH) != 0) {     /* taken: he keeps clear of it */
            hop += ROUND_CORNER;
        }
    }
    next = square_beside(square, distance);
    if (next == NO_SQUARE) {
        return false;
    }
    hop += way * HOPS_A_WAY;
    figure->path.turn = (u8)hop;
    figure->path.way_back = path_turns[hop].way_back;
    figure->path.square = (u8)next;
    figure->path.countdown = HOP_STEPS - 1;
    figure_mover(number)->facing = (Facing)path_turns[hop].facing;
    return true;
}

/* Finds the way for a walk. False if there is none. */
static bool start_path(unsigned number, Point goal)
{
    BattleFigure *figure = &figures[number];
    Point from = mover_place(figure_mover(number));

    figure->path.place = from;
    figure->path.begun++;
    if (!BattleGfxFindPath(from, goal, path_maps[number])) {
        return false;
    }
    figure->path.square = (u8)square_of(from);
    figure->path.turn = 0;
    figure->path.way_back = FACING_NONE;
    figure->path.countdown = -1;
    figure->path.on = true;
    return true;
}

/*
 * @routine C1:5437 BattleGfxScriptWalkRound
 * WHAT IT DOES: The common part of the commands that send a fighter to a place round what is in the way. The script
 *   stays at the command until he is there, or the last of all targets. A sprite does not walk.
 * HOW: The first time it finds the way. After that, each time he has done a hop, it takes the next square of the way
 *   and chooses, by the squares after it, among going straight on and four ways of cutting the corner. The walk ends at
 *   the last square before the goal.
 */
static u8 BattleGfxScriptWalkRound(unsigned part, Point goal, u8 length)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);
    bool begins = true, walking = false;

    for (unsigned i = 0; i < count; i++) {
        begins = begins && !figures[list[i]].path.on;
    }
    for (unsigned i = 0; i < count; i++) {
        BattleFigure *figure = &figures[list[i]];

        if (begins) {
            walking |= start_path(list[i], goal);
            continue;
        }
        if (figure->path.on && figure->path.countdown < 0) {
            figure->path.on = next_hop(list[i]);
        }
        walking |= figure->path.on;
    }
    return walking ? 0 : length;
}

/*
 * @routine C1:5409 BattleGfxScriptWalkRoundTo
 * WHAT IT DOES: Script command: walks to the place that its two operands give, round what is in the way.
 */
u8 BattleGfxScriptWalkRoundTo(unsigned part, const u8 *command)
{
    return BattleGfxScriptWalkRound(part, (Point){ command[1], command[2] }, 3);
}

/*
 * @routine C1:541B BattleGfxScriptWalkRoundToMark
 * WHAT IT DOES: Script command: the same, to the point that the script has marked.
 */
u8 BattleGfxScriptWalkRoundToMark(unsigned part, const u8 *command)
{
    (void)command;
    return BattleGfxScriptWalkRound(part, (Point){ script.mark_x, script.mark_y }, 1);
}

/*
 * @routine C1:542D BattleGfxScriptWalkRoundToPoint
 * WHAT IT DOES: Script command: the same, to a point named by its number, such as another fighter's place.
 */
u8 BattleGfxScriptWalkRoundToPoint(unsigned part, const u8 *command)
{
    return BattleGfxScriptWalkRound(part, script_goal(part, command[1]), 2);
}
