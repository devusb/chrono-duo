/* battle_handover.c: from the map into a battle: who takes part, where everybody stands on the screen, and what the
   ground is there. Battles are fought where the enemies are met, on the map's own picture. */
#include <string.h>

#include "field/field.h"
#include "field/field_colours.h"
#include "field/field_events.h"
#include "field/field_frame.h"

enum { ENEMIES_CHOSEN = 6 };

/* A tile on the screen, counted from the one at the view's corner. */
static u8 from_view(u8 tile, u8 view) { return (u8)(tile - (view >> 1)); }

static BattlePlace place_on_screen(const FieldObject *object, u8 pose)
{
    return (BattlePlace){
        .column = from_view(object_column(object), MapViewLeft()), .row = from_view(object_row(object), MapViewTop()),
        .dot_x = object->screen_x & 15, .dot_y = object->screen_y & 15, .pose = pose
    };
}

/*
 * @routine C0:0617 FieldFindEnemies
 * WHAT IT DOES: Finds the enemies near enough to fight, six at most: those that are shown, or kept back for a battle,
 *   and stand in columns 1 to 14 and rows 1 to 13 of the original's screen. Hands back how many.
 * HOW: Goes through the place's objects from the last down to the second; the first is the place itself.
 */
static unsigned find_enemies(u8 found[ENEMIES_CHOSEN])
{
    enum { COLUMNS_END = 15, ROWS_END = 14 };
    unsigned count = 0;

    for (int number = object_count - 1; number > 0 && count < ENEMIES_CHOSEN; number--) {
        const FieldObject *object = &field_objects[number];
        u8 column = from_view(object_column(object), MapViewLeft()), row = from_view(object_row(object), MapViewTop());

        if (object_is_enemy(object) && (object->drawing_state < 0 || object->on_screen)
            && column != 0 && column < COLUMNS_END && row != 0 && row < ROWS_END) {
            found[count++] = (u8)number;
        }
    }
    return count;
}

/*
 * @routine C0:039B FieldTellBattleGround
 * WHAT IT DOES: Gives the battle the ground of the part of the map on the screen, 16 by 16 tiles from the view's
 *   corner, and has all colours shown as they are meant.
 */
static void tell_ground(void)
{
    enum { CLOSED = 0x80 };

    for (int row = 0; row < 16; row++) {
        for (int column = 0; column < 16; column++) {
            const MapGround *ground = MapGroundOf(MapInside((MapViewLeft() >> 1) + column, (MapViewTop() >> 1) + row));

            battle_request.walls[0][row][column] = ground->square_closed ? CLOSED : 0;
            battle_request.walls[1][row][column] = ground->closed_to_objects ? CLOSED : 0;
        }
    }
    memcpy(shown_colours, screen_colours, sizeof shown_colours);
    for (unsigned object = 0; object < FIELD_OBJECTS; object++) {
        memcpy(object_palettes[object].shown, object_palettes[object].meant, sizeof object_palettes[object].shown);
    }
}

/*
 * @routine C0:041A FieldTellBattleParty
 * WHAT IT DOES: Gives the battle the places of the party's one to three members on the screen, and gives their sprites
 *   the depth they have in a battle.
 */
static void tell_party(void)
{
    enum { BEFORE_ALL = 0x10 };

    for (unsigned member = 0; member < PARTY; member++) {
        FieldObject *object = party_object(member);

        if (object != NULL) {
            battle_request.party[member] = place_on_screen(object, object->pose);
            object->upper_priority = object->lower_priority = battle_request.setup & BEFORE_ALL ? 3 : 2;
        }
    }
}

/*
 * @routine C0:0557 FieldTellBattleEnemy
 * WHAT IT DOES: Enters one enemy into the battle's list: place, kind, picture and colours. One without a place in
 *   battles is left out.
 */
static void tell_enemy(u8 number)
{
    FieldObject *object = &field_objects[number];
    BattleEnemyPlace *place;

    if (object->battle_place >= BATTLE_ENEMIES) {
        return;
    }
    battle_objects[object->battle_place] = number;
    if (object->drawing_state < 0) {
        ObjectFindEnemyPalette(object);
    }
    place = &battle_request.enemies[object->battle_place];
    *place = (BattleEnemyPlace){
        .place = place_on_screen(object, object->look.size == LOOK_HUGE ? 0 : object->pose),
        .there = true, .kind = object->kind, .size = object->look.size, .stays = object->type == OBJECT_ENEMY_STAYS,
        .kept_back = object->drawing_state < 0, .picture_set = object->look.figure, .colours = object->colours,
        .palette = object->palette_number == NO_PALETTE_NUMBER ? 0 : object->palette_number
    };
}

/*
 * @routine C0:024C FieldPrepareBattle, C0:038F FieldTellBattle, C0:04ED FieldTellBattleEnemies, C0:066D
 *   FieldTellBattlePicture
 * WHAT IT DOES: Gets the field ready for the battle a script has asked for. False when there is nobody to fight: the
 *   battle is skipped then, and the followers gather again.
 * HOW: An open window is closed, the battle is told the places and the ground, and the leader's tile and facing are
 *   kept. The picture needs no telling: it is the field's own.
 */
bool FieldPrepareBattle(void)
{
    u8 enemies[ENEMIES_CHOSEN];
    unsigned count = find_enemies(enemies);
    const FieldObject *leader = party_object(0);

    if (count == 0) {
        FieldGatherParty();
        return false;
    }
    if (dialogue.step != DIALOGUE_NONE) {
        FieldDialogueClose();
    }
    tell_ground();
    tell_party();
    memset(battle_request.enemies, 0, sizeof battle_request.enemies);
    memset(battle_objects, NO_OBJECT, sizeof battle_objects);
    for (unsigned n = 0; n < count; n++) {
        tell_enemy(enemies[n]);
    }
    field_screen.main = field_map.main;
    field_screen.sub = field_map.sub;
    field_screen.mixing = field_map.mixing;
    field_screen.unmixed = REGION_NEVER;
    if (leader != NULL) {
        game.arrival.x = object_column(leader);
        game.arrival.y = object_row(leader);
        game.arrival.facing = leader->facing;
    }
    return true;
}

/*
 * @routine C0:0AFF FieldBattleLineTables, C0:0005 FieldEnterLineTables
 * WHAT IT DOES: What the place changes from line to line, for a battle, which goes on with the field's picture.
 */
void FieldBattleLines(void)
{
    FieldLinesShow(true);
}
