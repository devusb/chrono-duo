/*
 * script_points.c: the numbers by which the animation scripts name a point of the battle field, 0 to 71, and a
 * direction to look in, 0 to 24.
 */
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

/* The first number of each kind of point. */
enum {
    POINT_FIGHTERS = 0, POINT_BODIES = 9, POINT_UNCHANGED = 18, POINT_HALF_WAY_TARGET, POINT_HALF_WAY_HELPER_1,
    POINT_HALF_WAY_HELPER_2, POINT_BETWEEN_THREE, POINT_IN_FRONT, POINT_MIDDLE, POINT_START_PLACES,
    POINT_SPRITES = 28, POINT_BETWEEN = 36, POINT_STORED = 42, POINT_BETWEEN_HELPER = 50, POINT_BETWEEN_BODIES = 57,
    POINT_HALF_WAY_HELPERS = 64, POINT_BETWEEN_SPRITE = 65
};
/* And of each kind of direction. */
enum { FACE_LIKE = 0, FACE_TOWARDS = 10, FACE_FIXED = 20, FACE_MIDDLE = 24 };

/* The parts, in eighths, that two places have in a point between them. */
enum { SHARE_BITS = 3 };
static const struct { u8 first, second; } point_shares[7] = {
    { 7, 1 }, { 6, 2 }, { 5, 3 }, { 3, 5 }, { 2, 6 }, { 1, 7 }, { 4, 4 }
};

/* ---- places ---- */

/* No script means the very corner by 0: that is where nobody has been put yet. */
Point script_place_in_picture(int x, int y)
{
    enum { NEAR = 2 };

    if (x > 0 && x <= NEAR) {
        x += battle_first_column();
    } else if (x >= SCREEN_WIDTH - 1 - NEAR && x < SCREEN_WIDTH) {
        x += battle_last_column() - (SCREEN_WIDTH - 1);
    }
    return (Point){ (s16)x, (s16)y };
}

Point script_place_on_screen(Point place)
{
    if (place.x < 0) {
        place.x = (s16)(place.x - battle_first_column());
    } else if (place.x >= SCREEN_WIDTH) {
        place.x = (s16)(place.x - (battle_last_column() - (SCREEN_WIDTH - 1)));
    }
    return place;
}

static Point place_of(const Mover *mover)
{
    return (Point){ mover->x, mover->y };
}

/* A fighter of the action by the scripts' numbers. An enemy that acts alone has no helpers: it stands for them itself.
   */
static u8 fighter_of(unsigned number)
{
    u8 fighter = script_actor(number);

    return fighter == FIGHTER_NONE ? action_show.actor : fighter;
}

/*
 * @routine C1:7639 BattleGfxPointFighter
 * WHAT IT DOES: Points 0 to 8: where a fighter of the action stands.
 */
static Point BattleGfxPointFighter(unsigned number)
{
    return place_of(figure_mover(fighter_of(number)));
}

/*
 * @routine C1:764A BattleGfxPointFighterBody
 * WHAT IT DOES: Points 9 to 17: the middle of the body of a fighter of the action, but not above the field or below it.
 */
static Point BattleGfxPointFighterBody(unsigned number)
{
    u8 fighter = fighter_of(number);
    const Mover *mover = figure_mover(fighter);
    int down = mover->y + figures[fighter].body_y;

    return (Point){ (s16)(mover->x + figures[fighter].body_x), (s16)(down < 0 ? 0 : down > 255 ? 255 : down) };
}

/*
 * @routine C1:77EC BattleGfxPointSprite
 * WHAT IT DOES: Points 28 to 35: where an effect sprite is, with the shift of its picture.
 */
static Point BattleGfxPointSprite(unsigned sprite)
{
    const Mover *mover = sprite_mover(sprite);

    return (Point){
        (s16)(mover->x + effect_sprites[sprite].shift_x), (s16)(mover->y + effect_sprites[sprite].shift_y)
    };
}

/* ---- between two or three ---- */

/*
 * @routine C1:767E BattleGfxPointHalfWayTarget, C1:7686 BattleGfxPointHalfWayHelper1,
 *   C1:768E BattleGfxPointHalfWayHelper2, C1:7693 BattleGfxPointHalfWayActor, C1:7697 BattleGfxPointHalfWay,
 *   C1:7914 BattleGfxPointHalfWayHelpers
 * WHAT IT DOES: Points 19 to 21 and 64: half way between two fighters of the action.
 */
static Point BattleGfxPointHalfWay(unsigned one, unsigned other)
{
    Point from = BattleGfxPointFighter(one), to = BattleGfxPointFighter(other);

    return (Point){ (s16)((from.x + to.x) >> 1), (s16)((from.y + to.y) >> 1) };
}

/*
 * @routine C1:76D8 BattleGfxPointBetweenThree
 * WHAT IT DOES: Point 22: between who acts and both helpers. How far across they are in the middle is also how far down
 *   the point is: the actions that go there have always been seen so.
 */
static Point BattleGfxPointBetweenThree(void)
{
    int across = 0;

    for (unsigned number = PART_ACTOR; number <= PART_HELPER_2; number++) {
        across += BattleGfxPointFighter(number).x;
    }
    return (Point){ (s16)(across / 3), (s16)(across / 3) };
}

/*
 * @routine C1:780B BattleGfxPointBetween, C1:7920 BattleGfxPointBetweenSprite
 * WHAT IT DOES: Points 36 to 41, 50 to 63 and 65 to 71: part of the way from one place to another, by shares in
 *   eighths.
 */
static Point BattleGfxPointBetween(Point from, Point to, unsigned shares)
{
    int first = point_shares[shares].first, second = point_shares[shares].second;

    return (Point){
        (s16)((from.x * first + to.x * second) >> SHARE_BITS),
        (s16)((from.y * first + to.y * second) >> SHARE_BITS)
    };
}

/*
 * @routine C1:774E BattleGfxPointInFront
 * WHAT IT DOES: Point 23: 24 dots in front of who asks, the way they head.
 */
static Point BattleGfxPointInFront(const Mover *mover)
{
    enum { IN_FRONT = 24 };

    return (Point){
        (s16)(mover->x + BattleGfxSineTimes((u8)(mover->walk_heading + QUARTER_TURN), IN_FRONT)),
        (s16)(mover->y + BattleGfxSineTimes(mover->walk_heading, IN_FRONT))
    };
}

/*
 * @routine C1:762E BattleGfxScriptPoint, C1:767D BattleGfxPointUnchanged, C1:77D1 BattleGfxPointMiddle,
 *   C1:77DA BattleGfxPointStartPlace, C1:7901 BattleGfxPointStored
 * WHAT IT DOES: Works out the point that a script's command names.
 */
Point BattleGfxScriptPoint(unsigned number, unsigned mover)
{
    if (number < POINT_BODIES) {
        return BattleGfxPointFighter(number - POINT_FIGHTERS);
    }
    if (number < POINT_UNCHANGED) {
        return BattleGfxPointFighterBody(number - POINT_BODIES);
    }
    switch (number) {
    case POINT_UNCHANGED:
        return place_of(&movers[mover]);
    case POINT_HALF_WAY_TARGET:
        return BattleGfxPointHalfWay(PART_ACTOR, PART_FIRST_TARGET);
    case POINT_HALF_WAY_HELPER_1:
        return BattleGfxPointHalfWay(PART_ACTOR, PART_HELPER_1);
    case POINT_HALF_WAY_HELPER_2:
        return BattleGfxPointHalfWay(PART_ACTOR, PART_HELPER_2);
    case POINT_BETWEEN_THREE:
        return BattleGfxPointBetweenThree();
    case POINT_IN_FRONT:
        return BattleGfxPointInFront(&movers[mover]);
    case POINT_MIDDLE:
        return (Point){ 128, 128 };
    case POINT_HALF_WAY_HELPERS:
        return BattleGfxPointHalfWay(PART_HELPER_1, PART_HELPER_2);
    default:
        break;
    }
    if (number < POINT_SPRITES) {
        return action_show.start_places[number - POINT_START_PLACES];
    }
    if (number < POINT_BETWEEN) {
        return BattleGfxPointSprite(number - POINT_SPRITES);
    }
    if (number < POINT_STORED) {
        return BattleGfxPointBetween(BattleGfxPointFighter(PART_ACTOR), BattleGfxPointFighter(PART_FIRST_TARGET),
            number - POINT_BETWEEN);
    }
    if (number < POINT_BETWEEN_HELPER) {
        Point stored = script_variable_point(number - POINT_STORED);

        return script_place_in_picture(stored.x, stored.y);
    }
    if (number < POINT_BETWEEN_BODIES) {
        return BattleGfxPointBetween(BattleGfxPointFighter(PART_HELPER_1), BattleGfxPointFighter(PART_FIRST_TARGET),
            number - POINT_BETWEEN_HELPER);
    }
    if (number < POINT_HALF_WAY_HELPERS) {
        return BattleGfxPointBetween(BattleGfxPointFighterBody(PART_ACTOR),
            BattleGfxPointFighterBody(PART_FIRST_TARGET), number - POINT_BETWEEN_BODIES);
    }
    return BattleGfxPointBetween(BattleGfxPointFighter(PART_ACTOR), place_of(sprite_mover(0)),
        (number - POINT_BETWEEN_SPRITE) % COUNT(point_shares));
}

/* ---- directions ---- */

/*
 * @routine C1:75CC BattleGfxScriptFacing, C1:75D7 BattleGfxFacingLikeFighter, C1:75E3 BattleGfxFacingTowardsFighter,
 *   C1:760A BattleGfxFacingFixed, C1:7612 BattleGfxFacingTowardsMiddle
 * WHAT IT DOES: Works out the direction that a script's command names: as a fighter of the action looks (0 to 9),
 *   towards one (10 to 19), one of the four as such (20 to 23), or towards the middle of the field (24).
 */
Facing BattleGfxScriptFacing(unsigned number, unsigned mover)
{
    static const Point field_middle = { 128, 112 };
    Point from = place_of(&movers[mover]);

    if (number < FACE_TOWARDS) {
        return figure_mover(fighter_of(number - FACE_LIKE))->facing;
    }
    if (number < FACE_FIXED) {
        return BattleGfxFacingOf(BattleGfxAngleBetween(from, BattleGfxPointFighter(number - FACE_TOWARDS)));
    }
    if (number < FACE_MIDDLE) {
        return (Facing)(number - FACE_FIXED);
    }
    return BattleGfxFacingOf(BattleGfxAngleBetween(from, field_middle));
}
