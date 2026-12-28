/*
 * tunnel_scene.c: the flight through a tunnel of light. Event scripts call it with the scene commands $80 to $83, in
 * place of a scene: three lengths, and one that flickers. A floor and a ceiling of coloured waves rush by and a star of
 * rays stands in the middle (tunnel_picture.c). At the start a round hole opens on it; at the end a dark disc grows
 * from the middle until nothing is left.
 */
#include <math.h>

#include "data/field_screen_tables.h"
#include "field/field_frame.h"
#include "system/system.h"
#include "system/window_shapes.h"

enum { GROW_FRAMES = 32 };              /* the round window takes so many to grow */

/* The frames when the dark disc begins to grow, when all is dark, and the last one. */
typedef struct Course { u16 closes, dark, last; bool flickers; } Course;

/*
 * @routine FD:DA00 FieldTunnelLong, FD:DA5F FieldTunnelMiddle, FD:DABE FieldTunnelShort, FD:DB1D FieldTunnelFlickering
 */
static const Course courses[] = {
    [TUNNEL_LONG] = { 0x2A0, 0x2C0, 0x2FF, false },
    [TUNNEL_MIDDLE] = { 0x0A0, 0x0C0, 0x0FF, false },
    [TUNNEL_SHORT] = { 0x040, 0x060, 0x09F, false },
    [TUNNEL_FLICKERING] = { 0x2A0, 0x2C0, 0x2FF, true }
};

static struct {
    u8 kind;                            /* TunnelKind */
    u16 frame;                          /* counted from 1 */
    u8 flicker_clock, flicker_step;
} flight;

/* The round window's radius in a frame while it grows. The list has a frame less than it takes: in the last one it
   grows on as it has in the one before. In a larger window it is larger by as much. */
static u16 window_radius(unsigned frame)
{
    enum { LAST = TUNNEL_WINDOW_STEPS - 1 };
    unsigned step = frame % GROW_FRAMES;
    float across = (float)(picture_last_column() + 1 - picture_first_column());
    float down = (float)(picture_last_line() + 1 - picture_first_line());
    float larger = sqrtf((across * across + down * down) / (SCREEN_WIDTH * SCREEN_WIDTH + SCREEN_LINES * SCREEN_LINES));
    unsigned radius = step <= LAST ? tunnel_window_sizes[step]
                                   : 2u * tunnel_window_sizes[LAST] - tunnel_window_sizes[LAST - 1];

    return (u16)lroundf((float)radius * larger);
}

/*
 * @routine FD:EB8B FieldTunnelRoundWindow
 * WHAT IT DOES: The round window: at first the tunnel is seen inside it alone, at the end only outside it.
 */
static void show_window(const Course *course)
{
    enum { MIDDLE_COLUMN = 128, MIDDLE_LINE = 112 };
    bool opens = flight.frame < GROW_FRAMES, closes = flight.frame >= course->closes;

    if (!opens && !closes) {
        WindowShapeOff(0);
        picture.window_main = 0;
        return;
    }
    WindowCircle(0, MIDDLE_COLUMN, MIDDLE_LINE, window_radius(flight.frame));
    picture.window_use[LAYER_1] = opens ? NSHVC_WIN1 | NSHVC_WIN1_INVERT : NSHVC_WIN1;
    picture.window_main = SHOW_1;
}

/*
 * @routine FD:DE15 FieldTunnelVblank
 * WHAT IT DOES: The tunnel's work in each frame: shows the frame that the flight has come to. The flickering one has
 *   its brightness from a list, which it goes round.
 */
static void show_flight(void)
{
    enum { FULL_BRIGHTNESS = 15 };
    const Course *course = &courses[flight.kind];

    TunnelPictureShow(flight.frame);
    show_window(course);
    picture.main = flight.frame < course->dark ? SHOW_1 : 0;
    picture.off = false;
    picture.brightness = course->flickers ? tunnel_flicker_levels[flight.flicker_step] : FULL_BRIGHTNESS;
}

/* A frame further. The flicker goes on by a little more than half an entry of its list. */
static void next_frame(void)
{
    enum { CLOCK_STEP = 0x98, CLOCK_ROUND = 0x100 };
    unsigned clock = flight.flicker_clock + CLOCK_STEP;

    flight.frame++;
    flight.flicker_clock = (u8)clock;
    flight.flicker_step = (u8)((flight.flicker_step + clock / CLOCK_ROUND) % TUNNEL_FLICKERS);
}

/*
 * @routine FD:DB97 FieldTunnelStart, FD:EAC8 FieldTunnelScreenOff
 * WHAT IT DOES: Shows the flight, and is over when it is; the picture is black then. Where the party comes to has been
 *   said before.
 */
Flow FieldTunnel(TunnelKind kind)
{
    enum { START, FLIES };
    static const FrameWork tunnel_frame_work = { .run = show_flight, .frames_late = 0 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        flight.kind = (u8)kind;
        flight.frame = 0;
        flight.flicker_clock = flight.flicker_step = 0;
        TunnelPictureMake();
        (void)system_frame_work(&tunnel_frame_work);
        step->at = FLIES;
    }
    if (flight.frame < courses[flight.kind].last) {
        next_frame();
        return flow_wait();
    }
    (void)system_frame_work(NULL);
    picture_reset();
    return flow_done();
}
