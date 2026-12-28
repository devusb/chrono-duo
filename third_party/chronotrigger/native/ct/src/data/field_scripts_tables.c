/* field_scripts_tables.c: the scripts and the dialogue, bound to their sections. */
#include "data/field_scripts_tables.h"

BlockSet place_scripts;
const u8 *own_scripts;
BlockSet dialogue_texts[DIALOGUE_LISTS];
BlockSet chest_texts;

void data_bind_field_scripts(void)
{
    char name[] = "dialogue_texts_00";

    place_scripts = data_blocks("place_scripts", PLACE_SCRIPTS);
    DATA_BIND(own_scripts, "own_scripts", OWN_SCRIPT_BYTES);
    for (unsigned list = 0; list < DIALOGUE_LISTS; list++) {
        name[sizeof(name) - 3] = (char)('0' + list / 10);
        name[sizeof(name) - 2] = (char)('0' + list % 10);
        dialogue_texts[list] = data_blocks(name, 0);
    }
    chest_texts = data_blocks("chest_texts", 3);
}
