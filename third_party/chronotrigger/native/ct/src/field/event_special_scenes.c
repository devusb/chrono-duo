/*
 * event_special_scenes.c: event commands that leave the field for one of the game's special scenes, and those that
 * start an effect over the picture: light that grows from a point, the ragged wipe of a gate, a shape of four corners.
 * What the effects do from frame to frame is in screen_shapes.c.
 *
 * The object whose script it is is done for this frame after each of them.
 */
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "scene/scene.h"
#include "system/window_shapes.h"

enum { COMMAND_BYTES = 2 };             /* of most of them: $FF and the second byte */

/* ---- the shape of four corners ---- */

/*
 * @routine C0:3F26 EventDrawPolygon
 * WHAT IT DOES: Command $FE: mixes the tint into a shape with four corners that changes into another one over a number
 *   of frames, such as the light of a door that opens.
 * HOW: Behind the number of frames each corner has four bytes: its column at the start and at the end, and its line at
 *   the start and at the end.
 */
EventNext EventDrawPolygon(u16 at)
{
    enum { CORNERS = 4, CORNER_BYTES = 4, FIRST_CORNER = 2 };
    int frames = EventByte((u16)(at + 1));

    for (unsigned n = 0; n < CORNERS; n++) {
        u16 from = (u16)(at + FIRST_CORNER + n * CORNER_BYTES);
        ScreenCorner *corner = &field_effect.corners[n];

        corner->x = EventByte(from) * 256;
        corner->y = EventByte((u16)(from + 2)) * 256;
        corner->step_x = frames == 0 ? 0 : (EventByte((u16)(from + 1)) * 256 - corner->x) / frames;
        corner->step_y = frames == 0 ? 0 : (EventByte((u16)(from + 3)) * 256 - corner->y) / frames;
    }
    field_effect.frames_left = (u16)frames;
    field_effect.number = EFFECT_POLYGON;
    return event_stop((u16)(at + FIRST_CORNER + CORNERS * CORNER_BYTES));
}

/* ---- the scenes ---- */

/*
 * @routine C0:3FAF EventSpecialScene
 * WHAT IT DOES: Command $FF: leaves the field for a special scene, or with a second byte from $90 on does one of the
 *   further commands that work on the field itself.
 */
EventNext EventSpecialScene(u16 at)
{
    enum { FIRST_COMMAND = 0x90, COMMANDS = 16 };
    u8 number = EventByte((u16)(at + 1));

    if (number < FIRST_COMMAND) {
        event_leave(WAY_SCENE, number);
        return event_stop(at);
    }
    if (number - FIRST_COMMAND >= COMMANDS) {
        return event_stop((u16)(at + COMMAND_BYTES));
    }
    return event_stop(event_special_commands[number - FIRST_COMMAND](at).at);
}

/* A frame of darkening the picture, a step each, while the field goes on scrolling. False when it is black. */
static bool darkens(void)
{
    if (field_screen.brightness == 0) {
        return false;
    }
    field_screen.brightness--;
    MapWalkAndScroll();
    FieldMoveColours();
    return true;
}

static TunnelKind tunnel_of(u8 number)
{
    switch (number) {
    case 0x80:
        return TUNNEL_LONG;
    case 0x81:
        return TUNNEL_MIDDLE;
    case 0x82:
        return TUNNEL_SHORT;
    default:
        return TUNNEL_FLICKERING;
    }
}

/*
 * WHAT IT DOES: The way out of the field to a scene: the picture fades to black, and the scene runs, or from 0x80 on
 *   one of the tunnels. `at_once`: there is no fade, and the number is always a scene's, which can then begin with the
 *   picture that is there.
 */
Flow EventLeaveForScene(u8 number, bool at_once)
{
    enum { FADES, TUNNEL, SCENE };
    enum { FIRST_TUNNEL = 0x80 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == FADES) {
        if (!at_once && darkens()) {
            return FieldFrameEnds();
        }
        step->at = !at_once && number >= FIRST_TUNNEL ? TUNNEL : SCENE;
        if (step->at == SCENE) {
            scene_request.number = number;
        }
    }
    if ((step->at == TUNNEL ? FieldTunnel(tunnel_of(number)) : SceneRun()) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C0:4181 EventRestartGame
 * WHAT IT DOES: Command $FF $96: starts the whole game over, as after switching on.
 */
EventNext EventRestartGame(u16 at)
{
    event_leave(WAY_POWER_ON, 0);
    return event_stop(at);
}

/* ---- light and tint that grow and shrink ---- */

/* A shape that grows from nothing: its middle, and how far it grows. */
static EventNext start_growing(u16 at, ScreenEffectNumber effect)
{
    field_effect.circle_x = EventByte((u16)(at + 2));
    field_effect.circle_y = EventByte((u16)(at + 3));
    field_effect.last_radius = EventByte((u16)(at + 4));
    field_effect.radius = 0;
    field_effect.number = (u8)effect;
    return event_stop((u16)(at + 5));
}

/*
 * @routine C0:41BA EventStartEffect
 * WHAT IT DOES: Starts a screen effect that needs nothing but its number; the common part of six commands.
 */
static EventNext start_effect(u16 at, ScreenEffectNumber effect)
{
    field_effect.number = (u8)effect;
    return event_stop((u16)(at + COMMAND_BYTES));
}

/*
 * @routine C0:4036 EventLightGrows
 * WHAT IT DOES: Command $FF $90: a round hole of light grows in the picture.
 */
EventNext EventLightGrows(u16 at)
{
    return start_growing(at, EFFECT_LIGHT_GROWS);
}

/*
 * @routine C0:4055 EventLightShrinks
 * WHAT IT DOES: Command $FF $91: it shrinks away again, from the size it has reached.
 */
EventNext EventLightShrinks(u16 at)
{
    return start_effect(at, EFFECT_LIGHT_SHRINKS);
}

/*
 * @routine C0:4191 EventTintGrows
 * WHAT IT DOES: Command $FF $97: a spot of the tint grows in the picture.
 */
EventNext EventTintGrows(u16 at)
{
    return start_growing(at, EFFECT_TINT_GROWS);
}

/*
 * @routine C0:41B0 EventTintShrinks
 * WHAT IT DOES: Command $FF $98: it shrinks away again, from the size it has reached.
 */
EventNext EventTintShrinks(u16 at)
{
    return start_effect(at, EFFECT_TINT_SHRINKS);
}

/*
 * @routine C0:41C4 EventEndTint
 * WHAT IT DOES: Command $FF $9C: the tint and its shape are gone at once.
 */
EventNext EventEndTint(u16 at)
{
    return start_effect(at, EFFECT_TINT_ENDS);
}

/* ---- the gates ---- */

typedef enum GateForm { GATE_OPENS, GATE_CLOSES, GATE_CLOSES_TO_BLACK, GATE_OPENS_TO_BLACK } GateForm;

/* The wipe of a gate, begun as soon as no other effect is under way. The command is looked at again each frame; when
   the wipe is over the script goes on, and what the wipe has covered is seen again, or the picture stays black. */
static EventNext gate(u16 at, WipeWay way, GateForm form)
{
    if (field_effect.number == EFFECT_NONE) {
        WindowWipeStart(way);
        field_effect.gate_way = (u8)way;
        field_effect.gate_form = (u8)form;
        field_effect.number = EFFECT_GATE;
        return event_stop(at);
    }
    if (field_effect.number != EFFECT_GATE || field_effect.gate_way != WIPE_RESTS) {
        return event_stop(at);
    }
    if (form == GATE_CLOSES_TO_BLACK || form == GATE_OPENS_TO_BLACK) {
        field_screen.brightness = 0;
    }
    field_effect.number = EFFECT_NONE;
    return event_stop((u16)(at + COMMAND_BYTES));
}

/*
 * @routine C0:405D EventGateFirst
 * WHAT IT DOES: Command $FF $92: the first movement of a gate, which covers the picture; then it is seen again.
 */
EventNext EventGateFirst(u16 at)
{
    return gate(at, WIPE_COVERS, GATE_OPENS);
}

/*
 * @routine C0:40EF EventGateSecond
 * WHAT IT DOES: Command $FF $93: the second movement, which uncovers the picture.
 */
EventNext EventGateSecond(u16 at)
{
    return gate(at, WIPE_UNCOVERS, GATE_CLOSES);
}

/*
 * @routine C0:40B3 EventGateFirstToBlack
 * WHAT IT DOES: Command $FF $94: the first movement, and the picture stays black after it.
 */
EventNext EventGateFirstToBlack(u16 at)
{
    return gate(at, WIPE_COVERS, GATE_OPENS_TO_BLACK);
}

/*
 * @routine C0:4145 EventGateSecondToBlack
 * WHAT IT DOES: Command $FF $95: the second movement, and the picture stays black after it.
 */
EventNext EventGateSecondToBlack(u16 at)
{
    return gate(at, WIPE_UNCOVERS, GATE_CLOSES_TO_BLACK);
}

/* ---- the others ---- */

/*
 * @routine C0:41B4 EventStartEffect7
 * WHAT IT DOES: Command $FF $99: the third layer is seen only in a circle.
 */
EventNext EventStartEffect7(u16 at)
{
    return start_effect(at, EFFECT_LAYER_3_IN_CIRCLE);
}

/*
 * @routine C0:41B8 EventStartEffect9
 * WHAT IT DOES: Command $FF $9A: the third layer has a round hole.
 */
EventNext EventStartEffect9(u16 at)
{
    return start_effect(at, EFFECT_LAYER_3_CUT);
}

/*
 * @routine C0:41C0 EventStartEffect11
 * WHAT IT DOES: Command $FF $9B: a scene takes over with the picture as it is.
 */
EventNext EventStartEffect11(u16 at)
{
    return start_effect(at, EFFECT_TO_SCENE);
}

/*
 * @routine C0:41C8 EventRunEffect12
 * WHAT IT DOES: Command $FF $9E: another layer shows in a circle that grows and shrinks, and the script waits until
 *   that is over. It waits first for any other effect to end. EFFECT_RESTS stays behind.
 */
EventNext EventRunEffect12(u16 at)
{
    if (field_effect.number == EFFECT_NONE) {
        field_effect.number = EFFECT_CIRCLE_SHOWS_LAYER;
    } else if (field_effect.number == EFFECT_RESTS) {
        return event_stop((u16)(at + COMMAND_BYTES));
    }
    return event_stop(at);
}

/*
 * @routine C0:41DC EventAllowPush
 * WHAT IT DOES: Command $FF $9D: the push of an object is over, and the next can begin. The game's own script for the
 *   push ends with it.
 */
EventNext EventAllowPush(u16 at)
{
    field_party.push_under_way = false;
    return event_stop((u16)(at + COMMAND_BYTES));
}
