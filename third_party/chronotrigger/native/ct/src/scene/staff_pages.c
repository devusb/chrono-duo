/* staff_pages.c: the short staff list: one of five pages of names, shown for a second and a half each time the scene is
   called. It is white on black, so that a larger window has only more of the black. */
#include "data/scene_staff_tables.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"

enum { PAGE_FRAMES = 90 };

static u8 next_page;                    /* the one the next call shows */

/*
 * @routine 7E:6B04 SceneStaffPageSetUp
 * @routine 7E:6BE4 SceneStaffNothing
 * @routine 7E:6BF9 SceneStaffLetters
 * @routine 7E:6C4D SceneStaffWriteNames
 * @routine 7E:6C71 SceneStaffWriteDuties
 * WHAT IT DOES: Shows the next page of the short staff list: the names on the layer and the duties above them in small
 * sprites.
 */
void SceneStaffPageSetUp(void)
{
    enum { SPRITE_COLOURS_FIRST = 128, SMALL_LETTERS_TILE = 16 };
    static const u16 shades[] = { 0x0000, 0x77BD, 0x4631, 0x1CE7 };
    unsigned page = next_page, count = 0;

    next_page = (u8)((page + 1) % STAFF_PAGES);
    tiles_write(&scene_over_tiles, 0, roll_letters, ROLL_LETTERS);
    tiles_write(&scene_sprite_tiles, SMALL_LETTERS_TILE, page_letters, PAGE_LETTERS);
    for (unsigned i = 0; i < COUNT(shades); i++) {
        shown_colours[i] = shades[i];
        shown_colours[SPRITE_COLOURS_FIRST + i] = shades[i];
    }
    for (unsigned i = page_names_starts[page]; i < page_names_starts[page + 1]; i++) {
        map_put(&scene_maps[LAYER_1], page_names[i].x, page_names[i].y, (Cell){ .tile = page_names[i].tile });
    }
    for (unsigned i = page_duties_starts[page]; i < page_duties_starts[page + 1]; i++) {
        picture.sprites[count++] = (Sprite){
            .x = page_duties[i].x, .y = page_duties[i].y, .tile = page_duties[i].tile, .shown = true
        };
    }
    picture.mode = 0;
    SceneLayerShows(LAYER_1, &scene_over_tiles);
    picture.sprite_tiles = &scene_sprite_tiles;
    picture.main = SHOW_1 | SHOW_SPRITES;
    picture.wide = true;
    picture.tall = true;
    scene_fade_frames = scene_fade_left = 1;
    SceneAddFrameTask(RUN_FADE_IN);
    SceneAddFrameTask(RUN_STAFF_PAGE_WAIT);
}

/*
 * @routine 7E:6BE5 SceneStaffPageWait
 * WHAT IT DOES: A frame task: after 90 frames it becomes the task that fades the page out and ends the scene.
 */
void SceneStaffPageWait(void)
{
    if (scene_frame == PAGE_FRAMES) {
        SceneReplaceTask(RUN_FADE_OUT_AND_END);
    }
}
