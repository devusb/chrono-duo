/*
 * battle_party_tables.h: how the characters grow, how long everybody waits, the battles that play by themselves, and
 * the table that battles draw their numbers from.
 */
#ifndef CT_BATTLE_PARTY_TABLES_H
#define CT_BATTLE_PARTY_TABLES_H

#include "battle/fighters.h"
#include "data/items_tables.h"

enum { MOST_LEVEL = 99 };

/* What a new level adds to the most points: the first step whose last level is not below the one that is reached. */
typedef struct GainStep { u8 last_level, gain; } GainStep;
enum { GAIN_STEPS = 4 };
extern const GainStep (*hit_point_gains)[GAIN_STEPS];   /* by character */
extern const GainStep (*magic_point_gains)[GAIN_STEPS];
extern const Abilities *growth_of_characters;   /* hundredths for each level since the first; speed does not grow */
extern const u16 *experience_for_level; /* by the level that is reached: what the next one takes; MOST_LEVEL + 1 */
extern const u16 (*points_for_technique)[OWN_TECHNIQUES];       /* by character: what each of his techniques takes */

enum { BATTLE_SPEEDS = 8, SPEED_THAT_COUNTS = 16 };
extern const s8 (*wait_added_by_speed)[SPEED_THAT_COUNTS];      /* by the setting and a fighter's speed less one */

/* The battles that play by themselves behind the title: what each member has and does. */
enum { SHOW_BATTLES = 3 };
typedef struct ShowPoints { u16 hp, hp_most, mp, mp_most; } ShowPoints;
extern const ShowPoints (*show_points)[CHARACTERS];
extern const MemberOrder (*show_orders)[MEMBERS];

enum { RANDOM_NUMBERS = 256 };
extern const u8 *battle_random_numbers;

#endif
