/* world_script_tables.c: the scripts of the world maps and their pictures, bound to their sections. */
#include "data/world_script_tables.h"

const WorldStep *world_steps;
const u16 *world_first_steps;
const u16 *world_engine_scripts;
const u16 (*world_event_scripts)[2];
const WorldTileCopy *world_tile_copies;
const u16 *world_picture_scripts;
const WorldPictureStep *world_picture_steps;
const WorldPicture *world_pictures;
const WorldPart *world_parts;

void data_bind_world_script(void)
{
    DATA_BIND(world_steps, "world_steps", 0);
    DATA_BIND(world_first_steps, "world_first_steps", WORLDS);
    DATA_BIND(world_engine_scripts, "world_engine_scripts", WORLD_ENGINE_SCRIPTS);
    DATA_BIND(world_event_scripts, "world_event_scripts", WORLDS);
    DATA_BIND(world_tile_copies, "world_tile_copies", 0);
    DATA_BIND(world_picture_scripts, "world_picture_scripts", PICTURE_SCRIPTS);
    DATA_BIND(world_picture_steps, "world_picture_steps", 0);
    DATA_BIND(world_pictures, "world_pictures", 0);
    DATA_BIND(world_parts, "world_parts", 0);
}
