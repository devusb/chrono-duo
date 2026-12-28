/*
 * items_tables.h: items and techniques, which the menus, the shops and the battle go by, and what each character has
 * when a new game begins.
 *
 * Items have one row of numbers, class behind class: weapons, armour, helmets, accessories, and what is used up or only
 * kept. The first of each class of gear is "nothing worn".
 */
#ifndef CT_ITEMS_TABLES_H
#define CT_ITEMS_TABLES_H

#include "data/data.h"
#include "system/game.h"

enum {
    ITEMS = 242,
    FIRST_ARMOUR = 0x5A, FIRST_HELMET = 0x7B, FIRST_ACCESSORY = 0x94, FIRST_USED_ITEM = 0xBC,
    WEAPONS = FIRST_ARMOUR, ARMOURS = FIRST_ACCESSORY - FIRST_ARMOUR, ACCESSORIES = FIRST_USED_ITEM - FIRST_ACCESSORY,
    USED_ITEMS = ITEMS - FIRST_USED_ITEM
};

/* ---- every item ---- */

enum {                                  /* ItemFacts.flags */
    ITEM_FOR_BATTLE = 0x80,
    ITEM_OF_THE_STORY = 0x10,           /* a new game that begins with the old one's things does not have it */
    ITEM_KEY = 0x08,
    ITEM_NOT_FOR_SALE = 0x04,
    ITEM_FOR_MENU = 0x02
};
enum { ELEMENT_BITS = 0xF0 };           /* 0x80 lightning, 0x40 shadow, 0x20 water, 0x10 fire, wherever elements are
                                           named */
typedef struct ItemFacts {
    u16 value;                          /* the price */
    u8 flags;
    u8 wearers;                         /* bit 7 the first character; 0 for what is not worn */
    u8 extras;                          /* number in figure_raises, 0 none */
    u8 strength;                        /* a weapon's power, a piece's defence */
    u8 element_bonus;                   /* added to the wearer's figures for `elements` */
    u8 elements;                        /* which, of ELEMENT_BITS */
} ItemFacts;
extern const ItemFacts *item_facts;     /* by the item's number */

/* What gear or an item adds to a character's figures: the same to each that is named. */
enum {                                  /* FigureRaise.figures */
    RAISE_POWER = 0x80, RAISE_SPEED = 0x40, RAISE_STAMINA = 0x20, RAISE_ACCURACY = 0x10,
    RAISE_EVASION = 0x08, RAISE_MAGIC = 0x04, RAISE_MAGIC_DEFENCE = 0x02
};
typedef struct FigureRaise { u8 figures; u8 amount; } FigureRaise;
enum { FIGURE_RAISES = 22 };
extern const FigureRaise *figure_raises;

/* ---- gear, by its number within its class ---- */

/* A place in a fighter's record that data names: gear, added effects, attacks and the enemies' scripts go by these
   (battle/fighters.h, fighter_field). */
typedef enum FighterField {
    FIELD_STATES,                       /* and the rows behind the first: 5 rows of states */
    FIELD_GUARDS = FIELD_STATES + 5,    /* 3 rows */
    FIELD_GEAR_STATES = FIELD_GUARDS + 3,   /* 2 rows */
    FIELD_WEAPON = FIELD_GEAR_STATES + 2,
    FIELD_POWER, FIELD_STAMINA, FIELD_SPEED, FIELD_MAGIC, FIELD_ACCURACY, FIELD_EVASION, FIELD_MAGIC_DEFENCE,
    FIELD_ATTACK, FIELD_DEFENCE,
    FIELD_ELEMENTS,                     /* 4 figures */
    FIELD_LEVEL = FIELD_ELEMENTS + 4,
    FIGHTER_FIELDS,
    FIELD_NONE = 0xFF
} FighterField;

typedef struct WeaponRecord {
    u8 power;
    u8 critical_chance;                 /* in 100 */
    u8 effect;                          /* number in added_effects (battle_attacks_tables.h), 0 none */
} WeaponRecord;
extern const WeaponRecord *weapon_records;

typedef struct ArmourRecord {
    u8 defence;
    u8 field, bits;                     /* set in the wearer's record for the battle: FighterField or FIELD_NONE */
} ArmourRecord;
extern const ArmourRecord *armour_records;      /* armour, and the helmets behind it */

typedef struct AccessoryRecord {
    u8 field, bits;                     /* as an armour's */
    u8 extras;                          /* number in figure_raises, 0 none; for the battle alone */
    u8 answer_chance;                   /* in 100: strikes back at once when he was struck; 0 never */
} AccessoryRecord;
extern const AccessoryRecord *accessory_records;

/* Pieces of gear that the program knows by name. */
enum {
    WEAPON_BARE_HANDS = 0x44,           /* Ayla's: one more for each 24 levels */
    ACCESSORY_QUARTER_MORE_LIFE = 0xA0, ACCESSORY_HALF_MORE_LIFE = 0xA1,
    ACCESSORY_HALF_COST = 0xA2, ACCESSORY_QUARTER_COST = 0xA3,      /* of techniques, in magic points */
    ACCESSORY_THIEF = 0xA5,             /* takes things from enemies three times as often */
    ACCESSORY_MONEY = 0xA9,             /* the experience of a battle is given in money */
    ACCESSORY_CLEAR_MIND = 0xAB,        /* and a guard against confusion */
    ACCESSORY_SURER_CRITICAL = 0xB3     /* with one of two weapons a blow is critical every other time */
};

/* ---- items to use, by their number from FIRST_USED_ITEM ---- */

enum {                                  /* ItemUse.kind: what it does; the menu goes by the highest of the bits */
    USE_HEALS = 0x80, USE_GIVES_STATE = 0x40,
    USE_BY_CHANCE = 0x10, USE_SHELTER = 0x08,
    USE_CURES = 0x04,                   /* takes harmful states away */
    USE_RAISES = 0x02                   /* one of the character's own figures for good */
};
enum { HEALS_HP = 0x80, HEALS_MP = 0x40, HEALS_LOOKS = 0x03 };  /* ItemUse.heals; the rest is the healing's picture */
enum { STATE_ROW_NONE = 0xFF };
enum { HEALS_ALL = 0x0F };              /* ItemUse.amount: up to the most there can be */
typedef struct ItemUse {
    u8 kind;
    u8 heals;
    u8 amount;                          /* times `strength`; HEALS_ALL */
    u8 strength;                        /* the number that is healed by, 50 for hit points and 10 for magic points */
    bool lifts_fallen;                  /* of USE_CURES: */
    bool cures_and_heals;
    u8 state_row, state_bits;           /* of USE_GIVES_STATE: battle/fighters.h; else STATE_ROW_NONE */
    u8 reach;                           /* TargetReach */
} ItemUse;
extern const ItemUse *item_uses;

/* ---- techniques ---- */

/* Whom something can be aimed at, and whom it then strikes. "Friends" are the side of the one who does it. */
typedef enum TargetReach {
    REACH_ONE_FRIEND = 0x00,            /* who stands */
    REACH_OWN_SIDE = 0x01,
    REACH_SELF = 0x02,
    REACH_FALLEN_FRIEND = 0x03,
    REACH_WHOLE_PARTY = 0x04,           /* the fallen too */
    REACH_ONE_ENEMY = 0x07,
    REACH_OTHER_SIDE = 0x08,
    REACH_KIND = 0x7F,                  /* the bits that say which of these it is */
    REACH_HEALS = 0x80                  /* besides: it gives points back or takes states away. The menu can use a
                                           character's own techniques that have it */
    /* The other numbers take their targets from the ground: StrikeArea in battle_attacks_tables.h. */
} TargetReach;

enum {
    TECHNIQUES = 117, PLAIN_TECHNIQUES = TECHNIQUES,    /* behind them each character's plain attack */
    TECHNIQUE_RECORDS = TECHNIQUES + CHARACTERS,
    FIRST_PAIR_TECHNIQUE = 0x39, FIRST_TRIPLE_TECHNIQUE = 0x66,     /* 1 is the first; before these 8 for each
                                                                       character */
    OWN_TECHNIQUES = 8,
    STEPS = 3, STEP_NONE = 0xFF,
    CHARACTER_NONE = 0xFF
};
typedef struct TechniqueRecord {
    u8 characters[STEPS];               /* who does it; CHARACTER_NONE behind the last */
    u8 costs[STEPS];                    /* magic points that each of them pays */
    u8 waits[STEPS];                    /* tenths by which each one's next wait is longer than usual */
    u8 steps[STEPS];                    /* number in attack_steps: what each of them does; STEP_NONE */
    u8 effects[STEPS];                  /* number in added_effects, with each step; 0 none */
    u8 reach;                           /* TargetReach */
    u8 area;                            /* number in strike_areas, 0 none */
    bool needs_leave;                   /* it is not learned before the story gives leave */
    u8 steps_added;                     /* so many numbers behind the first are added to it and shown as one */
    bool cannot_miss;
    bool strikes_every_kind;            /* also those enemies whose kind an attack does nothing to */
    bool miss_ends;                     /* a step that misses is the last */
    bool plain;                         /* a plain attack, for the enemies' scripts */
    u8 elements;                        /* of ELEMENT_BITS, and SORT_BLOW and on (battle_attacks_tables.h) */
} TechniqueRecord;
extern const TechniqueRecord *technique_records;    /* 0 is none */

/* The groups that have techniques together, in the order of game.techniques behind the characters' own: 15 pairs with 3
   each, then triples with one. */
enum { TECHNIQUE_PAIRS = 15, TECHNIQUE_GROUPS = 30, GROUPS_THAT_LEARN = 25 };
typedef struct TechniqueGroup {
    u8 characters[3];                   /* the lowest number first; CHARACTER_NONE */
    u8 first, count;                    /* techniques */
    u8 needs[3][3];                     /* by technique and character: how many of his own he must know, or which one of
                                           them it takes, 1 the first, for the groups from GROUPS_THAT_LEARN on, whose
                                           technique is there for as long as somebody wears its stone */
} TechniqueGroup;
extern const TechniqueGroup *technique_groups;

/* ---- the characters ---- */

/* As they are when a new game begins. `raised` holds what the figures are at level 1, from which levels reckon. */
extern const Character *start_characters;
extern const u8 *character_elements;    /* a character's own, of ELEMENT_BITS: he takes it better than others do */

#endif
