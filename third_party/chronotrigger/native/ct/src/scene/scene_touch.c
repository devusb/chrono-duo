/* scene_touch.c: what the touch controls have to know of the scenes (input/touch_game.h). */
#include "scene/race.h"
#include "scene/scene.h"
#include "video/picture.h"

/* The race on the jet bikes: the stick steers, by the way the view faces. The buttons are there for what the race can
   do now: the plain one has the boosts, the other form lets the view be turned. */
static TouchGame say_race(void)
{
    enum { GAUGES_LINE = 0xC0 };
    TouchGame say = {
        .layout = TOUCH_RACE, .leader = game.march[0] & 7, .free_to = (s16)(GAUGES_LINE + picture_rows_below())
    };

    if (race.boosts != 0 && race.boost_wait == 0) {
        say.spots |= SPOT_BIT(SPOT_BOOST);
    }
    if (race.view_moves) {
        say.spots |= SPOT_BIT(SPOT_NEARER) | SPOT_BIT(SPOT_FARTHER);
        if (race.other_form) {
            say.spots |= SPOT_BIT(SPOT_TURN_LEFT) | SPOT_BIT(SPOT_TURN_RIGHT);
        }
    }
    return say;
}

/* The title, the pages of the staff, the refused future and the race's end go on by a touch, which is the button that
   they wait for; the others, as the staff roll, go on by themselves and take no notice. */
TouchGame SceneTouchGame(void)
{
    unsigned scene = scene_number & SCENE_MASK;

    if ((scene == SCENE_RACE || scene == SCENE_RACE_OTHER) && !race.watched && !race.lost && race.step == RACE_RUNS) {
        return say_race();
    }
    return (TouchGame){ .layout = TOUCH_WATCH, .leader = game.march[0] & 7 };
}
