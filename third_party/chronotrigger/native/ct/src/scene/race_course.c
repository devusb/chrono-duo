/*
 * race_course.c: the bike race itself: speeds, steering, boosts, bumps and points of the two bikes, and what happens at
 * the end.
 */
#include "data/scene_race_tables.h"
#include "scene/race.h"
#include "scene/scene_routines.h"
#include "sound/sound.h"

enum {
    RESULT_WON = 1, RESULT_LOST = 2,    /* scene_result.race */
    SLOWING = 0x80,                     /* what a bike loses of its speed each frame */
    GAUGE_FULL = 16, FRAMES_A_DOT = 8   /* the boosts' bar */
};
/* How the bikes lie to each other: two of these together, or 0 where they touch. */
enum { PLAYER_AHEAD = 0x01, PLAYER_BEHIND = 0x02, PLAYER_LOW = 0x10, PLAYER_HIGH = 0x20 };

static s32 between(s32 number, s32 least, s32 most)
{
    return number < least ? least : number > most ? most : number;
}

static void add_points(s32 points)
{
    race.points = race.points + points > 0 ? race.points + points : 0;
}

/* ---- the riding ---- */

/* A gain is worked out for the next frame. */
static void speed_up(RaceBike *bike, s32 gain, bool drives)
{
    bike->speed = bike->speed > SLOWING ? bike->speed - SLOWING : 0;
    if (drives) {
        bike->speed += bike->gain;
    }
    bike->gain = bike->speed > bike->limit ? 0 : gain;
}

/* The boost: its gauge fills up again bit by bit, and each press of the button spends one. */
static void boost(Buttons held)
{
    enum { WAIT = 0x80, BOOST = 0x1700, TOP_SPEED = 0x7FFF };

    if (race.boost_wait != 0) {
        if (race.boosts != 0 && race.boost_wait % FRAMES_A_DOT == 0 && race.gauge < GAUGE_FULL) {
            race.gauge++;
        }
        race.boost_wait--;
        return;
    }
    if (!(held & BUTTON_B)) {
        race.boost_held = false;
        return;
    }
    if (race.boost_held) {
        return;
    }
    race.boost_held = true;
    if (race.boosts != 0) {
        race.boosts--;
        race.boost_wait = WAIT;
        race.gauge = 0;
        race.player.speed = between(race.player.speed + BOOST, 0, TOP_SPEED);
    }
}

/* What the rival does: behind the player he keeps clear of them sideways, ahead he steers into their way. Two points a
   frame for the player's lead, one less for being behind. */
static RaceSteer rival_steers(void)
{
    enum { CLEAR = 0x20, FAR_SIDE = 0x40 };
    s32 player = race.player.side, rival = race.rival.side, column = player / SIDE_PARTS;

    race.rival_drives = race.step == RACE_RUNS;
    if (!race.rival_drives) {
        return STEERS_ON;
    }
    if (race.lead > 0) {
        add_points(2);
        if (scene_size(column - rival / SIDE_PARTS) >= CLEAR) {
            return STEERS_ON;
        }
        return column < FAR_SIDE ? STEERS_UP : STEERS_DOWN;
    }
    add_points(-1);
    return player < rival ? STEERS_DOWN : STEERS_UP;
}

/* The two sideways pushes grow while the bike is steered that way, and die away all the time. */
static void push(RaceBike *bike, bool up, bool down, s32 growth)
{
    enum { STRONGEST = 0x210, DYING = 0x10 };

    bike->push_up = between(between(bike->push_up + (up ? growth : 0), 0, STRONGEST) - DYING, 0, STRONGEST);
    bike->push_down = between(between(bike->push_down + (down ? growth : 0), 0, STRONGEST) - DYING, 0, STRONGEST);
}

static void go_on(RaceBike *bike)
{
    bike->place += bike->speed >> 6;
    bike->side = between(bike->side + bike->push_up, 0, ROAD_EDGE);
    bike->side = between(bike->side - bike->push_down, 0, ROAD_EDGE);
}

/* ---- the bikes touch ---- */

/* Half of a bike's length, in places. */
enum { PLAYER_LONG = 0x100, RIVAL_LONG = 0xC0, BIKE_WIDE = 0x1000 };

static unsigned how_they_lie(void)
{
    enum { ROOM_BEFORE = 0x200, ROOM_BEHIND = 0x180 };
    s32 player = race.player.place + PLAYER_LONG, rival = race.rival.place + RIVAL_LONG;
    unsigned lie = 0;

    if (rival + ROOM_BEFORE < player) {
        lie = PLAYER_AHEAD;
    } else if (rival - ROOM_BEHIND >= player) {
        lie = PLAYER_BEHIND;
    }
    if (race.rival.side - BIKE_WIDE >= race.player.side) {
        lie |= PLAYER_LOW;
    } else if (race.rival.side + BIKE_WIDE < race.player.side) {
        lie |= PLAYER_HIGH;
    }
    return lie;
}

static void swap(s32 *one, s32 *other)
{
    s32 kept = *one;

    *one = *other;
    *other = kept;
}

/*
 * @routine 7E:4C3F SceneRaceBumpPlayerAhead
 * @routine 7E:4C84 SceneRaceBumpPlayerBehind
 * @routine 7E:4CC7 SceneRaceSwapSpeeds
 * WHAT IT DOES: One bike has run into the other from behind: the one in front is thrown on and the other back, and they
 * exchange their speeds.
 * HOW: Each by as much as the two overlap. In the original the one behind lost only the upper half of that number,
 * which is hardly ever more than nothing.
 */
static void bump_lengthways(RaceBike *front, s32 front_long, RaceBike *behind, s32 behind_long)
{
    s32 overlap = behind->place + behind_long - (front->place - front_long);

    front->place += overlap;
    behind->place -= overlap;
    swap(&front->speed, &behind->speed);
}

/*
 * @routine 7E:4CD0 SceneRaceBumpPlayerLeft
 * @routine 7E:4CE7 SceneRaceBumpPlayerRight
 * @routine 7E:4CFC SceneRaceSwapPushes
 * WHAT IT DOES: The bikes touch side by side: they are thrown apart by as much as they overlap, and exchange their
 * sideways pushes.
 */
static void bump_sideways(RaceBike *low, RaceBike *high)
{
    s32 overlap = low->side + BIKE_WIDE - high->side;

    low->side -= overlap;
    high->side += overlap;
    swap(&low->push_up, &high->push_up);
    swap(&low->push_down, &high->push_down);
}

/* How they lay before they touched says who is thrown where. Points are for a bump along the road alone. */
static void bump(void)
{
    enum { BUMP_SOUND = 0x98, FOR_THE_FRONT = 20, FOR_THE_BACK = -10 };
    RaceBike *player = &race.player, *rival = &race.rival;
    unsigned before = race.apart_before;

    if (before & PLAYER_AHEAD) {
        bump_lengthways(player, PLAYER_LONG, rival, RIVAL_LONG);
    } else if (before & PLAYER_BEHIND) {
        bump_lengthways(rival, RIVAL_LONG, player, PLAYER_LONG);
    }
    if (before & PLAYER_LOW) {
        bump_sideways(player, rival);
    } else if (before & PLAYER_HIGH) {
        bump_sideways(rival, player);
    }
    if (before == PLAYER_AHEAD) {
        add_points(FOR_THE_FRONT);
    } else if (before == PLAYER_BEHIND) {
        add_points(FOR_THE_BACK);
    }
    SceneSound(SOUND_EFFECT_LOWER, BUMP_SOUND, SOUND_MIDDLE, 0);
}

/*
 * @routine 7E:48FD SceneRaceRide
 * WHAT IT DOES: One frame of riding for both bikes: speed, boost, the rival's driving, steering, bumps, the engine's
 * sound, and the new places.
 * HOW: Each speed falls by 128 and then rises by 256, 248 for the rival, unless it is over its limit. The limits of who
 * is ahead and who is behind differ, so that the bikes stay together. The road follows the middle between the two. The
 * player's speed is the pitch of the engine.
 */
static void ride(Buttons held)
{
    enum { PLAYER_GAIN = 0x100, RIVAL_GAIN = 0xF8, PLAYER_PUSH = 0x28, RIVAL_PUSH = 0x18,
           VIEW_BEFORE = 139, HALVES = 2 * PLACE_PARTS, LAND = RACE_LAND_CELLS * 8 };
    RaceBike *player = &race.player, *rival = &race.rival;
    RaceSteer rival_turns;
    bool up, down;
    s32 middle;

    speed_up(player, PLAYER_GAIN, true);
    speed_up(rival, RIVAL_GAIN, race.rival_drives);
    if (race.step == RACE_RUNS) {
        boost(held);
    }
    player->limit = race.lead < 0 ? player->limit_behind : player->limit_ahead;
    rival->limit = race.lead < 0 ? rival->limit_ahead : rival->limit_behind;

    rival_turns = rival_steers();
    up = (held & RaceSteerButton(STEERS_UP)) != 0;
    down = (held & RaceSteerButton(STEERS_DOWN)) != 0;
    race.steers = (u8)(down ? STEERS_DOWN : up ? STEERS_UP : STEERS_ON);
    push(player, up, down, PLAYER_PUSH);
    push(rival, rival_turns == STEERS_UP, rival_turns == STEERS_DOWN, RIVAL_PUSH);

    if (race.step == RACE_RUNS) {
        unsigned lie = how_they_lie();

        if (lie == 0) {
            bump();
        } else {
            race.apart_before = (u8)lie;
        }
        if (!scene_request.without_sound) {
            SoundSendDirect(SOUND_EFFECT_PITCH, (u8)(player->speed >> 8), 0, 0);
        }
    }
    go_on(player);
    go_on(rival);
    race.lead = (player->place - rival->place) / (2 * PLACE_PARTS);
    middle = player->place + rival->place + LAND * HALVES;      /* in half places; the land comes round after so many */
    scene_view.scroll_x = (s16)((middle / HALVES - VIEW_BEFORE) & (LAND - 1));
    race.road_part = (float)(middle % HALVES) / HALVES;
}

/* ---- the end ---- */

/* The white line is there while the bikes are near it: the land comes round again long before the course ends. */
static void look_after_line(void)
{
    enum { NEAR = 2048 * PLACE_PARTS };
    s32 middle = (race.player.place + race.rival.place) / 2;
    bool near = middle < NEAR || scene_size(middle - COURSE_END) < NEAR;

    if (race.line_lies != near) {
        race.line_lies = near;
        SceneAddBlankTask(near ? RUN_RACE_STRIP_BLANK : RUN_RACE_STRIP_RESTORE);
    }
}

/* What a number of points is worth to the event scripts: the kind in the low bits, and a bit for each number
   reached. */
static u8 marks_of(u16 points)
{
    enum { MARK_EQUAL_DIGITS = 1, MARK_SEVENS, MARK_IN_ORDER, MARK_THOUSANDS };
    static const struct { u16 points; u8 mark; } reached[] = { { 1300, 0x20 }, { 1500, 0x40 }, { 2000, 0x80 } };
    u8 marks = 0;

    if (points == 777) {
        marks = MARK_SEVENS;
    } else if (points == 123 || points == 1234) {
        marks = MARK_IN_ORDER;
    } else if (points == 1000 || points == 2000 || points == 3000) {
        marks = MARK_THOUSANDS;
    } else {
        for (unsigned i = 0; i < RACE_EQUAL_DIGITS; i++) {
            if (points == race_equal_digits[i]) {
                marks = MARK_EQUAL_DIGITS;
            }
        }
    }
    for (unsigned i = 0; i < COUNT(reached); i++) {
        if (points >= reached[i].points) {
            marks |= reached[i].mark;
        }
    }
    return marks;
}

/*
 * @routine 7E:4788 SceneRaceWon
 * WHAT IT DOES: The player has reached the end first: sets the result, the points and what they are worth, and the
 * ending.
 * HOW: The view is not the player's any more, music for the winner starts, and SceneRaceAfterWin takes the task's
 * place. Of the two places across the road that the bikes ride to in the other form each gets the one on its own side.
 */
static void won(void)
{
    enum { FADE_FRAMES = 5, WINNERS_MUSIC = 0x1B, WHEELS_TURN = 0x0FFF, LOW_GOAL = 0x2000, HIGH_GOAL = 0x6000 };
    bool high = race.player.side >= race.rival.side;

    scene_result.race = RESULT_WON;
    scene_result.points = (u16)(race.points / 2);
    scene_result.marks = marks_of(scene_result.points);
    race.kept_lead = race.lead;
    if (race.other_form) {
        race.rival.limit_ahead = race.rival.limit_behind = 0x4000;
    } else {
        race.player.limit_ahead = race.player.limit_behind = 0x7000;
    }
    scene_moving.road.bikes_wheel = WHEELS_TURN;
    scene_fade_frames = scene_fade_left = FADE_FRAMES;
    scene_music = WINNERS_MUSIC;
    scene_can_pause = false;
    RaceViewStands();
    SceneAddFrameTask(RUN_RACE_WAIT_FOR_MUSIC);
    race.step = RACE_WON;
    race.player.push_up = race.player.push_down = 0;
    race.player_goal = high ? HIGH_GOAL : LOW_GOAL;
    race.rival_goal = high ? LOW_GOAL : HIGH_GOAL;
    SceneReplaceTask(RUN_RACE_AFTER_WIN);
}

/* The rival has reached it first: the road runs on by itself under the bikes, and the points are taken away. */
static void lost(void)
{
    enum { SPEED_PARTS = 64 * PLACE_PARTS };
    float speed = (float)(race.player.speed + race.rival.speed) / (2 * SPEED_PARTS);

    scene_result.race = RESULT_LOST;
    race.lost = true;
    RaceViewStands();
    scene_view.road_speed = (s16)speed;
    race.road_speed_part = speed - (float)(s16)speed;
    SceneAddFrameTask(RUN_RACE_DRAIN_POINTS);
    SceneScriptStart(VIEW_OBJECT, SCRIPT_RACE_LOST);
    SceneEndTask();
}

/*
 * @routine 7E:485D SceneRaceRun
 * WHAT IT DOES: The frame task of the running race: looks who has reached the end, and lets the bikes ride.
 */
void SceneRaceRun(void)
{
    enum { FRAMES_A_STEP = 64 };

    race.frames++;
    if (race.player.place >= COURSE_END) {
        won();
        return;
    }
    if (race.rival.place >= COURSE_END) {
        lost();
        return;
    }
    if (race.way_less != 0 && (race.frames + 1) % FRAMES_A_STEP == 0) {
        race.way_less--;
    }
    look_after_line();
    ride(scene_buttons);
}

/* A bike goes over to another place across the road. */
static void glide_to(RaceBike *bike, s32 goal)
{
    enum { STEP = 0x80 };

    bike->side += between(goal - bike->side, -STEP, STEP);
}

/*
 * @routine 7E:4677 SceneRaceAfterWin
 * WHAT IT DOES: The frame task once the player has won: the bikes ride on by themselves, and the A button ends the
 * scene.
 * HOW: In the plain race the player's bike goes over to the middle and the rival falls behind; in the other form each
 * goes to its own side. When everything is in its place, the rival is not shown any more.
 */
void SceneRaceAfterWin(void)
{
    enum { LEFT_BEHIND = 1024 };        /* dots: he is out of every picture then */

    if (!race.leaves && (scene_buttons & BUTTON_A)) {
        race.leaves = true;
        SceneAddFrameTask(RUN_FADE_OUT_AND_END);
    }
    look_after_line();
    if (race.step == RACE_WON) {
        race.rival_drives = race.other_form;
        if (!scene_request.without_sound) {
            if (race.other_form) {
                glide_to(&race.player, race.player_goal);
                glide_to(&race.rival, race.rival_goal);
            } else {
                glide_to(&race.player, ROAD_MIDDLE);
            }
            if (race.kept_lead != 0) {  /* a large lead goes the faster */
                race.kept_lead -= race.kept_lead / 128 + (race.kept_lead > 0 ? 1 : -1);
            }
            if (race.kept_lead == 0 && !race.other_form && race.lead >= LEFT_BEHIND
                && race.player.side == ROAD_MIDDLE) {
                race.player.push_up = race.player.push_down = 0;
                race.step = RACE_RIDES_ON;
                race.rival_gone = true;
            }
        }
    }
    ride(0);
}

/*
 * @routine 7E:4755 SceneRaceWaitForMusic
 * WHAT IT DOES: A frame task: once the winner's music plays, the closing look round the bike begins.
 */
void SceneRaceWaitForMusic(void)
{
    if (scene_request.without_sound || !SoundSongPlays()) {
        return;
    }
    scene_frame = 0;
    SceneScriptStart(VIEW_OBJECT, SCRIPT_RACE_WON);
    SceneReplaceTask(RUN_RACE_SETTLE_VIEW);
}

/*
 * @routine 7E:44CE SceneRaceDrainPoints
 * WHAT IT DOES: After a lost race, counts the player's points down to nothing, a step every fourth frame, and then ends
 * itself.
 */
void SceneRaceDrainPoints(void)
{
    static const u16 parts[] = { 2000, 200, 20, 2 };

    if (scene_frame % 4 != 0) {
        return;
    }
    for (unsigned i = 0; i < COUNT(parts); i++) {
        if (race.points >= parts[i]) {
            race.points -= parts[i];
            return;
        }
    }
    race.points = 0;
    SceneEndTask();
}
