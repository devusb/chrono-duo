/*
 * fighters.h: what the battle's rules (src/battle) and its display (src/btlgfx) share: the records of all who fight,
 * the orders of the party, and what the rules ask the display to find, to show and to say.
 *
 * A fighter has one number everywhere: the party's three places 0 to 2, then the eight places of enemies, 3 to 10.
 * Every list "by fighter" goes by it. Lists of the enemies alone go by their place 0 to 7; fighter = FIRST_ENEMY +
 * enemy.
 */
#ifndef CT_FIGHTERS_H
#define CT_FIGHTERS_H

#include "system/game.h"

enum {
    MEMBERS = PARTY,
    ENEMIES = BATTLE_ENEMIES,
    FIRST_ENEMY = MEMBERS,
    FIGHTERS = MEMBERS + ENEMIES,
    FIGHTER_NONE = 0xFF,                /* no fighter, in any list or field that names one */
    WHO_NONE = 0xFF                     /* nobody at a place, in lists of characters and kinds of enemies */
};
static inline bool is_member(u8 fighter) { return fighter < MEMBERS; }
static inline bool is_enemy(u8 fighter) { return fighter >= FIRST_ENEMY && fighter < FIGHTERS; }

/* ---- the fighters' records ---- */

/* The rows of states. Gear can give those of the last two rows for as long as it is worn, and guard against those of
   the first three: Fighter.gear_states[row - ROW_HELP], Fighter.guards[row]. */
typedef enum StateRow { ROW_FALLEN, ROW_AILMENTS, ROW_HOLDS, ROW_HELP, ROW_BARRIERS, STATE_ROWS } StateRow;
enum { GUARD_ROWS = 3, GEAR_ROWS = 2 };

/* row ROW_FALLEN */
enum { STATE_FALLEN = 0x80 };
/* in guards[ROW_FALLEN]: he comes back to life by himself, once */
enum { GUARD_COMES_BACK = 0x80 };
/* row ROW_AILMENTS */
enum {
    STATE_STOPPED = 0x80, STATE_POISONED = 0x40, STATE_SLOW = 0x20,
    STATE_BLEEDS = 0x10,                /* loses a hit point again and again */
    STATE_LOCKED = 0x08,                /* no techniques */
    STATE_CONFUSED = 0x04, STATE_ASLEEP = 0x02, STATE_BLIND = 0x01,
    AILMENTS_CANNOT_ACT = STATE_STOPPED | STATE_CONFUSED | STATE_ASLEEP
};
/* row ROW_HOLDS: nothing gives a state of it */
/* row ROW_HELP */
enum {
    STATE_HASTE = 0x80,
    STATE_NIMBLE = 0x40                 /* evasion two and a half times */
};
/* row ROW_BARRIERS */
enum {
    STATE_BERSERK = 0x80,
    STATE_SHIELD = 0x40,                /* against blows: a third less */
    STATE_GAINS_MP = 0x20,
    STATE_STRONGER_HALF = 0x08,         /* deals half as much again */
    STATE_BARRIER = 0x04,               /* against magic: a third less */
    STATE_STRONGER_QUARTER = 0x02
};

/* Fighter.marks */
enum { MARK_NEAR_DEATH = 0x01, MARK_LEARNS_NOTHING = 0x10 };
/* Fighter.kind_bits: what kind of being an enemy is; attacks name those that they do nothing to */
enum { KIND_HARD_TO_FELL = 0x80 };
/* Fighter.enemy_kind: weapons and techniques that are stronger against a kind go by it; for the display: */
enum { KIND_LOOK_1 = 0x01, KIND_HIDES_LIFE = 0x02 };

enum { ELEMENTS = 4 };                  /* lightning, shadow, water, fire, in the order of the bits 0x80 to 0x10 */
/* How a fighter takes an element: 4 times the damage is divided by it, so that 4 is as usual, and more is better for
   him. */
enum { ELEMENT_USUAL = 4, ELEMENT_FIGURE = 0x3F, ELEMENT_WEAKER = 0x40, ELEMENT_DOES_GOOD = 0x80 };

/* What the pieces that a member wears do through the whole battle, from their records (data/items_tables.h). All 0 for
   an enemy. */
typedef struct FighterGear {
    u8 weapon_power;                    /* +67 */
    u8 critical_chance;                 /* +69: in 100 */
    u8 weapon_effect;                   /* +70: an added effect that goes with his blows, 0 none */
    u8 answer_chance;                   /* +78: in 100: he strikes back at once when he was struck; 0 never */
} FighterGear;

/* $7E5E2D + 128 n. A member's is his Character with what the battle adds. */
typedef struct Fighter {
    u8 number;                          /* +0: the character, or the kind of enemy */
    u8 marks;                           /* +2 */
    u16 hp, hp_most;                    /* +3, +5 */
    u16 mp, mp_most;                    /* +7, +9 */
    Abilities plain;                    /* +11: without gear */
    u8 level;                           /* +18 */
    u32 experience;                     /* +19 */
    u32 technique_points;               /* +22 */
    u8 kind_bits, enemy_kind, own_attack;   /* +25, +26, +27 */
    u8 states[STATE_ROWS];              /* +29 */
    u8 guards[GUARD_ROWS];              /* +34: states he cannot get */
    u8 gear_states[GEAR_ROWS];          /* +37: states he has for good */
    u8 helmet, armour, weapon, accessory;   /* +39 to +42: items */
    u16 experience_wanted;              /* +43 */
    u16 points_wanted;                  /* +45 */
    Abilities first;                    /* +47: what `plain` was at level 1, which growth is reckoned from */
    Abilities now;                      /* +54: with gear, and as the battle has changed them */
    u8 attack, defence;                 /* +61, +62 */
    u8 elements[ELEMENTS];              /* +63 */
    FighterGear gear;
} Fighter;
extern Fighter fighters[FIGHTERS];

/* A state row with what gear gives for good. */
static inline u8 states_of(const Fighter *fighter, StateRow row)
{
    return row < ROW_HELP ? fighter->states[row]
                          : (u8)(fighter->states[row] | fighter->gear_states[row - ROW_HELP]);
}

/* The byte of a record that the data names: a gear's, an effect's or a script's FighterField (data/items_tables.h);
   NULL for FIELD_NONE. */
u8 *fighter_field(Fighter *fighter, u8 field);

/* Who is there, by fighter: the character or the kind of enemy; WHO_NONE. */
extern u8 who_takes_part[FIGHTERS];     /* $7EAF0A: in the battle, standing or not */
extern u8 who_stands[FIGHTERS];         /* $7EAEFF */
extern u8 member_place_of[CHARACTERS];  /* $7EB1BE: the place of a character in the party; FIGHTER_NONE */
extern bool member_sits_out[MEMBERS];   /* $7EA09B: the field gave him a mark that keeps him out of all of it; the
                                           display sets it */

/* ---- the enemies on the ground ---- */

/* How an enemy moves of its own accord while nobody acts. */
typedef enum WantedMove {
    MOVE_NONE = 0x00,
    MOVE_WITHIN_32 = 0x01, MOVE_WITHIN_64 = 0x02, MOVE_WITHIN_4 = 0x03,    /* up to the one it aims at */
    MOVE_STANDS = 0x04,
    MOVE_WITHIN_ANY = 0x05,             /* stops at once */
    MOVE_TO_DISTANCE = 0x06,            /* to a spot 64 dots from him */
    MOVE_CHARGE = 0x07,                 /* straight at him until something is in the way */
    MOVE_ALONG_Y = 0x08, MOVE_ALONG_X = 0x09,                               /* until it is level with him */
    MOVE_PACE_SMALL = 0x0A, MOVE_PACE = 0x0B, MOVE_PACE_FLYING = 0x0C,      /* round where it began */
    MOVE_ORBIT_STANDING = 0x0D, MOVE_ORBIT_WIDE = 0x0E, MOVE_ORBIT_FLYING = 0x0F,   /* round him */
    MOVE_KEEPS_AWAY = 0x10,
    MOVE_UP = 0x11, MOVE_DOWN, MOVE_RIGHT, MOVE_LEFT, MOVE_DOWN_RIGHT, MOVE_DOWN_LEFT, MOVE_UP_LEFT, MOVE_UP_RIGHT,
    MOVE_TO_MIDDLE = 0x19
} WantedMove;
/* The ways up to MOVE_KEEPS_AWAY were numbered by what walks up to somebody and what goes on by itself:
   battle_turns.c. */
extern u8 fighter_wanted_moves[FIGHTERS];   /* $7E5E0A: WantedMove; the rules set it, the display carries it out.
                                               Members' stay 0 */
extern u8 enemy_aims[ENEMIES];          /* $7E5E15: the fighter each goes by */
extern bool stands_watching[FIGHTERS];  /* $7E9826: it has come to where it was to go, and may act; the display sets
                                           it */

/* ---- the orders of the party ---- */

typedef enum MenuState {
    MENU_NONE,
    MENU_WAITS,                         /* 0x01: he may choose, or is taken along by another's order */
    MENU_OPEN,                          /* 0x81: he is in the display's line of those who choose */
    MENU_ANSWERED                       /* 0x41: his order is given */
} MenuState;
typedef enum OrderKind { ORDER_NONE, ORDER_ATTACK, ORDER_TECHNIQUE, ORDER_ITEM } OrderKind;    /* 0, 0x80, 0x20, 0x40 */

/* $7E93EE + 7 n. BattleGfxGiveOrder writes it when a target is chosen, with the member's number behind command_queue's
   last. */
typedef struct MemberOrder {
    u8 menu;                            /* +0: MenuState */
    u8 kind;                            /* +1: OrderKind */
    u8 target;                          /* +3: the fighter aimed at */
    u8 partners[2];                     /* +5: the members who take part besides; FIGHTER_NONE */
    u8 number;                          /* +6: the technique or the item */
} MemberOrder;
extern MemberOrder member_orders[MEMBERS];

typedef struct CommandQueue { u8 members[MEMBERS + 1]; u8 length; } CommandQueue;
extern CommandQueue command_queue;      /* $7E99D4: who gave an order, the first of them first; FIGHTER_NONE behind the
                                           last */

/* The gauges of the panel: what is left of a wait, and the whole of it. */
extern u8 gauge_wait_shown[MEMBERS];    /* $7E99DD */
extern u8 gauge_length_shown[MEMBERS];  /* $7E9F22 */
extern bool battle_waits;               /* $7E99E0: time stands still while the player looks through a list; the display
                                           sets it */
extern bool member_techs_locked[MEMBERS];   /* $7EA0D1 */

/* The lists of the battle's menus, made at its start. */
typedef struct TechniqueEntry {
    u8 number;                          /* +0: TECHNIQUE_NONE */
    u8 reach;                           /* +1: whom it can be aimed at (data/items_tables.h) */
    bool unusable;                      /* +2 bit 7: it cannot be chosen now; the display sets it */
    u8 costs[MEMBERS];                  /* +3, +5, +6: what each member pays; COST_NONE for one who takes no part */
    u8 partners[2];                     /* +4: FIGHTER_NONE */
} TechniqueEntry;
enum {
    TECHNIQUE_NONE = 0xFF, COST_NONE = 0xFF,
    SINGLE_ENTRIES = 8, FIRST_PAIR_ENTRY = 10, PAIR_ENTRIES = 6, TRIPLE_ENTRY = 18,    /* the headings lie between */
    TECHNIQUE_ENTRIES = 20
};
extern TechniqueEntry technique_menu[MEMBERS][TECHNIQUE_ENTRIES];   /* $7E1A80 */

typedef struct BattleItem {
    u8 item;                            /* +0: 0 for an empty place */
    u8 reach;                           /* +1 */
    bool unusable;                      /* +2 bit 7 */
    u8 count;                           /* +3 */
    u8 users;                           /* +4: bit 7 the first member, and on */
} BattleItem;
enum { BATTLE_ITEMS = BAG_PLACES };
extern BattleItem battle_items[BATTLE_ITEMS];   /* $7E1580 */
extern BattleItem party_weapons[MEMBERS];       /* $7E1C48: what each held as the battle began */
/* An item won in the middle of the battle. The display puts it into battle_items as soon as no list is open, and drops
   it when there is no empty place (BattleGfxHandItemBack); the bag has it already when it cannot be used in battle. */
extern bool item_won_waits[MEMBERS];    /* $7EA0B5 */
extern BattleItem items_won[MEMBERS];   /* $7EA0B8 */

/* ---- who stands where: the display's services 5 and 7 ---- */

/* Service 5. The answer is a yes or no, and for the first four the fighter found. */
typedef enum PlaceQuestion {
    PLACE_NEAREST_MEMBER, PLACE_FARTHEST_MEMBER, PLACE_NEAREST_ENEMY, PLACE_FARTHEST_ENEMY,
    PLACE_FURTHER_THAN_32,              /* the two are more than 32 dots apart */
    PLACE_OTHER_HEIGHT,                 /* one is more than 32 dots above or below the other */
    PLACE_BELOW, PLACE_TO_THE_RIGHT,    /* the asker stands as low as the other or lower, as far to the right or further
                                           */
    PLACE_WAY_CLOSED,                   /* something stands on the straight way to the other */
    PLACE_UPPER_HALF, PLACE_LOWER_HALF, PLACE_LEFT_PART, PLACE_RIGHT_PART,  /* the asker stands in it */
    PLACE_FURTHER_THAN_48
} PlaceQuestion;
typedef struct PlaceAsked {
    u8 question;                        /* $7E986E: PlaceQuestion */
    u8 asker, other;                    /* $7E986F, $7E9870 */
    bool answer;                        /* $7E9872 */
    u8 found;                           /* $7E9873: FIGHTER_NONE when nobody is there to be found */
} PlaceAsked;
extern PlaceAsked place_asked;

/* Service 7: everybody of one side who stands in an area. The fighter it goes by comes first in the list. */
typedef enum AreaShape { AREA_LINE, AREA_CIRCLE, AREA_TRIANGLE, AREA_ROW } AreaShape;
typedef struct SearchArea {             /* $7E9604, $7E99CC */
    u8 shape;                           /* AreaShape */
    bool of_members;                    /* else it looks for enemies, as it always does in a triangle, whose corners are
                                           the party */
    u8 fighters[2];                     /* a circle's and a row's middle; a line's first and second */
    u8 size;                            /* a line's half width in 8 dots; the square of a circle's half width in 16 dots
                                           */
    bool ends_at_second;                /* a line: else it goes on for ever */
} SearchArea;
extern SearchArea search_area;
extern u8 area_found[FIGHTERS + 1];     /* $7E99C0: FIGHTER_NONE behind the last */

/* ---- an action to be shown: service 4 ---- */

typedef enum ActionKind { ACTION_NOTHING, ACTION_ATTACK, ACTION_TECHNIQUE, ACTION_ITEM } ActionKind;
typedef struct BattleAction {           /* $7EAE90 */
    u8 actor;                           /* +1 */
    u8 kind;                            /* +2: ActionKind */
    u8 number;                          /* +3: an enemy's attack or technique, a technique of the party's, an item */
    bool second_look;                   /* +4 bit 6: another set of pictures, as for one that misses */
    bool critical;                      /* +11 bit 7 */
    u8 partners[2];                     /* +7, +8: FIGHTER_NONE */
    u8 main_target;                     /* +5: played on first */
    bool other_targets[FIGHTERS];       /* +9: then on these, by their numbers */
} BattleAction;
extern BattleAction battle_action;
/* Techniques of the party's that are only pictures of the rules' own. */
enum {
    TECHNIQUE_RUNS_AWAY = 0x79, TECHNIQUE_COMES_BACK = 0x7A,
    TECHNIQUE_MISS_ONE = 0x7B, TECHNIQUE_MISS_TWO = 0x7C, TECHNIQUE_MISS_THREE = 0x7D,  /* by how many take part */
    TECHNIQUE_NUMBERS_ONLY = 0x7F
};

/* The numbers that go up over the fighters: a page for each blow of the action's pictures. */
typedef enum PointsKind {
    POINTS_NONE, POINTS_HP_GAIN, POINTS_MP_GAIN, POINTS_HP_LOSS, POINTS_MP_LOSS, POINTS_MISS
} PointsKind;
typedef struct ShownPoints { u16 points; u8 kind; } ShownPoints;
enum { RESULT_PAGES = 4, SHOWN_PAGES = 6 };     /* the rules fill the first four; the pictures count up to six blows */
extern ShownPoints shown_points[SHOWN_PAGES][FIGHTERS];     /* $7EAD9C */

/* Enemies whose fall is to be shown: service 6. The display takes a mark off when it has taken the enemy out itself. */
extern bool any_enemy_falls;            /* $7EAEB2 */
extern bool enemy_falls[ENEMIES];       /* $7EAEB3 */

/* ---- what is said ---- */

/* The battle's messages (BattleGfxMessage), and what they put in. */
typedef enum BattleMessage {
    MESSAGE_EXPERIENCE, MESSAGE_POINTS, MESSAGE_MONEY, MESSAGE_ITEM, MESSAGE_LEVEL,
    MESSAGE_TECHNIQUE, MESSAGE_PAIR_TECHNIQUE, MESSAGE_TRIPLE_TECHNIQUE,
    MESSAGE_FLED, MESSAGE_CAME_BACK,
    MESSAGE_NOTHING_TO_STEAL = 13
} BattleMessage;
typedef struct MessageValues {
    u32 numbers[2];                     /* $7E0200: an amount; or a character, and behind it a technique */
    u8 item;                            /* $7F0200 */
} MessageValues;
extern MessageValues message_values;

/* ---- the course of the battle ---- */

/* In battle_request.setup: a battle that plays by itself behind the title. The rules take the mark off while the
   display starts, and put it back behind that. */
enum { SETUP_SHOW = 0x20 };

extern u32 battle_frames;               /* $7E96F1: the display counts it up; scripts read it and set it back to 0 */
extern bool enemy_life_known[ENEMIES];  /* $7E9F2C: the life of this kind is no secret */
extern bool enemy_life_shown;           /* $7E9F34: somebody wears what shows the enemies' life; the display sets it */
extern u16 escape_effort;               /* $7E99CD: not 0: the party has got away; the display sets it */
extern bool defeat_shown;               /* $7EA10E: the party is beaten, and nobody can run any more */

#endif
