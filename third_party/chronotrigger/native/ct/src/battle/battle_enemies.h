/*
 * battle_enemies.h: the enemies: their records, and the scripts they fight by (data/battle_enemies_tables.h).
 *
 * Behind each turn every enemy who has no action ready looks for the first part of his script that holds
 * (BattleScriptPrepareAll): its next action is made ready, which chooses its target and starts his walk there. When his
 * wait is over he does it (BattleScriptRunAction). One who was struck goes through his parts for answers instead, at
 * once (battle_turns.c).
 */
#ifndef CT_BATTLE_ENEMIES_H
#define CT_BATTLE_ENEMIES_H

#include "battle/battle_flow.h"
#include "data/battle_enemies_tables.h"

/* ---- the records (enemy_records.c) ---- */

/* Empties all fighters' records, and lists who is in the battle: who_takes_part, who_stands, member_place_of,
   enemy_kept_back. */
void BattleListFighters(void);
void BattleMakeEnemyRecord(u8 enemy);   /* fighters[FIRST_ENEMY + enemy], of the kind that who_takes_part has there */
/* All who have fallen come back with `comes_with` (ComesWith) of their hit points: chosen_targets. */
void BattleEnemyBringsBack(u8 comes_with);
bool enemy_can_come_back(u8 enemy);     /* he fell, and is not kept back */
void BattleFellAllEnemies(void);        /* the party has run away */
void BattleNoteEnemyMarks(void);        /* enemy_gone for the field: STORY_ENEMIES_FALLEN */

/* ---- the scripts (enemy_script_run.c, enemy_script_steps.c) ---- */

typedef enum ScriptResult {
    SCRIPT_HOLDS,
    SCRIPT_FAILS,                       /* a condition does not hold */
    SCRIPT_NOTHING_TO_DO                /* the action has no target, or came to nothing */
} ScriptResult;
enum { PART_NONE = 0xFFFF };

/* Where an enemy is in his script. */
typedef struct EnemyTurn {
    bool ready;                         /* $7EB2B6: his next action is made ready, and stays so until he has done it */
    u8 result;                          /* $7EB24A: ScriptResult of the last search; only with SCRIPT_HOLDS he gets a
                                           turn */
    u16 part_begun;                     /* $7EB26B: the part, in script_parts, whose actions he goes through.
                                           PART_NONE: he begins anew, and a turn that comes before the next search is
                                           lost */
    u16 next_action;                    /* $7EB1D4: number in script_actions */
    u8 target;                          /* $7EB16E: whom the technique that is ready is for */
    u8 counter;                         /* $7EB320: for his script to count with */
} EnemyTurn;
extern EnemyTurn enemy_turns[ENEMIES];
extern u8 script_enemy;                 /* whose script it is now, 0 to 7 */
extern u8 script_result;                /* ScriptResult: what came of the part, and then of the action */
extern u16 script_answer;               /* number in script_actions: the action of an answer (answers_due) that is
                                           ready */

/* The script he goes by now: his kind's, or the one of all who are berserk or confused. */
const EnemyScript *BattleScriptOf(u8 enemy);
/* Whether all conditions of a part, a number in script_parts, hold for script_enemy, and an action of it can be made
   ready: into script_result and back. In an answer (answers_due) that is its first action, into script_answer, and his
   own place in the script stays; else it is the one behind his last, or the first of a part that he has not begun. */
ScriptResult BattleScriptTryPart(u16 part);
void BattleScriptPrepareAll(void);
/* Looks for the first part of script_enemy's own turns that holds, and makes its next action ready. */
void BattleScriptFindPart(void);
/* The next action of a part whose conditions hold: into EnemyTurn.next_action, or script_answer. False when there is
   nothing to do in it now. */
bool BattleScriptMakeReady(u16 part);
enum { NO_SCRIPT_ACTION = 0xFFFF };     /* next_action, script_answer: the part has none */
/* script_enemy does what is ready, and it is shown. script_result: SCRIPT_NOTHING_TO_DO when it came to nothing. When
   he struck enemies, answers_due is set. */
Flow BattleScriptRunAction(void);

/* The two tables by the kind of what is in the script. */
bool BattleScriptCondition(const ScriptCondition *condition);   /* enemy_conditions_*.c */
typedef bool ConditionRoutine(const ScriptCondition *condition);
ConditionRoutine BattleConditionAlways, BattleConditionHalfLife, BattleConditionInState, BattleConditionIsKind,
                 BattleConditionPointsAtMost, BattleConditionByteAtLeast, BattleConditionByteAtMost,
                 BattleConditionByteIs;                                 /* enemy_conditions_target.c */
ConditionRoutine BattleConditionWithin32, BattleConditionWithin48, BattleConditionOwnPlace;     /* _place.c */
ConditionRoutine BattleConditionHitByTechnique, BattleConditionHitByNumber, BattleConditionHitBySort,
                 BattleConditionHitByElement;                           /* _hit.c */
/* Makes the action ready (enemy_action_checks.c); false when there is no target for it. */
bool BattleScriptActionCheck(const ScriptAction *action);
/* For ACTION_ONE_OF_FOUR at `action`, a number in script_actions: that of the one that is drawn. */
u16 BattleActionCheckRandom(u16 action);
/* Does it (enemy_actions_self.c, enemy_actions_strike.c, script_stat_changes.c). What is left to be done: */
typedef enum ScriptStep { SCRIPT_STRIKES, SCRIPT_SHOWS, SCRIPT_GOES_ON } ScriptStep;
extern u8 script_next_step;             /* the attack or technique is to be aimed and worked out, then shown; only the
                                           picture is to be shown; nothing */
Flow BattleScriptAction(const ScriptAction *action);
typedef Flow ActionRoutine(const ScriptAction *action);
ActionRoutine BattleScriptWalkOn, BattleScriptAttack, BattleScriptTechnique;    /* enemy_actions_strike.c */
ActionRoutine BattleScriptReplace, BattleScriptDie, BattleScriptCounters, BattleScriptRaiseEnemies;     /* _self.c */
ActionRoutine BattleScriptChangeOwnStats;                                       /* script_stat_changes.c */
/* Makes the action's changes in the figures of turn_actor. */
void BattleChangeStat(const ScriptAction *action);

/* What an enemy's technique or blow does (enemy_actions.c): turn_action on turn_targets. */
void BattleEnemyTechnique(void);
void BattleEnemyAttack(void);

/* ---- targets (target_choice_*.c, target_lists.c) ---- */

/* Makes chosen_targets by a TargetChoice as script_enemy sees it; none: its count is 0. turn_targets are the same, and
   chosen_target is the first. */
void BattleTargetByNumber(u8 choice);
void aim_at(u8 fighter);                /* chosen_targets is he alone, and nobody for FIGHTER_NONE */
void add_target(u8 fighter);            /* one more of chosen_targets */
u8 first_drawn_target(void);            /* the first of chosen_targets in enemy_order_drawn; FIGHTER_NONE */
typedef void TargetRoutine(void);
TargetRoutine BattleTargetNobody, BattleTargetWholeParty, BattleTargetSelf, BattleTargetLastAttacker,
              BattleTargetOtherEnemies, BattleTargetAllEnemies;         /* target_choice_lists.c */
void BattleTargetEnemyPlace(u8 enemy);
TargetRoutine BattleTargetMemberByChance, BattleTargetNearestMember, BattleTargetFarthestMember,
              BattleTargetWeakestMember, BattleTargetStrongestMember, BattleTargetNearestOtherEnemy,
              BattleTargetFarthestOtherEnemy, BattleTargetWeakestEnemy,
              BattleTargetOtherEnemyByChance;                           /* target_choice_search.c */
TargetRoutine BattleTargetMemberAsleep;                                 /* target_choice_states.c */
void BattleTargetClearLists(void);      /* turn_targets and chosen_targets */

/* ---- the action that the display plays (target_lists.c) ---- */

void BattleOrderMainTarget(void);       /* battle_action.main_target from chosen_targets */
void BattleOrderOtherTargets(void);     /* and .other_targets, all behind the first */
/* Plays battle_action, and takes point_changes off the fighters' points (BattleEnterPoints). */
Flow BattleShowActionAndSettle(void);
Flow BattleShowEnemiesFall(void);       /* those of enemy_falls; not in a battle that plays by itself */

#endif
