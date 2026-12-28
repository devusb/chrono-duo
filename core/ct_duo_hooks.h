/* ct_duo_hooks.h: shared interface between Chrono Duo's iOS bridge, nativeshvc, and native/ct. */
#ifndef CT_DUO_HOOKS_H
#define CT_DUO_HOOKS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Live settings & state atomics (defined in host_duo.m) ---- */
int  duo_get_force_43(void);
void duo_set_force_43(int on);

int  duo_get_hide_battle_hud(void);
void duo_set_hide_battle_hud(int on);

int  duo_get_crt_mode(void);
int  duo_get_crt_flags(void);
void duo_set_crt(int mode, int flags);

int  duo_get_dimmed(void);
void duo_set_dimmed(int dimmed);

void duo_get_orbit(int *ox, int *oy);
void duo_set_orbit(int ox, int oy);

void duo_set_view_margins(int margin_cols, int margin_rows);
void duo_get_view_margins(int *margin_cols, int *margin_rows);

uint16_t duo_get_pad_mask(void);
void     duo_set_pad_mask(uint16_t mask);

int  duo_get_ff_speed(void);
void duo_set_ff_speed(int speed);

int  duo_get_paused(void);
void duo_set_paused(int paused);
int  duo_take_pause_edge(int *out_paused);

uint64_t duo_get_frame_generation(void);
void     duo_bump_frame_generation(void);

/* Game-thread position accessors (avoid private area header collisions in Obj-C++). */
int  duo_get_field_leader_pos(int *world_x, int *world_y, int *screen_dx, int *screen_dy);
void duo_get_world_cam_pos(int *cam_x, int *cam_y);

/* Called on native/ct's game thread at the end of every update() (implemented in CTEngineBridge.mm). */
void duo_on_game_init(void);
void duo_on_game_frame(void);

/* Host control API (implemented in host_duo.m, called by CTEngineBridge.mm / ScreenMetalView). */
void duo_host_set_save_dir(const char *path);
void duo_host_set_active(int active);
void duo_host_set_layer(void *ca_metal_layer, int pixel_w, int pixel_h, float point_w, float point_h, float scale);
void duo_host_resize(int pixel_w, int pixel_h, float point_w, float point_h, float scale);
int  duo_host_pull_audio(float *left, float *right, int frame_count);
void duo_host_start_game_thread(void);
void duo_host_stop_game_thread(void);
int  duo_host_is_running(void);

#ifdef __cplusplus
}
#endif

#endif
