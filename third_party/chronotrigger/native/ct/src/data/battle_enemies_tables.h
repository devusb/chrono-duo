/*
 * battle_enemies_tables.h: the kinds of enemies: what they are, what they leave behind, and the scripts they fight by.
 * What their techniques and blows do is in battle_attacks_tables.h, their names are in text_tables.h.
 */
#ifndef CT_BATTLE_ENEMIES_TABLES_H
#define CT_BATTLE_ENEMIES_TABLES_H

#include "data/items_tables.h"

enum { ENEMY_KINDS = 256 };

/* What Fighter is made from. */
typedef struct EnemyRecord {
    u16 hp;
    u8 level;
    u8 guards[3], gear_states[2];       /* Fighter's; he begins with the states he has for good */
    u8 stamina, speed, magic, accuracy, evasion, magic_defence;
    u8 attack, defence;
    u8 elements[4];
    u8 kind_bits, enemy_kind;           /* Fighter's */
    u8 own_attack;                      /* number in enemy_blows */
} EnemyRecord;
extern const EnemyRecord *enemy_records;

typedef struct EnemyLoot {
    u16 experience, money;
    u8 dropped_item, robbed_item;       /* 0 none */
    u8 technique_points;
} EnemyLoot;
extern const EnemyLoot *enemy_loot;

/* ---- scripts ---- */

/*
 * A script is a list of parts for the enemy's own turns and one for his answers to being hit. The first part whose
 * conditions all hold is taken; its actions follow one another, one for each turn.
 */

/* Whom a condition or an action is about. The enemy himself is the one whose script it is. */
typedef enum TargetChoice {
    TARGET_NOBODY,
    TARGET_WHOLE_PARTY,
    TARGET_SELF,
    TARGET_LAST_ATTACKER,               /* who struck him last */
    TARGET_MEMBER_BY_CHANCE, TARGET_NEAREST_MEMBER, TARGET_FARTHEST_MEMBER,
    TARGET_WEAKEST_MEMBER, TARGET_STRONGEST_MEMBER,     /* by the hit points they have */
    TARGET_SLEEPING_MEMBER,
    TARGET_OTHER_ENEMIES, TARGET_ALL_ENEMIES,
    TARGET_NEAREST_OTHER_ENEMY, TARGET_FARTHEST_OTHER_ENEMY, TARGET_OTHER_ENEMY_BY_CHANCE,
    TARGET_WEAKEST_ENEMY,               /* he may be it himself */
    TARGET_FIRST_ENEMY_PLACE,           /* the enemy at that place, and behind it at the other seven */
    TARGET_CHOICES = TARGET_FIRST_ENEMY_PLACE + 8
} TargetChoice;

typedef enum ScriptConditionKind {
    CONDITION_ALWAYS,
    CONDITION_HALF_LIFE,                /* who: half the hit points or less */
    CONDITION_IN_STATE,                 /* one of who: all bits `number` of the row `field` */
    CONDITION_IS_KIND,                  /* one of who: the character or kind `number` */
    CONDITION_ENEMY_PRESENT,            /* kind `number` is there; `otherwise`: is not */
    CONDITION_FEW_ENEMIES,              /* no more than `number` */
    CONDITION_COUNTER,                  /* his own counter has come to `number` */
    CONDITION_HP_AT_MOST,               /* who: `number` */
    CONDITION_FIELD_AT_LEAST, CONDITION_FIELD_AT_MOST, CONDITION_FIELD_IS,      /* who: `field` and `number` */
    CONDITION_WITHIN_32, CONDITION_WITHIN_48,   /* who is no further from him, in dots; `otherwise`: is further */
    CONDITION_NOT_ON_THE_LEFT,          /* he does not stand in the left part of the ground */
    CONDITION_HIT_BY_TECHNIQUE,         /* the last hit: any technique that is `special` or is not */
    CONDITION_HIT_BY_NUMBER,            /* the technique `number`, which is `special` or is not */
    CONDITION_HIT_BY_SPECIAL,           /* anything that is `special` or is not */
    CONDITION_HIT_BY_ELEMENT,           /* it had all of these: ELEMENT_BITS and SORT_ bits in `number` */
    CONDITION_CHANCE,                   /* `number` in 100 */
    CONDITION_ONLY_KIND_LEFT,           /* no enemy but of the kind `number`; with `special` it never holds
                                           (enemy_conditions_battle.c) */
    CONDITION_FEW_MEMBERS,              /* no more than `number` still stand */
    CONDITION_STRUCK_DOWN,              /* he has just been felled: his last action */
    SCRIPT_CONDITION_KINDS
} ScriptConditionKind;
typedef struct ScriptCondition {
    u8 kind;                            /* ScriptConditionKind */
    u8 who;                             /* TargetChoice */
    u8 field;                           /* FighterField */
    bool otherwise, special;
    u16 number;
} ScriptCondition;

typedef enum ScriptActionKind {
    ACTION_WALK,                        /* towards who, the way `move`; the turn itself is spent on nothing */
    ACTION_ATTACK_TARGET,               /* who, walked to by `move`; `number` 1 is his own_attack, 0 blow 0 */
    ACTION_USE_TECHNIQUE,               /* `number` on who, with `partners` */
    ACTION_ONE_OF_FOUR,                 /* one of the four actions behind it, by chance */
    ACTION_REPLACE,                     /* one of the kind `called` takes his place, with the picture `number` */
    ACTION_DIE,                         /* with the picture `number` */
    ACTION_CHANGE,                      /* nothing but the changes and the line */
    ACTION_COUNT_UP, ACTION_COUNT_FROM_ZERO,            /* his own counter */
    ACTION_RAISE,                       /* all fallen enemies come back, with the picture `number` */
    SCRIPT_ACTION_KINDS
} ScriptActionKind;
/* What one comes into the battle with. */
typedef enum ComesWith { COMES_WITH_ALL, COMES_WITH_HALF, COMES_WITH_LEFT /* the hit points of the one he replaces */ }
                                                                             ComesWith;
typedef enum ChangeWay { CHANGE_SET, CHANGE_ADD, CHANGE_TAKE } ChangeWay;       /* no lower than 0, no higher than
                                                                                   255 */
typedef struct ScriptChange { u8 field, way, value; } ScriptChange;     /* FighterField, ChangeWay */
enum { SCRIPT_CHANGES = 5 };
typedef struct ScriptAction {
    u8 kind;                            /* ScriptActionKind */
    u8 who;                             /* TargetChoice */
    u8 number;                          /* a technique: enemy_techniques; its picture has the same number */
    u8 move;                            /* WantedMove (battle/fighters.h) */
    u8 partners[2];                     /* TargetChoice; TARGET_NOBODY */
    u8 line;                            /* what he says: BattleGfxEnemySpeech; 0 nothing */
    u8 called;                          /* the kind of enemy */
    u8 comes_with;                      /* ComesWith */
    u8 change_count;                    /* figures of his own that he changes first, whatever comes of the action */
    ScriptChange changes[SCRIPT_CHANGES];
} ScriptAction;

typedef struct ScriptPart {
    u16 first_condition, first_action;  /* in script_conditions, script_actions */
    u8 conditions, actions;             /* how many */
} ScriptPart;
typedef struct EnemyScript {
    u16 first_part;                     /* in script_parts: those of his turn, and right behind them his answers */
    u8 turn_parts, answer_parts;
} EnemyScript;
enum { SCRIPT_BERSERK = ENEMY_KINDS, SCRIPT_CONFUSED, ENEMY_SCRIPTS };  /* what everybody does in those states */
extern const EnemyScript *enemy_scripts;        /* by the kind of enemy */
extern const ScriptPart *script_parts;
extern const ScriptCondition *script_conditions;
extern const ScriptAction *script_actions;

#endif
