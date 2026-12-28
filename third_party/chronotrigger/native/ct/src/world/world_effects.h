/*
 * world_effects.h: colours and brightness that change, light and shapes over the picture, what moves layer 3, and the
 * music.
 */
#ifndef CT_WORLD_EFFECTS_H
#define CT_WORLD_EFFECTS_H

#include "system/window_shapes.h"
#include "video/picture.h"
#include "world/world_objects.h"

/* ---- colours (palette_fade.c) ---- */

enum { COLOUR_LINES = 16, LINE_COLOURS = 16, FADE_STEPS = 32 };

/* One change of a line of colours at a time: a new one on a line takes the place of the one that is under way. */
typedef struct WorldFade {
    bool on;
    u8 frames_a_step, frames, step;
    u16 from[LINE_COLOURS], to[LINE_COLOURS];
} WorldFade;
extern WorldFade world_fades[COLOUR_LINES];

void WorldChangeColours(unsigned line, const u16 to[LINE_COLOURS], u8 frames_a_step);   /* 0: at once */
void WorldRunFades(void);                       /* once a frame, behind the objects */
void WorldClearColours(void);                   /* all black, and nothing under way */

/* ---- brightness and blocks (screen_fade.c) ---- */

/* The object that does it is told by numbers[0] how many frames a step takes, 0 at once, and by numbers[1] the layers
   (SHOW_ bits) that go into blocks. */
WorldObjectRun WorldFadeOutRun, WorldFadeInRun, WorldIntoBlocksRun, WorldFromBlocksRun;

/* ---- line by line (script_lines.c, native_lines.c, native_shapes.c) ---- */

/* A few such effects at a time. A script starts each on its channel, moves it on with a routine, and can hide and show
   it (VALUE_LINES_1, VALUE_LINES_2). WorldShowLines works out from these few numbers what each line has, for all lines
   that are seen, above and below the original's screen too, and brings it into the picture: once a frame, behind the
   objects. */
typedef enum WorldLinesKind {
    LINES_NONE,
    LINES_WINDOW_1, LINES_WINDOW_2,             /* `round` cut out by the picture's window 0 or 1 */
    LINES_WIPE,                                 /* that of window 0 which a line wipe has uncovered */
    LINES_LIGHT_LIST, LINES_GROUND_LIGHT,       /* the fixed colour */
    LINES_NOISE_1, LINES_NOISE_2,               /* layer 1 or 2, across */
    LINES_SWAY,                                 /* layer 2, across */
    LINES_HEAVE_1, LINES_HEAVE_2,               /* layer 1 or 2, down */
    LINES_WAVE_3, LINES_INTERLACE_3             /* layer 3, across */
} WorldLinesKind;
typedef struct WorldLineChannel {
    u8 kind;                                    /* WorldLinesKind */
    bool shown;
    WindowRound round;
    s16 phase;                                  /* how far it has moved: lines, or FINE_TURN steps, as each has it */
    s16 strength;
} WorldLineChannel;
/* The scripts' two, one that is for layer 1's heave alone, and script_layers.c's for layer 3. */
enum { LINE_CHANNEL_1, LINE_CHANNEL_2, LINE_CHANNEL_LAYER_1, LINE_CHANNEL_LAYER_3, LINE_CHANNELS };
extern WorldLineChannel world_line_channels[LINE_CHANNELS];

WorldLineChannel *WorldStartLines(unsigned channel, WorldLinesKind kind);       /* shown; the rest 0, the round empty */
void WorldShowLines(void);
void WorldLinesOff(void);                       /* all end, and the picture has no lines of theirs */

/* What WorldShowLines calls: each gives one kind its lines, as the channel stands. */
void WorldDrawRound(unsigned window, const WindowRound *round);         /* native_shapes.c */
void WorldDrawLightList(const WorldLineChannel *channel);               /* native_lines.c */
void WorldDrawGroundLight(const WorldLineChannel *channel);
void WorldDrawLayer1Heave(const WorldLineChannel *channel);
void WorldDrawLayer3Wave(const WorldLineChannel *channel);              /* script_layers.c */
void WorldDrawLayer3Interlace(const WorldLineChannel *channel);

/* The scroll of LAYER_1, LAYER_2 or LAYER_3 for each line, across or down, in 256ths of a dot. */
typedef struct WorldScrollLines { s32 *dots, *parts; s32 place; } WorldScrollLines;     /* place: the layer's own */
WorldScrollLines WorldLinesOfLayer(unsigned layer, bool down);
static inline void world_scroll_line(WorldScrollLines lines, int line, s32 swing)
{
    lines.dots[line] = (lines.place + swing) >> 8;
    lines.parts[line] = (lines.place + swing) & 0xFF;
}

/* ---- layer 3 and layer 1 by themselves (script_layers.c) ---- */

/* LAYER_1, LAYER_2 or LAYER_3 by so many 256ths of a dot; back and up are negative. What is over the whole dots goes to
   the layer's scroll_x_part and scroll_y_part. */
void WorldMoveLayer(unsigned layer, s32 across, s32 down);

WorldObjectRun WorldLayer3Drift, WorldLayer3WaveDrift, WorldLayer3Wave, WorldLayer3Slide, WorldLayer3Interlace,
    WorldLayer3SlideFast, WorldLayer1Creep;

/* ---- music (music.c) ---- */

WorldObjectRun WorldMusicRun;                   /* the song of the region that the party walks in */
void WorldOrderPictureSong(void);               /* that of the region in the middle of the picture */

#endif
