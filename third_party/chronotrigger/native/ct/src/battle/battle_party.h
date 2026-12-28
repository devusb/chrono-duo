/*
 * battle_party.h: the party in the battle: its records, gear, items and techniques, the orders of the members and their
 * turns, and what a battle that was won brings.
 */
#ifndef CT_BATTLE_PARTY_H
#define CT_BATTLE_PARTY_H

#include "battle/battle_flow.h"
#include "data/battle_party_tables.h"
#include "data/items_tables.h"

/* What a member's figures and points stop at. */
enum { MOST_HIT_POINTS = 999, MOST_MAGIC_POINTS = 99, MOST_FIGURE = 99, MOST_SPEED = 16, MOST_EVASION = 255 };
enum { MOST_EXPERIENCE = 9999999 };     /* and technique points: all that somebody ever got */

/* ---- setting up ---- */

void BattleMakeShowParty(void);         /* party_records.c: only for a battle that plays by itself */
void BattleCopyMemberRecord(u8 member); /* fighters[member] from the character's record, with nothing worn yet in
                                           `gear` */

void BattleSetUpMemberFigures(u8 member);       /* `now`, from `plain` and what weapon, armour and helmet add */
void BattleCopyPieceData(u8 member);    /* `gear`, from the records of the weapon and the accessory */
/* Adds one row of figure_raises to a member's figures. Speed goes up to 16, evasion to 255, the others to 99. */
void BattleRaiseFigures(Abilities *figures, u8 raise);
void BattleMemberElements(u8 member);
void BattleNoteAccessories(void);       /* money_for_experience */
/* What gear gives for the whole battle: surer critical blows, and the bits that armour and helmet set. */
void BattleEquipmentEffects(void);
void BattleAccessoryAtStart(u8 member); /* the bits that the accessory sets; more hit points */
void BattleAccessoryGivesState(void);   /* the guard against confusion */

void BattleListSingleTechs(u8 member);  /* technique_menu */
void BattleListDoubleTechs(u8 member);
void BattleListTripleTechs(u8 member);
void BattleListItems(void);             /* battle_items, from the bag */
bool item_for_battle(u8 item);          /* it can be used in a battle, and so has its place in battle_items */
BattleItem battle_item_of(u8 item, u8 count);   /* the entry of such an item */
void BattleListWeapons(void);           /* party_weapons */
/* The magic points a technique costs one who wears `accessory`. */
u8 BattleSaveMp(u8 accessory, u8 cost);
void BattlePayMp(u8 character, u8 cost);        /* so lowered, off the points of one who has them */

/* ---- the members' turns ---- */

extern bool member_ready[MEMBERS];      /* $7EB188: his wait is over, and he may act as soon as he has an order */

TargetList target_alone(u8 fighter);    /* a list of one */
bool BattleCanTakePart(u8 member);      /* no state keeps him from acting as he is told */

/* A state makes the member act of his own accord: he does, and *acted is set. */
Flow BattleActOnItsOwn(u8 member, bool *acted);
/* The member at the head of the queue carries out his order, with those who take part in it. */
Flow BattleMemberTurn(u8 member);
/* turn_actor strikes turn_targets' first with his weapon. */
Flow BattleMemberAttack(void);
/* His wait begins again, by his states, and his order is forgotten, and that of those who were to take part. */
void BattleEndMemberTurn(u8 member);
void BattleForgetOrder(u8 member);      /* his and his partners' */
/* The same for all who took part in the technique turn_action, but for their orders: the second and the third wait some
   tenths longer than usual. */
void BattleRestartGaugesAfterTech(void);
/* The members who were struck strike turn_attacker, by the chance their gear gives (party_may_answer, which is false
   behind it). */
Flow BattleAnswerAttack(void);
/* Halves a wait that has just begun for one with haste, and doubles it for a slow one, up to LONGEST_WAIT; never 0. A
   member's gauge shows it. */
void BattleSpeedStatesOnWait(u8 fighter);

/* Closes the menu of a member who cannot act now, and takes back what he chose. */
void BattleTakeMenuFromMember(u8 member);
/* The item he has chosen and not used is counted in battle_items again. */
void BattleGiveBackChosenItem(u8 member);
/* Takes orders with partners back from all of them when one of them cannot act any more. */
void BattleDropOrdersWithoutPartner(void);
/* Takes the orders back from all who are marked, and they wait anew; with `closes` only from those whose turn has come,
   and their menus are closed. */
void BattlePartnersActed(const bool marked[MEMBERS], bool closes);
void BattleCloseAllMenus(void);
/* For a battle that plays by itself: everybody may act, and has the order of show_orders. */
void BattleGiveAllMenus(void);
void BattleSetUpFixedOrders(void);

/* ---- what the battle brings ---- */

/* What the fallen enemies have left (battle_spoils.c). */
enum { SPOILS_BY_CHANCE = 3, SPOILS_ITEMS = 2 * SPOILS_BY_CHANCE };
typedef struct Spoils {
    u32 experience, money, technique_points;
    u8 items[SPOILS_ITEMS];             /* no item twice in either half: first what was dropped by chance, then what is
                                           always left; 0 none */
    bool tells_experience, tells_points;        /* somebody had use for them */
} Spoils;
extern Spoils spoils;
extern bool money_for_experience;       /* somebody wears ACCESSORY_MONEY */
void BattleCollectSpoils(u8 fighter);   /* an enemy who falls */
void BattleExperienceToMoney(void);
void BattleShareRewards(void);          /* experience and technique points, also to those who wait outside */
void BattleLearnTechniques(void);       /* the part of it for technique points */

/* What the members have learned, for BattleTellSpoils. */
typedef struct MemberNews {
    u8 levels;                          /* so many higher */
    u8 techniques[OWN_TECHNIQUES];      /* numbers in technique_records, in the order in which they came */
    u8 technique_count;
} MemberNews;
extern MemberNews member_news[MEMBERS];
typedef struct SharedNews { u8 techniques[TECHNIQUE_GROUPS * 3]; u8 count; } SharedNews;
extern SharedNews pair_news, triple_news;
Flow BattleTellSpoils(void);

void BattleWinItem(u8 item);            /* item_won.c: turn_actor has stolen it: items_won, or the bag */
/* What a member has won and the display has not yet put into battle_items goes there. */
void BattleListWonItem(u8 member);

/* ---- back to the game ---- */

void BattleKeepPartyRecords(void);
void BattleKeepItems(void);             /* the bag, from battle_items; what was chosen and not used is there again */

#endif
