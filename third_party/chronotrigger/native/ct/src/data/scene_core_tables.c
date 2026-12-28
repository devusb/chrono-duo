/* scene_core_tables.c: what the scenes share, bound to its sections. */
#include "data/scene_core_tables.h"

const SceneCommand *scene_scripts;
const u16 *scene_script_starts;
const u8 *scene_sines;
const u8 *scene_letter_widths, *scene_letter_tiles;
const ScenePart *scene_digits;

void data_bind_scene_core(void)
{
    scene_scripts = data_section("scene_scripts", sizeof(SceneCommand), 0, NULL);
    DATA_BIND(scene_script_starts, "scene_script_starts", SCENE_SCRIPTS);
    DATA_BIND(scene_sines, "scene_sines", TURN);
    DATA_BIND(scene_letter_widths, "scene_letter_widths", LETTERS_OF_SPRITES);
    DATA_BIND(scene_letter_tiles, "scene_letter_tiles", LETTERS_OF_SPRITES);
    DATA_BIND(scene_digits, "scene_digits", SCENE_DIGITS);
}
