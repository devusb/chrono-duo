/* enemy_wander.c: how the enemies move about the field while nobody acts: standing, coming closer, circling somebody,
   pacing round a spot. The rules say how (fighter_wanted_moves) and whom each goes by (enemy_aims). An enemy goes eight
   dots at a time (path_stepper.c) and rests between; here it is decided where the next eight lead. */
#include "battle/fighters.h"
#include "btlgfx/btlgfx_figures.h"
#include "data/btlgfx_figures_tables.h"

/* EnemyMove.routine */
typedef enum MoveRoutine {
    ROUTINE_STANDS, ROUTINE_COMES_CLOSER, ROUTINE_CHARGES, ROUTINE_COMES_ABREAST, ROUTINE_KEEPS_DISTANCE,
    ROUTINE_ORBITS, ROUTINE_PACES_ROUND, ROUTINE_GOES_STRAIGHT, ROUTINE_GOES_TO_MIDDLE
} MoveRoutine;

enum {
    STEP = 8,                           /* dots an enemy goes at a time */
    ROUND_ON = 0x10,                    /* a sixteenth of a turn */
    ANGLE_RIGHT = 0x00, ANGLE_DOWN = 0x40, ANGLE_LEFT = 0x80, ANGLE_UP = 0xC0
};

/* An enemy whose turn it is to walk on. */
typedef struct Wanderer {
    u8 fighter;                         /* its number among all */
    EnemyFigure *own;
    Mover *mover;
} Wanderer;

static Point target_place(const Wanderer *enemy)
{
    return mover_place(figure_mover(enemy->own->target));
}

/* The original has the spots that an enemy makes for in bytes: one that would lie beyond the field's edge lies at the
   other side of it. An enemy near the edge goes there, and does here. */
static Point point_round(Point middle, u8 angle, int across, int down)
{
    return (Point){
        (u8)(middle.x + BattleGfxSineTimes((u8)(angle + QUARTER_TURN), across)),
        (u8)(middle.y + BattleGfxSineTimes(angle, down))
    };
}

/* ---- the next step ---- */

/* The next step leads along an angle, and the enemy looks that way. */
static void turn_along(const Wanderer *enemy, u8 angle)
{
    enemy->own->heading = angle;
    enemy->mover->facing = BattleGfxFacingOf(angle);
}

/* Is there a wall or a hole a step on, or another fighter? Holes and fighters stop only those who do not pass them. */
static bool way_is_closed(const Wanderer *enemy, bool passes_holes, bool passes_fighters)
{
    u8 angle = enemy->own->heading;
    bool closed;

    box_places[enemy->fighter] = (Point){
        (s16)(enemy->mover->x + BattleGfxSineTimes((u8)(angle + QUARTER_TURN), STEP)),
        (s16)(enemy->mover->y + BattleGfxSineTimes(angle, STEP))
    };
    BattleGfxFindBox(enemy->fighter);
    ground_free = passes_holes;
    closed = BattleGfxTouchesObstacle(enemy->fighter)
        || (!passes_fighters && BattleGfxTouchesAnybody(enemy->fighter) != FIGHTER_NONE);
    ground_free = false;
    return closed;
}

/* The enemy stops, and remembers where the one it goes by stood. */
static void stand_and_watch(const Wanderer *enemy)
{
    stands_watching[enemy->fighter] = true;
    enemy->own->kept_move = fighter_wanted_moves[enemy->fighter];
    enemy->own->watched = target_place(enemy);
    enemy->own->walks = false;
}

/* The enemy walks, if the way is free. Else it stays, and next time it tries the next of the four straight ways. */
static void walk_or_turn_aside(const Wanderer *enemy, bool closed)
{
    EnemyFigure *own = enemy->own;

    if (closed) {
        own->heading = (u8)(own->heading + QUARTER_TURN) & 0xC0;
        own->turned_aside++;
        own->walks = false;
    } else {
        own->turned_aside = 0;
        own->walks = true;
    }
}

/* ---- by somebody ---- */

/*
 * @routine C1:3772 BattleGfxEnemyStand
 * WHAT IT DOES: An enemy that stands still. If it had stopped by the fighter it goes by and that one has moved since,
 *   it goes back to its old way of moving.
 */
static void BattleGfxEnemyStand(const Wanderer *enemy)
{
    EnemyFigure *own = enemy->own;
    Point now = target_place(enemy);

    if (!stands_watching[enemy->fighter]) {
        return;
    }
    own->pace.kept = false;
    if (now.x != own->watched.x || now.y != own->watched.y) {
        fighter_wanted_moves[enemy->fighter] = own->kept_move;
        stands_watching[enemy->fighter] = false;
    }
}

/*
 * @routine C1:379A BattleGfxEnemyComeCloser
 * WHAT IT DOES: An enemy that walks up to the fighter it goes by and stops within reach.
 * HOW: Three ways of moving differ in how near is near enough; a fourth stops at once. If something is in front the
 *   enemy turns to one of the four straight ways and goes on from there next time. The one that comes nearest passes
 *   holes and other fighters.
 */
static void BattleGfxEnemyComeCloser(const Wanderer *enemy)
{
    EnemyFigure *own = enemy->own;
    Point place = mover_place(enemy->mover), target = target_place(enemy);
    u8 angle = own->heading;
    bool passes = own->move == MOVE_WITHIN_4;
    bool arrived;

    own->pace.kept = false;
    if (own->turned_aside == 0) {
        own->walk_from = place;
        angle = BattleGfxAngleBetween(place, target);
    }
    turn_along(enemy, angle);
    box_places[enemy->fighter] = place;
    switch (own->move) {
    case MOVE_WITHIN_32:
        arrived = BattleGfxPlacesAreWithin(place, target, 32);
        break;
    case MOVE_WITHIN_64:
        arrived = BattleGfxPlacesAreWithin(place, target, 64);
        break;
    case MOVE_WITHIN_4:
        arrived = BattleGfxPlacesAreWithin(place, target, 4);
        break;
    default:
        arrived = true;
        break;
    }
    if (arrived) {
        stand_and_watch(enemy);
    } else {
        walk_or_turn_aside(enemy, way_is_closed(enemy, passes, passes));
    }
}

/*
 * @routine C1:38BF BattleGfxEnemyCharge
 * WHAT IT DOES: An enemy that walks straight at the fighter it goes by until something is in the way, and stops there.
 */
static void BattleGfxEnemyCharge(const Wanderer *enemy)
{
    EnemyFigure *own = enemy->own;

    own->pace.kept = false;
    own->walk_from = mover_place(enemy->mover);
    turn_along(enemy, BattleGfxAngleBetween(own->walk_from, target_place(enemy)));
    own->walks = true;
    if (way_is_closed(enemy, false, false)) {
        stand_and_watch(enemy);
    }
}

/*
 * @routine C1:3959 BattleGfxEnemyComeAbreast
 * WHAT IT DOES: An enemy that walks only up and down, or only left and right, until it is level with the fighter it
 *   goes by.
 * HOW: It stops when both are in the same strip of 32 dots, or when something is in the way.
 */
static void BattleGfxEnemyComeAbreast(const Wanderer *enemy)
{
    enum { STRIP_SHIFT = 5 };
    EnemyFigure *own = enemy->own;
    Point place = mover_place(enemy->mover), target = target_place(enemy);
    bool level;

    own->pace.kept = false;
    own->walk_from = place;
    if (own->move == MOVE_ALONG_Y) {
        turn_along(enemy, target.y < place.y ? ANGLE_UP : ANGLE_DOWN);
        level = target.y >> STRIP_SHIFT == place.y >> STRIP_SHIFT;
    } else {
        turn_along(enemy, target.x < place.x ? ANGLE_LEFT : ANGLE_RIGHT);
        level = target.x >> STRIP_SHIFT == place.x >> STRIP_SHIFT;
    }
    own->walks = true;
    if (way_is_closed(enemy, false, false) || level) {
        stand_and_watch(enemy);
    }
}

/* Chooses the spot at a distance from the fighter the enemy goes by, on the line through both, and gives the way to it:
   along that line, outwards or back, by the side of the spot that the enemy is on. One to the left of the spot counts
   as below it only if it stands a row lower, one to the right if it stands as low. */
static u8 way_to_spot(const Wanderer *enemy, int distance)
{
    Point target = target_place(enemy), place = mover_place(enemy->mover);
    u8 angle = BattleGfxAngleBetween(target, place);
    Point spot = point_round(target, angle, distance, distance);
    bool right = place.x >= spot.x;
    bool below = right ? place.y >= spot.y : place.y > spot.y;
    bool past;

    enemy->own->walk_from = place;
    enemy->own->spot = spot;
    switch (angle / QUARTER_TURN) {
    case 0:                             /* it is right of him and below */
        past = right || below;
        break;
    case 1:                             /* left, below */
        past = !right || below;
        break;
    case 2:                             /* left, above */
        past = !right || !below;
        break;
    default:                            /* right, above */
        past = right || !below;
        break;
    }
    return past ? (u8)(angle + HALF_TURN) : angle;
}

/*
 * @routine C1:3A3D BattleGfxEnemyKeepDistance
 * WHAT IT DOES: An enemy that walks to a spot 64 dots from the fighter it goes by, and stops there. The one that keeps
 *   away has the spot twice as far off and never stops for having reached it.
 * HOW: Whether it is there is asked of the place that it tried last.
 */
static void BattleGfxEnemyKeepDistance(const Wanderer *enemy)
{
    enum { DISTANCE = 0x40, FAR_AWAY = 0x80, THERE = 4 };
    EnemyFigure *own = enemy->own;
    bool keeps_away = own->move == MOVE_KEEPS_AWAY;

    own->pace.kept = false;
    turn_along(enemy, own->turned_aside != 0 ? own->heading : way_to_spot(enemy, keeps_away ? FAR_AWAY : DISTANCE));
    if (!keeps_away && BattleGfxPlacesAreWithin(box_places[enemy->fighter], own->spot, THERE)) {
        stand_and_watch(enemy);
    } else {
        walk_or_turn_aside(enemy, way_is_closed(enemy, false, false));
    }
}

/* On the circle: the way to a point of it a little further round. A way that would lead straight at the middle is
   turned by a trifle. */
static u8 way_round(const Wanderer *enemy, int radius, int small_radius)
{
    Point target = target_place(enemy), place = mover_place(enemy->mover);
    u8 before = BattleGfxAngleBetween(target, place);
    u8 angle = (u8)(enemy->own->orbits_back ? before - ROUND_ON : before + ROUND_ON);
    u8 way = BattleGfxAngleBetween(place, point_round(target, angle, radius, radius));

    if (way == (u8)(before + HALF_TURN)) {
        way += radius == small_radius ? 2 : 1;
    }
    return way;
}

/*
 * @routine C1:3BC2 BattleGfxEnemyOrbit
 * WHAT IT DOES: An enemy that goes to a circle round the fighter it goes by and then walks round him.
 * HOW: Off the circle it makes for the nearest spot of it. On it, it aims each time at a point a sixteenth of a turn
 *   further on, and goes the other way round when something is in front. One of the three ways of moving has a circle
 *   twice as wide; one does not walk up to the circle but stands until the fighter comes that near; one passes holes
 *   and other fighters.
 */
static void BattleGfxEnemyOrbit(const Wanderer *enemy)
{
    enum { RADIUS = 0x20, WIDE_RADIUS = 0x40, ON_CIRCLE = 16 };
    EnemyFigure *own = enemy->own;
    int radius = own->move == MOVE_ORBIT_WIDE ? WIDE_RADIUS : RADIUS;
    bool flies = own->move == MOVE_ORBIT_FLYING;

    own->pace.kept = false;
    turn_along(enemy, own->turned_aside != 0 ? own->heading : way_to_spot(enemy, radius));
    if (BattleGfxPlacesAreWithin(box_places[enemy->fighter], own->spot, ON_CIRCLE)) {
        own->turned_aside = 0;
        own->walk_from = mover_place(enemy->mover);
        turn_along(enemy, way_round(enemy, radius, RADIUS));
        if (way_is_closed(enemy, flies, flies)) {
            own->orbits_back = !own->orbits_back;
        } else {
            own->walks = true;
        }
    } else if (own->move == MOVE_ORBIT_STANDING) {
        own->walks = false;
    } else {
        walk_or_turn_aside(enemy, way_is_closed(enemy, flies, flies));
    }
}

/* ---- by itself ---- */

/*
 * @routine C1:3E33 BattleGfxEnemyPaceRound
 * WHAT IT DOES: An enemy that walks round and round the place where it began, whoever is near.
 * HOW: The first time it keeps a middle point sixteen dots below itself and starts at the top. Then it aims each time
 *   at the point of an oval, wider than high, a sixteenth of a turn further on. When something is in front it turns
 *   back and skips a good part of the oval. One of the three ways of moving has a small oval; one passes holes and
 *   other fighters.
 */
static void BattleGfxEnemyPaceRound(const Wanderer *enemy)
{
    enum { MIDDLE_BELOW = 16, HEIGHT = 0x20, SMALL_HEIGHT = 0x10, WIDER_BY = 0x20, SKIPS = 0x58, SMALL_SKIPS = 0x30 };
    EnemyFigure *own = enemy->own;
    Point place = mover_place(enemy->mover);
    bool small = own->move == MOVE_PACE_SMALL, flies = own->move == MOVE_PACE_FLYING;
    int height = small ? SMALL_HEIGHT : HEIGHT;

    own->walk_from = place;
    if (!own->pace.kept) {
        own->pace.kept = true;
        own->pace.middle = (Point){ place.x, (s16)(place.y + MIDDLE_BELOW) };
        own->pace.angle = ANGLE_UP;
        own->pace.back = false;
    }
    own->pace.angle = (u8)(own->pace.back ? own->pace.angle - ROUND_ON : own->pace.angle + ROUND_ON);
    turn_along(enemy, BattleGfxAngleBetween(place, point_round(own->pace.middle, own->pace.angle, height + WIDER_BY,
                                                               height)));
    if (way_is_closed(enemy, flies, flies)) {
        u8 skips = small ? SMALL_SKIPS : SKIPS;

        own->pace.angle = (u8)(own->pace.back ? own->pace.angle + skips : own->pace.angle - skips);
        own->pace.back = !own->pace.back;
    } else {
        own->walks = true;
    }
}

/*
 * @routine C1:3F5A BattleGfxEnemyGoStraight
 * WHAT IT DOES: An enemy that walks one fixed way, one of eight, and stops when something is in front.
 */
static void BattleGfxEnemyGoStraight(const Wanderer *enemy)
{
    /* From MOVE_UP on. Along a slanting way the enemy looks to the side that the figures of the field do. */
    static const struct { u8 angle; Facing facing; } ways[] = {
        { ANGLE_UP, FACE_UP }, { ANGLE_DOWN, FACE_DOWN }, { ANGLE_RIGHT, FACE_RIGHT }, { ANGLE_LEFT, FACE_LEFT },
        { 0x20, FACE_RIGHT }, { 0x60, FACE_DOWN }, { 0xA0, FACE_LEFT }, { 0xE0, FACE_UP }
    };
    EnemyFigure *own = enemy->own;
    unsigned way = own->move >= MOVE_UP && own->move < MOVE_UP_RIGHT ? own->move - (unsigned)MOVE_UP
                                                                     : MOVE_UP_RIGHT - (unsigned)MOVE_UP;

    own->walk_from = mover_place(enemy->mover);
    own->heading = ways[way].angle;
    enemy->mover->facing = ways[way].facing;
    own->walks = true;
    if (way_is_closed(enemy, false, false)) {
        own->walks = false;
        stands_watching[enemy->fighter] = true;
    }
}

/*
 * @routine C1:4021 BattleGfxEnemyGoToMiddle
 * WHAT IT DOES: An enemy that walks towards the middle of the field, whatever is in the way.
 */
static void BattleGfxEnemyGoToMiddle(const Wanderer *enemy)
{
    static const Point middle = { 128, 112 };

    enemy->own->walk_from = mover_place(enemy->mover);
    turn_along(enemy, BattleGfxAngleBetween(enemy->own->walk_from, middle));
    enemy->own->walks = true;
}

/* ---- all of them ---- */

/*
 * @routine C1:373B BattleGfxEnemyStep
 * WHAT IT DOES: One enemy's next step, by the way it moves. It takes over whom the rules want it to go by.
 */
static void BattleGfxEnemyStep(unsigned number)
{
    enum { NO_MOVE = 0x80 };
    EnemyFigure *own = &enemy_figures[number];
    Wanderer enemy = { (u8)(FIRST_ENEMY + number), own, figure_mover(FIRST_ENEMY + number) };
    MoveRoutine routine;

    if (!enemy_figure(number)->present) {
        return;
    }
    own->target = enemy_aims[number];
    if ((own->move & NO_MOVE) != 0) {
        return;
    }
    routine = (MoveRoutine)enemy_moves[own->move].routine;
    if (routine <= ROUTINE_ORBITS && own->target >= FIGHTERS) {
        return;                         /* there is nobody to go by */
    }
    switch (routine) {
    case ROUTINE_STANDS:
        BattleGfxEnemyStand(&enemy);
        break;
    case ROUTINE_COMES_CLOSER:
        BattleGfxEnemyComeCloser(&enemy);
        break;
    case ROUTINE_CHARGES:
        BattleGfxEnemyCharge(&enemy);
        break;
    case ROUTINE_COMES_ABREAST:
        BattleGfxEnemyComeAbreast(&enemy);
        break;
    case ROUTINE_KEEPS_DISTANCE:
        BattleGfxEnemyKeepDistance(&enemy);
        break;
    case ROUTINE_ORBITS:
        BattleGfxEnemyOrbit(&enemy);
        break;
    case ROUTINE_PACES_ROUND:
        BattleGfxEnemyPaceRound(&enemy);
        break;
    case ROUTINE_GOES_STRAIGHT:
        BattleGfxEnemyGoStraight(&enemy);
        break;
    case ROUTINE_GOES_TO_MIDDLE:
        BattleGfxEnemyGoToMiddle(&enemy);
        break;
    }
}

/*
 * @routine C1:3714 BattleGfxEnemiesWander
 * WHAT IT DOES: Lets the enemies move of their own accord while nobody acts.
 * HOW: Each that has a way of moving takes its next step when its rest is over. Nothing moves while the menus hold time
 *   still.
 */
void BattleGfxEnemiesWander(void)
{
    if (battle_waits) {
        return;
    }
    for (unsigned n = 0; n < ENEMIES; n++) {
        EnemyFigure *own = &enemy_figures[n];

        if (own->move != MOVE_NONE && --own->walk_countdown == 0) {
            own->walk_countdown = own->walk_pause;
            BattleGfxEnemyStep(n);
        }
    }
}
