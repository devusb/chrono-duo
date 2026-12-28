/*
 * battle_attacks.h: what an attack, a technique or an item does to those it strikes, worked out before anything of it
 * is seen: into point_changes, which BattleEnterPoints then takes off the fighters' points, and into shown_points,
 * which the display shows. And the states: how they are given, how long they last, how they end.
 *
 * None of this waits but what plays an action in between (state_timers.c, and the miss of action_targets.c).
 */
#ifndef CT_BATTLE_ATTACKS_H
#define CT_BATTLE_ATTACKS_H

#include "battle/battle_flow.h"
#include "data/battle_attacks_tables.h"

enum { MOST_DAMAGE = 9999 };

/* ---- whom it strikes (action_targets.c, target_areas.c) ---- */

/* Makes turn_targets from turn_actor, turn_kind, turn_action and chosen_target, by the action's reach and area; of an
   enemy's technique also from battle_action.partners. action_failed: it cannot be done. It waits only to show a
   member's technique that strikes nobody. */
Flow BattleChooseActionTargets(void);

/* ---- the attack in hand ---- */

/* One step of an action, as it goes from target to target. It lives as long as the routine that works the action out
   (BattleMemberTechnique, BattleEnemyTechnique, BattleItemHeal and on), which hands it down. */
typedef struct Attack {
    u8 actor;
    u8 target;                          /* the one of turn_targets it is at now. They are gone through from the last to
                                           the first */
    AttackStep step;                    /* with what the technique says for all its steps: always_hits,
                                           strikes_every_kind */
    u8 effect;                          /* number in added_effects, 0 none */
    AttackNote note;                    /* goes to each target's last_attack_notes. Its elements are the attack's */
    u8 part;                            /* the step of the action: its place in point_changes */
    u8 page;                            /* its place in shown_points */
    u32 points;                         /* the damage or the healing in hand */
    u32 whole;                          /* all that this step has done so far */
    bool misses;                        /* how it came out for the last target */
    bool does_good;                     /* the target takes in this element: the damage becomes a gain */
} Attack;

/* Carries out the step by its kind, on all of turn_targets: a table of the routines of attack_kinds.c. */
void BattleStepKind(Attack *attack);

/* What a member's technique or plain attack does, all its steps: turn_actor, turn_kind, turn_action, turn_targets, and
   chosen_targets for a plain attack. False when it is not done after all: somebody has too few magic points or his
   techniques locked, or no enemy is left. battle_action gets the partners, `critical` and `second_look`, and for a
   plain attack the number of its picture. */
bool BattleMemberTechnique(void);

/* What an item does: item_uses[turn_action], by its kind. */
void BattleItemHeal(void);
void BattleItemCure(void);
void BattleItemState(void);

/* How a theft came out, set anew by each technique of a member. */
typedef enum TheftOutcome { THEFT_NONE, THEFT_MISSED, THEFT_NOTHING_LEFT, THEFT_ITEM } TheftOutcome;
extern u8 theft_outcome;                /* $7EB3BF */
extern u8 stolen_item;
/* What each enemy still has on him; set at the start, whatever he is. */
extern bool robbed_item_left[ENEMIES], dropped_item_left[ENEMIES];

/* ---- marks that outlast an action ---- */

/* $7EAE9B: the last critical blow is still to be felt. Only a member's plain attack and an enemy's action take the
   mark away, so that a technique behind such a blow, whoever struck it, is a critical one for the weapons that go by
   it. Kept as part of the balance. battle_action.critical is for the picture of one action. */
extern bool critical_struck;
/* $7EB1FC bit 0: an effect has left somebody one hit point. From then on no barrier lessens any damage until the battle
   is over. Kept as part of the balance. */
extern bool barriers_passed;

/* ---- the results (damage_lists.c) ---- */

/* What each step of an action takes from each fighter's points; a gain is below 0. */
typedef struct PointChange { s32 loss; bool of_magic; bool without_effect; } PointChange;
extern PointChange point_changes[STEPS][FIGHTERS];      /* $7EB328 */
void BattleEnterResult(u8 part, u8 fighter, s32 loss, bool of_magic);
void BattleShowPoints(u8 page, u8 fighter, u32 points, PointsKind kind);    /* up to MOST_DAMAGE, into shown_points */
void BattleAddUpResults(u8 more);       /* so many pages behind the first are added to it, and shown as one */
/* Takes point_changes off the fighters' points; who has none left has fallen, and an enemy leaves what he has. The list
   is empty after it. */
void BattleEnterPoints(void);

/* ---- states (states_given.c, states_cleared.c, state_timers.c) ---- */

void BattleEndPartyStates(void);        /* all but having fallen */
void BattleLiftTheFallen(void);         /* that too */

/* What state_timers.c does when a clock ran out; battle_main.c has them in a table. */
Flow BattleTimerStop(void);
Flow BattleTimerPoison(void);
Flow BattleTimerSlow(void);
Flow BattleTimerHaste(void);
Flow BattleTimerNimble(void);
Flow BattleTimerFirstBarrier(void);
Flow BattleTimerLosePoint(void);
Flow BattleTimerGainMagicPoints(void);
Flow BattleTimerSecondBarrier(void);

/* Plays one of the techniques that are only pictures (fighters.h), and settles what is in point_changes. */
Flow BattleShowMessage(u8 technique);

/* ---- between the files of the attacks ---- */

/* One who stands, by chance: a number as BattleRandomBetween draws it, again and again until somebody stands there. In
   a battle that plays by itself it is the first who stands. FIGHTER_NONE when nobody does. */
u8 draw_who_stands(u8 end, u8 low);     /* action_targets.c */
u8 BattleStandInForTarget(u8 target);   /* himself as long as he stands */
/* Whom an area of strike_areas holds, laid from turn_actor, those who take part, and chosen_target: area_found. */
void BattleFindInStrikeArea(u8 area);   /* target_areas.c */

/* A tenth, rounded as the battle's rules have it: now and then one less. */
static inline u32 tenth_of(u32 number)
{
    u32 share = number >> 6, tenth = (number >> 3) - share;

    share >>= 1;
    tenth -= share;
    return tenth - (share >> 3);
}

void BattleWakeTarget(u8 target);       /* attack_strength.c: sleep and confusion end, and his wait begins anew */
/* The strength of a strike, and what a number by chance adds to the damage behind the defence. It wakes the target. */
u32 BattleAttackStrength(const Attack *attack, u32 *spread);
u32 BattleTargetDefence(const Attack *attack);      /* up to 255 */

bool BattleEnemyShrugsOff(const Attack *attack);    /* hit_chance.c: he is of a kind that it does nothing to */
bool BattleHitRoll(const Attack *attack);

void BattleDamageTarget(Attack *attack, u32 strength, u32 spread, u32 defence);     /* damage_lists.c */
/* It missed, or did nothing to a target who is spared. */
void BattleEnterMiss(Attack *attack, bool spared);

void BattleAddedEffects(Attack *attack);            /* attack_effects.c: on `points`: the step's, then the weapon's */
bool BattleEffectChance(const Attack *attack);      /* a theft: it is the better of the two things */

/* Gives the target points: `rate` times `figure`, or all with HEALS_ALL; `heals` has HEALS_HP, HEALS_MP. */
void BattleGiveBackPoints(const Attack *attack, u8 heals, u8 figure, u8 rate);      /* healing.c */
void BattleDrain(const Attack *attack, bool of_magic, u8 page);

/* Unless he is guarded against it, of which nothing is said. STATE_ROW_NONE does nothing. */
void BattleGiveState(u8 target, u8 row, u8 bits);   /* states_given.c */
void BattleWeaponState(const Attack *attack);       /* the state of a strike, by its chance */
void BattleClearStates(u8 target, bool lifts_fallen);       /* states_cleared.c */

void BattleStealItem(const Attack *attack);         /* item_theft.c: theft_outcome */

#endif
