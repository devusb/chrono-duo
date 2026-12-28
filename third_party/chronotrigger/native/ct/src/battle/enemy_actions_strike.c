/* The actions of the enemies' scripts that strike: attacks and techniques; and the walk, whose turn does nothing. */
#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"
#include "btlgfx/btlgfx.h"

/* A member of the party is struck, whose gear may answer. */
static void note_member_struck(void)
{
    if (turn_targets.count != 0 && is_member(turn_targets.fighters[0])) {
        party_may_answer = true;
    }
}

/* One fighter is the only target, in both lists. */
static void strike_only(u8 target)
{
    aim_at(target);
    turn_targets = chosen_targets;
    chosen_target = target;
}

/*
 * @routine C1:99B8 BattleScriptWalkOn
 * WHAT IT DOES: A walk: the turn itself has nothing to do, the walk is already going on.
 */
Flow BattleScriptWalkOn(const ScriptAction *action)
{
    (void)action;
    FLOW_ENTER_PLAIN();
    script_next_step = SCRIPT_GOES_ON;
    return flow_done();
}

/*
 * @routine C1:99BE BattleScriptAttack
 * WHAT IT DOES: A plain attack on the fighter the enemy has walked to: the one of his own record, or the first of all.
 */
Flow BattleScriptAttack(const ScriptAction *action)
{
    enum { ATTACK_FROM_RECORD = 1 };

    FLOW_ENTER_PLAIN();
    turn_kind = ACTION_ATTACK;
    turn_action = action->number == ATTACK_FROM_RECORD ? fighters[turn_actor].own_attack : 0;
    strike_only(enemy_aims[script_enemy]);
    note_member_struck();
    script_next_step = SCRIPT_STRIKES;
    return flow_done();
}

/* Who takes part in a technique besides: the first whom the script's choice names. */
static u8 choose_partner(u8 choice)
{
    if (choice == TARGET_NOBODY) {
        return FIGHTER_NONE;
    }
    BattleTargetByNumber(choice);
    return chosen_targets.count != 0 ? chosen_targets.fighters[0] : FIGHTER_NONE;
}

/*
 * @routine C1:9A3D BattleScriptTechnique
 * @routine C1:9A39 BattleScriptTechniqueStart
 * @routine C1:9FD2 BattleScriptSetOwnFiguresAndTechnique
 * @routine C1:A20B BattleScriptTechAndChangeOwnStats
 * WHAT IT DOES: Carries out a technique from an enemy's script, alone or with one or two others, and before it changes
 * figures of his own.
 * HOW: The target is the one kept when the action was prepared. The technique's own choice of targets then makes the
 * full list. If that fails nothing is struck and nothing said, but the changes stay.
 */
Flow BattleScriptTechnique(const ScriptAction *action)
{
    enum { START, TARGETS, SPEAKS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleChangeStat(action);
        turn_kind = ACTION_TECHNIQUE;
        turn_action = action->number;
        battle_action.partners[0] = choose_partner(action->partners[0]);
        battle_action.partners[1] = choose_partner(action->partners[1]);
        BattleTargetClearLists();
        strike_only(enemy_turns[script_enemy].target);
        script_next_step = SCRIPT_STRIKES;
        step->at = TARGETS;
        // fall through
    case TARGETS:
        if (BattleChooseActionTargets() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (action_failed) {
            script_result = SCRIPT_NOTHING_TO_DO;
            return flow_done();
        }
        chosen_targets = turn_targets;
        BattleOrderMainTarget();
        BattleOrderOtherTargets();
        note_member_struck();
        step->at = SPEAKS;
        // fall through
    case SPEAKS:
        if (action->line != 0 && BattleGfxEnemySpeech(action->line) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}
