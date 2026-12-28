/* fighter_states.c: how a fighter's state shows: the pose it puts him in, and the mark at his side or the colours that
   go with it. */
#include <string.h>

#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "data/btlgfx_figures_tables.h"

enum { STEP_ANEW = 0xFF };              /* MemberFigure.pose_step */

static bool has_fallen(unsigned fighter)
{
    return (fighters[fighter].states[ROW_FALLEN] & STATE_FALLEN) != 0;
}

/*
 * @routine C1:2F22 BattleGfxFaceEnemy
 * WHAT IT DOES: Turns a member of the party towards the nearest enemy, and tells whether he looks another way now.
 * HOW: One member at a time. Whoever comes while it is another's turn asks for the next one, if nobody else has, and
 *   that is all. Nobody turns who has fallen or sleeps.
 */
bool BattleGfxFaceEnemy(unsigned member)
{
    Mover *mover = figure_mover(member);
    const Mover *enemy;
    u8 nearest;
    Facing facing;

    if (member != figure_show.turning_member) {
        if (!figure_show.turning_asked) {
            figure_show.turning_member = (u8)member;
            figure_show.turning_asked = true;
        }
        return false;
    }
    figure_show.turning_asked = false;
    if (has_fallen(member) || (fighters[member].states[ROW_AILMENTS] & STATE_ASLEEP) != 0) {
        return false;
    }
    nearest = BattleGfxNearestEnemy(member);
    if (nearest == FIGHTER_NONE) {
        return false;
    }
    member_figures[member].nearest_enemy = nearest;
    enemy = figure_mover(nearest);
    facing = BattleGfxFacingOf(BattleGfxAngleBetween((Point){ mover->x, mover->y }, (Point){ enemy->x, enemy->y }));
    if (facing == mover->facing) {
        return false;
    }
    mover->facing = facing;
    return true;
}

/* ---- the pose ---- */

/* The byte of a fighter's states that a row of state_looks goes by. */
static u8 states_looked_at(unsigned fighter, unsigned row)
{
    enum { FIRST_GEAR_ROW = STATE_ROWS + GUARD_ROWS };
    const Fighter *own = &fighters[fighter];

    return row >= FIRST_GEAR_ROW ? own->gear_states[row - FIRST_GEAR_ROW] : own->states[row];
}

static void begin_pose_anew(unsigned fighter)
{
    if (is_member((u8)fighter)) {
        member_figures[fighter].pose_step = STEP_ANEW;
    }
}

/* This action brings him down: he falls before the rules say so. */
static bool falls_now(unsigned fighter)
{
    return is_member((u8)fighter) && member_figures[fighter].falls;
}

/* Whether somebody shows that he is weak, in a pose of his own. */
static bool shows_weakness(unsigned fighter)
{
    return (fighters[fighter].marks & MARK_NEAR_DEATH) != 0
        && !(is_member((u8)fighter) && member_sits_out[fighter]);
}

/*
 * @routine C1:2F97 BattleGfxFindPose
 * WHAT IT DOES: Finds the pose and the way of showing (look_wanted) that a fighter's state asks for.
 * HOW: The list of states is gone through, the most important first, and the first that he is in counts. One of them
 *   shows only where the party can run. If he is in none he can be weak; else he waits, or stands idle if he takes no
 *   part. When the way it shows is new, his pose begins anew. That of the weak does so each time, so that only its
 *   first picture is ever seen.
 */
u8 BattleGfxFindPose(unsigned fighter)
{
    enum { POSE_IDLE = 0, POSE_WAITS = 3, POSE_WEAK = 0x12, POSE_OWN = 0xFF, SHOWS_NOTHING = 0x80 };
    BattleFigure *figure = &figures[fighter];
    bool falls = falls_now(fighter);

    figure->look_wanted = STATE_LOOK_NONE;
    if (falls || has_fallen(fighter)) {
        figure->is_out = true;
        begin_pose_anew(fighter);
    }
    for (unsigned n = 0; n < STATE_LOOK_ROWS; n++) {
        const StateLook *way = &state_looks[n];

        if ((states_looked_at(fighter, way->row) & way->bits) == 0 && !(n == 0 && falls)) {
            continue;
        }
        if (way->pose == POSE_OWN && no_escape) {
            continue;
        }
        if ((way->look & SHOWS_NOTHING) == 0) {
            figure->look_wanted = way->look;
            if (way->look != figure->look_shown) {
                begin_pose_anew(fighter);
            }
        }
        return way->pose == POSE_OWN ? POSE_WAITS : way->pose;
    }
    if (shows_weakness(fighter)) {
        figure->look_wanted = STATE_LOOK_WEAK;
        begin_pose_anew(fighter);
        return POSE_WEAK;
    }
    return is_member((u8)fighter) && member_sits_out[fighter] ? POSE_IDLE : POSE_WAITS;
}

/* ---- the ways of showing ---- */

static u16 *colours_of(u16 *colours, unsigned fighter)
{
    return &colours[SPRITE_COLOURS + figures[fighter].palette * 16];
}

/*
 * @routine C1:30B6 BattleGfxStateShowsNot
 * WHAT IT DOES: A fighter shows no state: the mark and the glow are stopped, and a member of the party has his own
 *   colours again.
 */
void BattleGfxStateShowsNot(unsigned fighter)
{
    BattleFigure *figure = &figures[fighter];

    figure->mark.on = false;
    figure->glows = false;
    figure->state_colours = false;
    if (is_member((u8)fighter)) {
        memcpy(colours_of(shown_colours, fighter), colours_of(screen_colours, fighter),
               (1 + FIGURE_COLOURS) * sizeof(u16));
    }
}

/* Two of a member's colours are others: the third and the fourth of his figure's. */
static void take_state_colours(unsigned fighter)
{
    enum { FIRST_CHANGED = 3 };

    figures[fighter].state_colours = true;
    if (is_member((u8)fighter)) {
        u16 *own = colours_of(shown_colours, fighter);

        own[FIRST_CHANGED] = state_figure_colours[0];
        own[FIRST_CHANGED + 1] = state_figure_colours[1];
    }
}

/* A mark begins with its first picture in the next frame. */
static void begin_mark(BattleFigure *figure, u8 kind)
{
    enum { BEFORE_THE_FIRST = 0xFF };

    figure->glow_step = 0;
    figure->mark.on = true;
    figure->mark.kind = kind;
    figure->mark.picture = BEFORE_THE_FIRST;
    figure->mark.countdown = 1;
    figure->mark.delay = state_mark_frames[kind - 1];
}

/*
 * @routine C1:308C BattleGfxShowState
 * @routine C1:30E1 BattleGfxStateMark2, C1:3141 BattleGfxStateMark7, C1:3163 BattleGfxStateMark6
 * @routine C1:3185 BattleGfxStateColours, C1:3191 BattleGfxStateMark1, C1:31B0 BattleGfxStateMark3
 * @routine C1:31D2 BattleGfxStateMark4, C1:31F4 BattleGfxStateMark5
 * WHAT IT DOES: Begins the way of showing that a fighter's state asks for (look_wanted), if it is a new one: nothing,
 *   one of seven marks at his side, or colours that glow.
 * HOW: What was shown before is stopped, but not the two other colours of his figure where the first mark follows. One
 *   mark brings those colours with it. Whoever has fallen stays out until he has got up.
 */
void BattleGfxShowState(unsigned fighter)
{
    enum { WAY_GLOWS = 0xFF, WAY_COLOURS = 2, WAY_KEEPS_COLOURS = 1 };
    /* by look: the mark, WAY_GLOWS, or 0 for nothing */
    static const u8 ways[STATE_LOOKS] = {
        0, 1, 1, 2, 3, 4, WAY_GLOWS, WAY_GLOWS, 5, 6, 1, WAY_GLOWS, WAY_GLOWS, WAY_GLOWS, 7
    };
    BattleFigure *figure = &figures[fighter];
    u8 way;

    if (!figure->present || figure->look_wanted == figure->look_shown) {
        return;
    }
    figure->look_shown = figure->look_wanted;
    figure->mark.on = false;
    figure->glows = false;
    figure->glow_step = 0;
    if (!has_fallen(fighter) && !falls_now(fighter)) {
        figure->is_out = false;
    }
    way = figure->look_wanted < STATE_LOOKS ? ways[figure->look_wanted] : 0;
    if (way != WAY_KEEPS_COLOURS) {
        BattleGfxStateShowsNot(fighter);
    }
    if (way == WAY_GLOWS) {
        figure->glows = true;
    } else if (way != 0) {
        begin_mark(figure, way);
        if (way == WAY_COLOURS) {
            take_state_colours(fighter);
        }
    }
}

/*
 * @routine C1:305C BattleGfxCheckStates
 * WHAT IT DOES: Looks after how the fighters' states show, outside the party's own animation.
 * HOW: Each call finds the state of one fighter, the next one each time; behind the last it goes on with the first
 *   enemy and says that the round is done. Then for all of them the way their state shows is changed if it is new.
 */
void BattleGfxCheckStates(void)
{
    if (figures[figure_show.state_turn].present) {
        (void)BattleGfxFindPose(figure_show.state_turn);
    }
    figure_show.state_turn++;
    if (figure_show.state_turn == FIGHTERS) {
        figure_show.states_round_done = true;
        figure_show.state_turn = FIRST_ENEMY;
    }
    for (unsigned n = 0; n < FIGHTERS; n++) {
        BattleGfxShowState(n);
    }
}
