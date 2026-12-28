/* The actions of the enemies' scripts that change who is in the battle, or only count. */
#include "battle/battle_enemies.h"
#include "btlgfx/btlgfx.h"

/* Has the display play one of the enemies' techniques as a picture alone. */
static void order_picture(u8 number)
{
    battle_action.actor = turn_actor;
    battle_action.kind = ACTION_TECHNIQUE;
    battle_action.number = number;
}

/* The first enemy of a kind who is kept back for the acting one, or for nobody but himself; FIGHTER_NONE. */
static u8 find_replacement(u8 kind)
{
    u8 fighter;

    for (fighter = FIRST_ENEMY; fighter < FIGHTERS; fighter++) {
        u8 pair = fighter_stand_in[fighter];

        if (who_takes_part[fighter] == kind && who_stands[fighter] != kind && (pair == fighter || pair == turn_actor)
            && enemy_kept_back[fighter - FIRST_ENEMY]) {
            return fighter;
        }
    }
    return FIGHTER_NONE;
}

/* The new enemy comes in, the acting one goes and is kept back; each remembers the other's place. */
static void change_places(u8 comes)
{
    u8 pair = fighter_stand_in[comes];

    who_stands[comes] = who_takes_part[comes];
    enemy_kept_back[comes - FIRST_ENEMY] = false;
    fighter_stand_in[comes] = fighter_stand_in[turn_actor];
    who_stands[turn_actor] = WHO_NONE;
    enemy_kept_back[turn_actor - FIRST_ENEMY] = true;
    fighter_stand_in[turn_actor] = pair;
}

/*
 * @routine C1:9B8D BattleScriptReplace
 * WHAT IT DOES: The enemy gives up his place to another one who was kept back, as when he changes his shape.
 * HOW: The other one comes with a fresh record or takes over the hit points the first one has left. Only one who is
 * paired with this enemy, or with nobody, comes. If there is none nothing is done.
 */
Flow BattleScriptReplace(const ScriptAction *action)
{
    u8 comes = find_replacement(action->called);

    FLOW_ENTER_PLAIN();
    order_picture(action->number);
    script_next_step = SCRIPT_SHOWS;
    if (comes == FIGHTER_NONE) {
        script_result = SCRIPT_NOTHING_TO_DO;
        return flow_done();
    }
    change_places(comes);
    aim_at(comes);
    BattleOrderMainTarget();
    if (action->comes_with == COMES_WITH_LEFT) {
        fighters[comes].hp = fighters[turn_actor].hp;
    } else {
        BattleMakeEnemyRecord(comes - FIRST_ENEMY);
    }
    return flow_done();
}

/*
 * @routine C1:9CB3 BattleScriptDie
 * WHAT IT DOES: The enemy makes an end of himself, with a picture and perhaps a last word.
 * HOW: He has no hit points left, gets the mark of the fallen, and is taken off both lists, so nobody can bring him
 * back.
 */
Flow BattleScriptDie(const ScriptAction *action)
{
    enum { DIES, SPEAKS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == DIES) {
        BattleTargetClearLists();
        order_picture(action->number);
        fighters[turn_actor].hp = 0;
        fighters[turn_actor].states[ROW_FALLEN] |= STATE_FALLEN;
        who_stands[turn_actor] = who_takes_part[turn_actor] = WHO_NONE;
        aim_at(turn_actor);
        BattleOrderMainTarget();
        script_next_step = SCRIPT_SHOWS;
        step->at = SPEAKS;
    }
    if (action->line != 0 && BattleGfxEnemySpeech(action->line) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C1:9DCE BattleScriptCounters
 * WHAT IT DOES: The enemy's own counter goes up by one, or back to 0, and he may say something.
 */
Flow BattleScriptCounters(const ScriptAction *action)
{
    enum { COUNTS, SPEAKS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == COUNTS) {
        u8 *counter = &enemy_turns[script_enemy].counter;

        *counter = action->kind == ACTION_COUNT_UP ? *counter + 1 : 0;
        script_next_step = SCRIPT_GOES_ON;
        step->at = SPEAKS;
    }
    if (action->line != 0 && BattleGfxEnemySpeech(action->line) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C1:9E78 BattleScriptRaiseEnemies
 * @routine C1:A396 BattleScriptRaiseFriends
 * WHAT IT DOES: All fallen enemies come back, and the enemy may change figures of his own and say something.
 * HOW: Those who were kept back stay so. Each one gets a new record and starts his script anew.
 */
Flow BattleScriptRaiseEnemies(const ScriptAction *action)
{
    enum { RAISES, SPEAKS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == RAISES) {
        BattleTargetClearLists();
        BattleChangeStat(action);
        BattleEnemyBringsBack(action->comes_with);
        order_picture(action->number);
        BattleOrderMainTarget();
        BattleOrderOtherTargets();
        script_next_step = SCRIPT_SHOWS;
        step->at = SPEAKS;
    }
    if (action->line != 0 && BattleGfxEnemySpeech(action->line) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}
