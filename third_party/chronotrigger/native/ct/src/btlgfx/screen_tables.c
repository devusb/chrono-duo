/* screen_tables.c: the waves that the background of the last battle has by itself. */
#include <string.h>

#include "btlgfx/btlgfx_screen.h"
#include "data/btlgfx_scene_tables.h"

/*
 * @routine CE:E18E BattleGfxSceneWaves
 * WHAT IT DOES: Gives layer 2 of the last battle's living background its waves for this frame, or none.
 * HOW: They are up to two dots across and down on each of 32 lines, and go on by a line every fourth frame. While the
 *   background stands still they rest where they are.
 */
void BattleGfxSceneWaves(void)
{
    enum { STEPS_A_LINE = 4 };
    unsigned start = living_scene.wave_step / STEPS_A_LINE;

    if (living_scene.waves_off) {
        memset(living_scene.waves, 0, sizeof living_scene.waves);
        return;
    }
    living_scene.wave_step++;
    for (unsigned line = 0; line < WAVE_LINES; line++) {
        const s8 *wave = scene_waves[(start + line) % WAVE_LINES];

        living_scene.waves[line] = (LineScroll){ .x = wave[0], .y = wave[1] };
    }
}
