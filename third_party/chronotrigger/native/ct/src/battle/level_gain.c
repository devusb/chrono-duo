/* level_gain.c: what experience brings after a battle: levels, and the figures that grow with them. */
#include "battle/battle_party.h"

/* What levels change of a character, whether he is in the battle or waits outside. */
typedef struct Growing {
    u8 number;
    u8 *level;
    u16 *hp_most, *mp_most;
    u16 *wanted;                        /* experience, for the next level */
    const Abilities *first;             /* at level 1 */
    Abilities *figures;
} Growing;

/* What a level adds to the most points. */
static u8 gain_at(const GainStep steps[GAIN_STEPS], u8 level)
{
    unsigned i = 0;

    while (i < GAIN_STEPS - 1 && steps[i].last_level < level) {
        i++;
    }
    return steps[i].gain;
}

static u16 up_to(unsigned value, u16 most)
{
    return value < most ? (u16)value : most;
}

/*
 * @routine C1:F871 BattleRaiseMostPoints
 * WHAT IT DOES: Raises the most hit points and magic points of a character for his new level.
 */
static void raise_most_points(const Growing *who)
{
    *who->hp_most = up_to(*who->hp_most + gain_at(hit_point_gains[who->number], *who->level), MOST_HIT_POINTS);
    *who->mp_most = up_to(*who->mp_most + gain_at(magic_point_gains[who->number], *who->level), MOST_MAGIC_POINTS);
}

/* Works one figure out anew: what it was at level 1, and the growth for each level since in hundredths. */
static u8 grown(u8 first, u8 growth, u8 level)
{
    return (u8)up_to(first + growth * (level - 1u) / 100, MOST_FIGURE);
}

/*
 * @routine C1:F7B9 BattleSpendExperience
 * @routine C1:F623 BattleGainLevel
 * WHAT IT DOES: Puts experience toward a character's next levels, and raises his figures for each that he reaches. The
 * answer is how many.
 * HOW: Hit points and magic points grow by steps from their own tables. The other figures are worked out from their
 * first value, so nothing is lost by rounding; speed does not grow. At level 99 the rest is thrown away and nothing
 * more is wanted.
 */
static u8 spend_experience(const Growing *who, u32 in_hand)
{
    const Abilities *growth = &growth_of_characters[who->number];
    u8 gained = 0;

    while (*who->level < MOST_LEVEL && in_hand >= *who->wanted) {
        u8 level = ++*who->level;

        in_hand -= *who->wanted;
        *who->wanted = experience_for_level[level];
        gained++;

        raise_most_points(who);
        who->figures->power = grown(who->first->power, growth->power, level);
        who->figures->stamina = grown(who->first->stamina, growth->stamina, level);
        who->figures->accuracy = grown(who->first->accuracy, growth->accuracy, level);
        who->figures->evasion = grown(who->first->evasion, growth->evasion, level);
        who->figures->magic = grown(who->first->magic, growth->magic, level);
        who->figures->magic_defence = grown(who->first->magic_defence, growth->magic_defence, level);
    }
    *who->wanted = *who->level < MOST_LEVEL ? (u16)(*who->wanted - in_hand) : 0;
    return gained;
}

/*
 * @routine C1:F908 BattleAddExperience
 * WHAT IT DOES: Adds experience to all a character has ever had, up to the most there can be.
 */
static void add_experience(u32 *all, u32 gained)
{
    *all = *all + gained < MOST_EXPERIENCE ? *all + gained : MOST_EXPERIENCE;
}

/*
 * @routine C1:F9EB BattleShareWithReserve
 * WHAT IT DOES: Gives the characters who are with the party but not in the battle three quarters of the experience. One
 * who has fallen gets no levels, though it counts in the sum of all his experience.
 */
static void share_with_reserve(void)
{
    enum { PARTS = 15, OF = 20 };
    u32 share = spoils.experience * PARTS / OF;
    unsigned i;

    for (i = 0; i < CHARACTERS; i++) {
        Character *character = &game.characters[i];
        const Growing who = {
            .number = character->number,
            .level = &character->level,
            .hp_most = &character->hp_most,
            .mp_most = &character->mp_most,
            .wanted = &character->experience_wanted,
            .first = &character->raised,
            .figures = &character->abilities,
        };

        if (!(game.joined & (0x80 >> i)) || member_place_of[i] != FIGHTER_NONE) {
            continue;
        }
        add_experience(&character->experience, share);
        if (!(character->states[ROW_FALLEN] & STATE_FALLEN)) {
            spend_experience(&who, share);
        }
    }
}

/*
 * @routine C1:F93E BattleShareRewards
 * WHAT IT DOES: Gives the party the experience and technique points of a battle that was won.
 * HOW: Each member who still stands gets all of the experience, not a share. Then come the technique points, and at
 * last the characters who stayed behind.
 */
void BattleShareRewards(void)
{
    unsigned member;

    for (member = 0; member < MEMBERS; member++) {
        Fighter *fighter = &fighters[member];
        const Growing who = {
            .number = fighter->number,
            .level = &fighter->level,
            .hp_most = &fighter->hp_most,
            .mp_most = &fighter->mp_most,
            .wanted = &fighter->experience_wanted,
            .first = &fighter->first,
            .figures = &fighter->plain,
        };

        if (who_stands[member] == WHO_NONE) {
            continue;
        }
        add_experience(&fighter->experience, spoils.experience);
        member_news[member].levels += spend_experience(&who, spoils.experience);
        spoils.tells_experience = true;
    }
    BattleLearnTechniques();
    share_with_reserve();
}
