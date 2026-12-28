/* leader_place_triggers.c: what happens when the leader has stepped on a marked tile: the place's name comes up, a
   script starts, or both. */
#include "world/world_map.h"
#include "world/world_people.h"

/* The script of the event underfoot leads the party from here on. An event happens once. */
static void hand_over_to_script(void)
{
    WorldStartScript(WorldReadEventScript());
    for (unsigned member = 0; member < PARTY; member++) {
        world_map.walker_scripts[member] = NO_WORLD_STEP;
    }
    world_map.events[world_map.event_found].on = false;
    world_map.event_over = false;
    game.travel.guidance = LED_BY_SCRIPT;
}

/*
 * @routine C2:3349 WorldPlaceTriggersRun
 * @routine C2:338E WorldPlaceTriggerNone
 * @routine C2:338F WorldPlaceTriggerExit
 * @routine C2:339A WorldPlaceTriggerMark
 * @routine C2:33AA WorldPlaceTriggerEvent
 * @routine C2:33D4 WorldPlaceTriggerExitAndEvent
 *
 * WHAT IT DOES: Acts on what was found under the leader. An exit has its name shown; an event has its script started,
 * which leads the party until it is over. A mark counts only where there is neither: its value is noted and the main
 * loop stands still for good.
 */
void WorldPlaceTriggersRun(void)
{
    world_map.place_name = 0;
    if (world_map.exit_found != NOTHING_FOUND) {
        WorldReadExitName();
    }
    if (world_map.event_found != NOTHING_FOUND) {
        hand_over_to_script();
    } else if (world_map.exit_found == NOTHING_FOUND && world_map.mark_found != NOTHING_FOUND) {
        WorldReadMark();
        world_map.main_state = WORLD_RESTS;
    }
}
