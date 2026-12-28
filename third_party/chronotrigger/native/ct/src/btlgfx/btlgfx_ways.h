/*
 * btlgfx_ways.h: how things of a battle move over the field: straight ways, arcs, walks, circles, high leaps, ellipses,
 * shaking and curves that home in on a goal.
 *
 * What moves is a Mover. Each of the eleven figures has one, and each of the eight effect sprites of an action
 * (btlgfx_figures.h): figure_mover, sprite_mover. A command of an animation script sets a mover going (script_*.c), and
 * the frame work moves it on (path_*.c) until `over` is set, by which the script sees that it may go on.
 *
 * Places are dots of the screen, with a sign: beside the middle of a wide picture they go on below 0 and above 255. The
 * original kept a figure's place in a byte, which went round; here nothing goes round. Angles are bytes, 256 to a full
 * turn: 0 to the right, 64 down, 128 to the left, 192 up.
 */
#ifndef CT_BTLGFX_WAYS_H
#define CT_BTLGFX_WAYS_H

#include "field/field_objects.h"
#include "system/types.h"

typedef struct Point { s16 x, y; } Point;

enum { QUARTER_TURN = 64, HALF_TURN = 128 };

/* The four ways a figure can look are the field's: Facing. */
enum { FACING_NONE = 0xFF };

typedef enum MotionKind {
    MOTION_LINE, MOTION_ARC, MOTION_WALK, MOTION_CIRCLE, MOTION_HIGH_LEAP, MOTION_ELLIPSE, MOTION_SHAKE, MOTION_CURVE,
    MOTION_KINDS
} MotionKind;

/* The parts of a high leap (leap_part). */
typedef enum LeapPart { LEAP_RISES, LEAP_IS_ABOVE, LEAP_FALLS } LeapPart;

typedef struct Mover {
    s16 x, y;                           /* where it stands ($7E1D0C, $7E1D23; $7EA240, $7EA250) */
    Facing facing;                      /* $7E96DB, $7EA230 */

    bool moving;                        /* the frame work moves it ($7EA337, $7EA342) */
    MotionKind motion;                  /* $7EA86D, $7EA878 */
    bool over;                          /* its motion has come to its end ($7EA19D, $7EA1E0) */

    u8 speed;                           /* dots a step ($7EA324, $7EA32F) */
    u8 step_delay, step_countdown;      /* frames between two steps, and until the next ($7EA2FE, $7EA309; $7EA2EB,
                                           $7EA2F6) */

    Point from, goal;                   /* $7EA35D, $7EA368, $7EA370, $7EA37B; $7EA383, $7EA38E, $7EA396, $7EA3A1 */

    /* a straight way, and the ground under a leap: steps of 1/256 dot */
    s16 step_x, step_y;                 /* $7EA888, $7EA89E; $7EA8AE, $7EA8C4 */
    s32 moved_x, moved_y;               /* $7EA8D4, $7EA8EA; $7EA8FA, $7EA910 */
    u8 line_steps;                      /* steps left ($7EABEB, $7EABF6) */

    /* a leap: heights and what they change by, in 1/65536 dot */
    s32 rise, height;                   /* $7EA920, $7EA94C; $7EA96C, $7EA998 */
    u16 gravity;                        /* $7EA9B8, $7EA9CE */
    u16 first_rise;                     /* $7EAA3D, $7EAA53 */
    u16 leap_height;                    /* 0 doubles it ($7EAA04, $7EAA1A) */
    bool falling;                       /* $7EA9DE, $7EA9F4 */
    bool leap_downwards;                /* it dips first ($7EAA2A, $7EAA35) */
    LeapPart leap_part;                 /* $7EAB00, $7EAB0B */
    u8 leap_steps;                      /* $7EABFE, $7EAC09 */

    /* a walk */
    u8 walked;                          /* dots since it set out ($7EA311, $7EA31C) */
    u8 steps_left;                      /* $7EA639, $7EA644 */
    u8 walk_heading;                    /* $7EA34A, $7EA355 */
    u8 heading;                         /* $7EA5AA, $7EA5B5 */

    struct {                            /* a circle or an ellipse */
        Point middle;                   /* $7EAA74 to $7EAA99 */
        u8 angle;                       /* $7EAA9A, $7EAAA5 */
        s8 turn;                        /* what the angle changes by at each step ($7EAAD3, $7EAADE) */
        u8 radius;                      /* $7EAAE6, $7EAAF1 */
        u16 steps;                      /* left ($7EAAAD, $7EAAC3) */
    } circle;

    struct {                            /* a curve */
        u8 angle;                       /* it flies in ($7EAC11, $7EAC1C) */
        bool straight;                  /* it has turned to its goal ($7EAC24, $7EAC2F) */
        bool shrinks;                   /* which way it turns: else the angle grows ($7EAC37, $7EAC42) */
    } homing;
} Mover;

enum { MOVER_FIGURES = 11, MOVER_SPRITES = 8, MOVERS = MOVER_FIGURES + MOVER_SPRITES };
/* 0 to 10 are the figures, 11 to 18 the effect sprites. */
extern Mover movers[MOVERS];
static inline Mover *figure_mover(unsigned figure) { return &movers[figure]; }
static inline Mover *sprite_mover(unsigned sprite) { return &movers[MOVER_FIGURES + sprite]; }

/* ---- what two movers of one high leap share ---- */

extern Point leap_peak;                 /* the point in the air above the middle of the way ($7EAAF9) */
extern u16 leap_wait;                   /* frames until the leaper of a pair starts ($7EAAFC) */
extern u16 dash_wait;                   /* frames until the dash to the peak starts ($7EAAFE) */

/* ---- measuring (battle_numbers.c, way_measures.c, path_sums.c) ---- */

/* How far down a point of a circle lies, `size` dots from its middle; with QUARTER_TURN more, how far across. Rounded
   down, a negative one too, as the original's middle byte of the product was. BattleGfxPathSine and
   BattleGfxPathMultiply are the same sum. */
s16 BattleGfxSineTimes(u8 angle, int size);
/* The direction from one point to another, from the table of 32 by 32 angles in a quarter turn (BattleGfxHeadingTo is
   the same). A way longer than the table has, as there are in a wide picture, is halved until it fits. */
u8 BattleGfxAngleBetween(Point from, Point to);
Facing BattleGfxFacingOf(u8 angle);     /* facing_of_angle */
/* Whether both the way across and the way down are shorter than `limit`. */
bool BattleGfxIsNear(Point place, Point goal, int limit);

/* A way divided: a dot a step along the longer side, the right part of one along the shorter, in 1/256 dot. */
typedef struct WayMeasure {
    s16 step_x, step_y;
    u16 longer;                         /* the longer side in dots: so many steps. Some commands take half of it */
    bool longer_down;                   /* that is the way down */
} WayMeasure;
WayMeasure BattleGfxWaySteps(Point from, Point to);
/* The end of a way's first quarter. Some leaps work out their start from it and then make four times as many steps. */
Point BattleGfxWayQuarter(Point from, Point to);
/* A high leap, which is done in 64 steps: their size. Sets leap_peak, 64 dots above the middle of the way but not above
   the field, and leap_wait, 36. */
WayMeasure BattleGfxWayPeak(Point from, Point to);

/* ---- moving on ---- */

/* Every mover that is on a way goes a step on; between actions the enemies walk instead, unless they are held. */
void BattleGfxStepPaths(void);

/* Each kind of motion, a step of one mover (tables BattleGfxFigurePath and BattleGfxEffectPath). */
typedef void MotionStep(unsigned number);
MotionStep BattleGfxFigureLine, BattleGfxFigureLeapLine, BattleGfxFigureFlyOut, BattleGfxFigureCircle;
MotionStep BattleGfxFigureLeapTo, BattleGfxFigureOval, BattleGfxFigureHoming, BattleGfxShake;
MotionStep BattleGfxEffectLine, BattleGfxEffectLeapLine, BattleGfxEffectFlyOut, BattleGfxEffectCircle;
MotionStep BattleGfxEffectLeapTo, BattleGfxEffectOrbit, BattleGfxEffectHoming;

/* ---- setting out: what the commands of animation scripts share (script_straight_ways.c) ---- */

static inline Point mover_place(const Mover *mover) { return (Point){ mover->x, mover->y }; }

/* Makes a way's steps so many dots long, and says how many of them it has. `times` as many are made: 4 for a leap that
   was measured by its first quarter, else 1. There are never more than 255; a way that would need more has longer
   ones. */
u8 way_at_speed(WayMeasure *way, unsigned speed, unsigned times);

/* A command that lasts goes through three states with the movers it is for (script_movers): none of them is on its way
   and all have to set out; some are on their way; all are there. ways_are_over also takes the mark `moving` off them
   when the last has come to its end; until then the others stay where they are. Nobody at all is there at once. */
bool ways_begin(const u8 *list, unsigned count);
bool ways_are_over(const u8 *list, unsigned count);

/* The point a command names by a number, for whom the part is for; for all targets it is the first one's. */
Point script_goal(unsigned part, u8 number);

/* A mover, a figure's or a sprite's, sets out in a straight line and looks that way. */
void start_line(unsigned number, Point goal);

#endif
