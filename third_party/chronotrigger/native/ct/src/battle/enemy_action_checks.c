/* What is tested or set up for each action of an enemy's script when it is prepared, before the enemy's turn comes. */
#include "battle/battle_enemies.h"

/* Whether an enemy who moves so goes by where somebody else is. */
static bool move_goes_by_somebody(u8 move)
{
    switch (move) {
    case MOVE_WITHIN_32:
    case MOVE_WITHIN_64:
    case MOVE_WITHIN_4:
    case MOVE_TO_DISTANCE:
    case MOVE_CHARGE:
    case MOVE_ALONG_Y:
    case MOVE_ALONG_X:
    case MOVE_ORBIT_STANDING:
    case MOVE_ORBIT_WIDE:
    case MOVE_ORBIT_FLYING:
    case MOVE_KEEPS_AWAY:
        return true;
    default:
        return false;
    }
}

static void start_walk(u8 move, u8 aim)
{
    fighter_wanted_moves[FIRST_ENEMY + script_enemy] = move;
    enemy_aims[script_enemy] = aim;
}

/*
 * @routine C1:9810 BattleActionCheckWalk
 * WHAT IT DOES: Prepares a walk: the enemy starts it at once.
 * HOW: Of several targets he goes by the first. Without one he can still move about by himself, and then goes by his
 * own place.
 */
static bool check_walk(const ScriptAction *action)
{
    BattleTargetByNumber(action->who);
    if (chosen_targets.count != 0) {
        start_walk(action->move, chosen_targets.fighters[0]);
        return true;
    }
    if (move_goes_by_somebody(action->move)) {
        return false;
    }
    start_walk(action->move, FIRST_ENEMY + script_enemy);
    return true;
}

/*
 * @routine C1:983A BattleActionCheckStrike
 * WHAT IT DOES: Prepares an attack or a technique: its target is chosen now.
 * HOW: Of several targets it is the first in the order that was drawn for the battle, which may have none of them
 * (first_drawn_target). For an attack the enemy starts to walk to him; for a technique the target is kept until the
 * enemy's turn. Without a target there is nothing to do.
 */
static bool check_strike(const ScriptAction *action)
{
    u8 target;

    BattleTargetByNumber(action->who);
    target = chosen_targets.count == 1 ? chosen_targets.fighters[0] : first_drawn_target();
    if (target == FIGHTER_NONE) {
        return false;
    }
    if (action->kind == ACTION_USE_TECHNIQUE) {
        enemy_turns[script_enemy].target = target;
    } else {
        start_walk(action->move, target);
    }
    return true;
}

/*
 * @routine C1:98C5 BattleActionCheckRandom
 * WHAT IT DOES: One of the four actions that follow is drawn, each with the same chance.
 */
u16 BattleActionCheckRandom(u16 action)
{
    enum { EACH_IN_100 = 25 };

    return (u16)(action + 1 + BattleRandomBetween(100, 0) / EACH_IN_100);
}

/*
 * @routine C1:9981 BattleActionCheckRaise
 * WHAT IT DOES: Prepares the bringing back of enemies: tests whether there is anybody to bring back.
 */
static bool check_raise(void)
{
    u8 enemy;

    for (enemy = 0; enemy < ENEMIES; enemy++) {
        if (enemy_can_come_back(enemy)) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C1:9962 BattleActionCheckReplace
 * @routine C1:9979 BattleActionCheckSetFigure
 * @routine C1:99B4 BattleActionCheckAlways
 * WHAT IT DOES: Makes an action ready, by its kind. All but those that need somebody can always be done.
 */
bool BattleScriptActionCheck(const ScriptAction *action)
{
    switch (action->kind) {
    case ACTION_WALK:
        return check_walk(action);
    case ACTION_ATTACK_TARGET:
    case ACTION_USE_TECHNIQUE:
        return check_strike(action);
    case ACTION_RAISE:
        return check_raise();
    default:
        return true;
    }
}
