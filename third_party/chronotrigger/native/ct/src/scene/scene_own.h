/* scene_own.h: the numbers of single scenes that their scripts change (SceneOwnNumber), each in its scene's own
   state. */
#ifndef CT_SCENE_OWN_H
#define CT_SCENE_OWN_H

#include "data/scene_core_tables.h"
#include "system/types.h"
#include "scene/scene_state.h"

/* title_screen.c */
enum { TITLE_LETTERS = 5, TITLE_WAVE_COLUMNS = 512 };
typedef struct TitleState {
    bool closes;                        /* the title ends by itself: no button counts any more */
    bool left;                          /* by a button */
    s16 late_line_frames;               /* for so long the line about the licence stays */
    u16 swing, swing_width;             /* the pendulum's: an angle that goes on, and how far it swings */
    float angle;                        /* that it hangs at */
    bool word_shows;                    /* it lies flat now, and the word has the ground's place */
    s16 arc, emblem_x, emblem_y;        /* the large letter's angle on its arc, and its place */
    s16 group_x[TITLE_LETTERS], group_goal[TITLE_LETTERS];      /* in sixteenths of a dot */
    s16 waves[TITLE_WAVE_COLUMNS];      /* by columns from the screen's second one on */
} TitleState;
extern TitleState title;

/* whirl_scene.c */
typedef struct WhirlState {
    u8 mosaic;                          /* the pattern's blocks are so many dots more than 1; or MOSAIC_JUMPS */
    u8 jumped;                          /* the last size of those that jump about */
    u8 step_frames, frames_left;        /* a step of the growing blocks */
    bool moves;                         /* the pattern goes from one of its movements to another, as chance has it */
    u16 frames;
    float wave_angle;                   /* that of the wave at the screen's foot */
    float turned;                       /* how far the figures have gone round */
} WhirlState;
enum { MOSAIC_JUMPS = 0xFF };
extern WhirlState whirl;
void WhirlFiguresStart(void);

/* craft_flight.c */
typedef struct CraftState {
    bool outside;                       /* the craft is seen from the outside; else the rock from its cabin */
    s16 row;                            /* the cabin's front begins on this line */
    u16 opening;                        /* how far the light has opened, in frames */
    u16 sway;                           /* which bits of a random number the cabin shakes by */
    bool sparks_change;                 /* and what is drawn of them now */
    ScenePart sparks[6];
    u8 motion, motion_frames;           /* the place in craft_motion, and how long it still shows */
    bool side_shows;                    /* the craft has been drawn from its side */
    s16 beam_first, beam_end;           /* the lines with the beam in them */
} CraftState;
extern CraftState craft;

/* the ending flight: flight_start.c, flight_view.c, flight_flyer.c, flight_parts.c, flight_names.c, flight_light.c */
typedef enum FlightPlane { PLANE_NIGHT, PLANE_DAY, PLANE_MOON, PLANE_PLANET } FlightPlane;
enum { FLIGHT_FOG = 0x40, FLIGHT_BOX = 0x20 };  /* bits of NUMBER_LINES that count */
enum {                                  /* tiles of the scene's sprites */
    FLIGHT_LETTERS_TILE = 0x100,
    FLIGHT_READY_TILE = 0x280,          /* the first ready picture's; the next ones 256 tiles further each */
    FLIGHT_LAST_WORDS_TILE = 0x600,
    FLIGHT_FLYER_TILE = 0x700
};
typedef struct FlightBox { float x, y, wide, high; } FlightBox;
typedef struct FlightState {
    u8 scene;                           /* SceneKind: which of the four it is */
    u8 plane;                           /* FlightPlane */
    u8 lines;                           /* what is done to single lines: FLIGHT_FOG, FLIGHT_BOX */
    bool large;                         /* the ground is seen from right above, and the flyer too */
    /* names (flight_names.c) */
    u16 names_at;                       /* in flight_names */
    u16 names_to_come;
    u16 names_frames_left, names_pause, names_time;
    bool names_show;                    /* else the pause between two of them */
    u8 names_place_column, names_place_line;    /* what the script asked for */
    u8 names_column, names_line;
    /* what moves (flight_flyer.c) */
    u8 sway;                            /* dots */
    float sway_x, sway_y;
    float x_part, y_part;               /* what the flyer's place on its circle is past whole dots */
    u8 turn;                            /* of FLYER_TURNS */
    bool flyer_shows;                   /* the scaled one has been drawn */
    u8 ready;                           /* which of the ready pictures */
    u8 ready_frames, ready_step;        /* of the part of the first one that moves */
    bool box_shows;
    FlightBox box;                      /* round the ready picture: in it sprites are not added to what is behind */
    bool fireworks_end;
    /* the end (flight_light.c) */
    bool light_opens;                   /* the last picture has begun */
} FlightState;
extern FlightState flight;
void FlightFireworksStart(void);
void FlightViewOff(void);               /* nothing is left of a part's ground, lines and window */
/* The far lamps of the land by night, under the flyer (flight_lamps.c). */
void FlightLampsShow(const SceneEye *eye, const SceneGround *ground);
float FlightAcross(float x);            /* places on the console's screen, on the window's */
float FlightDown(float y);
bool FlightIsOver(void);                /* its script has come to its last command */

/* staff_roll.c */
void RollBegin(bool in_flight);         /* its text on the layer: the second in the flight, else the third */

/* future_refused.c */
extern bool future_is_dark;            /* no new light glimmers any more */

#endif
