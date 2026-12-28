/* scene_whirl_tables.c: the motions of the whirl's figures, bound to their sections. */
#include "data/scene_whirl_tables.h"

const u8 *whirl_motions, *whirl_looks;

void data_bind_scene_whirl(void)
{
    DATA_BIND(whirl_motions, "whirl_motions", WHIRL_CHARACTERS);
    DATA_BIND(whirl_looks, "whirl_looks", WHIRL_QUARTERS);
}
