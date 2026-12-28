/*
 * world_script_tables.h: the scripts of the world maps and the pictures of what goes about on them.
 *
 * All scripts of the eight worlds, and the short ones the program starts by itself, are one array of steps. A script is
 * the number of its first step; a jump, a call and a script that is started have in `to` the number of the step they
 * lead to. What a step's numbers are is behind each command. tools/convert/world_script.py reads the enums below by
 * their names from this file.
 */
#ifndef CT_WORLD_SCRIPT_TABLES_H
#define CT_WORLD_SCRIPT_TABLES_H

#include "data/data.h"

/* ---- what a script can ask for and change ---- */

enum { WORLD_NUMBERS = 17 };

typedef enum WorldValue {
    /* the object that runs the script */
    VALUE_NUMBER,                       /* its own numbers, WORLD_NUMBERS of them: +34 to +49 of its slot, and +30 */
    VALUE_X = VALUE_NUMBER + WORLD_NUMBERS, VALUE_Y,    /* whole dots */
    VALUE_TILE,                         /* added to the tiles of its picture */
    VALUE_IN_FRONT, VALUE_UNSORTED, VALUE_LARGE, VALUE_ON_MAP, VALUE_STOPPED,
    VALUE_WAY,

    /* the party's travels (game.travel, game.arrival) */
    VALUE_TRAVEL_BY, VALUE_TRAVEL_BY_BEFORE, VALUE_CRAFT, VALUE_CHOSEN_TIME,
    VALUE_EPOCH_STATUS, VALUE_EPOCH_X, VALUE_EPOCH_Y, VALUE_WORLD_OF_EPOCH,
    VALUE_DACTYL_STATUS,
    VALUE_AIR_PLACE_X, VALUE_AIR_PLACE_Y,
    VALUE_PLACE, VALUE_PLACE_X, VALUE_PLACE_Y, VALUE_PARTY_WAY,
    VALUE_PARTY_MEMBER, VALUE_PARTY_MEMBER_END = VALUE_PARTY_MEMBER + 3,    /* as WorldKeepParty noted them */

    /* the world */
    VALUE_ANSWER = VALUE_PARTY_MEMBER_END,      /* of the routine that ran last */
    VALUE_MAIN_STATE,                   /* WorldMainState */
    VALUE_EVENT_OVER, VALUE_PLACE_NAME,
    VALUE_STILL,                        /* frames since the leader's last step, as a script counts them */
    VALUE_MARK,                         /* a bit that scripts leave for each other */
    VALUE_CHANCE,                       /* where the chance numbers are read */
    VALUE_BUTTONS, VALUE_OTHER_BUTTONS, /* just pressed: A, X and the shoulders; the rest and the directions */
    VALUE_MOVED_X, VALUE_MOVED_Y,
    /* small tiles, at the picture's upper left corner */
    VALUE_LAYER_1_COLUMN, VALUE_LAYER_2_COLUMN, VALUE_LAYER_1_ROW, VALUE_LAYER_2_ROW,
    VALUE_STORY_POINT,
    VALUE_REGION_SONG, VALUE_REGION_SONG_END = VALUE_REGION_SONG + 11,
    VALUE_EVENT_FLAGS = VALUE_REGION_SONG_END, VALUE_EVENT_FLAGS_END = VALUE_EVENT_FLAGS + 16,

    /* the picture */
    VALUE_COLOUR = VALUE_EVENT_FLAGS_END, VALUE_COLOUR_END = VALUE_COLOUR + 4,  /* 15 bits, the first four */
    VALUE_MODE = VALUE_COLOUR_END,
    VALUE_MAIN, VALUE_SUB,              /* SHOW_ bits */
    VALUE_WINDOW_ALL,                   /* the first window is open from edge to edge */
    VALUE_WINDOW_USE_1, VALUE_WINDOW_USE_2, VALUE_WINDOW_USE_3, VALUE_WINDOW_USE_SPRITES, VALUE_WINDOW_USE_COLOUR,
                                        /* NSHVC_WIN and INVERT bits */
    VALUE_WINDOW_JOIN_COLOUR,           /* NSHVC_WIN_OR to XNOR */
    VALUE_WINDOW_MAIN, VALUE_WINDOW_SUB,        /* SHOW_ bits */
    VALUE_MATHS_OFF,                    /* ColourRegion */
    VALUE_MATHS_WITH_SUB, VALUE_MATHS_SUBTRACT, VALUE_MATHS_HALF,
    VALUE_MATHS_LAYERS,                 /* SHOW_ bits */
    VALUE_FIXED_RED, VALUE_FIXED_GREEN, VALUE_FIXED_BLUE,       /* 0 to 31, and round again */
    VALUE_LINES_1, VALUE_LINES_2,       /* what the two channels give line by line is shown, or not */

    /* the tilted ground (world_effects.h) */
    VALUE_GROUND_TILT, VALUE_GROUND_SIZE, VALUE_GROUND_X, VALUE_GROUND_Y,
    WORLD_VALUES
} WorldValue;

/* ---- the commands ---- */

typedef enum WorldCommand {
    /*                                     what                 to                      x, y */
    STEP_END,                           /* the object is gone */
    STEP_RESET,
    STEP_SET_PALETTE,                   /* palette 0 to 7 */
    STEP_SET_DEPTH,                     /* depth 0 to 3         on the map              x: in front of all */
    STEP_PUT_TILES,                     /* WorldTilesTo         first tile asked for    first, count */
    STEP_COLOURS,                       /* palette line 0-15    line of the source      WorldColours, frames a step */
    STEP_OPEN_MAP,                      /* facing               place                   column, row */
    STEP_SET_TILE,                      /* layer                big tile                column, row */
    STEP_COPY_TILES,                    /*                      WorldTileCopy */
    STEP_TAKE_OVER,                     /* character            script */
    STEP_START_SCRIPT,                  /*                      script */
    STEP_START_SCRIPT_KEPT,             /*                      script: runs before all others */
    STEP_START_OBJECT,                  /* WorldObjectKind */
    STEP_SET,                           /* WorldValue                                   x */
    STEP_ADD,                           /* WorldValue                                   x */
    STEP_SET_BITS, STEP_CLEAR_BITS,     /* WorldValue                                   x */
    STEP_COPY,                          /* WorldValue           WorldValue to copy */
    STEP_GO_TO,                         /*                      step */
    STEP_LOOP,                          /* WorldValue           step, till it is 0 */
    STEP_IF, STEP_IF_NOT,               /* WorldValue           step                    x: equal, not equal */
    STEP_IF_BITS, STEP_IF_NO_BITS,      /* WorldValue           step                    x */
    STEP_IF_BELOW, STEP_IF_FROM,        /* WorldValue           step                    x: below it; it or above */
    STEP_CALL, STEP_RETURN,             /*                      step */
    STEP_FADE_OUT, STEP_FADE_IN,        /*                                              x: frames a step, 0 at once */
    STEP_INTO_BLOCKS, STEP_FROM_BLOCKS, /* SHOW_ bits                                   x: frames a step, 0 at once */
    STEP_SET_PLACE,                     /*                                              place on the map */
    STEP_SPEED_ACROSS, STEP_SPEED_DOWN, /*                                              x: 16.16 dots a frame */
    STEP_SET_PICTURE,                   /* picture script */
    STEP_MOVE,                          /*                                              x: frames, 0: for ever, here */
    STEP_SHOW,                          /*                                              x: frames       and in the */
    STEP_WAIT,                          /*                                              x: frames       others too */
    STEP_GO_ACROSS, STEP_GO_DOWN,       /* picture back         picture forth           x: where to */
    STEP_SCROLL_MAP,                    /*                                              x: frames */
    STEP_SCROLL_LAYER,                  /* layer                                        x: frames */
    STEP_DRAW_LAYER,                    /* layer */
    STEP_RUN,                           /* WorldRoutine                                 x: what it is given */
    STEP_PLACE_ON, STEP_PLACE_OFF,      /* WorldPlaceList       number */
    STEP_SOUND,                         /* SoundCommand                                 x: values, the first lowest */
    STEP_SONG,                          /* song                 1: only when battles do not keep theirs */
    WORLD_COMMANDS
} WorldCommand;

typedef struct WorldStep {
    u8 command, what;
    u16 to;
    s32 x, y;
} WorldStep;

/* where STEP_PUT_TILES puts them */
typedef enum WorldTilesTo { TILES_TO_SPRITES, TILES_TO_LAYER_3, CELLS_TO_LAYER_3 } WorldTilesTo;

/* the sets of colours STEP_COLOURS takes a line of */
typedef enum WorldColours {
    COLOURS_OF_WORLD,                   /* that the world opened with */
    COLOURS_BESIDE,                     /* its second set */
    COLOURS_OF_ALL,                     /* a set that all worlds share */
    COLOURS_ASKED_FOR,                  /* by ROUTINE_ASK_COLOURS */
    COLOURS_FIXED,                      /* the three lines of world_fixed_colours */
    COLOURS_OF_DIAL
} WorldColours;

typedef enum WorldPlaceList { LIST_EXITS, LIST_EVENTS } WorldPlaceList;

typedef struct WorldTileCopy { u8 layer, column, row, to_layer, to_column, to_row, width, height; } WorldTileCopy;

/* What runs in a place of the objects (world_objects.h). */
typedef enum WorldObjectKind {
    OBJECT_NONE,
    OBJECT_SCRIPT,
    OBJECT_MUSIC, OBJECT_TRAVEL, OBJECT_PLACE_WATCH, OBJECT_PLACE_NAME,
    OBJECT_LEADER, OBJECT_FOLLOWER,
    OBJECT_EPOCH, OBJECT_EPOCH_SHADOW, OBJECT_AIR_PLACE_WATCH,
    OBJECT_DACTYL, OBJECT_DACTYL_SHADOW, OBJECT_WING_DACTYL, OBJECT_WING_SHADOW,
    OBJECT_LAYER_3_DRIFT, OBJECT_LAYER_3_WAVE_DRIFT, OBJECT_LAYER_3_WAVE, OBJECT_LAYER_3_SLIDE,
    OBJECT_LAYER_3_INTERLACE,
    OBJECT_LAYER_3_SLIDE_FAST, OBJECT_LAYER_1_CREEP,
    OBJECT_FADE_OUT, OBJECT_FADE_IN, OBJECT_INTO_BLOCKS, OBJECT_FROM_BLOCKS,
    OBJECT_ERA_TURN, OBJECT_ERA_PARTY, OBJECT_ERA_CRAFT, OBJECT_ERA_NAME,
    OBJECT_NEEDLE, OBJECT_RIPPLE, OBJECT_SIGN,
    WORLD_OBJECT_KINDS
} WorldObjectKind;

/* What STEP_RUN calls. */
typedef enum WorldRoutine {
    /* loads and what the story keeps (script_loads.c, native_loads.c) */
    ROUTINE_ASK_TILES,                  /* x: number in world_tile_blocks; for STEP_PUT_TILES */
    ROUTINE_ASK_LAYER_3,                /* x: number in world_layer_3_maps */
    ROUTINE_ASK_SPRITES,                /* x: number in world_sprite_blocks */
    ROUTINE_ASK_COLOURS,                /* x: number in world_colour_blocks; for STEP_COLOURS */
    ROUTINE_MAKE_BLOCK_PATTERN,         /* tiles too */
    ROUTINE_KEEP_PARTY,
    ROUTINE_FLAG_A, ROUTINE_FLAG_B, ROUTINE_ASK_FLAG, ROUTINE_BYTE_A, ROUTINE_BYTE_B, ROUTINE_STORY_BYTE,
    ROUTINE_ASK_STORY_NUMBER, ROUTINE_CLEAR_SHARED, ROUTINE_SONG_PLAYING, ROUTINE_KEEP_SONG_IN_BATTLE,
    ROUTINE_CHANGE_SONG_IN_BATTLE,
    ROUTINE_NOTE_LEFT_PLACE,            /* game.left is game.arrival; x: 1 the place's number alone */
    ROUTINE_REGION_SONG,
    ROUTINE_DRAW_WORLD_SMALL, ROUTINE_ERA_BACKDROP, ROUTINE_ERA_TILE_MAP,
    /* places and speeds (chance_places.c, native_places.c) */
    ROUTINE_PLACE_BELOW, ROUTINE_PLACE_BELOW_AT_SPOT, ROUTINE_PICK_SPEED, ROUTINE_IS_ON_SCREEN, ROUTINE_SPEED_UP_DOWN,
    ROUTINE_NUDGE_RIGHT, ROUTINE_PLACE_IN_FIRST_SQUARE, ROUTINE_PLACE_IN_SECOND_SQUARE, ROUTINE_PLACE_IN_VIEW,
    ROUTINE_SPEED_UP_BY_SLOT, ROUTINE_PLACE_ON_RIM, ROUTINE_DRIFT_FASTER,
    /* lines (script_lines.c, native_lines.c, native_shapes.c) */
    ROUTINE_START_WINDOW_1, ROUTINE_START_WINDOW_2,
    ROUTINE_CIRCLE, ROUTINE_SECOND_CIRCLE, ROUTINE_FLAT_CIRCLE_1, ROUTINE_FLAT_CIRCLE_2,
    ROUTINE_LONG_CIRCLE_1, ROUTINE_LONG_CIRCLE_2,
    ROUTINE_NOISE_START, ROUTINE_NOISE_MOVE, ROUTINE_NOISE_SHOW, ROUTINE_NOISE_REST,
    ROUTINE_SWAY_START, ROUTINE_SWAY_MOVE, ROUTINE_HEAVE_START, ROUTINE_HEAVE_MOVE,
    ROUTINE_LIGHT_START, ROUTINE_LIGHT_MOVE, ROUTINE_GROUND_LIGHT_START, ROUTINE_GROUND_LIGHT_MOVE,
    ROUTINE_WIPE_START, ROUTINE_WIPE_STEP, ROUTINE_LAYER_1_HEAVE_START, ROUTINE_LAYER_1_HEAVE_MOVE,
    /* the tilted ground (tilted_ground.c) */
    ROUTINE_GROUND_START, ROUTINE_GROUND_DRAW, ROUTINE_GROUND_TURN,     /* x: by how much */
    /* the Epoch (epoch_travel.c) */
    ROUTINE_EPOCH_SHOW_WAY, ROUTINE_EPOCH_LEAP_AHEAD,
    WORLD_ROUTINES
} WorldRoutine;

/* The scripts that the program starts. */
typedef enum WorldEngineScript {
    SCRIPT_FADE_OUT, SCRIPT_FADE_IN, SCRIPT_BLOCKS_OUT, SCRIPT_BLOCKS_IN,       /* of the main loop's */
    SCRIPT_EPOCH_FIRST_FOUND,           /* C2:31A8: the first time the party comes to the Epoch */
    SCRIPT_EPOCH_TO_ITS_PLACE,          /* C2:4A9B: into the Epoch's own place at the end of time */
    SCRIPT_EPOCH_LEAVES,                /* C2:4AAD: into another time */
    SCRIPT_EPOCH_ARRIVES,               /* C2:4B8C */
    SCRIPT_EPOCH_VISIT,                 /* C2:4C8F: to the end of time */
    SCRIPT_ERA_IN, SCRIPT_ERA_OUT, SCRIPT_ERA_MARKS,                    /* of the era's map */
    SCRIPT_DIAL_LEAVE, SCRIPT_DIAL_HAND, SCRIPT_DIAL_COLOURS, SCRIPT_DIAL_IN,   /* of the dial */
    WORLD_ENGINE_SCRIPTS
} WorldEngineScript;

enum { WORLDS = 8, NO_WORLD_STEP = 0xFFFF };

extern const WorldStep *world_steps;
extern const u16 *world_first_steps;    /* the script each of the WORLDS opens with */
extern const u16 *world_engine_scripts; /* by WorldEngineScript */
extern const u16 (*world_event_scripts)[2];     /* those that the exits and events of each of the WORLDS start, by their
                                           number; NO_WORLD_STEP: none */
extern const WorldTileCopy *world_tile_copies;

/* ---- pictures ---- */

/* A picture script shows one picture after the other. */
typedef enum WorldPictureCommand {
    PICTURE_END,                        /* nothing any more */
    PICTURE_SHOW,                       /* to: WorldPicture; x: frames, 0: for ever */
    PICTURE_NOTHING,                    /* x: frames */
    PICTURE_GO_TO,                      /* to: step */
    PICTURE_ADD,                        /* to: WorldValue; x: added to it */
    PICTURE_CLEAR,                      /* to: WorldValue */
    PICTURE_PUT_TILES                   /* to: first of world_moving_tiles; x: first sprite tile; count: how many */
} WorldPictureCommand;
typedef struct WorldPictureStep { u8 command, count; u16 to, x; } WorldPictureStep;

/* A picture is some sprites side by side. */
typedef struct WorldPart {
    s8 x, y;                            /* from the object's place */
    bool hflip, vflip;
    u16 tile;
} WorldPart;
typedef struct WorldPicture { u16 first; u16 count; } WorldPicture;     /* in world_parts */

/* The scripts by number: those of the list that the worlds' scripts and the program name, and behind them the era map's
   two marks. */
enum {
    WORLD_PICTURES = 166, PICTURE_ERA_PARTY = WORLD_PICTURES, PICTURE_ERA_CRAFT, PICTURE_PLACE_NAME, PICTURE_SCRIPTS
};
extern const u16 *world_picture_scripts;        /* PICTURE_SCRIPTS first steps in world_picture_steps */
extern const WorldPictureStep *world_picture_steps;
extern const WorldPicture *world_pictures;
extern const WorldPart *world_parts;

#endif
