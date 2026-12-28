/* fighter_boxes.c: the boxes that fighters take up on the field, and whether they touch each other or something in the
   way. */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_screen.h"

/* An edge of a box on the field, which the ground is known of. */
static s16 on_the_field(int edge)
{
    return (s16)(edge < 0 ? 0 : edge > SCREEN_WIDTH - 1 ? SCREEN_WIDTH - 1 : edge);
}

/*
 * @routine C1:285A BattleGfxFindBox
 * WHAT IT DOES: Works out one fighter's box from the place that he is tried at (box_places).
 * HOW: Half his width to either side and his height up. The bottom is 8 dots below his place, or at it when the
 *   battle's setup says so. All edges are held at the field's.
 */
void BattleGfxFindBox(unsigned figure)
{
    enum { MARGIN = 8 };
    const BattleFigure *own = &figures[figure];
    Point place = box_places[figure];
    int below = (battle_request.setup & SETUP_PARTY_SQUARES_FREE) != 0 ? 0 : MARGIN;

    boxes[figure] = (Box){
        .left = on_the_field(place.x - own->half_width), .top = on_the_field(place.y - own->box_height),
        .right = on_the_field(place.x + own->half_width), .bottom = on_the_field(place.y + below)
    };
}

/*
 * @routine C1:283D BattleGfxFindAllBoxes
 * WHAT IT DOES: Notes where every fighter stands, and works out his box.
 */
void BattleGfxFindAllBoxes(void)
{
    for (unsigned n = 0; n < FIGHTERS; n++) {
        if (figures[n].present) {
            box_places[n] = (Point){ figure_mover(n)->x, figure_mover(n)->y };
            BattleGfxFindBox(n);
        }
    }
}

/*
 * WHAT IT DOES: Whether a fighter's box touches that of one other. Nobody is stopped by somebody who is not there, is
 *   kept back or lets everybody pass.
 */
bool BattleGfxTouchesFighter(unsigned figure, unsigned other)
{
    const Box *one = &boxes[figure], *two = &boxes[other];

    if (other == figure || !figures[other].present || figures[other].hiding == FIGURE_KEPT_BACK
        || figures[other].front == FRONT_FREE) {
        return false;
    }
    return one->left <= two->right && two->left <= one->right && one->top <= two->bottom && two->top <= one->bottom;
}

/*
 * @routine C1:28B0 BattleGfxTouchesFighter
 * WHAT IT DOES: The first of all others whose box a fighter's touches, or FIGHTER_NONE.
 */
u8 BattleGfxTouchesAnybody(unsigned figure)
{
    for (unsigned other = 0; other < FIGHTERS; other++) {
        if (BattleGfxTouchesFighter(figure, other)) {
            return (u8)other;
        }
    }
    return FIGHTER_NONE;
}

/*
 * @routine C1:2926 BattleGfxTouchesObstacle
 * WHAT IT DOES: Whether a fighter's box lies over a part of the field that he cannot stand on.
 * HOW: Every square of 16 dots that the box has a part of is looked up in the field's map. A wall always stops him, a
 *   hole unless `ground_free` lets him pass.
 */
bool BattleGfxTouchesObstacle(unsigned figure)
{
    enum { SQUARE = 16 };
    const Box *box = &boxes[figure];
    u8 closed = ground_free ? SQUARE_WALL : SQUARE_WALL | SQUARE_HOLE;

    for (int row = box->top / SQUARE; row <= box->bottom / SQUARE; row++) {
        for (int column = box->left / SQUARE; column <= box->right / SQUARE; column++) {
            if ((ground_map[row * SQUARE + column] & closed) != 0) {
                return true;
            }
        }
    }
    return false;
}
