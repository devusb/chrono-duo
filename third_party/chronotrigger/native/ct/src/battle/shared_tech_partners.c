/* shared_tech_partners.c: whether those who wait to do a technique together still can. */
#include "battle/battle_party.h"

/*
 * @routine C1:B575 BattleDropOrdersWithoutPartner
 * WHAT IT DOES: Takes the orders back from all who wait for a shared technique when one of them can no longer act. A
 * member without partners is looked at too.
 */
void BattleDropOrdersWithoutPartner(void)
{
    bool marked[MEMBERS] = { false };
    unsigned member, i;

    for (member = 0; member < MEMBERS; member++) {
        bool group[MEMBERS] = { false };
        bool off = false;

        group[member] = true;
        for (i = 0; i < 2; i++) {
            u8 partner = member_orders[member].partners[i];

            if (partner < MEMBERS) {
                group[partner] = true;
            }
        }
        for (i = 0; i < MEMBERS; i++) {
            off |= group[i] && !BattleCanTakePart((u8)i);
        }
        for (i = 0; i < MEMBERS; i++) {
            marked[i] |= off && group[i];
        }
    }
    BattlePartnersActed(marked, true);
}
