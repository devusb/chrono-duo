/* host_duo.m: custom embedded nativeshvc host for Chrono Duo (iOS / iPhone Duo).
 *
 * Replaces upstream host_ios.m so Chrono Duo's SwiftUI shell owns the UIWindow,
 * dual-screen layouts, Companion, Touch Deck, and AudioPlayer, while nativeshvc
 * renders native/ct directly into our SwiftUI CAMetalLayer.
 */
#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#import <Metal/Metal.h>

#include <os/lock.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "host.h"
#include "ct_duo_hooks.h"

/* native/ct's main(), renamed to nshvc_game_main by compile macro. */
int nshvc_game_main(int argc, char **argv);

/* ---- Shared Chrono Duo settings & runtime atomics ---- */
static _Atomic int      g_force_43        = 0;
static _Atomic int      g_hide_battle_hud = 1;
static _Atomic int      g_crt_mode        = 1; /* PVM default */
static _Atomic int      g_crt_flags       = 7; /* Scanlines | Mask | Glow */
static _Atomic int      g_dimmed          = 0;
static _Atomic int      g_orbit_x         = 0;
static _Atomic int      g_orbit_y         = 0;
static _Atomic int      g_view_margin     = 0;
static _Atomic int      g_view_margin_row = 0;
static _Atomic uint16_t g_pad_mask        = 0;
static _Atomic int      g_ff_speed        = 1;
static _Atomic int      g_paused          = 0;
static _Atomic uint64_t g_frame_gen       = 0;

int  duo_get_force_43(void)        { return atomic_load_explicit(&g_force_43, memory_order_relaxed); }
void duo_set_force_43(int on)      { atomic_store_explicit(&g_force_43, on ? 1 : 0, memory_order_relaxed); }
int  duo_get_hide_battle_hud(void) { return atomic_load_explicit(&g_hide_battle_hud, memory_order_relaxed); }
void duo_set_hide_battle_hud(int on) { atomic_store_explicit(&g_hide_battle_hud, on ? 1 : 0, memory_order_relaxed); }
int  duo_get_crt_mode(void)        { return atomic_load_explicit(&g_crt_mode, memory_order_relaxed); }
int  duo_get_crt_flags(void)       { return atomic_load_explicit(&g_crt_flags, memory_order_relaxed); }
void duo_set_crt(int mode, int flags) {
    atomic_store_explicit(&g_crt_mode, mode, memory_order_relaxed);
    atomic_store_explicit(&g_crt_flags, flags, memory_order_relaxed);
}
int  duo_get_dimmed(void)          { return atomic_load_explicit(&g_dimmed, memory_order_relaxed); }
void duo_set_dimmed(int d)         { atomic_store_explicit(&g_dimmed, d ? 1 : 0, memory_order_relaxed); }
void duo_get_orbit(int *ox, int *oy) {
    if (ox) *ox = atomic_load_explicit(&g_orbit_x, memory_order_relaxed);
    if (oy) *oy = atomic_load_explicit(&g_orbit_y, memory_order_relaxed);
}
void duo_set_orbit(int ox, int oy) {
    atomic_store_explicit(&g_orbit_x, ox, memory_order_relaxed);
    atomic_store_explicit(&g_orbit_y, oy, memory_order_relaxed);
}
void duo_set_view_margins(int cols, int rows) {
    atomic_store_explicit(&g_view_margin, cols, memory_order_relaxed);
    atomic_store_explicit(&g_view_margin_row, rows, memory_order_relaxed);
}
void duo_get_view_margins(int *cols, int *rows) {
    if (cols) *cols = atomic_load_explicit(&g_view_margin, memory_order_relaxed);
    if (rows) *rows = atomic_load_explicit(&g_view_margin_row, memory_order_relaxed);
}
uint16_t duo_get_pad_mask(void)    { return atomic_load_explicit(&g_pad_mask, memory_order_relaxed); }
void     duo_set_pad_mask(uint16_t m) { atomic_store_explicit(&g_pad_mask, m, memory_order_relaxed); }
int  duo_get_ff_speed(void)        { return atomic_load_explicit(&g_ff_speed, memory_order_relaxed); }
void duo_set_ff_speed(int s)       { atomic_store_explicit(&g_ff_speed, s < 1 ? 1 : (s > 8 ? 8 : s), memory_order_relaxed); }
int  duo_get_paused(void)          { return atomic_load_explicit(&g_paused, memory_order_relaxed); }
void duo_set_paused(int p)         { atomic_store_explicit(&g_paused, p ? 1 : 0, memory_order_relaxed); }
static int g_last_sound_paused = 0;
int  duo_take_pause_edge(int *out_paused) {
    int cur = atomic_load_explicit(&g_paused, memory_order_relaxed);
    if (out_paused) *out_paused = cur;
    if (cur != g_last_sound_paused) {
        g_last_sound_paused = cur;
        return 1;
    }
    return 0;
}
uint64_t duo_get_frame_generation(void) { return atomic_load_explicit(&g_frame_gen, memory_order_acquire); }
void     duo_bump_frame_generation(void) { atomic_fetch_add_explicit(&g_frame_gen, 1, memory_order_release); }

/* ---- Paths ---- */
static char s_save[1024] = "";
static char s_res[1024]  = "";
static const char *s_app_dir = "ChronoDuo";
static const char *s_app_title = "Chrono Duo";

void duo_host_set_save_dir(const char *path) {
    if (path && path[0]) {
        snprintf(s_save, sizeof s_save, "%s", path);
    }
}

void host_set_app_name(const char *dir, const char *title) {
    if (dir) s_app_dir = dir;
    if (title) s_app_title = title;
}

void host_init(int argc, char **argv) {
    (void)argc;
    (void)argv;
    @autoreleasepool {
        if (!s_save[0]) {
            NSString *base = [NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory,
                                                                 NSUserDomainMask, YES) firstObject];
            snprintf(s_save, sizeof s_save, "%s/%s", base ? [base fileSystemRepresentation] : ".", s_app_dir);
        }
        [[NSFileManager defaultManager] createDirectoryAtPath:[NSString stringWithUTF8String:s_save]
                                  withIntermediateDirectories:YES attributes:nil error:NULL];
    }
}

const char *host_resource_dir(void) {
    if (!s_res[0]) {
        @autoreleasepool {
            NSString *r = [[NSBundle mainBundle] resourcePath];
            snprintf(s_res, sizeof s_res, "%s", r ? [r fileSystemRepresentation] : ".");
        }
    }
    return s_res;
}

const char *host_save_dir(void) { return s_save; }
void host_set_save_in_game_folder(int on) { (void)on; }
int  host_save_in_game_folder(void) { return 0; }

void host_shutdown(void) {
    host_audio_close();
    host_window_close();
}

/* ---- Event queue ---- */
#define DUO_QMAX 128
static host_event s_q[DUO_QMAX];
static int s_qh = 0, s_qt = 0;
static os_unfair_lock s_qlock = OS_UNFAIR_LOCK_INIT;

static void qpush(const host_event *e) {
    os_unfair_lock_lock(&s_qlock);
    int n = (s_qt + 1) % DUO_QMAX;
    if (n != s_qh) {
        s_q[s_qt] = *e;
        s_qt = n;
    }
    os_unfair_lock_unlock(&s_qlock);
}

/* ---- Window / CAMetalLayer state (seqlock for sizes + mutex for layer handoff) ---- */
static __strong CAMetalLayer *s_layer = nil;
static _Atomic uint32_t s_seq = 0;
static _Atomic int   s_pw = 768, s_ph = 672;
static _Atomic float s_ptw = 256.0f, s_pth = 224.0f;
static _Atomic float s_scale = 3.0f;
static void (*_Atomic s_watch)(void) = NULL;

static pthread_mutex_t s_pm = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  s_pc = PTHREAD_COND_INITIALIZER;
static _Atomic int s_active   = 1;
static _Atomic int s_quitting = 0;
static int s_taken = 0;
static int s_parked = 0;
static int s_running = 0;
static pthread_t s_game_sys_thread;

static void watch_tell(void) {
    void (*fn)(void) = atomic_load(&s_watch);
    if (fn) fn();
}

static void sizes_publish(int pw, int ph, float tw, float th, float sc) {
    if (pw < 1) pw = 1;
    if (ph < 1) ph = 1;
    if (tw < 1.0f) tw = 1.0f;
    if (th < 1.0f) th = 1.0f;
    if (sc <= 0.0f) sc = 1.0f;
    uint32_t q = atomic_load_explicit(&s_seq, memory_order_relaxed);
    atomic_store_explicit(&s_seq, q + 1, memory_order_relaxed);
    atomic_thread_fence(memory_order_release);
    atomic_store_explicit(&s_pw, pw, memory_order_relaxed);
    atomic_store_explicit(&s_ph, ph, memory_order_relaxed);
    atomic_store_explicit(&s_ptw, tw, memory_order_relaxed);
    atomic_store_explicit(&s_pth, th, memory_order_relaxed);
    atomic_store_explicit(&s_scale, sc, memory_order_relaxed);
    atomic_store_explicit(&s_seq, q + 2, memory_order_release);
}

static void sizes_read(int *pw, int *ph, float *tw, float *th) {
    for (;;) {
        uint32_t a = atomic_load_explicit(&s_seq, memory_order_acquire);
        if (a & 1u) continue;
        int w = atomic_load_explicit(&s_pw, memory_order_relaxed);
        int h = atomic_load_explicit(&s_ph, memory_order_relaxed);
        float fw = atomic_load_explicit(&s_ptw, memory_order_relaxed);
        float fh = atomic_load_explicit(&s_pth, memory_order_relaxed);
        atomic_thread_fence(memory_order_acquire);
        uint32_t b = atomic_load_explicit(&s_seq, memory_order_relaxed);
        if (a == b) {
            if (pw) *pw = w;
            if (ph) *ph = h;
            if (tw) *tw = fw;
            if (th) *th = fh;
            return;
        }
    }
}

void duo_host_set_layer(void *ca_metal_layer, int pixel_w, int pixel_h, float point_w, float point_h, float scale) {
    CAMetalLayer *layer = (__bridge CAMetalLayer *)ca_metal_layer;
    pthread_mutex_lock(&s_pm);
    /* Wait until any in-flight Metal encode releases the previous layer. */
    while (s_taken) {
        pthread_cond_wait(&s_pc, &s_pm);
    }
    s_layer = layer;
    if (pixel_w >= 1 && pixel_h >= 1) {
        sizes_publish(pixel_w, pixel_h, point_w, point_h, scale);
    }
    pthread_cond_broadcast(&s_pc);
    pthread_mutex_unlock(&s_pm);
    watch_tell();
}

void duo_host_resize(int pixel_w, int pixel_h, float point_w, float point_h, float scale) {
    if (pixel_w < 1 || pixel_h < 1) return;
    sizes_publish(pixel_w, pixel_h, point_w, point_h, scale);
    watch_tell();
}

void duo_host_set_active(int active) {
    if (active) {
        pthread_mutex_lock(&s_pm);
        atomic_store(&s_active, 1);
        pthread_cond_broadcast(&s_pc);
        pthread_mutex_unlock(&s_pm);
        host_event e = { .type = HOST_EV_FOCUS, .down = 1 };
        qpush(&e);
        watch_tell();
    } else {
        host_event e = { .type = HOST_EV_FOCUS, .down = 0 };
        qpush(&e);
        struct timespec until;
        clock_gettime(CLOCK_REALTIME, &until);
        until.tv_nsec += 500000000L;
        if (until.tv_nsec >= 1000000000L) {
            until.tv_sec++;
            until.tv_nsec -= 1000000000L;
        }
        pthread_mutex_lock(&s_pm);
        atomic_store(&s_active, 0);
        while ((s_running && !s_parked) || s_taken) {
            if (pthread_cond_timedwait(&s_pc, &s_pm, &until) != 0) break;
        }
        pthread_mutex_unlock(&s_pm);
        watch_tell();
    }
}

/* ---- nativeshvc host window hooks ---- */
int  host_window_open(int width, int height, const char *title) { (void)width; (void)height; (void)title; return 1; }
void host_window_show(void) {}
void host_window_close(void) {}
int  host_window_visible(void) { return s_layer != nil && atomic_load(&s_active) != 0; }
void *host_window_handle(void) { return (__bridge void *)s_layer; }
int  host_windowed(void) { return 1; }
CAMetalLayer *host_metal_layer(void) { return s_layer; }
void host_metal_layer_fit(int *w, int *h) { sizes_read(w, h, NULL, NULL); }
void host_window_watch(void (*changed)(void)) { atomic_store(&s_watch, changed); }
void host_window_pixels(int *w, int *h) { sizes_read(w, h, NULL, NULL); }
void host_window_points(float *w, float *h) { sizes_read(NULL, NULL, w, h); }
void host_window_sizes(int *pw, int *ph, float *tw, float *th) { sizes_read(pw, ph, tw, th); }
float host_display_scale(void) { return atomic_load_explicit(&s_scale, memory_order_relaxed); }
int  host_full_screen_switch(void) { return 0; }
int  host_window_full_screen(void) { return 1; }
void host_window_set_full_screen(int on) { (void)on; }
void host_safe_area(float *l, float *t, float *r, float *b) {
    if (l) *l = 0; if (t) *t = 0; if (r) *r = 0; if (b) *b = 0;
}
void host_text_input(int on) { (void)on; }
int  host_keyboard_attached(void) { return 0; }
int  host_pad_read(int index, host_pad *p) { (void)index; if (p) memset(p, 0, sizeof *p); return 0; }

void *host_window_take(int *w, int *h) {
    pthread_mutex_lock(&s_pm);
    while (!atomic_load(&s_active) && !atomic_load(&s_quitting)) {
        pthread_cond_wait(&s_pc, &s_pm);
    }
    if (atomic_load(&s_quitting) || s_layer == nil) {
        pthread_mutex_unlock(&s_pm);
        if (w) *w = 0;
        if (h) *h = 0;
        return NULL;
    }
    void *l = (__bridge void *)s_layer;
    s_taken = 1;
    pthread_mutex_unlock(&s_pm);
    sizes_read(w, h, NULL, NULL);
    return l;
}

void host_window_give(void *kept) {
    (void)kept;
    pthread_mutex_lock(&s_pm);
    s_taken = 0;
    pthread_cond_broadcast(&s_pc);
    pthread_mutex_unlock(&s_pm);
}

int host_poll_event(host_event *ev, uint32_t wait_ms) {
    uint64_t until = host_ticks_ns() + (uint64_t)wait_ms * 1000000ull;
    if (!atomic_load(&s_active) && !atomic_load(&s_quitting)) {
        pthread_mutex_lock(&s_pm);
        s_parked = 1;
        pthread_cond_broadcast(&s_pc);
        while (!atomic_load(&s_active) && !atomic_load(&s_quitting)) {
            pthread_cond_wait(&s_pc, &s_pm);
        }
        s_parked = 0;
        pthread_mutex_unlock(&s_pm);
    }
    for (;;) {
        os_unfair_lock_lock(&s_qlock);
        int got = (s_qh != s_qt);
        if (got) {
            *ev = s_q[s_qh];
            s_qh = (s_qh + 1) % DUO_QMAX;
        }
        os_unfair_lock_unlock(&s_qlock);
        if (got || wait_ms == 0 || (wait_ms != 0xFFFFFFFFu && host_ticks_ns() >= until)) {
            return got;
        }
        host_sleep_ms(1);
    }
}

void host_message_box(const char *text, const char *caption) {
    fprintf(stderr, "Chrono Duo [%s]: %s\n", caption ? caption : s_app_title, text ? text : "");
}

/* ---- Audio pull bridge (Chrono Duo's AVAudioSourceNode pulls 48 kHz float stereo) ---- */
static os_unfair_lock s_audio_lock = OS_UNFAIR_LOCK_INIT;
static host_audio_fn  s_audio_fn   = NULL;
static void          *s_audio_user = NULL;
static int            s_audio_held = 0;

int host_audio_open(int rate, host_audio_fn fn, void *user) {
    (void)rate;
    os_unfair_lock_lock(&s_audio_lock);
    s_audio_fn   = fn;
    s_audio_user = user;
    s_audio_held = 0;
    os_unfair_lock_unlock(&s_audio_lock);
    return 1;
}

void host_audio_close(void) {
    os_unfair_lock_lock(&s_audio_lock);
    s_audio_fn   = NULL;
    s_audio_user = NULL;
    os_unfair_lock_unlock(&s_audio_lock);
}

void host_audio_hold(int on) {
    os_unfair_lock_lock(&s_audio_lock);
    s_audio_held = on ? 1 : 0;
    os_unfair_lock_unlock(&s_audio_lock);
}

int duo_host_pull_audio(float *left, float *right, int frame_count) {
    if (!left || !right || frame_count <= 0) return 0;
    os_unfair_lock_lock(&s_audio_lock);
    host_audio_fn fn = s_audio_held ? NULL : s_audio_fn;
    void *user = s_audio_user;
    if (!fn) {
        os_unfair_lock_unlock(&s_audio_lock);
        memset(left, 0, (size_t)frame_count * sizeof(float));
        memset(right, 0, (size_t)frame_count * sizeof(float));
        return frame_count;
    }
    /* Pull in chunks up to 1024 stereo frames on stack (zero heap alloc on audio thread). */
    float tmp[2048];
    int done = 0;
    while (done < frame_count) {
        int chunk = frame_count - done;
        if (chunk > 1024) chunk = 1024;
        fn(tmp, chunk, user);
        for (int i = 0; i < chunk; i++) {
            left[done + i]  = tmp[i * 2];
            right[done + i] = tmp[i * 2 + 1];
        }
        done += chunk;
    }
    os_unfair_lock_unlock(&s_audio_lock);
    return frame_count;
}

/* ---- Lifecycle for native/ct main thread ---- */
static void *duo_sys_thread_entry(void *arg) {
    (void)arg;
    static char prog[] = "ChronoDuo";
    char *argv[] = { prog, NULL };
    nshvc_game_main(1, argv);
    pthread_mutex_lock(&s_pm);
    s_running = 0;
    pthread_cond_broadcast(&s_pc);
    pthread_mutex_unlock(&s_pm);
    return NULL;
}

void duo_host_start_game_thread(void) {
    pthread_mutex_lock(&s_pm);
    if (s_running) {
        pthread_mutex_unlock(&s_pm);
        return;
    }
    atomic_store(&s_quitting, 0);
    atomic_store(&s_active, 1);
    s_running = 1;
    pthread_attr_t a;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 16u << 20);
    pthread_create(&s_game_sys_thread, &a, duo_sys_thread_entry, NULL);
    pthread_attr_destroy(&a);
    pthread_mutex_unlock(&s_pm);
}

void duo_host_stop_game_thread(void) {
    pthread_mutex_lock(&s_pm);
    if (!s_running) {
        pthread_mutex_unlock(&s_pm);
        return;
    }
    atomic_store(&s_quitting, 1);
    atomic_store(&s_active, 1);
    pthread_cond_broadcast(&s_pc);
    pthread_mutex_unlock(&s_pm);

    host_event e = { .type = HOST_EV_CLOSE };
    qpush(&e);
    watch_tell();
    pthread_join(s_game_sys_thread, NULL);
}

int duo_host_is_running(void) {
    pthread_mutex_lock(&s_pm);
    int r = s_running;
    pthread_mutex_unlock(&s_pm);
    return r;
}
