/* script_map.c: the commands of the worlds' scripts that work on the world itself: its tiles, its places, who leads
   on it, and leaving it. */
#include "world/world_map.h"
#include "world/world_scripts.h"

/*
 * @routine C2:1100 WorldScriptOpenMap
 *
 * WHAT IT DOES: The party leaves the world for another place.
 */
WorldScriptGoes WorldStepOpenMap(WorldObject *object, const WorldStep *step)
{
    (void)object;
    WorldGoTo((Arrival){ .place = step->to, .x = (u8)step->x, .y = (u8)step->y, .facing = step->what });
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:116B WorldScriptSetTile
 *
 * WHAT IT DOES: Puts another big tile somewhere in the world.
 */
WorldScriptGoes WorldStepSetTile(WorldObject *object, const WorldStep *step)
{
    (void)object;
    WorldPutBigTile(step->what, (unsigned)step->x, (unsigned)step->y, (u8)step->to);
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:1B2F WorldScriptCopyTiles
 *
 * WHAT IT DOES: Copies a rectangle of big tiles to another place, even to the other layer.
 */
WorldScriptGoes WorldStepCopyTiles(WorldObject *object, const WorldStep *step)
{
    const WorldTileCopy *copy = &world_tile_copies[step->to];

    (void)object;
    for (unsigned row = 0; row < copy->height; row++) {
        for (unsigned column = 0; column < copy->width; column++) {
            u8 tile = world_map.map[copy->layer][(copy->row + row) % WORLD_BIG_ROWS]
                                   [(copy->column + column) % WORLD_BIG_COLUMNS];

            WorldPutBigTile(copy->to_layer, copy->to_column + column, copy->to_row + row, tile);
        }
    }
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:11B2 WorldScriptTakeOver
 *
 * WHAT IT DOES: Names the script by which a character walks, whichever place in the party that one has. Whoever is not
 * in the party has none.
 */
WorldScriptGoes WorldStepTakeOver(WorldObject *object, const WorldStep *step)
{
    enum { NOBODY_OF_THE_PARTY = 7 };

    (void)object;
    if (step->what == NOBODY_OF_THE_PARTY) {
        world_map.other_script = step->to;
        return SCRIPT_GOES_ON;
    }
    for (unsigned member = 0; member < PARTY; member++) {
        if (game.march[member] == step->what) {
            world_map.walker_scripts[member] = step->to;
            break;
        }
    }
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:1947 WorldScriptDrawLayer
 *
 * WHAT IT DOES: Shows a layer from the place that the script has put it to.
 */
WorldScriptGoes WorldStepDrawLayer(WorldObject *object, const WorldStep *step)
{
    (void)object;
    WorldDrawLayer(step->what);
    return SCRIPT_GOES_ON;
}

/* An exit, or a place where something starts, does what it is for, or nothing. */
static void switch_place(const WorldStep *step, bool on)
{
    if (step->what == LIST_EXITS) {
        world_map.exits[step->to].on = on;
    } else {
        world_map.events[step->to].on = on;
    }
}

/*
 * @routine C2:1A52 WorldScriptPlaceOn
 *
 * WHAT IT DOES: Makes an exit or an event of the world work.
 */
WorldScriptGoes WorldStepPlaceOn(WorldObject *object, const WorldStep *step)
{
    (void)object;
    switch_place(step, true);
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:1AAC WorldScriptPlaceOff
 *
 * WHAT IT DOES: Makes an exit or an event of the world do nothing.
 */
WorldScriptGoes WorldStepPlaceOff(WorldObject *object, const WorldStep *step)
{
    (void)object;
    switch_place(step, false);
    return SCRIPT_GOES_ON;
}
