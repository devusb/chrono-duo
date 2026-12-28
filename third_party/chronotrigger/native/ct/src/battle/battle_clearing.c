/* The battle's state, and emptying it: all of it at the start, and single lists again and again. */
#include <string.h>

#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"
#include "battle/battle_party.h"

/* battle_flow.h */
bool enemy_kept_back[ENEMIES];
bool enemy_gone[ENEMIES];
u8 fighter_stand_in[FIGHTERS];
bool party_all_down;
u8 turn_actor, turn_kind, turn_action;
u8 chosen_target;
TargetList turn_targets, chosen_targets;
bool action_failed;
TargetList fighters_struck;
u8 turn_attacker;
bool answers_due, party_may_answer;
AttackNote last_attack_notes[FIGHTERS];
bool confusion_seen[FIGHTERS];

/* battle_attacks.h */
u8 theft_outcome;
u8 stolen_item;
bool robbed_item_left[ENEMIES], dropped_item_left[ENEMIES];
bool critical_struck, barriers_passed;
PointChange point_changes[STEPS][FIGHTERS];

/* battle_enemies.h */
EnemyTurn enemy_turns[ENEMIES];
u8 script_enemy;
u8 script_result;
u16 script_answer;
u8 script_next_step;

/* battle_party.h */
bool member_ready[MEMBERS];
Spoils spoils;
bool money_for_experience;
MemberNews member_news[MEMBERS];
SharedNews pair_news, triple_news;

#define CLEAR(variable) memset(&(variable), 0, sizeof(variable))

/*
 * @routine FD:A982 BattleClearMemory
 * @routine FD:B732 BattleClearCounters
 * WHAT IT DOES: Sets all that the battle's rules keep to what a battle begins with.
 */
void BattleClearMemory(void)
{
    unsigned i;

    CLEAR(enemy_kept_back);
    CLEAR(enemy_gone);
    CLEAR(party_all_down);
    CLEAR(turn_actor);
    CLEAR(turn_kind);
    CLEAR(turn_action);
    CLEAR(action_failed);
    CLEAR(turn_attacker);
    CLEAR(answers_due);
    CLEAR(party_may_answer);
    CLEAR(last_attack_notes);
    CLEAR(confusion_seen);
    CLEAR(theft_outcome);
    CLEAR(stolen_item);
    CLEAR(robbed_item_left);
    CLEAR(dropped_item_left);
    CLEAR(critical_struck);
    CLEAR(barriers_passed);
    CLEAR(script_enemy);
    CLEAR(script_result);
    CLEAR(script_answer);
    CLEAR(script_next_step);
    CLEAR(member_ready);
    CLEAR(spoils);
    CLEAR(money_for_experience);
    CLEAR(member_news);
    CLEAR(pair_news);
    CLEAR(triple_news);
    CLEAR(battle_action);
    CLEAR(any_enemy_falls);
    CLEAR(enemy_falls);
    CLEAR(fighter_wanted_moves);
    CLEAR(enemy_aims);
    CLEAR(member_techs_locked);
    CLEAR(item_won_waits);
    CLEAR(items_won);
    CLEAR(stands_watching);
    CLEAR(escape_effort);
    CLEAR(battle_waits);
    CLEAR(defeat_shown);
    CLEAR(battle_frames);

    BattleClearResults();
    BattleClearShownResults();
    BattleTargetClearLists();
    fighters_struck = turn_targets;
    chosen_target = FIGHTER_NONE;
    battle_action.partners[0] = battle_action.partners[1] = FIGHTER_NONE;
    for (i = 0; i < ENEMIES; i++) {
        enemy_turns[i] = (EnemyTurn){ .part_begun = PART_NONE, .target = FIGHTER_NONE };
    }
    for (i = 0; i < MEMBERS; i++) {
        member_orders[i] = (MemberOrder){ .partners = { FIGHTER_NONE, FIGHTER_NONE } };
    }
    memset(command_queue.members, FIGHTER_NONE, sizeof command_queue.members);
    command_queue.length = 0;
}

/*
 * @routine FD:ACEE BattleClearShownResults
 * WHAT IT DOES: Empties the list of numbers shown over the fighters.
 */
void BattleClearShownResults(void)
{
    CLEAR(shown_points);
}

/*
 * @routine FD:ACFD BattleClearResults
 * WHAT IT DOES: Empties the battle's own list of losses and gains.
 */
void BattleClearResults(void)
{
    CLEAR(point_changes);
}

/*
 * @routine FD:AD09 BattleClearCommandLists
 * WHAT IT DOES: Marks every place in the lists of the party's techniques as empty.
 */
void BattleClearCommandLists(void)
{
    unsigned member, entry;

    for (member = 0; member < MEMBERS; member++) {
        for (entry = 0; entry < TECHNIQUE_ENTRIES; entry++) {
            technique_menu[member][entry] = (TechniqueEntry){
                .number = TECHNIQUE_NONE,
                .costs = { COST_NONE, COST_NONE, COST_NONE },
                .partners = { FIGHTER_NONE, FIGHTER_NONE },
            };
        }
    }
}
