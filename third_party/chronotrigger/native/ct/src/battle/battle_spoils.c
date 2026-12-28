/* battle_spoils.c: what a battle brings: collected as the enemies fall, and told to the player at the end. */
#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"
#include "battle/battle_party.h"
#include "btlgfx/btlgfx.h"

/* Puts an item in the first free of three places, once. */
static void keep_item(u8 items[SPOILS_BY_CHANCE], u8 item)
{
    unsigned i;

    for (i = 0; i < SPOILS_BY_CHANCE && items[i] != item; i++) {
        if (items[i] == 0) {
            items[i] = item;
            return;
        }
    }
}

/*
 * @routine FD:ABA2 BattleCollectSpoils
 * WHAT IT DOES: Collects what a fallen enemy leaves: experience, money, technique points and perhaps an item.
 * HOW: If the item he drops is not the one he can be robbed of, he leaves it nine times out of ten and only if he still
 * has it; if both are the same, he always leaves it.
 */
void BattleCollectSpoils(u8 fighter)
{
    enum { CHANCE = 90 };
    const EnemyLoot *loot;

    if (who_takes_part[fighter] == WHO_NONE) {
        return;
    }
    loot = &enemy_loot[who_takes_part[fighter]];
    spoils.experience += loot->experience;
    spoils.money += loot->money;
    spoils.technique_points += loot->technique_points;

    if (loot->dropped_item == 0) {
        return;
    }
    if (loot->dropped_item == loot->robbed_item) {
        keep_item(&spoils.items[SPOILS_BY_CHANCE], loot->dropped_item);
    } else if (dropped_item_left[fighter - FIRST_ENEMY] && BattleRandomBetween(100, 0) < CHANCE) {
        keep_item(spoils.items, loot->dropped_item);
    }
}

/*
 * @routine FD:B201 BattleExperienceToMoney
 * WHAT IT DOES: Turns the experience of a battle into money if a member wears the accessory for it.
 */
void BattleExperienceToMoney(void)
{
    if (money_for_experience) {
        spoils.money += spoils.experience;
        spoils.experience = 0;
    }
}

/* What there is to tell, in this order. */
typedef enum Topic {
    TOPIC_EXPERIENCE, TOPIC_POINTS, TOPIC_MONEY, TOPIC_ITEMS,
    TOPIC_LEVELS, TOPIC_TECHNIQUES,     /* of one member after the other */
    TOPIC_PAIRS, TOPIC_TRIPLES, TOPICS
} Topic;

/* The message that comes next: one of a topic, which may have many. */
typedef struct Telling { u8 topic, member, next; } Telling;

/* Sets an amount for a message; nothing is said of none. */
static bool tell_amount(u32 amount)
{
    message_values.numbers[0] = amount;
    return amount != 0;
}

/* Makes the message of a topic that is due, if there is one: its values, and that the next one is due. */
static bool make_message(Telling *telling)
{
    const MemberNews *news = &member_news[telling->member];
    u8 next = telling->next++;

    switch (telling->topic) {
    case TOPIC_EXPERIENCE:
        return next == 0 && spoils.tells_experience && tell_amount(spoils.experience);
    case TOPIC_POINTS:
        return next == 0 && spoils.tells_points && tell_amount(spoils.technique_points);
    case TOPIC_MONEY:
        return next == 0 && tell_amount(spoils.money);
    case TOPIC_ITEMS:
        while (next < SPOILS_ITEMS && spoils.items[next] == 0) {
            next++;
        }
        telling->next = next + 1;
        if (next < SPOILS_ITEMS) {
            message_values.item = spoils.items[next];
        }
        return next < SPOILS_ITEMS;
    case TOPIC_LEVELS:
        message_values.numbers[0] = who_stands[telling->member];
        return who_stands[telling->member] != WHO_NONE && next < news->levels;
    case TOPIC_TECHNIQUES:
        if (who_stands[telling->member] == WHO_NONE || next >= news->technique_count) {
            return false;
        }
        message_values.numbers[0] = who_stands[telling->member];
        message_values.numbers[1] = news->techniques[next];
        return true;
    case TOPIC_PAIRS:
        return next < pair_news.count && tell_amount(pair_news.techniques[next]);
    case TOPIC_TRIPLES:
        return next < triple_news.count && tell_amount(triple_news.techniques[next]);
    }
    return false;
}

/* Goes on to the next topic, or to the next member's levels. */
static void next_topic(Telling *telling)
{
    telling->next = 0;
    if (telling->topic == TOPIC_TECHNIQUES && telling->member < MEMBERS - 1) {
        telling->member++;
        telling->topic = TOPIC_LEVELS;
    } else {
        telling->topic++;
    }
}

/*
 * @routine FD:AD17 BattleTellSpoils
 * WHAT IT DOES: Tells the player what a battle has brought: experience, technique points, money, items, new levels and
 * new techniques.
 */
Flow BattleTellSpoils(void)
{
    static const u8 messages[TOPICS] = {
        [TOPIC_EXPERIENCE] = MESSAGE_EXPERIENCE, [TOPIC_POINTS] = MESSAGE_POINTS, [TOPIC_MONEY] = MESSAGE_MONEY,
        [TOPIC_ITEMS] = MESSAGE_ITEM, [TOPIC_LEVELS] = MESSAGE_LEVEL, [TOPIC_TECHNIQUES] = MESSAGE_TECHNIQUE,
        [TOPIC_PAIRS] = MESSAGE_PAIR_TECHNIQUE, [TOPIC_TRIPLES] = MESSAGE_TRIPLE_TECHNIQUE,
    };
    enum { FINDS, SAYS };
    Telling *k;
    FlowStep *step = FLOW_ENTER(k);

    while (k->topic < TOPICS) {
        if (step->at == FINDS) {
            if (!make_message(k)) {
                next_topic(k);
                continue;
            }
            step->at = SAYS;
        }
        if (BattleGfxMessage(messages[k->topic]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = FINDS;
    }
    return flow_done();
}
