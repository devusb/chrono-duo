/* era_map_objects.c: the era's map comes near and goes away, and the marks and the name on it. */
#include "input/pads.h"
#include "world/world_craft.h"
#include "world/world_map.h"

enum { MIDDLE_COLUMN = 32, MIDDLE_ROW = 48, DOTS_A_COLUMN = 8 };        /* the world's first dot, and 8 of it to one */

/*
 * @routine C2:6736 WorldSetTurnMatrix
 * @routine C2:67B3 WorldDivideMatrix
 *
 * WHAT IT DOES: Lays the world's plane at one of its 32 sizes. The leader's place stays where it is.
 */
static void lay_era(unsigned size)
{
    float x = game.travel.walkers[0].x, y = game.travel.walkers[0].y;
    float across = 128.0f / era_map_sizes[size].across, down = 64.0f / era_map_sizes[size].down;
    float column = x / DOTS_A_COLUMN + MIDDLE_COLUMN, line = y / DOTS_A_COLUMN + MIDDLE_ROW;
    int first = picture_first_line(), end = picture_last_line() + 1;
    GroundEdge *edges = picture_ground(&world_plane_tiles, &world_plane_map, first, end);

    picture.ground.outside = GROUND_ENDS;
    for (int row = first; row <= end; row++) {
        edges[row] = (GroundEdge){
            .x = x - column * across, .y = y + ((float)(row + 1) - line) * down, .across_x = across, .across_y = 0
        };
    }
}

/*
 * @routine C2:666C WorldEraTurnObject
 * @routine C2:667D WorldEraTurnStart
 * @routine C2:66AB WorldEraTurnIn
 * @routine C2:66E9 WorldEraTurnWait
 * @routine C2:6704 WorldEraTurnOut
 *
 * WHAT IT DOES: The era comes out of the leader's place until it is there as a whole, waits for the button that closes
 * it, and goes back there.
 */
bool WorldEraTurnObject(WorldObject *object)
{
    enum { COMES, WAITS, GOES, IS_GONE };
    enum { LAST = ERA_MAP_TURN_STEPS - 1 };
    u8 *size = &object->numbers[0];

    switch (object->state) {
    case COMES:
        *size = object->frames < LAST ? (u8)object->frames : LAST;
        if (*size == LAST) {
            object->state = WAITS;
            WorldStartEngineScript(SCRIPT_ERA_MARKS);
        }
        break;
    case WAITS:
        if ((buttons.pressed & BUTTON_B) != 0) {
            object->state = GOES;
            WorldStartEngineScript(SCRIPT_ERA_OUT);
        }
        break;
    case GOES:
        lay_era(*size);
        if (--*size == 0) {
            object->state = IS_GONE;
            world_map.main_state = WORLD_SCENE;
        }
        return false;
    default:                            /* it stays as small as it got while the picture grows dark */
        *size = 1;
        break;
    }
    lay_era(*size);
    return false;
}

/*
 * @routine C2:688A WorldEraScalePlace
 *
 * WHAT IT DOES: Puts a mark where a place of the world is on the era's map.
 */
static void put_mark(WorldObject *mark, Spot place, u8 number)
{
    enum { DEPTH = 3 };

    mark->state = 1;
    world_craft_look(mark, false, DEPTH);
    mark->x = place.x * (WORLD_DOT / DOTS_A_COLUMN) + MIDDLE_COLUMN * WORLD_DOT;
    mark->y = place.y * (WORLD_DOT / DOTS_A_COLUMN) + MIDDLE_ROW * WORLD_DOT;
    WorldSetPicture(mark, number);
}

/* A mark is there until the map is being closed. */
static bool show_mark(WorldObject *mark)
{
    if (world_map.mark != 0) {
        return true;
    }
    WorldPictureScript(mark);
    return false;
}

/*
 * @routine C2:67FA WorldEraMarkParty
 *
 * WHAT IT DOES: Where the party is on the era's map: a mark that blinks.
 */
bool WorldEraPartyMark(WorldObject *mark)
{
    if (mark->state == 0) {
        put_mark(mark, game.travel.walkers[0], PICTURE_ERA_PARTY);
    }
    return show_mark(mark);
}

/*
 * @routine C2:683B WorldEraMarkCraft
 *
 * WHAT IT DOES: The same for the Epoch, when it is in this world.
 */
bool WorldEraCraftMark(WorldObject *mark)
{
    if (mark->state == 0) {
        if (!world_is(game.travel.world_of_epoch)) {
            return true;
        }
        put_mark(mark, game.travel.epoch, PICTURE_ERA_CRAFT);
    }
    return show_mark(mark);
}

/*
 * @routine C2:68A3 WorldEraNameSprite
 *
 * WHAT IT DOES: The era's name under its map.
 */
bool WorldEraNameMark(WorldObject *mark)
{
    enum { PICTURE_ERA_NAME = 0x47, LINE_OF_NAME = 0xC0 };

    if (mark->state == 0) {
        put_mark(mark, (Spot){ 0, 0 }, PICTURE_ERA_NAME);
        world_put_object(mark, era_map_name_places[world_map.number], LINE_OF_NAME);
    }
    return show_mark(mark);
}
