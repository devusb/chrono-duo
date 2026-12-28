/* native_shapes.c: round windows about an object of a world: circles, spots of light, and beams. */
#include "world/world_effects.h"
#include "world/world_scripts.h"

/* The channel's window has a round shape about the object. What the scripts give in the object's numbers: the radius in
   the first two, and for a beam how much longer than round it is in the next two. */
enum { NUMBER_RADIUS = 0, NUMBER_LENGTH = 2 };

static void set_round(unsigned channel, RoundForm form, const WorldObject *object, u16 radius, u16 length)
{
    world_line_channels[channel].round = (WindowRound){
        .form = (u8)form, .x = (s16)world_whole(object->x), .y = (s16)world_whole(object->y),
        .radius = radius, .length = length
    };
}

static void set_circle(unsigned channel, RoundForm form, const WorldObject *object)
{
    set_round(channel, form, object, object->numbers[NUMBER_RADIUS], 0);
}

static void set_beam(unsigned channel, const WorldObject *object)
{
    set_round(channel, ROUND_LONG, object, (u16)world_number_pair(object, NUMBER_RADIUS),
              (u16)world_number_pair(object, NUMBER_LENGTH));
}

/*
 * @routine C2:7911 WorldCircleDraw
 *
 * WHAT IT DOES: Cuts the first window to a circle about the object.
 */
void WorldCircleDraw(WorldObject *object, s32 given)
{
    (void)given;
    set_circle(LINE_CHANNEL_1, ROUND_CIRCLE, object);
}

/*
 * @routine C2:7981 WorldSecondCircleDraw
 *
 * WHAT IT DOES: Cuts the second window to a circle about the object whose lower half is pressed flat.
 */
void WorldSecondCircleDraw(WorldObject *object, s32 given)
{
    (void)given;
    set_circle(LINE_CHANNEL_2, ROUND_FLAT_BELOW, object);
}

/*
 * @routine C6:E368 WorldFlatCircleWindow1
 * @routine C6:E3B8 WorldDrawFlatCircle
 *
 * WHAT IT DOES: Cuts the first window to a circle about the object that is pressed to half its height.
 */
void WorldFlatCircleWindow1(WorldObject *object, s32 given)
{
    (void)given;
    set_circle(LINE_CHANNEL_1, ROUND_FLAT, object);
}

/*
 * @routine C6:E391 WorldFlatCircleWindow2
 *
 * WHAT IT DOES: The same for the second window.
 */
void WorldFlatCircleWindow2(WorldObject *object, s32 given)
{
    (void)given;
    set_circle(LINE_CHANNEL_2, ROUND_FLAT, object);
}

/*
 * @routine C6:E498 WorldLongCircleWindow1
 * @routine C6:E4E2 WorldDrawLongCircle
 *
 * WHAT IT DOES: Cuts the first window to a beam from the object down: a circle pulled long, or without a radius a line
 * one dot wide.
 */
void WorldLongCircleWindow1(WorldObject *object, s32 given)
{
    (void)given;
    set_beam(LINE_CHANNEL_1, object);
}

/*
 * @routine C6:E4BE WorldLongCircleWindow2
 *
 * WHAT IT DOES: The same for the second window.
 */
void WorldLongCircleWindow2(WorldObject *object, s32 given)
{
    (void)given;
    set_beam(LINE_CHANNEL_2, object);
}

/*
 * @routine C6:E101 WorldPlaceOnRim
 *
 * WHAT IT DOES: Puts the object somewhere on the left or right rim of the second window's shape, below the screen's
 * middle: not further down than the object's first number says.
 */
void WorldPlaceOnRim(WorldObject *object, s32 given)
{
    enum { MIDDLE = 0x88, ABOVE_PLACE = 8, RIGHT = 0x80 };
    unsigned height = object->numbers[0];
    unsigned down = (WorldChanceNumber() * height + 0x80) >> 8;
    bool right = (WorldChanceNumber() & RIGHT) != 0;
    WindowSpan rim;
    int y;

    (void)given;
    if (down >= height && down != 0) {
        down--;
    }
    y = MIDDLE + (int)down;
    rim = WindowRoundSpan(&world_line_channels[LINE_CHANNEL_2].round, y - ABOVE_PLACE);
    world_put_object(object, right ? rim.right : rim.left, y);
}

/* A beam that the screen's upper or lower edge cuts off goes on to the picture's. */
void WorldDrawRound(unsigned window, const WindowRound *round)
{
    WindowRound shown = *round;

    if (round->form == ROUND_LONG) {
        int foot = round->y + round->length + round->radius;

        if (round->y - round->radius <= 0) {
            int above = round->radius - picture_first_line();

            shown.y = (s16)(shown.y - above);
            shown.length = (u16)(shown.length + above);
        }
        if (foot >= SCREEN_LINES) {
            shown.length = (u16)(shown.length + round->radius + picture_last_line() + 1 - SCREEN_LINES);
        }
    }
    WindowRoundDraw(window, &shown);
}
