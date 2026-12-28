/* tech_lists.c: which techniques the party knows and can use: the lists behind the technique screen. */
#include <string.h>

#include "menu/menu_tech.h"

bool tech_known[TECHNIQUES], tech_next[TECHNIQUES], tech_for_menu[TECHNIQUES];
u8 tech_needs[CHARACTERS][TECHNIQUES];
bool triples_usable[TRIPLES_WITH_STONES];

static bool is_with_party(u8 character)
{
    for (unsigned place = 0; place < MARCHERS; place++) {
        if (game.march[place] == character) {
            return true;
        }
    }
    return false;
}

static bool all_with_party(const TechniqueGroup *group)
{
    for (unsigned n = 0; n < PARTY; n++) {
        if (group->characters[n] != CHARACTER_NONE && !is_with_party(group->characters[n])) {
            return false;
        }
    }
    return true;
}

/* A technique of a group, counted from 0: bit 7 is the first. */
static bool group_knows(u8 group, unsigned technique)
{
    return (game.techniques[group] & 0x80u >> technique) != 0;
}

static void copy_known(u8 group, unsigned techniques)
{
    for (unsigned n = 0; n < techniques; n++) {
        tech_known[first_tech_of(group) + n] = group_knows(group, n);
    }
}

/*
 * Names each one's next technique beside those known, unless it is magic and nobody has taught them any. It stands
 * behind the last that is known.
 */
static void show_next_one(u8 character)
{
    /* How many each can learn before somebody wakes their magic. */
    enum { ALL = 255 };
    static const u8 before_magic[CHARACTERS] = { 2, 2, 2, ALL, 2, ALL, 0 };
    bool taught = (game.story[STORY_MAGIC_TAUGHT] >> character & 1) != 0;
    unsigned known = OWN_TECHS_EACH;
    unsigned next;

    while (known != 0 && !group_knows(character, known - 1)) {
        known--;
    }
    if (known == OWN_TECHS_EACH || (!taught && known >= before_magic[character])) {
        return;
    }
    next = first_tech_of(character) + known;
    tech_known[next] = true;
    tech_next[next] = true;
    tech_for_menu[next] = false;
}

/* Which of their own techniques the characters of a group need for each that it has. */
static void list_needs(const TechniqueGroup *group)
{
    for (unsigned n = 0; n < group->count; n++) {
        for (unsigned of = 0; of < PARTY; of++) {
            if (group->characters[of] != CHARACTER_NONE) {
                tech_needs[group->characters[of]][group->first + n] = group->needs[n][of];
            }
        }
    }
}

/*
 * @routine FF:F813 MenuTechListsMake
 * WHAT IT DOES: Makes the lists of the technique screen: what each character knows and will learn next, which of their
 * own techniques a pair's or a three's needs, and which can be used from the menu.
 * HOW: Late in the story the screens show those who wait as well, unless the party's things are taken away. What a
 * group knows counts while all of it are with the party.
 */
void MenuTechListsMake(void)
{
    enum { STORY_LATE = 0x49, THINGS_TAKEN = 0x01 };
    bool waiting_too = game.story[STORY_PROGRESS] >= STORY_LATE
                    && (game.story[STORY_FIGHTER_FLAGS] & THINGS_TAKEN) == 0;

    members_shown_count = waiting_too ? members_count : party_count;
    memset(tech_known, 0, sizeof tech_known);
    memset(tech_next, 0, sizeof tech_next);
    memset(tech_needs, 0, sizeof tech_needs);
    for (unsigned technique = 0; technique < TECHNIQUES; technique++) {
        tech_for_menu[technique] = technique != 0 && technique < FIRST_DOUBLE_TECH
                                && (technique_records[technique].reach & REACH_HEALS) != 0;
    }
    MenuTriplesKnown();
    for (u8 character = 0; character < CHARACTERS; character++) {
        if (is_with_party(character)) {
            copy_known(character, OWN_TECHS_EACH);
            show_next_one(character);
        }
    }
    for (u8 n = 0; n < TECHNIQUE_GROUPS; n++) {
        if (all_with_party(&technique_groups[n])) {
            copy_known((u8)(GROUPS_DOUBLE + n), technique_groups[n].count);
        }
        list_needs(&technique_groups[n]);
    }
}

/*
 * @routine FF:F958 MenuTriplesKnown
 * WHAT IT DOES: Finds out which of the last five techniques of three the party can use: all three must be with it, and
 * each must know the one of their own that it takes.
 */
void MenuTriplesKnown(void)
{
    for (unsigned n = 0; n < TRIPLES_WITH_STONES; n++) {
        const TechniqueGroup *group = &technique_groups[GROUPS_THAT_LEARN + n];
        bool usable = all_with_party(group);

        for (unsigned of = 0; of < PARTY && usable; of++) {
            usable = group_knows(group->characters[of], group->needs[0][of] - 1u);
        }
        triples_usable[n] = usable;
    }
}
