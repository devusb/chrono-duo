/* main.c: the game's entry on the engine, and the frame (system.h). */
#include "field/field.h"
#include "input/controls.h"
#include "input/pads.h"
#include "input/touch.h"
#include "movie/movie.h"
#include "nshvc/nshvc.h"
#include "pause/pause.h"
#include "scene/scene.h"
#include "sound/sound.h"
#include "sound/sound_state.h"
#include "system/flow.h"
#include "system/language.h"
#include "system/quick_save.h"
#include "system/settings.h"
#include "system/state.h"
#include "system/system.h"
#include "system/window_shapes.h"
#include "video/picture.h"
#include "video/view.h"
#include "ct_duo_hooks.h"

static const FrameWork *frame_work;
STATE_LINK(frame_work);
static bool restart;
static bool turned;                     /* the window has another shape than as the pause screen came up */

const FrameWork *system_frame_work(const FrameWork *work)
{
    const FrameWork *before = frame_work;

    frame_work = work;
    return before;
}

const FrameWork *system_frame_work_now(void)
{
    return frame_work;
}

void system_restart(void)
{
    restart = true;
}

static void init(void)
{
    state_start();
    settings_start();
    language_start();
    sound_state_start();
    movie_quality_start();
    quick_save_start();
    picture_ground_start();
    picture_reset();
    duo_on_game_init();
}

/* One frame of the game. */
static void run_frame(void)
{
    if (restart) {
        restart = false;
        frame_work = NULL;
        flow_restart();
        movie_off();
        scene_title_shows = false;
        picture_reset();
    }
    SystemRandomFrame();
    if (frame_work != NULL) {
        frame_work->run();
    }
    flow_run(GameMain);
    picture_send();
}

/* How far ahead of the game its picture is, at the least so many frames. */
static void run_ahead_by(u32 least)
{
    u32 late = frame_work != NULL ? frame_work->frames_late : 0;

    nshvc_ahead_set(!STATE_RUNS_AHEAD ? 0 : late > least ? late : least);
}

/* The window's shape is looked at first: fingers are read by it. Under the pause screen the picture takes another shape
   too. The game stands still there, so it is the steps ahead that draw it anew, of which there is then at least one. */
static void update(const nshvc_input *input)
{
    bool other_view = view_follow_window();
    int paused_now = 0;

    if (duo_take_pause_edge(&paused_now)) {
        SoundSendDirect(SOUND_PAUSE, paused_now != 0, 0, 0);
    }

    controls_read(input);
    settings_update();
    if (!paused_now) {
        turned = false;
        pads_read();
        language_update();
        run_frame();
        language_update_ends();
        movie_follow();
        run_ahead_by(0);
    } else if (other_view || turned) {
        turned = true;
        run_ahead_by(1);
    }
    state_update_ends();
    duo_on_game_frame();
}

/* An update run ahead for the picture (system.h). */
static void run_ahead(const nshvc_input *input)
{
    if (duo_get_paused() == 0) {
        controls_read(input);
        pads_read();
    }
    run_frame();
}

static void draw(float between)
{
    (void)between;
    if (movie_shows()) {
        picture_black_off();
        movie_draw();
    } else {
        picture_draw();
    }
    /* Chrono Duo owns all touch, companion, and pause overlays in SwiftUI. */
}

/* On the audio thread. */
static void mix(float *lr, u32 frames)
{
    sound_mix(lr, frames);
    movie_mix(lr, frames);
}

int nshvc_game_main(int argc, char **argv)
{
    static const nshvc_game game = {
        .title = "Chrono Trigger",
        .id = "chrono-trigger",         /* where the saved games are */
        .update_hz = 60,
        .init = init,
        .update = update,
        .draw = draw,
        .run_ahead = STATE_RUNS_AHEAD ? FRAMES_LATE_MOST : 0,
        .ahead = run_ahead,
        .music = { .hz = SOUND_TICK_HZ, .tick = sound_tick, .queue_bytes = SOUND_QUEUE_BYTES,
                   .mix = mix }
    };

    return nshvc_run(&game, argc, argv);
}
