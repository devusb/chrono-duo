/* event_party_formation.c: event commands that send the three members of the party to places of their own and bring
   them together again. */
#include "field/field_events.h"

/* In a member's own walking script: the column, the row, a byte left alone, and the facing. */
enum { GOAL_COLUMN = 8, GOAL_ROW = 9, GOAL_FACING = 11 };

/* Fills in where a member walks to and how it turns. The command has a byte for each direction; the two top bits
   together say which way the member faces afterwards. */
static void set_goal(u16 script, u16 at)
{
    enum { TILE = 0x7F, TOP_BIT = 0x80 };
    u8 column = EventByte(at), row = EventByte((u16)(at + 1));

    script_data[script + GOAL_COLUMN] = column & TILE;
    script_data[script + GOAL_ROW] = row & TILE;
    script_data[script + GOAL_FACING] = (u8)((column & TOP_BIT ? 2 : 0) + (row & TOP_BIT ? 1 : 0));
}

/* Whether a member still runs one of the game's own scripts, which are at the most urgent level. */
static bool anybody_under_way(void)
{
    for (unsigned member = 0; member < PARTY; member++) {
        const FieldObject *object = party_object(member);

        if (object != NULL && object->level == 0) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C0:326C EventSendParty
 * WHAT IT DOES: Event command $D9: the leader and the followers walk to a tile each and turn the way they are told.
 * HOW: The first time it fills in the game's own walking scripts and starts them for those members there are; a
 *   counter then says how many are on their way, and each arrival counts it up. When all have arrived the followers'
 *   trail begins anew, and the command is over once nobody is at the most urgent level any longer.
 */
EventNext EventSendParty(u16 at)
{
    enum { LENGTH = 7 };
    unsigned on_their_way = 0;

    if (field_party.sending != PARTY_STAYS) {
        if (field_party.sending < PARTY_ALL_STARTED) {
            return event_stop(at);
        }
        PartyTrailRestart();
        if (anybody_under_way()) {
            return event_stop(at);
        }
        field_party.sending = PARTY_STAYS;
        return event_stop((u16)(at + LENGTH));
    }
    field_party.player_control = false;
    while (on_their_way < PARTY && party_object(on_their_way) != NULL) {
        u16 script = (u16)(OWN_SCRIPT_WALK + on_their_way * OWN_SCRIPT_WALK_APART);

        set_goal(script, (u16)(at + 1 + 2 * on_their_way));
        EventBeginFunction(field_party.members[on_their_way], 0, script);
        on_their_way++;
    }
    field_party.sending = (u8)(PARTY_ALL_STARTED - on_their_way);
    return event_stop(at);
}

/*
 * @routine C0:345A EventGatherParty
 * WHAT IT DOES: Event command $DA: the followers walk to the leader, and follow again from there. A party of one has
 *   nothing to do.
 */
EventNext EventGatherParty(u16 at)
{
    if (party_object(1) == NULL) {
        return event_stop((u16)(at + 1));
    }
    if (field_party.gather_command) {
        if (field_party.gathering < PARTY_IS_THERE) {
            return event_stop(at);
        }
        field_party.gather_command = false;
        PartyTrailRestart();
        return event_go_on((u16)(at + 1));
    }
    EventBeginFunction(field_party.members[1], 0, OWN_SCRIPT_GATHER);
    field_party.gathering = PARTY_ONE_GOES;
    if (party_object(2) != NULL) {
        EventBeginFunction(field_party.members[2], 0, OWN_SCRIPT_GATHER);
        field_party.gathering = PARTY_TWO_GO;
    }
    field_party.gather_command = true;
    return event_stop(at);
}
