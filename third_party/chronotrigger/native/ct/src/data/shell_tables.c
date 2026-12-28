/* shell_tables.c: the art and the names for the program round the game, bound to their sections. */
#include "data/shell_tables.h"

const u8 (*first_names)[NAME_LETTERS];
const LockLetter *lock_letters;
const EraMapPicture *era_map_pictures;
static BlockSet pictures;

const ShellPicture *shell_picture(unsigned number)
{
    return (const ShellPicture *)(const void *)block(&pictures, number).at;
}

void data_bind_shell(void)
{
    DATA_BIND(first_names, "first_names", NAMES);
    DATA_BIND(lock_letters, "lock_letters", LOCK_LETTERS);
    era_map_pictures = data_section("era_map_pictures", sizeof(u16), ERA_MAPS * ERA_MAP_HIGH * ERA_MAP_WIDE, NULL);
    pictures = data_blocks("touch_pictures", SHELL_PICTURES);
}
