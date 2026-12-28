/* The enemies' scripts, step by step: the next action of the part that holds is prepared, then carried out. */
#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"

/*
 * @routine C1:8C09 BattleScriptPrepareAll
 * WHAT IT DOES: Finds for every enemy the part of his script that holds now, unless his next action is still ready.
 * HOW: Goes through the eight places. A place without an enemy is passed over, but one who is kept back is prepared.
 */
void BattleScriptPrepareAll(void)
{
    for (script_enemy = 0; script_enemy < ENEMIES; script_enemy++) {
        EnemyTurn *turn = &enemy_turns[script_enemy];

        turn->result = SCRIPT_HOLDS;
        if ((enemy_kept_back[script_enemy] || who_stands[FIRST_ENEMY + script_enemy] != WHO_NONE) && !turn->ready) {
            BattleScriptFindPart();
        }
    }
    script_enemy = 0;
}

/* The action of the part that comes next for script_enemy, and which part that is, as he goes through it. */
static u16 next_in_part(const ScriptPart *part, u16 number)
{
    EnemyTurn *turn = &enemy_turns[script_enemy];
    bool goes_on = turn->part_begun == number && turn->next_action < part->first_action + part->actions;

    turn->part_begun = number;
    if (!goes_on || script_actions[part->first_action].kind == ACTION_ONE_OF_FOUR) {
        return part->first_action;
    }
    return turn->next_action;
}

/*
 * @routine C1:8C3E BattleScriptConditionHolds
 * @routine C1:8C63 BattleScriptFindAction
 * @routine C1:8C90 BattleScriptGoOnAt
 * @routine C1:8C9D BattleScriptTakeNextAction
 * @routine C1:8CB2 BattleScriptTakeFirstAction
 * @routine C1:8CD6 BattleScriptTakeAnswer
 * @routine C1:8CE0 BattleScriptCheckAction
 * WHAT IT DOES: Decides which action of the part comes next, and tests whether it can be done.
 * HOW: An answer to a hit always starts with the part's first action, and leaves the enemy's own place in his script as
 * it is. So does a part other than the last one begun. Otherwise the script goes on where it stopped, behind the last
 * action with the first again; but a part that starts with the drawing of one action out of four draws each time.
 */
bool BattleScriptMakeReady(u16 number)
{
    const ScriptPart *part = &script_parts[number];
    EnemyTurn *turn = &enemy_turns[script_enemy];
    u16 *place = answers_due ? &script_answer : &turn->next_action;
    u16 action;

    action = answers_due ? part->first_action : next_in_part(part, number);
    if (part->actions == 0) {
        *place = NO_SCRIPT_ACTION;
        return true;
    }
    if (script_actions[action].kind == ACTION_ONE_OF_FOUR) {
        action = BattleActionCheckRandom(action);
    }
    *place = action;
    if (!BattleScriptActionCheck(&script_actions[action])) {
        return false;
    }
    if (!answers_due) {
        turn->ready = true;
    }
    return true;
}

/* A member who still stands, at random: the target when the first choice is gone. FIGHTER_NONE if there is none. */
static u8 any_member(void)
{
    enum { DRAWS_TO = 0x30, DRAWS_EACH = 0x10 };
    u8 member;

    for (member = 0; who_stands[member] == WHO_NONE; member++) {
        if (member == MEMBERS - 1) {
            return FIGHTER_NONE;
        }
    }
    do {
        member = BattleRandomBetween(DRAWS_TO, 0) / DRAWS_EACH;
    } while (who_stands[member] == WHO_NONE);
    return member;
}

/* Whether the enemy who acts can still be shown doing it. One who is about to fall has his last action. */
static bool enemy_still_able(void)
{
    const Fighter *fighter = &fighters[turn_actor];

    if (!enemy_falls[turn_actor - FIRST_ENEMY] && (fighter->states[ROW_FALLEN] & STATE_FALLEN)) {
        return false;
    }
    return !(fighter->states[ROW_AILMENTS] & (STATE_STOPPED | STATE_ASLEEP));
}

/* Aims the attack or technique and works out what it does. False when it is not to be shown. *answered: it struck an
   enemy, and may be answered. */
static bool aim_action(const ScriptAction *action, bool *answered)
{
    bool technique = action->kind == ACTION_USE_TECHNIQUE;
    u8 target = turn_targets.count == 0 ? FIGHTER_NONE : turn_targets.fighters[0];

    battle_action.actor = turn_actor;
    battle_action.kind = technique ? ACTION_TECHNIQUE : ACTION_ATTACK;
    battle_action.number = action->number;

    if (is_enemy(target) && who_stands[target] == WHO_NONE) {
        fighter_wanted_moves[turn_actor] = MOVE_STANDS;
        return false;
    }
    if (target == FIGHTER_NONE || who_stands[target] == WHO_NONE) {
        target = any_member();
        if (target == FIGHTER_NONE) {
            return false;
        }
        turn_targets.fighters[0] = target;
    }
    chosen_targets.fighters[0] = target;
    BattleOrderMainTarget();
    if (technique) {
        BattleEnemyTechnique();
    } else {
        BattleEnemyAttack();
    }
    *answered = is_enemy(target) && !(technique && (enemy_techniques[turn_action].elements & SORT_UNANSWERED));
    return chosen_targets.count != 0 && enemy_still_able();
}

/* What is left when the action is over, or came to nothing. */
static void end_action(bool answered)
{
    enemy_turns[script_enemy].ready = false;
    BattleClearShownResults();
    if (answered) {
        answers_due = true;
    }
}

/* The action that is ready for script_enemy; NO_SCRIPT_ACTION when he has to begin his script anew. */
static u16 action_that_is_ready(void)
{
    if (answers_due) {
        return script_answer;
    }
    stands_watching[turn_actor] = false;
    return enemy_turns[script_enemy].part_begun == PART_NONE ? NO_SCRIPT_ACTION
                                                             : enemy_turns[script_enemy].next_action;
}

/*
 * @routine C1:8CF9 BattleScriptRunAction
 * WHAT IT DOES: Carries out the prepared action of an enemy's script, shows it, and moves the script on.
 * HOW: The order for the display is cleared. The action's routine says what it left: an attack or technique, which is
 * aimed here, only a picture, or nothing. If the target is gone, another member is drawn; if it was another enemy, the
 * turn is lost. The enemy is not shown acting if he fell, was stopped or fell asleep meanwhile. When the target is an
 * enemy, the enemies are asked for their answers, unless the technique is one that nobody answers.
 */
Flow BattleScriptRunAction(void)
{
    enum { START, ACTS, SHOWS };
    struct { u16 action; bool answered; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == START) {
        script_result = SCRIPT_HOLDS;
        turn_actor = FIRST_ENEMY + script_enemy;
        battle_action = (BattleAction){
            .partners = { FIGHTER_NONE, FIGHTER_NONE },
            .main_target = FIGHTER_NONE,
        };
        critical_struck = false;
        k->action = action_that_is_ready();
        if (k->action == NO_SCRIPT_ACTION) {
            end_action(false);
            return flow_done();
        }
        step->at = ACTS;
    }
    if (step->at == ACTS) {
        const ScriptAction *action = &script_actions[k->action];

        if (BattleScriptAction(action) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (script_result != SCRIPT_HOLDS
            || (script_next_step == SCRIPT_STRIKES && !aim_action(action, &k->answered))) {
            end_action(k->answered);
            return flow_done();
        }
        step->at = SHOWS;
    }
    if (script_next_step != SCRIPT_GOES_ON && BattleShowActionAndSettle() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    if (!answers_due) {
        enemy_turns[script_enemy].next_action = k->action + 1;
    }
    end_action(k->answered);
    return flow_done();
}

/* The routine of each kind. That one of four is drawn is done when the action is made ready. */
Flow BattleScriptAction(const ScriptAction *action)
{
    static ActionRoutine *const routines[SCRIPT_ACTION_KINDS] = {
        [ACTION_WALK] = BattleScriptWalkOn, [ACTION_ATTACK_TARGET] = BattleScriptAttack,
        [ACTION_USE_TECHNIQUE] = BattleScriptTechnique, [ACTION_ONE_OF_FOUR] = BattleScriptWalkOn,
        [ACTION_REPLACE] = BattleScriptReplace, [ACTION_DIE] = BattleScriptDie,
        [ACTION_CHANGE] = BattleScriptChangeOwnStats, [ACTION_COUNT_UP] = BattleScriptCounters,
        [ACTION_COUNT_FROM_ZERO] = BattleScriptCounters, [ACTION_RAISE] = BattleScriptRaiseEnemies,
    };

    return routines[action->kind](action);
}
