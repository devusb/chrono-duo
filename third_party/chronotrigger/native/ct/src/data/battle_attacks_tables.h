/*
 * battle_attacks_tables.h: what attacks do: the steps that techniques and blows are made of, the enemies' techniques
 * and blows, the effects that come with a step or with a weapon, and the areas on the ground that are struck.
 */
#ifndef CT_BATTLE_ATTACKS_TABLES_H
#define CT_BATTLE_ATTACKS_TABLES_H

#include "data/items_tables.h"

/* ---- steps ---- */

typedef enum StepKind {
    STEP_HEAL, STEP_CURE, STEP_GIVE_STATE, STEP_STRIKE,
    STEP_DRAIN = 5, STEP_STEAL,
    STEP_HEAL_FOR_LIFE,                 /* heals, and takes all the hit points of the one who does it */
    STEP_STRIKE_AGAIN,                  /* a strike, `times` times */
    STEP_KINDS
} StepKind;

/* What the strength of a strike comes from (attack_strength.c). */
typedef enum StrengthKind {
    STRENGTH_NONE,
    STRENGTH_FROM_POWER, STRENGTH_FROM_ACCURACY,        /* with the weapon's */
    STRENGTH_FROM_MAGIC,                /* and level */
    STRENGTH_FROM_ATTACK,               /* an enemy's one figure for blows */
    STRENGTH_FROM_FISTS,                /* power and the square of the level */
    STRENGTH_FROM_LOST_LIFE,
    STRENGTH_KINDS
} StrengthKind;

enum { ALL_POINTS = 0x0F };             /* AttackStep.strength of what heals: up to the most there can be */

typedef struct AttackStep {
    u8 kind;                            /* StepKind */
    /* what heals, cures and drains */
    u8 heals;                           /* HEALS_HP, HEALS_MP: which points */
    u8 strength;                        /* times the attacker's magic; of a drain, twentieths of what the target has */
    bool lifts_fallen, cures_and_heals; /* of STEP_CURE */
    /* what gives a state, or steals */
    u8 state_row, state_bits;           /* a strike can give one too, when it hits; else STATE_ROW_NONE */
    u8 chance;                          /* in 100, of the state or the theft */
    u8 magic_divisor;                   /* of STEP_GIVE_STATE: the attacker's magic over this is added to it; 0
                                           nothing */
    /* what strikes */
    u8 times;                           /* of STEP_STRIKE_AGAIN */
    u8 strength_kind;                   /* StrengthKind */
    u8 power;
    u8 accuracy_field, evasion_field;   /* FighterField: the attacker's and the target's figure that say whether it
                                           hits */
    u8 defence_field;                   /* FighterField: the target's figure that lessens it; FIELD_NONE */
    u8 defence_quarters;                /* so much of it counts, 0 all */
    bool always_hits;
    bool strikes_every_kind;            /* else it does nothing to those of spared_kinds */
    u8 spared_kinds;                    /* of Fighter.kind_bits */
    bool past_shield, past_barrier;     /* that state of the target's does not lessen it */
    bool weapon_effect_too;             /* the effect of the attacker's weapon comes with it */
    bool second_look_miss;              /* the display plays its other pictures when it misses */
    bool second_look_spared;            /* and when it does nothing to the target */
} AttackStep;
enum { ATTACK_STEPS = 69 };
extern const AttackStep *attack_steps;  /* the party's: TechniqueRecord.steps */

/* ---- what the enemies do ---- */

enum {                                  /* the sort of an attack, in `elements` besides ELEMENT_BITS */
    SORT_UNANSWERED = 0x08,             /* nobody answers it */
    SORT_BLOW = 0x04, SORT_MAGIC = 0x02, SORT_FROM_AFAR = 0x01
};
typedef struct EnemyAttack {
    AttackStep step;
    u8 effect;                          /* number in added_effects, 0 none */
    u8 elements;
    u8 reach;                           /* TargetReach; of a blow always REACH_ONE_ENEMY */
    u8 area;                            /* number in strike_areas, 0 none */
    bool special;                       /* the enemies' scripts tell it apart from other techniques */
} EnemyAttack;
enum { ENEMY_TECHNIQUES = 255, ENEMY_BLOWS = 22 };
extern const EnemyAttack *enemy_techniques;
extern const EnemyAttack *enemy_blows;

/* ---- added effects ---- */

typedef enum EffectKind {
    EFFECT_NONE,
    EFFECT_CRITICAL,                    /* times `times`, by the attacker's critical chance */
    EFFECT_SCALE,                       /* times `times`, over `over` */
    EFFECT_AGAINST_KIND,                /* the same, for those of `kinds` */
    EFFECT_FOR_THE_FALLEN, EFFECT_BY_CLOCK,
    EFFECT_RANDOM_STATE,
    EFFECT_STATE_FOR_KIND,              /* `bits` of ROW_AILMENTS by `chance`, for those of `kinds` */
    EFFECT_STATE,                       /* `bits` of ROW_AILMENTS by `chance` */
    EFFECT_ALL_BUT_ONE,                 /* leaves one hit point, by `chance` */
    EFFECT_ELEMENT,
    EFFECT_SCALE_AND_ELEMENT,
    EFFECT_BETTER_LOOT,                 /* a theft: by `chance` the better of the two things */
    EFFECT_HALVE_LIFE,                  /* by `chance` */
    EFFECT_CLEAR_BITS,                  /* `bits` of `field` */
    EFFECT_LAST_FIGURE,                 /* times the last figure of the attacker's hit points, over `over` */
    EFFECT_FELLS_ATTACKER, EFFECT_FELLS_TARGET,
    EFFECT_FELL,                        /* by `chance`, those who can be felled so */
    EFFECT_CRITICAL_DOUBLED, EFFECT_CRITICAL_MOST,      /* for one that is critical: twice as much, or 9999 */
    EFFECT_KINDS
} EffectKind;
typedef struct AddedEffect {
    u8 kind;                            /* EffectKind */
    u8 chance;                          /* in 100 */
    u8 times, over;
    u8 kinds;                           /* of Fighter.enemy_kind */
    u8 field, bits;                     /* FighterField */
} AddedEffect;
enum { ADDED_EFFECTS = 57 };
extern const AddedEffect *added_effects;

/* ---- areas ---- */

/* Who an area is laid from: the first or second of those who take part, the target, the one who acts. */
typedef enum AreaMiddle { MIDDLE_FIRST, MIDDLE_TARGET, MIDDLE_SECOND, MIDDLE_ACTOR } AreaMiddle;
typedef struct StrikeArea {
    u8 shape;                           /* AreaShape (battle/fighters.h). A line goes from `middle` to the target; a
                                           triangle lies between first, target and second */
    u8 middle;                          /* AreaMiddle */
    u8 size;                            /* as SearchArea.size */
    bool ends_at_target;                /* a line: else it goes on for ever */
} StrikeArea;
enum { STRIKE_AREAS = 12 };
extern const StrikeArea *strike_areas;  /* 0 is none */

#endif
