/* technique_learning.c: what the party learns from technique points after a battle: a member's own techniques, and
   those that two or three members have together. */
#include "battle/battle_party.h"

/* Whether a technique waits for the story: the character has not been given leave for magic yet. */
static bool waits_for_leave(u8 character, u8 technique)
{
    return technique_records[technique].needs_leave && !(game.story[STORY_MAGIC_TAUGHT] & (1 << character));
}

/*
 * @routine C1:F4DF BattleLearnTechnique
 * WHAT IT DOES: Adds the next technique to those a member knows, and notes it for the messages. With his last one he is
 * marked as learning no more.
 */
static void learn_technique(u8 member, u8 technique)
{
    MemberNews *news = &member_news[member];
    u8 character = fighters[member].number;

    game.techniques[character] |= 0x80 >> game.techniques_counted[character];
    news->techniques[news->technique_count++] = technique;
    if (++game.techniques_counted[character] >= OWN_TECHNIQUES) {
        fighters[member].marks |= MARK_LEARNS_NOTHING;
    }
}

/*
 * @routine C1:F39A BattleMemberTechniquePoints
 * @routine C1:F45F BattleTryTechnique
 * WHAT IT DOES: Gives one member the technique points of the battle, and with them as many techniques as they are
 * enough for.
 * HOW: What is left over when a technique is learned counts for the next one. If it is not enough for that one too,
 * the points in hand count for it once more on top: so it is in the original, and the pace of learning goes by it.
 * While the next technique waits for the story the points do nothing for it.
 */
static void member_gets_points(u8 member)
{
    Fighter *fighter = &fighters[member];
    u8 character = fighter->number;
    u32 in_hand = spoils.technique_points, all;

    while (!(fighter->marks & MARK_LEARNS_NOTHING)) {
        u8 known = game.techniques_counted[character];
        u8 technique = (u8)(1 + OWN_TECHNIQUES * character + known);
        u32 left, cost;

        if (waits_for_leave(character, technique)) {
            break;
        }
        spoils.tells_points = true;
        if (in_hand < fighter->points_wanted) {
            fighter->points_wanted -= (u16)in_hand;
            break;
        }
        left = in_hand - fighter->points_wanted;
        learn_technique(member, technique);
        if (fighter->marks & MARK_LEARNS_NOTHING) {
            fighter->points_wanted = 0;
            break;
        }
        cost = points_for_technique[character][known + 1];
        if (cost < left) {
            in_hand = left;
            fighter->points_wanted = (u16)cost;
        } else {
            fighter->points_wanted = (u16)(cost - left);
        }
    }
    all = fighter->technique_points + spoils.technique_points;
    fighter->technique_points = all < MOST_EXPERIENCE ? all : MOST_EXPERIENCE;
}

/* Whether everybody of a group knows enough techniques of his own for one of the group's. */
static bool group_knows_enough(const TechniqueGroup *group, unsigned technique)
{
    unsigned i;

    for (i = 0; i < COUNT(group->characters) && group->characters[i] != CHARACTER_NONE; i++) {
        if (game.techniques_counted[group->characters[i]] < group->needs[technique][i]) {
            return false;
        }
    }
    return true;
}

/*
 * @routine C1:F533 BattleLearnGroupTechniques
 * WHAT IT DOES: Adds those techniques of a group of two or three that are new, and for which all know enough.
 */
static void learn_group_techniques(unsigned number)
{
    const TechniqueGroup *group = &technique_groups[number];
    u8 *known = &game.techniques[CHARACTERS + number];
    SharedNews *news = number < TECHNIQUE_PAIRS ? &pair_news : &triple_news;
    unsigned i;

    for (i = 0; i < group->count; i++) {
        u8 technique = (u8)(group->first + i);

        if (!(*known & (0x80 >> i)) && group_knows_enough(group, i) && !technique_records[technique].needs_leave) {
            *known |= 0x80 >> i;
            news->techniques[news->count++] = technique;
        }
    }
}

/* Finds the group of these characters, a bit for each, and lets it learn. Those that take a stone are not learned. */
static void group_learns(unsigned characters)
{
    unsigned number, i;

    for (number = 0; number < GROUPS_THAT_LEARN; number++) {
        const TechniqueGroup *group = &technique_groups[number];
        unsigned bits = 0;

        for (i = 0; i < COUNT(group->characters) && group->characters[i] != CHARACTER_NONE; i++) {
            bits |= 1u << group->characters[i];
        }
        if (bits == characters) {
            learn_group_techniques(number);
            return;
        }
    }
}

/*
 * @routine C1:F205 BattleLearnTechniques
 * @routine C1:F2DB BattlePartyGroups
 * WHAT IT DOES: Gives the party the technique points of a battle and finds the techniques they bring.
 * HOW: Each member who stands and has not learned all takes the points for himself. Then the pairs that the party can
 * form learn, and the three together: first the two who come last among the characters, then the first and the last,
 * then the first two.
 */
void BattleLearnTechniques(void)
{
    unsigned present[MEMBERS];          /* a bit for each who stands, by the order of the characters */
    unsigned count = 0, character;
    u8 member;

    for (member = 0; member < MEMBERS; member++) {
        if (who_stands[member] != WHO_NONE && !(fighters[member].marks & MARK_LEARNS_NOTHING)) {
            member_gets_points(member);
        }
    }
    for (character = 0; character < CHARACTERS; character++) {
        if (member_place_of[character] < MEMBERS && who_stands[member_place_of[character]] != WHO_NONE) {
            present[count++] = 1u << character;
        }
    }
    if (count == MEMBERS) {
        group_learns(present[1] | present[2]);
        group_learns(present[0] | present[2]);
        group_learns(present[0] | present[1]);
        group_learns(present[0] | present[1] | present[2]);
    } else if (count == 2) {
        group_learns(present[0] | present[1]);
    }
}
