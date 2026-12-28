/* fighter_questions.c: questions about where fighters stand, asked by the battle's rules and by the display itself: who
   is nearest or furthest, how far two are from each other, in which part of the field somebody stands, and whether the
   way to another is closed. */
#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_figures.h"

/* ---- distances ---- */

/* The square of a distance as the original has it, in 16 bits. Two who stand more than 255 dots apart, in opposite
   corners of the field, count as near: whom an enemy picks hangs on that sum. */
static u16 square_of_distance(Point one, Point other)
{
    int across = one.x - other.x, down = one.y - other.y;

    return (u16)(across * across + down * down);
}

bool BattleGfxPlacesAreWithin(Point one, Point other, unsigned dots)
{
    return square_of_distance(one, other) <= dots * dots;
}

/*
 * @routine C1:2AE3 BattleGfxIsWithin40, C1:2AEF BattleGfxIsWithin32, C1:2AFB BattleGfxIsWithin64
 * @routine C1:2B07 BattleGfxIsWithin4, C1:2B13 BattleGfxIsWithin4Again, C1:2B1F BattleGfxIsWithin16
 * @routine C1:2B49 BattleGfxMeasure
 * WHAT IT DOES: Whether two fighters stand no more than so many dots apart, by the places in box_places.
 */
bool BattleGfxIsWithin(unsigned one, unsigned other, unsigned dots)
{
    return BattleGfxPlacesAreWithin(box_places[one], box_places[other], dots);
}

/* ---- the nearest and the furthest ---- */

static void note_place(unsigned fighter)
{
    if (fighter < FIGHTERS) {
        box_places[fighter] = (Point){ figure_mover(fighter)->x, figure_mover(fighter)->y };
    }
}

/* Whoever is there for all to see and stands. */
static bool can_be_found(unsigned fighter)
{
    return figures[fighter].present && figures[fighter].hiding != FIGURE_KEPT_BACK
        && (fighters[fighter].states[ROW_FALLEN] & STATE_FALLEN) == 0;
}

/* Of those from `first` up to `end`, but for `left_out`, the nearest or the furthest; of two at the same distance the
   later one. */
static u8 find_by_distance(unsigned asker, unsigned first, unsigned end, bool furthest, unsigned left_out)
{
    u16 best = furthest ? 0 : 0xFFFF;
    u8 found = FIGHTER_NONE;

    for (unsigned n = first; n < end; n++) {
        u16 distance;

        if (n == left_out || !can_be_found(n)) {
            continue;
        }
        distance = square_of_distance(box_places[asker], box_places[n]);
        if (furthest ? distance >= best : distance <= best) {
            best = distance;
            found = (u8)n;
        }
    }
    return found;
}

/*
 * @routine C1:29B2 BattleGfxNearestMember
 * WHAT IT DOES: Which member of the party is nearest to a fighter. An asker from the party finds nobody but himself.
 */
u8 BattleGfxNearestMember(unsigned fighter)
{
    note_place(fighter);
    return find_by_distance(fighter, 0, MEMBERS, false, FIGHTER_NONE);
}

/*
 * @routine C1:2A43 BattleGfxNearestEnemy
 * WHAT IT DOES: Which enemy is nearest to a fighter, but not the fighter himself.
 */
u8 BattleGfxNearestEnemy(unsigned fighter)
{
    note_place(fighter);
    return find_by_distance(fighter, FIRST_ENEMY, FIGHTERS, false, fighter);
}

/* ---- the way to another ---- */

/*
 * @routine C1:2C02 BattleGfxAskWayTo
 * WHAT IT DOES: Whether the ground closes the straight way from one fighter to another.
 * HOW: Places along the way are tried, a step of his own walk further each time, until he is 32 dots from the other:
 *   then it is open. It is closed when his box lies over an obstacle before that. Others do not stand in it: nothing
 *   has ever asked for them to be looked at. He himself stays where he is.
 */
static bool way_is_closed(unsigned asker, unsigned other)
{
    enum { NEAR_ENOUGH = 32, FIELD_ACROSS = 256 };
    Point from = box_places[asker], to = box_places[other];
    u8 angle = BattleGfxAngleBetween(from, to);
    int step = figures[asker].usual_speed != 0 ? figures[asker].usual_speed : 1;
    bool closed = false;

    ground_free = false;
    for (int length = step; length < 2 * FIELD_ACROSS; length += step) {
        box_places[asker] = (Point){ (s16)(from.x + BattleGfxSineTimes((u8)(angle + QUARTER_TURN), length)),
                                     (s16)(from.y + BattleGfxSineTimes(angle, length)) };
        if (BattleGfxIsWithin(asker, other, NEAR_ENOUGH)) {
            break;
        }
        BattleGfxFindBox(asker);
        if (BattleGfxTouchesObstacle(asker)) {
            closed = true;
            break;
        }
    }
    box_places[asker] = from;
    BattleGfxFindBox(asker);
    return closed;
}

/* ---- the question ---- */

/*
 * @routine C1:2986 BattleGfxQuestion
 * @routine C1:29FB BattleGfxFurthestMember, C1:2A98 BattleGfxFurthestEnemy, C1:2B2B BattleGfxAskWithin48
 * @routine C1:2B37 BattleGfxAskWithin32, C1:2B41 BattleGfxMeasureAsked, C1:2BBC BattleGfxAskOtherHeight
 * @routine C1:2BDA BattleGfxAskBelow, C1:2BEE BattleGfxAskToTheRight, C1:2CA7 BattleGfxAskUpperHalf
 * @routine C1:2CBA BattleGfxAskLowerHalf, C1:2CCD BattleGfxAskLeftPart, C1:2CE0 BattleGfxAskRightPart
 * WHAT IT DOES: Answers the question in place_asked about where fighters stand.
 * HOW: Both places are taken as they are now. The field is told apart in squares of 16 dots: the upper half has the
 *   first 8 rows, the left part 11 columns and the right part all from the sixth on, so that the two share six.
 */
void BattleGfxAskPlaces(void)
{
    enum { NEAR = 32, LESS_NEAR = 48, LOWER_HALF = 8 * 16, LEFT_PART_END = 11 * 16, RIGHT_PART = 5 * 16 };
    unsigned asker = place_asked.asker, other = place_asked.other;
    Point own, his;

    place_asked.answer = false;
    place_asked.found = FIGHTER_NONE;
    if (asker >= FIGHTERS) {
        return;
    }
    note_place(asker);
    note_place(other);
    own = box_places[asker];
    his = other < FIGHTERS ? box_places[other] : own;
    switch ((PlaceQuestion)place_asked.question) {
    case PLACE_NEAREST_MEMBER:
        place_asked.found = BattleGfxNearestMember(asker);
        break;
    case PLACE_FARTHEST_MEMBER:
        place_asked.found = find_by_distance(asker, 0, MEMBERS, true, FIGHTER_NONE);
        break;
    case PLACE_NEAREST_ENEMY:
        place_asked.found = BattleGfxNearestEnemy(asker);
        break;
    case PLACE_FARTHEST_ENEMY:
        place_asked.found = find_by_distance(asker, FIRST_ENEMY, FIGHTERS, true, FIGHTER_NONE);
        break;
    case PLACE_FURTHER_THAN_32:
        place_asked.answer = !BattleGfxPlacesAreWithin(own, his, NEAR);
        break;
    case PLACE_FURTHER_THAN_48:
        place_asked.answer = !BattleGfxPlacesAreWithin(own, his, LESS_NEAR);
        break;
    case PLACE_OTHER_HEIGHT:
        place_asked.answer = own.y - his.y > NEAR || his.y - own.y > NEAR;
        break;
    case PLACE_BELOW:
        place_asked.answer = own.y >= his.y;
        break;
    case PLACE_TO_THE_RIGHT:
        place_asked.answer = own.x >= his.x;
        break;
    case PLACE_WAY_CLOSED:
        place_asked.answer = other < FIGHTERS && way_is_closed(asker, other);
        break;
    case PLACE_UPPER_HALF:
        place_asked.answer = own.y < LOWER_HALF;
        break;
    case PLACE_LOWER_HALF:
        place_asked.answer = own.y >= LOWER_HALF;
        break;
    case PLACE_LEFT_PART:
        place_asked.answer = own.x < LEFT_PART_END;
        break;
    case PLACE_RIGHT_PART:
        place_asked.answer = own.x >= RIGHT_PART;
        break;
    }
}
