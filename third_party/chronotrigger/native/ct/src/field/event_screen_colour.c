/*
 * event_screen_colour.c: event commands that change the whole picture: its brightness, a colour mixed into it, and its
 * shaking. What takes time goes on in screen_fades.c.
 */
#include "field/field_events.h"
#include "field/field_frame.h"

/*
 * @routine C0:3CD0 EventScreenBrightness
 * WHAT IT DOES: Command $F0: makes the picture brighter or darker: to the high half of the byte, with so many frames
 *   from step to step as the low half says, or at once when that is 0. The turn ends.
 */
EventNext EventScreenBrightness(u16 at)
{
    u8 goal = EventByte((u16)(at + 1)) >> 4;
    u8 frames = EventByte((u16)(at + 1)) & 15;

    if (frames == 0) {
        field_screen.brightness = goal;
    } else {
        brightness_fade = (ScreenFade){ .goes_on = true, .goal = goal, .frames = frames, .left = frames };
    }
    return event_stop((u16)(at + 2));
}

/*
 * @routine C0:3CFD EventWaitBrightness
 * WHAT IT DOES: Command $F2: waits until the brightness has reached its goal.
 */
EventNext EventWaitBrightness(u16 at)
{
    return event_stop(brightness_fade.goes_on ? at : (u16)(at + 1));
}

/*
 * @routine C0:3D07 EventTintScreen
 * WHAT IT DOES: Command $F1: mixes a colour into the whole picture, or takes it away again.
 * HOW: The second byte is the colour: the strength to reach, and in the top three bits which parts it has; 0 takes it
 *   away and ends the command. The low seven bits of the third byte are the frames from step to step; its top bit makes
 *   the colour darken instead of lighten. With 0 frames the colour is there at once and the script goes on, else the
 *   turn ends.
 */
EventNext EventTintScreen(u16 at)
{
    enum { STRENGTH = 31, PARTS_AT = 5, ALL_PARTS = TINT_RED | TINT_GREEN | TINT_BLUE };
    enum { DARKENS = 0x80, MIX_ADD = 0x17, MIX_SUBTRACT = 0x97 };       /* both on all layers and the ground's colour */
    u8 colour = EventByte((u16)(at + 1));
    u8 how = EventByte((u16)(at + 2));
    u8 goal = colour & STRENGTH;
    u8 frames = how & (u8)~DARKENS;

    if (colour == 0) {
        tint_fade.goal = 0;
        field_screen.tint = (Tint){ .parts = ALL_PARTS, .strength = 0 };
        field_screen.mixing = field_map.mixing;
        return event_go_on((u16)(at + 2));
    }
    tint_fade.goal = goal;
    field_screen.tint.parts = colour >> PARTS_AT;
    field_screen.mixing = FieldMixingOf(how & DARKENS ? MIX_SUBTRACT : MIX_ADD);
    if (frames == 0) {
        field_screen.tint.strength = goal;
        return event_go_on((u16)(at + 3));
    }
    tint_fade = (ScreenFade){ .goes_on = true, .goal = goal, .frames = frames, .left = frames };
    return event_stop((u16)(at + 3));
}

/*
 * @routine C0:3D7A EventWaitTint
 * WHAT IT DOES: Command $F3: waits until the colour mixed into the picture has reached its goal.
 */
EventNext EventWaitTint(u16 at)
{
    return event_stop(tint_fade.goes_on ? at : (u16)(at + 1));
}

/*
 * @routine C0:3D84 EventShakeScreen
 * WHAT IT DOES: Command $F4: starts or stops the shaking of the picture.
 */
EventNext EventShakeScreen(u16 at)
{
    field_map.shakes = EventByte((u16)(at + 1)) != 0;
    if (!field_map.shakes) {
        field_screen.shake_x = 0;
        field_screen.shake_y = 0;
    }
    return event_go_on((u16)(at + 2));
}
