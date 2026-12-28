/*
 * path_stepper.c: once a frame all that is on a way in a battle goes on: figures and effect sprites while an action is
 * shown, and between actions the enemies, who walk about by themselves.
 */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_scripts.h"

/*
 * @routine CF:F978 BattleGfxWalkEnemies
 * WHAT IT DOES: Lets the enemies that walk between actions take their next step.
 * HOW: A walk is eight dots long, along an angle from where it began. How often an enemy steps and how far are numbers
 *   of its kind.
 */
static void BattleGfxWalkEnemies(void)
{
    enum { WALK_LENGTH = 8 };

    for (unsigned n = ENEMIES; n-- > 0;) {
        EnemyFigure *enemy = &enemy_figures[n];
        const BattleFigure *figure = enemy_figure(n);
        Mover *mover = figure_mover(FIRST_ENEMY + n);
        u8 way;

        if (!enemy->walks || --enemy->step_countdown != 0) {
            continue;
        }
        enemy->step_countdown = figure->usual_delay;
        way = (u8)(enemy->walk_step + figure->usual_speed);
        enemy->walk_step = way;
        if (way >= WALK_LENGTH) {
            enemy->walks = false;
            enemy->walk_step = 0;
        }
        mover->x = (s16)(enemy->walk_from.x + BattleGfxSineTimes((u8)(enemy->heading + QUARTER_TURN), way));
        mover->y = (s16)(enemy->walk_from.y + BattleGfxSineTimes(enemy->heading, way));
    }
}

/* The motions of a figure (table BattleGfxFigurePath) and of an effect sprite (BattleGfxEffectPath). A sprite does not
   shake. */
static MotionStep *const figure_paths[MOTION_KINDS] = {
    [MOTION_LINE] = BattleGfxFigureLine, [MOTION_ARC] = BattleGfxFigureLeapLine, [MOTION_WALK] = BattleGfxFigureFlyOut,
    [MOTION_CIRCLE] = BattleGfxFigureCircle, [MOTION_HIGH_LEAP] = BattleGfxFigureLeapTo,
    [MOTION_ELLIPSE] = BattleGfxFigureOval, [MOTION_SHAKE] = BattleGfxShake, [MOTION_CURVE] = BattleGfxFigureHoming
};
static MotionStep *const effect_paths[MOTION_KINDS] = {
    [MOTION_LINE] = BattleGfxEffectLine, [MOTION_ARC] = BattleGfxEffectLeapLine, [MOTION_WALK] = BattleGfxEffectFlyOut,
    [MOTION_CIRCLE] = BattleGfxEffectCircle, [MOTION_HIGH_LEAP] = BattleGfxEffectLeapTo,
    [MOTION_ELLIPSE] = BattleGfxEffectOrbit, [MOTION_CURVE] = BattleGfxEffectHoming
};

/* One mover, if it is on a way and its frame for a step has come. */
static void step_mover(Mover *mover, MotionStep *const paths[MOTION_KINDS], unsigned number)
{
    if (!mover->moving || --mover->step_countdown != 0) {
        return;
    }
    mover->step_countdown = mover->step_delay;
    if (paths[mover->motion] != NULL) {
        paths[mover->motion](number);
    }
}

/*
 * @routine CF:EFAF BattleGfxStepPaths
 * WHAT IT DOES: Moves every figure and every effect sprite that is on a way by one step. Between actions it lets the
 *   enemies walk instead, unless they are held.
 */
void BattleGfxStepPaths(void)
{
    if (!action_show.playing) {
        if (!figure_show.walks_held) {
            BattleGfxWalkEnemies();
        }
        return;
    }
    for (unsigned figure = MOVER_FIGURES; figure-- > 0;) {
        step_mover(figure_mover(figure), figure_paths, figure);
    }
    for (unsigned sprite = MOVER_SPRITES; sprite-- > 0;) {
        step_mover(sprite_mover(sprite), effect_paths, sprite);
    }
}
