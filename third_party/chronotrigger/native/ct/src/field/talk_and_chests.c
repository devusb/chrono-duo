/* talk_and_chests.c: the button for talking and searching: who stands before the leader, and what lies in the chest
   there. */
#include <stdlib.h>

#include "battle/battle.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "input/pads.h"
#include "menu/menu.h"

/*
 * @routine C0:1CFC FieldFindTalkPartner, C0:1D5E FieldTalkUp, C0:1D84 FieldTalkDown, C0:1DAB FieldTalkLeft, C0:1DD1
 *   FieldTalkRight, C0:1DA7 FieldTalkTooFar
 * WHAT IT DOES: Finds the object the leader faces and is close enough to talk to: up to 28 dots ahead and 12 to either
 *   side. NO_OBJECT: there is none.
 * HOW: Asks about every object on the original's screen, from the last down to the second. The first that is close
 *   enough is taken, not the nearest.
 */
u8 FieldTalkPartner(void)
{
    enum { REACH = 28 * STEP_DOT, REACH_ASIDE = 12 * STEP_DOT };
    const FieldObject *leader = party_object(0);

    if (leader == NULL) {
        return NO_OBJECT;
    }
    for (int number = object_count - 1; number > 0; number--) {
        const FieldObject *object = &field_objects[number];
        int across = (s16)(object->x - leader->x), down = (s16)(object->y - leader->y);
        bool upright = leader->facing == FACE_UP || leader->facing == FACE_DOWN;
        int ahead = upright ? down : across, aside = upright ? across : down;

        if (leader->facing == FACE_UP || leader->facing == FACE_LEFT) {
            ahead = -ahead;
        }
        if (object != leader && object->on_screen && !object->out_of_play && ahead >= 0 && ahead < REACH
            && abs(aside) < REACH_ASIDE) {
            return (u8)number;
        }
    }
    return NO_OBJECT;
}

/* The chest whose own tile this is, or NULL. */
static const PlaceChest *chest_at(int column, int row)
{
    unsigned count;
    const PlaceChest *chests = chests_of(game.arrival.place % PLACES, &count);
    TileSpot tile = MapInside(column, row);
    u8 number = field_map.chests[tile.row][tile.column];

    if (number == NO_CHEST || number >= count || chests[number].column != column || chests[number].row != row) {
        return NULL;
    }
    return &chests[number];
}

/*
 * @routine C0:1E9A FieldSearchUp, C0:1EC7 FieldSearchDown, C0:1EE0 FieldSearchLeft, C0:1EF7 FieldSearchRight, C0:1EDE
 *   FieldSearchNothing
 * WHAT IT DOES: Looks for a chest on the tile before the leader, and upwards, if there is none, on the one behind that
 *   too.
 */
const PlaceChest *FieldChestAhead(void)
{
    const FieldObject *leader = party_object(0);
    const PlaceChest *chest;
    int column, row;

    if (leader == NULL) {
        return NULL;
    }
    column = object_column(leader);
    row = object_row(leader);
    switch ((Facing)leader->facing) {
    case FACE_UP:
        chest = chest_at(column, row - 1);
        return chest != NULL ? chest : chest_at(column, row - 2);
    case FACE_DOWN:
        return chest_at(column, row + 1);
    case FACE_LEFT:
        return chest_at(column - 1, row);
    default:
        return chest_at(column + 1, row);
    }
}

/*
 * @routine C0:1F0E FieldShowOwnText
 * WHAT IT DOES: Opens a text window with one of the field's own texts, those about chests. The leader is the speaker.
 */
static void show_chest_text(ChestText text)
{
    FieldDialogueStart((u8)text, true, DIALOGUE_BY_GAME);
    dialogue.speaker = field_party.members[0];
}

/*
 * @routine C0:1DF4 FieldSearchChest
 * WHAT IT DOES: Opens the chest before the leader: gives the party what is in it, asks for the open chest's picture and
 *   shows the text that says what was found, or that it is empty. While a window is open nothing happens. Some chests
 *   open without a word.
 */
static void search_chest(void)
{
    const PlaceChest *chest = FieldChestAhead();

    if (dialogue.step != DIALOGUE_NONE || chest == NULL) {
        return;
    }
    if (MapChestTaken(chest->number)) {
        show_chest_text(CHEST_TEXT_EMPTY);
        return;
    }
    MapTakeChest(chest->number);
    field_doors.chest = MapInside(chest->column, chest->row);
    field_requests.chest = true;
    if (chest->holds == CHEST_MONEY) {
        BattleAddMoney(chest->what);
        dialogue.writer.inserts[0] = chest->what;
        show_chest_text(CHEST_TEXT_MONEY);
    } else if (chest->holds == CHEST_ITEM) {
        BattleAddItem((u8)chest->what);
        dialogue.writer.item = (u8)chest->what;
        show_chest_text(CHEST_TEXT_ITEM);
    }
}

/*
 * @routine C0:1AAC FieldCheckTalkButton
 * WHAT IT DOES: Looks at the button for talking: lets a waiting text go on, or starts the talk function of the one the
 *   leader faces, and opens the chest before the leader.
 * HOW: Without control nothing but the text reacts. An object that the leader has run into is taken without a search.
 *   One that is found counts as touched in this frame too.
 */
void FieldCheckTalkButton(void)
{
    if ((buttons.pressed & WORK_CONFIRM) == 0) {
        return;
    }
    if (dialogue.wait == FOR_THE_BUTTON) {
        dialogue.wait = 0;
        return;
    }
    if (!field_party.player_control || party_object(0) == NULL) {
        return;
    }
    if (field_party.talk == NO_OBJECT) {
        field_party.talk = FieldTalkPartner();
    }
    if (field_party.talk != NO_OBJECT) {
        EventTalkToObject(field_party.talk);
    }
    search_chest();
}
