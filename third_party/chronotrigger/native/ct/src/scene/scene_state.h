/*
 * scene_state.h: what all scenes work with. A scene is a set-up (scene_main.c) that puts its art in place and says
 * which routines have work each frame; from then on everything is done by those and by the scripts of two objects.
 *
 *   tasks     two lists of routines. Those of the frame move things and draw sprites; those of the blank give the
 *             picture what the frame before has worked out. A task can end itself, or hand its place on to another.
 *   objects   sixteen numbers each, and a script that sets them and adds to them (data/scene_core_tables.h). What a
 *             number is for goes by the scene: the first object is mostly the view, the second whatever moves in it.
 *   sprites   drawn anew each frame into a list, the first in front.
 */
#ifndef CT_SCENE_STATE_H
#define CT_SCENE_STATE_H

#include "data/scene_core_tables.h"
#include "input/pads.h"
#include "scene/scene.h"
#include "system/game.h"
#include "video/picture.h"

/* ---- the objects ---- */

enum { VIEW_OBJECT, MOVING_OBJECT, SCENE_OBJECTS };
enum { SCENE_WORDS = 16, SCRIPT_COUNTERS = 7 };

/* The first object: the view, or a large picture that is turned. Angles go by TURN. */
typedef struct ViewWords {
    s16 size;                           /* how large the picture is shown, 256 as it is; the ground: how far one sees */
    s16 scroll_x, scroll_y;
    s16 centre_x, centre_y;
    s16 angle;
    s16 horizon;                        /* the line on which the ground begins; the title: how high its waves are */
    s16 backdrop;                       /* the layer behind: scroll across */
    s16 nearness;                       /* of the ground's first line: the number its distance is divided by; the craft:
                                           how fast the plane goes by */
    s16 road_speed;                     /* the race: how fast the road goes on by itself */
    s16 phase;                          /* the race: which of two pictures of a bike is shown */
    s16 lines_doubled;
    s16 turn_added;                     /* the race: eighths of a turn added to the way the bikes face */
    s16 rest[3];
} ViewWords;

/* The second object, by the scene. */
typedef struct StarWords {
    s16 depth, across, down;            /* speeds */
    s16 rest_1[2];
    s16 angle;                          /* the way they fly, when it turns */
    s16 rest_2[10];
} StarWords;
typedef struct WarpWords { s16 slope, scroll_y, frames_left; s16 rest[13]; } WarpWords;
typedef struct WhirlWords {
    s16 inner_window;                   /* the radius of the round window with the waves in it */
    s16 rest_1;
    s16 circling;                       /* how fast the figures go round */
    s16 rest_2[3];
    s16 outer_window;                   /* of the one round it, with the turning pattern */
    s16 rest_3;
    s16 wave_speed;
    s16 rest_4[7];
} WhirlWords;
typedef struct CraftWords {
    s16 distance, x, y;
    s16 rest_1[2];
    s16 sway;
    s16 window;                         /* the size of the round window that cuts the craft out of the picture */
    s16 rest_2[3];
    s16 speed;
    s16 rest_3[5];
} CraftWords;
typedef struct FlyerWords {
    s16 distance, x, y;
    s16 rest_1[2];
    s16 angle;                          /* on its circle */
    s16 reach;                          /* how far the view swings round the place it looks from */
    s16 rest_2;
    s16 radius;                         /* of its circle, or its speed */
    s16 rest_3[7];
} FlyerWords;
typedef struct RoadWords {
    s16 player_distance, unused_1, road_y, unused_2[3], rival_distance, unused_3[6], bikes_wheel;
    s16 rest[2];
} RoadWords;

typedef union SceneWords {
    s16 words[SCENE_WORDS];             /* as the scripts count them */
    ViewWords view;
    StarWords stars;
    WarpWords warp;
    WhirlWords whirl;
    CraftWords craft;
    FlyerWords flyer;
    RoadWords road;
} SceneWords;

typedef struct SceneObject {
    SceneWords of;
    u16 at;                             /* its script: the next command */
    u16 back;                           /* where a called piece of script goes back to */
    u16 turns[SCRIPT_COUNTERS];         /* of the loops that go round */
} SceneObject;
extern SceneObject scene_objects[SCENE_OBJECTS];
#define scene_view (scene_objects[VIEW_OBJECT].of.view)
#define scene_moving (scene_objects[MOVING_OBJECT].of)

void SceneScriptStart(unsigned object, SceneScript script);     /* it goes on there, from the next time it is run */
void SceneScriptRun(unsigned object);   /* a frame of it */
void SceneOwnNumber(SceneNumber number, s16 value);     /* a script sets a number of the scene that is shown
                                                           (scene_own.c) */

/* ---- the frame ---- */

extern u16 scene_number;                /* the scene asked for, with its flags; a script can change it */
extern bool scene_over;                 /* the scene ends */
extern u8 scene_light;                  /* 0 to 15 */
extern u8 scene_fade_frames, scene_fade_left;   /* frames for each step of a fade */
extern u8 scene_wipe_out;               /* WipeWay: how the ragged wipe goes that ends the scene */
extern u16 scene_frame;                 /* counts the frames */
extern Buttons scene_buttons;           /* held in this frame */
extern bool scene_can_pause, scene_paused;
extern bool scene_no_restart;           /* L, R, Start and Select do not start the game over */

void SceneAddFrameTask(SceneRoutine task);
void SceneRemoveFrameTask(SceneRoutine task);
void SceneAddBlankTask(SceneRoutine task);
void SceneRemoveBlankTask(SceneRoutine task);
void SceneFrameTasks(const u8 *tasks, unsigned count);  /* these SceneRoutines are the frame's, and no others */
void SceneNoTasks(void);                /* both lists empty but for the task that is running */
void SceneEndTask(void);                /* the running task has had its last frame */
void SceneReplaceTask(SceneRoutine task);       /* and this one takes its place */
void SceneRunFrameTasks(void);
void SceneRunBlankTasks(void);
void SceneRunRoutine(SceneRoutine routine);

/* ---- music ---- */

extern u8 scene_music;                  /* the piece wanted; another number starts another */
void SceneStartMusic(u8 music);
void SceneStopSound(void);
void SceneSound(u8 command, u8 value_1, u8 value_2, u8 value_3);        /* unless the scene is to be silent */

/* ---- numbers ---- */

s16 SceneSine(int angle);               /* 255 times the sine; the first half of a turn is negative */
s16 SceneCosine(int angle);
static inline s32 scene_size(s32 number) { return number < 0 ? -number : number; }
u32 SceneDivide(u32 number, u32 by);    /* by 0: the most that fits in 16 bits */
u16 SceneSquareRoot(u32 number);

/* A number a step nearer to another; true when it is there. */
bool SceneStepTo(s16 *number, s16 goal);

/* ---- sprites ---- */

enum { SCENE_SPRITES = 4096 };          /* more than any window has a use for */
void SceneSpriteAdd(Sprite sprite);     /* behind those that are there */
void SceneSpritesClear(void);
void SceneDrawPart(const ScenePart *part, int x, int y);
void SceneDrawParts(ScenePartList list, int x, int y);
void SceneDrawNumber(u16 number, int x, int y);

/* A text of sprites. Its bytes: letters, and these. */
enum { TEXT_PLACE = 0x00, TEXT_SPACE = 0x20, TEXT_NEXT_LINE = 0x2F, TEXT_ENDS = 0x40 };
/* With the letters' pictures from first_tile on. Gives the byte after its end. */
const u8 *SceneTextDraw(const u8 *text, u8 *column, u8 *line, u16 first_tile, u8 palette);

/* ---- colours ---- */

void SceneCopyColours(void);            /* the colours of the scene are what is shown */

/* Runs of colours that go on by themselves toward black or toward white and back (scene_colours.c). */
enum { COLOUR_FADES = 3 };
typedef enum ColourFadeKind { FADE_NONE, FADE_LIGHT, FADE_DARK } ColourFadeKind;
typedef enum ColourFadeParts { FADES_ALL, FADES_RED_GREEN } ColourFadeParts;
typedef struct ColourFade {
    u8 kind;                            /* ColourFadeKind; FADE_NONE again once it has come to its end */
    u8 first, count;                    /* of the colours */
    u8 step;                            /* how far the level goes each time */
    u8 clock, frames;                   /* a step every so many frames */
    u8 parts;                           /* ColourFadeParts */
    u8 level, end;                      /* 0 to 255. To white: 0 is the colour itself; to black: 255 nearly is */
} ColourFade;
void SceneSetLetterColors(void);        /* those of the letters made of sprites, and a black ground */
extern ColourFade scene_colour_fades[COLOUR_FADES];
void SceneNoColourFades(void);

/* Colours on their way to others, a shade at a time, by the task RUN_COLOURS_APPROACH. */
typedef enum ColourGoal {
    GOAL_FUTURE_DARK, GOAL_FUTURE_BURNT,        /* future_goals */
    GOAL_LAND                           /* flight_day_colours: the first of FLIGHT_DAY_LIGHTS */
} ColourGoal;
void SceneColoursChange(ColourGoal goal);
void SceneColoursChangeSlowly(ColourGoal goal);         /* at half the speed */

/* ---- stars that fly past (scene_stars.c) ---- */

void SceneStarsScatter(void);
void SceneStarsDraw(void);              /* where they are now, behind the sprites that are there already */
void SceneStarsBehind(void);            /* from now on they are all behind what else there is */

/* ---- planes that are turned or seen in depth (scene_ground.c) ---- */

float SceneSineFine(float angle);       /* as SceneSine, a part of 1 */
float SceneCosineFine(float angle);

/* The point of the plane that it turns about, and the plane's dot that would be at the screen's corner if nothing were
   turned: the original's centre and scroll. */
typedef struct SceneEye { float centre_x, centre_y, scroll_x, scroll_y; } SceneEye;

/* One picture, turned, `size` 256ths of the plane's dots to a dot of the screen. */
void SceneGroundTurned(TileSet *tiles, TileMap *map, const SceneEye *eye, float angle, float size);

/* Ground: a row's distance is the length over its nearness. */
#define SCENE_NEARNESS_LEAST 0.25f
typedef struct SceneGround {
    s16 first, end;                     /* the rows it is on */
    float angle;
    float length;                       /* how far one sees: dots of the ground to a dot of the screen where the
                                           nearness is 1 */
    float nearness, step;               /* that of the first row's upper edge, and by how much it grows with each row */
} SceneGround;
void SceneGroundDeep(TileSet *tiles, TileMap *map, const SceneEye *eye, const SceneGround *ground);
/* The same for a ground that has other rows too: the edges are picture_ground's. */
void SceneGroundRows(GroundEdge *edges, const SceneEye *eye, const SceneGround *ground);
/* And for one that is curved: a single edge, `size` dots of the plane to a dot of the screen. */
GroundEdge SceneGroundEdge(const SceneEye *eye, int row, float angle, float size);
GroundEdge SceneGroundEdgeStraight(const SceneEye *eye, int row, float size);  /* not turned; the angles' own 0 is not */

/* ---- the scenes' own (their files have more) ---- */

void SceneClearAll(void);
void SceneTitleSetUp(void);
void SceneTurningPictureSetUp(void);
void SceneFutureSetUp(void);
void SceneWhirlStart(void);
void SceneWarpSetUp(void);
void SceneCraftStart(void);
void SceneRaceLoad(void);
void SceneFlightStart(void);
void SceneStaffPageSetUp(void);
void SceneRollStartSlow(void);
void SceneRollStartFast(void);

#endif
