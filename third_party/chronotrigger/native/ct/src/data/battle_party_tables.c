/* battle_party_tables.c: how the characters grow and wait, bound to their sections. */
#include "data/battle_party_tables.h"

const GainStep (*hit_point_gains)[GAIN_STEPS];
const GainStep (*magic_point_gains)[GAIN_STEPS];
const Abilities *growth_of_characters;
const u16 *experience_for_level;
const u16 (*points_for_technique)[OWN_TECHNIQUES];
const s8 (*wait_added_by_speed)[SPEED_THAT_COUNTS];
const ShowPoints (*show_points)[CHARACTERS];
const MemberOrder (*show_orders)[MEMBERS];
const u8 *battle_random_numbers;

void data_bind_battle_party(void)
{
    DATA_BIND(hit_point_gains, "hit_point_gains", CHARACTERS);
    DATA_BIND(magic_point_gains, "magic_point_gains", CHARACTERS);
    DATA_BIND(growth_of_characters, "growth_of_characters", CHARACTERS);
    DATA_BIND(experience_for_level, "experience_for_level", MOST_LEVEL + 1);
    DATA_BIND(points_for_technique, "points_for_technique", CHARACTERS);
    DATA_BIND(wait_added_by_speed, "wait_added_by_speed", BATTLE_SPEEDS);
    DATA_BIND(show_points, "show_points", SHOW_BATTLES);
    DATA_BIND(show_orders, "show_orders", SHOW_BATTLES);
    DATA_BIND(battle_random_numbers, "battle_random_numbers", RANDOM_NUMBERS);
}
