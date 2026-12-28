/*
 * btlgfx_scripts.h: an action as it is seen: its animation script, which moves the figures, the effect sprites and the
 * colours, and what all that goes by.
 *
 * A script has up to sixteen parts that run side by side, each a list of commands with a place of its own:
 *
 *     0          who acts
 *     1, 2       the two who help him
 *     3          the first target
 *     4          all other targets at once
 *     8 to 15    the effect sprites 0 to 7
 *
 * Once a frame each part gets its turn (BattleGfxRunScriptParts): it does a command, and the ones behind it as long as
 * they say that the next may follow at once (`script.run_on`). A command that lasts, as a walk, sets a Mover going the
 * first time and stays where it is until the mover is there.
 *
 * The parts share sixteen variables, of which two together are a point too, and four numbers, of which the third and
 * the fourth are the point that scripts mark for themselves. The screen's own scripts (btlgfx_screen.h) read and write
 * the variables, so the two can wait for each other.
 */
#ifndef CT_BTLGFX_SCRIPTS_H
#define CT_BTLGFX_SCRIPTS_H

#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_ways.h"

enum {
    SCRIPT_PARTS = 16,
    PART_ACTOR = 0, PART_HELPER_1, PART_HELPER_2, PART_FIRST_TARGET, PART_TARGETS,
    PART_SPRITES = 8,
    SCRIPT_VARIABLES = 27, SCRIPT_POINTS = 8,
    ACTION_POINTS = 6
};

typedef struct ScriptPart {
    bool active;                        /* $7E5DAC */
    u32 place;                          /* the next command in action_scripts ($7E5DBD) */
    u32 return_place;                   /* behind the call of a common piece ($7EA569) */
    u8 wait;                            /* frames ($7E5DFD) */
} ScriptPart;

typedef struct ActionScript {
    ScriptPart parts[SCRIPT_PARTS];
    bool run_on;                        /* the command that is being done sets it: the next one follows in this frame
                                           ($7EA00F) */

    /* A command writes and reads 0 to 255 here, and a point, which can lie beside the screen, takes two of them as they
       are: point n is variables 2 n and 2 n + 1, for the first eight. Variable 14 is also the full radius of a circle
       of the screen, 15 its radius now or a counter; by those from 16 on a figure's script and the screen's tell each
       other how far they are ($7E5D80). */
    s16 variables[SCRIPT_VARIABLES];
    u8 first, second;                   /* the numbers a script works with ($7E5D9C, $7E5D9D) */
    s16 mark_x, mark_y;                 /* the third and the fourth: the point it has marked ($7E5D9E, $7E5D9F) */
} ActionScript;
extern ActionScript script;

/* The variables as commands number them. Behind the last of them the numbers go on: the scripts start the screen's
   effect and wait for its end by 27 (screen_effect.running), 28 and 29 are `first` and `second`, 30 and 31 the marked
   place, and from 32 on come the six points of the action, two each. Beyond those there is nothing. */
enum { SCRIPT_EFFECT_RUNNING = SCRIPT_VARIABLES, SCRIPT_FIRST, SCRIPT_SECOND, SCRIPT_MARK_X, SCRIPT_MARK_Y,
       SCRIPT_ACTION_POINTS };
int script_number(unsigned number);
void script_number_set(unsigned number, int value);

static inline Point script_variable_point(unsigned n)
{
    return (Point){ script.variables[2 * n], script.variables[2 * n + 1] };
}

/* Who takes part, as lists that end with FIGHTER_NONE. */
typedef struct ActionShow {
    bool playing;                       /* the animation runs ($7EA013) */
    bool ended;                         /* the script says it is over ($7E9876) */
    u32 frames;                         /* since it began, or between actions since the last one began ($7E9931).
                                           Every fourth is the menu's (battle_menu.turn_waits) */

    u8 actor, helpers[2];               /* $7EA014 */
    u8 targets[FIGHTERS + 1];           /* the main one first ($7EA017), the others behind it ($7EA018) */
    Point start_places[3];              /* where the actor and the helpers stood ($7E99AF) */
    u8 attack_reach;                    /* 1: he can walk up to the target; 0: he strikes from where he stands
                                           ($7E9930) */
    u8 weapon;                          /* the attacker's ($7EA4E7) */

    /* The six points the screen's effects go by, each kept on whom it is tied to. */
    Point points[ACTION_POINTS];        /* $7E5DA0 */
    u8 point_ties[ACTION_POINTS];       /* one more than the number of a point as commands name them, 0: to nobody
                                           ($7EA4E8) */

    bool numbers_shown;                 /* the digits over the figures are there: the sprites' parts stand still
                                           ($7EA3D1) */
    bool numbers_bounce;                /* $7EAC5A */
    u8 number_step;                     /* of their bounce ($7EA3D2) */
    u8 number_page;                     /* of shown_points: the next blow's ($7EA3D3) */
} ActionShow;
extern ActionShow action_show;

/* What the action uses of the art (BattleGfxStartAction; data/btlgfx_actions_tables.h). Its sprite tiles are all there
   from its first frame on. */
typedef struct ActionLook {
    u16 colour_list;                    /* the first of its steps in action_colours ($7E9882) */
    u16 frames;                         /* its sixteen lists: action_frame_sets ($7EA280, $7EA2A0) */
    u16 layouts;                        /* the set of effect_layouts ($7E2D00) */
} ActionLook;
extern ActionLook action_look;

/* Up to four of an action's colour sets go through its list of colours. */
enum { COLOUR_LOOPS = 4 };
typedef struct ColourLoop { bool on; u8 step, countdown, period, first, last; } ColourLoop;
extern ColourLoop colour_loops[COLOUR_LOOPS];   /* $7EA3B9 to $7EA3D0 */

/* ---- commands ----
 *
 * `command` points at the command itself, so that command[1] is its first operand. A command answers by how many bytes
 * the part goes on; 0 leaves it where it is, for the next frame. It sets script.run_on when the next command follows at
 * once. */
typedef u8 ScriptCommand(unsigned part, const u8 *command);

static inline bool part_is_sprite(unsigned part) { return part >= PART_SPRITES; }
static inline unsigned part_sprite(unsigned part) { return part - PART_SPRITES; }
/* The figures a part's command is for, one or, for PART_TARGETS, all targets but the first,
   who has PART_FIRST_TARGET; not for a sprite's part. How many there are. */
unsigned script_figures(unsigned part, u8 list[FIGHTERS]);
/* The movers it is for: a figure's, a sprite's, those of all targets but the first (numbers of `movers`). */
unsigned script_movers(unsigned part, u8 list[FIGHTERS]);
/* The one mover that a command asks when it needs a place or a heading: the first of them, or who acts if there is
   nobody. */
static inline unsigned script_mover(unsigned part)
{
    u8 list[FIGHTERS];

    return script_movers(part, list) != 0 ? list[0] : action_show.actor;
}
/* The figure of the action by the numbers of scripts: 0 the actor, 1 and 2 the helpers, from 3 the targets;
   FIGHTER_NONE. */
u8 script_actor(unsigned n);

/* script_parts.c */
ScriptCommand BattleGfxScriptEndPart, BattleGfxScriptEndAction, BattleGfxScriptCall, BattleGfxScriptReturn;
ScriptCommand BattleGfxScriptWait, BattleGfxScriptReturnIfZero, BattleGfxScriptWaitVariable, BattleGfxScriptWaitFirst;
ScriptCommand BattleGfxScriptWaitSecond, BattleGfxScriptEndIfNoTarget, BattleGfxScriptSkipByte;
/* script_animations.c */
ScriptCommand BattleGfxScriptPlay, BattleGfxScriptPlayOnce, BattleGfxScriptShowFirst, BattleGfxScriptOwnSpeed;
ScriptCommand BattleGfxScriptSpeed, BattleGfxScriptShowStep;
/* script_straight_ways.c, script_curved_ways.c, walk_paths.c, script_walks.c */
ScriptCommand BattleGfxScriptGoTo, BattleGfxScriptGoToMark, BattleGfxScriptGoToPoint;
ScriptCommand BattleGfxScriptCurveTo, BattleGfxScriptCurveToMark, BattleGfxScriptCurveToPoint;
ScriptCommand BattleGfxScriptWalkRoundTo, BattleGfxScriptWalkRoundToMark, BattleGfxScriptWalkRoundToPoint;
ScriptCommand BattleGfxScriptWalkOn, BattleGfxScriptWalkSteps, BattleGfxScriptWalkStepsFree;
/* script_places.c */
ScriptCommand BattleGfxScriptPutAt, BattleGfxScriptPutAtMark, BattleGfxScriptPutAtPoint, BattleGfxScriptFollow;
ScriptCommand BattleGfxScriptFollowNobody, BattleGfxScriptMarkPoint, BattleGfxScriptEffectPoint;
ScriptCommand BattleGfxScriptMarkBeside, BattleGfxScriptMarkHere, BattleGfxScriptTieEffectPoint;
/* script_marks.c */
ScriptCommand BattleGfxScriptInFront, BattleGfxScriptInRow, BattleGfxScriptHide, BattleGfxScriptUnhide;
ScriptCommand BattleGfxScriptClearShift, BattleGfxScriptAppear, BattleGfxScriptStopSceneryColours;
ScriptCommand BattleGfxScriptStartSceneryColours, BattleGfxScriptComeBack, BattleGfxScriptGoAway;
ScriptCommand BattleGfxScriptShowAllSprites, BattleGfxScriptHideAllSprites, BattleGfxScriptShowSprite;
ScriptCommand BattleGfxScriptHideSprite, BattleGfxScriptSpriteBefore, BattleGfxScriptSpriteBehind;
/* script_variables.c */
ScriptCommand BattleGfxScriptSetVariable, BattleGfxScriptSetFirst, BattleGfxScriptSetSecond;
ScriptCommand BattleGfxScriptCountUpVariable, BattleGfxScriptCountUpFirst, BattleGfxScriptCountUpSecond;
ScriptCommand BattleGfxScriptCountDownVariable, BattleGfxScriptCountDownFirst, BattleGfxScriptCountDownSecond;
ScriptCommand BattleGfxScriptAddToVariable, BattleGfxScriptAddToFirst, BattleGfxScriptAddVariableToFirst;
ScriptCommand BattleGfxScriptCopyVariable, BattleGfxScriptKeepFirst, BattleGfxScriptAddWithin;
ScriptCommand BattleGfxScriptSwapSecond, BattleGfxScriptSwapThird, BattleGfxScriptSwapFourth;
/* script_numbers.c, script_palettes.c */
ScriptCommand BattleGfxScriptNumbers;
ScriptCommand BattleGfxScriptColours, BattleGfxScriptStartColourLoop, BattleGfxScriptStopColourLoop;
ScriptCommand BattleGfxScriptColourFighters, BattleGfxScriptOwnColours, BattleGfxScriptStartColourRound;
ScriptCommand BattleGfxScriptFlicker, BattleGfxScriptStopColourRound;
/* script_headings.c, script_sounds.c */
ScriptCommand BattleGfxScriptTurn, BattleGfxScriptHeadAs, BattleGfxScriptHeadAlong, BattleGfxScriptHeadAside;
ScriptCommand BattleGfxScriptHead;
ScriptCommand BattleGfxScriptSound, BattleGfxScriptSoundAtPoint, BattleGfxScriptWeaponSound;
ScriptCommand BattleGfxScriptWeaponSecondSound, BattleGfxScriptShakeScreen;
/* script_arcs.c, script_leaps.c, script_circles.c */
ScriptCommand BattleGfxScriptLeapPoint, BattleGfxScriptLeapMemory, BattleGfxScriptDipPoint, BattleGfxScriptDipMemory;
ScriptCommand BattleGfxScriptHighLeap, BattleGfxScriptDashToPeak, BattleGfxScriptLeapWait, BattleGfxScriptDashWait;
ScriptCommand BattleGfxScriptMoveUntilDone, BattleGfxScriptRememberWayPoint;
ScriptCommand BattleGfxScriptCirclePoint, BattleGfxScriptCircleMemory, BattleGfxScriptEllipsePoint;
ScriptCommand BattleGfxScriptEllipseMemory;
/* script_figure_looks.c */
ScriptCommand BattleGfxScriptAfterImages, BattleGfxScriptAfterImagesEnd, BattleGfxScriptShiftDown;
ScriptCommand BattleGfxScriptShiftBack, BattleGfxScriptFigureMarkAdd, BattleGfxScriptFigureMarkClear;
ScriptCommand BattleGfxScriptShake, BattleGfxScriptSetPriority, BattleGfxScriptResetPriority;

/* ---- called from more than one file ---- */

/* A point as commands name it, 0 to 71: a fighter's place, the middle of his body, a point between two, a sprite's
   place, a pair of variables. `mover` is who asks, for the point in front of him, and for PointUnchanged, which leaves
   him where he is (script_points.c, table BattleGfxPointKind). */
Point BattleGfxScriptPoint(unsigned number, unsigned mover);
/* A place that a script gives as a number, not as somebody's. One at the very side of the original's screen, within two
   dots of it, is at the side of a wide picture instead: what crosses the screen crosses the picture. And back again,
   for what goes by the length of a way. */
Point script_place_in_picture(int x, int y);
Point script_place_on_screen(Point place);
/* A direction as commands name it, 0 to 24 (table BattleGfxFacingKind). */
Facing BattleGfxScriptFacing(unsigned number, unsigned mover);

/* An arc for whom the part is for, to a place: up first, or dipping first. The command is `length` bytes long; the
   answer is the command's (script_arcs.c; BattleGfxScriptLeapToPoint reads the operands of the leaps to a numbered
   point). */
u8 BattleGfxScriptLeap(unsigned part, Point goal, u8 height, bool downwards, u8 length);
u8 BattleGfxScriptLeapToPoint(unsigned part, const u8 *command, bool downwards);
/* A figure sets out in a straight line and looks that way (script_straight_ways.c). */
void BattleGfxStartFighterLine(unsigned figure, Point goal);

void BattleGfxRunScriptParts(void);                 /* script_parts.c */
void BattleGfxClearAction(void);                    /* action_actors.c */
void BattleGfxSetActors(void);
void BattleGfxMarkTakenSquares(void);
Flow BattleGfxStartAction(void);                    /* action_start.c: with the wait while the layer's effect is loaded
                                                       */
void BattleGfxAimAttacker(void);                    /* walk_paths.c: turns him to the target; action_show.attack_reach
                                                       */
void BattleGfxStepColourLoops(void);                /* effect_colours_and_parts.c */
void BattleGfxStepParts(void);
void BattleGfxShowActionColour(u8 step);               /* of the action's list, into PALETTE_ACTION */
/* The digits of up to six numbers for script_numbers.c (fighter_records.c, BattleGfxNumberTiles): tiles of the sprites.
   */
void BattleGfxNumberTiles(unsigned number, u16 tiles[4]);

#endif
