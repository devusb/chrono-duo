/* map_lookups.c: what the open world has at a place. */
#include "world/world_map.h"
#include "world/world_objects.h"

/*
 * @routine C2:6263 WorldReadExitName
 *
 * WHAT IT DOES: The name of the exit under the leader is the one to be shown.
 */
void WorldReadExitName(void)
{
    world_map.place_name = world_map.exits[world_map.exit_found].name;
}

/*
 * @routine C2:626E WorldReadEventScript
 *
 * WHAT IT DOES: Gives the script that the event under the leader starts.
 */
u16 WorldReadEventScript(void)
{
    return world_event_scripts[world_map.number][world_map.events[world_map.event_found].script];
}

/*
 * @routine C2:6286 WorldReadThirdRecord
 *
 * WHAT IT DOES: Notes the value that the mark under the leader has.
 */
void WorldReadMark(void)
{
    world_map.mark_value = world_map.marks[world_map.mark_found].value;
}

/*
 * @routine C2:62AE WorldReadGround
 *
 * WHAT IT DOES: Says what the ground is like at a small tile: whether one can walk, land or enter there.
 *
 * HOW: The kinds are those of layer 2's big tiles, one for each quarter.
 */
u8 WorldReadGround(int column, int row)
{
    u8 big_tile;

    column = (column % WORLD_COLUMNS + WORLD_COLUMNS) % WORLD_COLUMNS;
    row &= WORLD_ROWS - 1;
    big_tile = world_map.map[1][row / 2][column / 2];
    return world_ground_kinds[world_record()->ground_kinds][big_tile][row % 2 * 2 + column % 2];
}

/*
 * @routine C2:62ED WorldReadArea
 *
 * WHAT IT DOES: Gives the number, 0 to 15, of the region a big tile lies in.
 */
u8 WorldReadRegion(int column, int row)
{
    column = (column % WORLD_BIG_COLUMNS + WORLD_BIG_COLUMNS) % WORLD_BIG_COLUMNS;
    return world_regions[world_record()->regions][row & (WORLD_BIG_ROWS - 1)][column];
}
