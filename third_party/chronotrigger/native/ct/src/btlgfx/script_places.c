/*
 * script_places.c: the animation scripts' commands that put somebody somewhere at once, mark a place for later, and tie
 * sprites and the points of the screen's effects to somebody.
 */
#include "btlgfx/btlgfx_scripts.h"

/*
 * @routine C1:561F BattleGfxScriptPut
 * WHAT IT DOES: Puts whoever the part is for at a place, all targets at the same one.
 */
static u8 put(unsigned part, Point place, u8 length)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);

    for (unsigned n = 0; n < count; n++) {
        movers[list[n]].x = place.x;
        movers[list[n]].y = place.y;
    }
    return length;
}

/*
 * @routine C1:5611 BattleGfxScriptPutAt
 * WHAT IT DOES: Puts a figure at the place that the two operands give.
 */
u8 BattleGfxScriptPutAt(unsigned part, const u8 *command)
{
    return put(part, script_place_in_picture(command[1], command[2]), 3);
}

/*
 * @routine C1:566C BattleGfxScriptPutAtMark
 * WHAT IT DOES: The same, at the place that the script has marked.
 */
u8 BattleGfxScriptPutAtMark(unsigned part, const u8 *command)
{
    (void)command;
    return put(part, (Point){ script.mark_x, script.mark_y }, 1);
}

/*
 * @routine C1:567D BattleGfxScriptPutAtPoint
 * WHAT IT DOES: The same, at a point named by its number.
 */
u8 BattleGfxScriptPutAtPoint(unsigned part, const u8 *command)
{
    return put(part, BattleGfxScriptPoint(command[1], script_mover(part)), 2);
}

/*
 * @routine C1:5694 BattleGfxScriptFollow
 * WHAT IT DOES: A sprite stays with somebody and goes where they go: a figure of the action, or from 9 on another
 *   sprite. battle_frame_work.c carries it.
 */
u8 BattleGfxScriptFollow(unsigned part, const u8 *command)
{
    enum { FIRST_SPRITE_NAMED = 9 };

    if (part_is_sprite(part)) {
        effect_sprites[part_sprite(part)].leader = command[1] < FIRST_SPRITE_NAMED
            ? script_actor(command[1]) : (u8)(LEADER_SPRITE + (command[1] - FIRST_SPRITE_NAMED) % EFFECT_SPRITES);
    }
    script.run_on = true;
    return 2;
}
_Static_assert((int)LEADER_NONE == (int)FIGHTER_NONE, "a figure that is not there leads nobody");

/*
 * @routine C1:56BB BattleGfxScriptFollowNobody
 * WHAT IT DOES: A sprite, by its number, stays with nobody any more.
 */
u8 BattleGfxScriptFollowNobody(unsigned part, const u8 *command)
{
    (void)part;
    effect_sprites[command[1] % EFFECT_SPRITES].leader = LEADER_NONE;
    script.run_on = true;
    return 2;
}

/* ---- the mark ---- */

static void mark(Point place)
{
    script.mark_x = place.x;
    script.mark_y = place.y;
}

/*
 * @routine C1:591A BattleGfxScriptMarkPoint
 * WHAT IT DOES: Marks a point, named by its number, for later commands.
 */
u8 BattleGfxScriptMarkPoint(unsigned part, const u8 *command)
{
    mark(BattleGfxScriptPoint(command[1], script_mover(part)));
    return 2;
}

/*
 * @routine C1:5A0C BattleGfxScriptMarkBeside
 * WHAT IT DOES: Marks a place some way from a point: the operands are the point and how far across and down.
 */
u8 BattleGfxScriptMarkBeside(unsigned part, const u8 *command)
{
    Point place = BattleGfxScriptPoint(command[1], script_mover(part));

    place.x += (s8)command[2];
    place.y += (s8)command[3];
    mark(place);
    script.run_on = true;
    return 4;
}

/*
 * @routine C1:5A3E BattleGfxScriptMarkHere
 * WHAT IT DOES: Marks where the part's figure or sprite is; of all targets the first.
 */
u8 BattleGfxScriptMarkHere(unsigned part, const u8 *command)
{
    const Mover *mover = &movers[script_mover(part)];

    (void)command;
    mark((Point){ mover->x, mover->y });
    return 1;
}

/* ---- the points of the screen's effects ---- */

/*
 * @routine C1:59B9 BattleGfxScriptEffectPoint
 * WHAT IT DOES: Six commands, one for each point that the screen's effects go by: it is put at a point named by its
 *   number.
 */
u8 BattleGfxScriptEffectPoint(unsigned part, const u8 *command)
{
    enum { FIRST_FOUR = 0x3D, LAST_TWO = 0x45 };
    unsigned point = (unsigned)(command[0] < LAST_TWO ? command[0] - FIRST_FOUR : command[0] - LAST_TWO + 4);

    action_show.points[point] = BattleGfxScriptPoint(command[1], script_mover(part));
    script.run_on = true;
    return 2;
}

/*
 * @routine C1:623C BattleGfxScriptTieEffectPoint
 * WHAT IT DOES: Six commands that tie one of those points to a point named by its number, so that the effect goes with
 *   it (action_show.c, BattleGfxFollowPlaces).
 */
u8 BattleGfxScriptTieEffectPoint(unsigned part, const u8 *command)
{
    enum { FIRST_FOUR = 0x81, LAST_TWO = 0x47 };
    unsigned point = (unsigned)(command[0] >= FIRST_FOUR ? command[0] - FIRST_FOUR : command[0] - LAST_TWO + 4);

    (void)part;
    action_show.point_ties[point] = (u8)(command[1] + 1);
    return 2;
}
