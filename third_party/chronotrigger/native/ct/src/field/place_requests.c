/* place_requests.c: what the scripts and the player ask of the field, done between two frames: leaving the place,
   menus, doors and chests, moved pieces of the map, and battles. */
#include "btlgfx/btlgfx.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "menu/menu.h"

/* Fades out, a step in each turn of the main loop, and goes to the place asked for. Where the party left this one is
   kept, facing the other way. */
static void leave_place(void)
{
    const FieldObject *leader = party_object(0);

    if (field_screen.brightness != 0) {
        field_screen.brightness--;
        return;
    }
    game.left = game.arrival;
    if (leader != NULL) {
        game.left.x = object_column(leader);
        game.left.y = object_row(leader);
        game.left.facing = leader->facing ^ 1;
    }
    game.arrival = exit_taken;
    event_leave(WAY_PLACE, 0);
}

/* The door asked for is opened, with its sound if it was closed. */
static void open_door(void)
{
    const u16 *foot = &field_map.tiles[LAYER_1][field_doors.asked.row][field_doors.asked.column];
    u16 before = *foot;

    field_requests.door = false;
    MapOpenDoor(field_doors.asked);
    if (*foot != before) {
        FieldPlayDoorSound();
    }
}

static void open_chest(void)
{
    field_requests.chest = false;
    FieldPlayChestSound();
    MapOpenChest(field_doors.chest);
}

/* A frame in which the map scrolls as if the player had no control, and nobody moves. */
static Flow scroll_alone(void)
{
    bool control = field_party.player_control;
    Flow flow;

    field_party.player_control = false;
    flow = FieldStandStillFrame();
    field_party.player_control = control;
    return flow;
}

/* Which menu the script's number asks for; 0, the exchange, is not among them. */
static MenuCode menu_of(u8 asked, u8 *argument)
{
    enum { WITH_ARGUMENT = 0x80, SHOP = 2 };

    *argument = 0;
    if (asked & WITH_ARGUMENT) {
        *argument = asked & 0x3F;
        return asked >> 6 == SHOP ? MENU_SHOP : MENU_NAMING;
    }
    return asked & 1 ? MENU_START : MENU_SAVE;
}

/* Fades out and opens the menu that a script has asked for. */
static Flow open_menu(void)
{
    enum { DARKEN, EXCHANGE, IN_MENU, SHOW };
    struct { MenuAnswer answer; } *k;
    FlowStep *step = FLOW_ENTER(k);
    u8 argument;
    MenuCode menu = menu_of(field_requests.menu_asked, &argument);

    for (;;) {
        switch (step->at) {
        case DARKEN:
            if (field_screen.brightness != 0) {
                field_screen.brightness--;
                return scroll_alone();
            }
            FieldLeaveForMenu();
            step->at = field_requests.menu_asked == 0 ? EXCHANGE : IN_MENU;
            break;
        case EXCHANGE:
            if (FieldOpenExchange() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            field_requests.menu = false;
            field_requests.menu_done = true;
            return flow_done();
        case IN_MENU:
            if (MenuOpen(menu, argument, &k->answer) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (k->answer == MENU_GAME_BEGINS) {
                event_leave(WAY_PLACE, 0);
                return flow_done();
            }
            FieldComeBackFromMenu();
            ObjectSpritesClear();
            field_requests.menu = false;
            field_requests.menu_done = true;
            step->at = SHOW;
            break;
        default:
            if (FieldShowAgain() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            return flow_done();
        }
    }
}

/* Copies a piece of the map to another place on it and shows the layers it changed, once the view stands on a whole
   tile. Everybody moves meanwhile. If a script leaves the place, or lets a movie come, the request stays. */
static Flow change_map(void)
{
    enum { BEGIN, ALIGN, CHANGED };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case BEGIN:
        field_view_align = 1;
        step->at = ALIGN;
        // fall through
    case ALIGN:
        MapAlignViewToTile();
        FieldRunObjects();
        if (field_leaves.way != WAY_NONE) {
            field_view_align = 0;
            return flow_done();
        }
        if (field_view_align == 0) {
            field_requests.map_copy = false;
            MapCopyBlock(&map_copy);
            MapDrawCopy(&map_copy, field_requests.layers_to_redraw);
            field_requests.layers_to_redraw = 0;
            step->at = CHANGED;
        }
        return FieldFrameEnds();
    default:
        return flow_done();
    }
}

/* Runs a battle, up to the return on the map. When nobody is there to fight it is skipped. */
static Flow fight(void)
{
    enum { PREPARE, BATTLE, BACK, STANDS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    for (;;) {
        switch (step->at) {
        case PREPARE:
            if (FieldPrepareBattle()) {
                step->at = BATTLE;
                break;
            }
            field_requests.battle = false;
            field_requests.battle_done = true;
            step->at = STANDS;
            return FieldStandStillFrame();
        case BATTLE:
            if (BattleRun() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            field_requests.battle = false;
            field_requests.battle_done = true;
            step->at = BACK;
            break;
        case BACK:
            if (FieldReturnFromBattle() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (field_leaves.way != WAY_NONE) {
                return flow_done();
            }
            FieldReopenDoors();
            step->at = STANDS;
            return FieldStandStillFrame();
        default:
            return flow_done();
        }
    }
}

/*
 * @routine C0:0C76 FieldDoRequests
 * WHAT IT DOES: Goes on with fades and does what scripts and the player have asked for: go to another place, open a
 *   menu, open a door, open a chest, move a piece of the map, start a battle.
 * HOW: Leaving and menus come first, and nothing else is done in that turn. A battle waits for the turn after a change
 *   of the map.
 */
Flow FieldDoRequests(void)
{
    enum { LOOK, MENU, MAP_COPY, BATTLE };
    FlowStep *step = FLOW_ENTER_PLAIN();
    Flow flow;

    if (step->at == LOOK) {
        if (brightness_fade.goes_on) {
            FieldFadeBrightness();
        }
        if (tint_fade.goes_on) {
            FieldFadeColour();
        }
        if (field_requests.leave) {
            leave_place();
            return flow_done();
        }
        if (field_requests.menu) {
            step->at = MENU;
        } else {
            if (field_requests.door) {
                open_door();
            }
            if (field_requests.chest) {
                open_chest();
            }
            if (!field_requests.map_copy && !field_requests.battle) {
                return flow_done();
            }
            step->at = field_requests.map_copy ? MAP_COPY : BATTLE;
        }
    }
    switch (step->at) {
    case MENU:
        flow = open_menu();
        break;
    case MAP_COPY:
        flow = change_map();
        break;
    default:
        flow = fight();
        break;
    }
    return flow == FLOW_WAITS ? FLOW_WAITS : flow_done();
}

/*
 * @routine C0:28AA FieldForgetDoors
 * WHAT IT DOES: Empties the list of doors opened in this place.
 */
void FieldForgetDoors(void)
{
    field_doors.opened_count = 0;
}

/*
 * @routine C0:28E1 FieldReopenDoors
 * WHAT IT DOES: Opens all noted doors again on a map that was just loaded, without a sound.
 */
void FieldReopenDoors(void)
{
    for (unsigned n = 0; n < field_doors.opened_count; n++) {
        MapOpenDoor(field_doors.opened[n]);
    }
}
