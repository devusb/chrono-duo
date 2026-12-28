/* btlgfx_scripts_state.c: the state of an action's animation, and whom its commands are for (btlgfx_scripts.h). */
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

ActionScript script;
ActionShow action_show;
ActionLook action_look;
ColourLoop colour_loops[COLOUR_LOOPS];

/* A coordinate of the action's points, by its number behind theirs; NULL for none. */
static s16 *point_part(unsigned number)
{
    unsigned part = number - SCRIPT_ACTION_POINTS;
    Point *point;

    if (number < SCRIPT_ACTION_POINTS || part >= 2 * ACTION_POINTS) {
        return NULL;
    }
    point = &action_show.points[part / 2];
    return part % 2 == 0 ? &point->x : &point->y;
}

int script_number(unsigned number)
{
    const s16 *part = point_part(number);

    if (number < SCRIPT_VARIABLES) {
        return script.variables[number];
    }
    switch (number) {
    case SCRIPT_EFFECT_RUNNING:
        return screen_effect.running;
    case SCRIPT_FIRST:
        return script.first;
    case SCRIPT_SECOND:
        return script.second;
    case SCRIPT_MARK_X:
        return script.mark_x;
    case SCRIPT_MARK_Y:
        return script.mark_y;
    default:
        return part != NULL ? *part : 0;
    }
}

void script_number_set(unsigned number, int value)
{
    s16 *part = point_part(number);

    if (number < SCRIPT_VARIABLES) {
        script.variables[number] = (s16)value;
        return;
    }
    switch (number) {
    case SCRIPT_EFFECT_RUNNING:
        screen_effect.running = value != 0;
        break;
    case SCRIPT_FIRST:
        script.first = (u8)value;
        break;
    case SCRIPT_SECOND:
        script.second = (u8)value;
        break;
    case SCRIPT_MARK_X:
        script.mark_x = (s16)value;
        break;
    case SCRIPT_MARK_Y:
        script.mark_y = (s16)value;
        break;
    default:
        if (part != NULL) {
            *part = (s16)value;
        }
        break;
    }
}

u8 script_actor(unsigned n)
{
    if (n == PART_ACTOR) {
        return action_show.actor;
    }
    if (n < PART_FIRST_TARGET) {
        return action_show.helpers[n - PART_HELPER_1];
    }
    return n - PART_FIRST_TARGET < FIGHTERS ? action_show.targets[n - PART_FIRST_TARGET] : FIGHTER_NONE;
}

unsigned script_figures(unsigned part, u8 list[FIGHTERS])
{
    unsigned count = 0;

    if (part < PART_TARGETS) {
        u8 figure = script_actor(part);

        if (figure != FIGHTER_NONE) {
            list[count++] = figure;
        }
    } else if (part == PART_TARGETS) {
        const u8 *others = &action_show.targets[1];     /* the first has a part of his own */

        while (count < FIGHTERS && others[count] != FIGHTER_NONE) {
            list[count] = others[count];
            count++;
        }
    }
    return count;
}

unsigned script_movers(unsigned part, u8 list[FIGHTERS])
{
    if (part_is_sprite(part)) {
        list[0] = (u8)(MOVER_FIGURES + part_sprite(part));
        return 1;
    }
    return script_figures(part, list);      /* a figure's mover has the figure's number */
}
