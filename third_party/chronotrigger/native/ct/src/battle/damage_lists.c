/* damage_lists.c: the lists of results: what an attack takes from or gives to each fighter, for the battle and for the
   numbers shown, and entering it in the fighters' points at the end. */
#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"
#include "battle/battle_party.h"

/*
 * @routine C1:EBF8 BattleEnterResult
 * WHAT IT DOES: Enters what a fighter loses or gains in the battle's own list.
 */
void BattleEnterResult(u8 part, u8 fighter, s32 loss, bool of_magic)
{
    point_changes[part][fighter] = (PointChange){ .loss = loss, .of_magic = of_magic };
}

/*
 * @routine C1:DE6F BattleShowPoints
 * WHAT IT DOES: Enters points in the list that is shown.
 */
void BattleShowPoints(u8 page, u8 fighter, u32 points, PointsKind kind)
{
    shown_points[page][fighter] = (ShownPoints){
        .points = (u16)(points < MOST_DAMAGE ? points : MOST_DAMAGE), .kind = (u8)kind,
    };
}

/* What a barrier of the target's leaves of the damage: seven tenths. Only one of them counts, and none at all from the
   first time on that an effect has left somebody one hit point. */
static void lessen_by_barrier(Attack *attack)
{
    u8 barriers = states_of(&fighters[attack->target], ROW_BARRIERS);

    if (barriers_passed) {
        return;
    }
    if ((!attack->step.past_barrier && (barriers & STATE_BARRIER))
        || (!attack->step.past_shield && (barriers & STATE_SHIELD))) {
        attack->points = attack->points / 10 * 7;
    }
}

/* One who loses his last hit points: his turn is taken from him, and enemies who were after a member begin anew. */
static void strike_down(u8 fighter)
{
    unsigned enemy;

    clocks[TIMER_TURN][fighter].runs = false;
    if (is_enemy(fighter)) {
        any_enemy_falls = true;
        enemy_falls[fighter - FIRST_ENEMY] = true;
        fighter_wanted_moves[fighter] = MOVE_NONE;
        return;
    }
    for (enemy = 0; enemy < ENEMIES; enemy++) {
        if (enemy_aims[enemy] == fighter) {
            enemy_turns[enemy].part_begun = PART_NONE;
        }
    }
}

/*
 * @routine C1:DCAD BattleDamageTarget
 * @routine C1:DE0A BattleTargetStruckDown
 * @routine C1:DE3C BattleTargetSurvives
 * @routine C1:DE5B BattleShowDamage
 * WHAT IT DOES: Turns the strength of an attack and the target's defence into damage and enters it.
 * HOW: The strength times 256 less the defence, over 256, and what chance adds, at least 1. The added effects may
 * change it, one of the target's barriers lessens it, and the most is 9999. If the target takes in this element it is a
 * gain. Nothing is entered for a target without hit points.
 */
void BattleDamageTarget(Attack *attack, u32 strength, u32 spread, u32 defence)
{
    Fighter *target = &fighters[attack->target];

    target->states[ROW_AILMENTS] &= (u8)~(STATE_ASLEEP | STATE_CONFUSED);
    attack->points = (256 - defence) * strength / 256 + spread;
    if (attack->points == 0) {
        attack->points = 1;
    }
    attack->does_good = false;
    BattleAddedEffects(attack);
    lessen_by_barrier(attack);
    if (attack->points > MOST_DAMAGE) {
        attack->points = MOST_DAMAGE;
    }

    if (attack->does_good) {
        BattleEnterResult(attack->part, attack->target, -(s32)attack->points, false);
        BattleShowPoints(attack->page, attack->target, attack->points, POINTS_HP_GAIN);
        attack->whole += attack->points;
        return;
    }
    if (target->hp == 0) {
        return;
    }
    if (target->hp <= attack->points) {
        strike_down(attack->target);
    }
    BattleEnterResult(attack->part, attack->target, (s32)attack->points, false);
    BattleShowPoints(attack->page, attack->target, attack->points, POINTS_HP_LOSS);
    attack->whole += attack->points;
}

/*
 * @routine C1:E8E2 BattleEnterMiss
 * WHAT IT DOES: Enters for the target that the attack missed, or did nothing to him.
 * HOW: The step says for each of the two whether the display plays its other pictures.
 */
void BattleEnterMiss(Attack *attack, bool spared)
{
    BattleShowPoints(attack->page, attack->target, 0, POINTS_MISS);
    BattleEnterResult(attack->part, attack->target, 0, false);
    point_changes[attack->part][attack->target].without_effect = true;
    if (spared ? attack->step.second_look_spared : attack->step.second_look_miss) {
        battle_action.second_look = true;
    }
    attack->misses = true;
}

/* What all pages of one fighter come to. Gains count against losses. A miss on any of them is a miss. */
static ShownPoints add_up(u8 fighter, u8 more)
{
    s32 loss = 0;
    u8 kind = POINTS_NONE;
    unsigned page;

    for (page = 0; page <= more; page++) {
        const ShownPoints *shown = &shown_points[page][fighter];

        switch (shown->kind) {
        case POINTS_NONE:
            continue;
        case POINTS_MISS:
            return (ShownPoints){ .kind = POINTS_MISS };
        case POINTS_HP_GAIN:
        case POINTS_MP_GAIN:
            loss -= shown->points;
            break;
        default:
            loss += shown->points;
            break;
        }
        kind = shown->kind;
    }
    if (loss != 0) {
        bool of_magic = kind == POINTS_MP_GAIN || kind == POINTS_MP_LOSS;

        kind = loss > 0 ? (of_magic ? POINTS_MP_LOSS : POINTS_HP_LOSS) : (of_magic ? POINTS_MP_GAIN : POINTS_HP_GAIN);
    }
    if (loss < 0) {
        loss = -loss;
    }
    return (ShownPoints){ .points = (u16)(loss < MOST_DAMAGE ? loss : MOST_DAMAGE), .kind = kind };
}

/*
 * @routine C1:EB68 BattleAddUpResults
 * WHAT IT DOES: Adds up the parts of an action that strikes in several parts, so that one number is shown for each
 * fighter.
 */
void BattleAddUpResults(u8 more)
{
    u8 fighter;

    for (fighter = 0; fighter < FIGHTERS; fighter++) {
        shown_points[0][fighter] = add_up(fighter, more);
    }
}

/*
 * @routine C1:EC39 BattleDropMisses
 * WHAT IT DOES: Takes out of the battle's list all points of a fighter for whom any part of the action was without
 * effect. An enemy is also no longer marked as struck down.
 */
static void drop_misses(void)
{
    unsigned fighter, part;

    for (fighter = 0; fighter < FIGHTERS; fighter++) {
        bool without_effect = false;

        for (part = 0; part < STEPS; part++) {
            without_effect |= point_changes[part][fighter].without_effect;
        }
        if (!without_effect) {
            continue;
        }
        for (part = 0; part < STEPS; part++) {
            point_changes[part][fighter].loss = 0;
        }
        if (is_enemy((u8)fighter)) {
            enemy_falls[fighter - FIRST_ENEMY] = false;
            enemy_gone[fighter - FIRST_ENEMY] = false;
            any_enemy_falls = false;
            for (part = 0; part < ENEMIES; part++) {
                any_enemy_falls |= enemy_falls[part];
            }
        }
    }
}

/* What a fighter has left of his hit points or magic points, from nothing up to the most he can have. */
static u16 points_left(u8 fighter, bool of_magic, u16 points, u16 most)
{
    s32 left = points;
    unsigned part;

    for (part = 0; part < STEPS; part++) {
        if (point_changes[part][fighter].of_magic == of_magic) {
            left -= point_changes[part][fighter].loss;
        }
    }
    return (u16)(left < 0 ? 0 : left < most ? left : most);
}

/* One without hit points is down, and an enemy leaves what he has. */
static void fall(u8 fighter)
{
    u8 *fallen = &fighters[fighter].states[ROW_FALLEN];

    if ((*fallen & STATE_FALLEN) || who_stands[fighter] == WHO_NONE) {
        return;
    }
    if (is_enemy(fighter)) {
        BattleCollectSpoils(fighter);
    }
    *fallen |= STATE_FALLEN;
}

/*
 * @routine C1:EC7F BattleEnterPoints
 * WHAT IT DOES: Takes the losses and gains of an action off the fighters' hit points and magic points.
 * HOW: All are added before it is seen whether anything is left, whether the fighter stands or not: a member who comes
 * back by himself gets his points here. If the first part is of magic points, the hit points are left alone. Of one
 * without hit points the magic points stay as they are.
 */
void BattleEnterPoints(void)
{
    u8 fighter;

    drop_misses();
    for (fighter = 0; fighter < FIGHTERS; fighter++) {
        Fighter *who = &fighters[fighter];

        if (!point_changes[0][fighter].of_magic) {
            who->hp = points_left(fighter, false, who->hp, who->hp_most);
            if (who->hp == 0) {
                fall(fighter);
                continue;
            }
        }
        who->mp = points_left(fighter, true, who->mp, who->mp_most);
    }
    BattleClearResults();
}
