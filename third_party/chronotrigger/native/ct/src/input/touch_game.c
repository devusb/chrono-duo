/* touch_game.c: what the program that has the screen says of itself to the touch controls (touch_game.h). */
#include "btlgfx/btlgfx.h"
#include "field/field.h"
#include "input/touch_game.h"
#include "menu/menu.h"
#include "movie/movie.h"
#include "scene/scene.h"
#include "system/system.h"
#include "world/world.h"

TouchGame touch_game(void)
{
    static const struct { void (*run)(void); TouchGame (*says)(void); } areas[] = {
        { FieldFrameWork, FieldTouchGame }, { WorldFrameWork, WorldTouchGame }, { MenuFrameWork, MenuTouchGame },
        { BattleGfxFrameWork, BattleTouchGame }, { SceneFrameWork, SceneTouchGame }
    };
    const FrameWork *work = system_frame_work_now();

    if (movie_shows()) {
        return MovieTouchGame();
    }
    if (work == NULL) {                 /* one program makes way for another */
        return (TouchGame){ .layout = TOUCH_WATCH, .may_pass = true };
    }
    for (size_t i = 0; i < COUNT(areas); i++) {
        if (work->run == areas[i].run) {
            return areas[i].says();
        }
    }
    return (TouchGame){ .layout = TOUCH_WATCH };
}
