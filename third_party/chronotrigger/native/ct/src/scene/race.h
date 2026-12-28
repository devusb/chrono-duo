/* race.h: the bike race, whose files are race_load.c (its start, and the race that is only watched), race_course.c (the
   riding, the win and the loss), race_view.c (the land, the horizon and the bikes) and race_sprites.c (the gauges). */
#ifndef CT_RACE_H
#define CT_RACE_H

#include "scene/scene_state.h"

typedef enum RaceStep { RACE_RUNS, RACE_WON, RACE_RIDES_ON } RaceStep;
typedef enum RaceSteer { STEERS_ON, STEERS_UP, STEERS_DOWN } RaceSteer;     /* on, to higher places, to lower ones */

/* Places along the course are in sixteenths of a dot of the land, places across it in 256ths, from 0 to ROAD_EDGE. */
enum {
    PLACE_PARTS = 16, SIDE_PARTS = 256,
    ROAD_EDGE = 0x7000, ROAD_MIDDLE = 0x4000,
    COURSE_END = 8 << 16
};

typedef struct RaceBike {
    s32 place, side;
    s32 speed;                          /* 64ths of a place a frame */
    s32 gain;                           /* of speed in the next frame */
    s32 limit;                          /* no gain above it */
    s32 limit_ahead, limit_behind;      /* that one, by where the other bike is */
    s32 push_up, push_down;             /* sideways, each growing while it is steered that way */
} RaceBike;

typedef struct RaceState {
    bool watched;                       /* nobody rides: a scene to look at */
    bool other_form;                    /* the race that is ridden for fun: no boosts, the view can be turned */
    u8 step;                            /* RaceStep */
    bool lost;
    u16 frames;                         /* of the riding */
    RaceBike player, rival;
    s32 lead;                           /* of the player: dots, half of what is between the two */
    s32 kept_lead;                      /* in its place after the end; it dies away */
    bool rival_drives;
    bool rival_gone;                    /* he is far behind, and not shown any more */
    bool rival_nearer;                  /* than the player, on the picture */
    u8 steers;                          /* RaceSteer: the player */
    u8 apart_before;                    /* how the bikes lay to each other when they last did not touch */
    s32 points;                         /* twice what is shown */
    u16 boost_wait;                     /* frames until the gauge is full */
    u8 boosts;
    u8 gauge, gauge_drawn;              /* dots of its bar */
    bool boost_held;                    /* a boost for each press */
    u8 way_less;                        /* taken from the way that is left */
    s32 player_goal, rival_goal;        /* where across the road they ride at the end */
    bool leaves;                        /* a button has begun the end's fade */
    bool line_lies;                     /* the white line across the road */
    u16 frames_left;                    /* of the watched race, once a button has ended it */
    /* the view */
    bool view_moves;                    /* the player may change it */
    u8 swing_right, swing_left;         /* how strongly it turns */
    u8 quarters;                        /* of a step of its angle */
    float road_part;                    /* what the road's place is past whole dots */
    float road_speed_part;
    float passed;                       /* dots of the road since the race was lost: the horizon goes by them */
    float size_part, reach_part, horizon_part;
    u8 phase, phase_frames;             /* which pictures of the wheels */
} RaceState;
extern RaceState race;

enum { RACE_BIKE_TILES_FIRST = 0x100 }; /* of scene_tiles */
typedef struct RaceLand {
    TileSet *tiles;
    TileMap *map;
} RaceLand;
RaceLand RaceLandForWindow(void);       /* race_load.c: the land with the road in it, as this window needs it */
TileSet *RaceShowHorizon(void);         /* race_load.c: sky and mountains as this window needs them; the city's tiles */
Buttons RaceSteerButton(RaceSteer steer);       /* race_view.c: by the way the view faces */
void RaceViewStands(void);              /* race_view.c: the player has no more say in it */
void RaceGaugeShow(void);               /* race_sprites.c: the bar of the boosts */

#endif
