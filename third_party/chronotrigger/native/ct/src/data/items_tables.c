/* items_tables.c: items, gear, techniques and the characters of a new game, bound to their sections. */
#include "data/items_tables.h"

const ItemFacts *item_facts;
const FigureRaise *figure_raises;
const WeaponRecord *weapon_records;
const ArmourRecord *armour_records;
const AccessoryRecord *accessory_records;
const ItemUse *item_uses;
const TechniqueRecord *technique_records;
const TechniqueGroup *technique_groups;
const Character *start_characters;
const u8 *character_elements;

void data_bind_items(void)
{
    DATA_BIND(item_facts, "item_facts", ITEMS);
    DATA_BIND(figure_raises, "figure_raises", FIGURE_RAISES);
    DATA_BIND(weapon_records, "weapon_records", WEAPONS);
    DATA_BIND(armour_records, "armour_records", ARMOURS);
    DATA_BIND(accessory_records, "accessory_records", ACCESSORIES);
    DATA_BIND(item_uses, "item_uses", USED_ITEMS);
    DATA_BIND(technique_records, "technique_records", TECHNIQUE_RECORDS);
    DATA_BIND(technique_groups, "technique_groups", TECHNIQUE_GROUPS);
    DATA_BIND(start_characters, "start_characters", CHARACTERS);
    DATA_BIND(character_elements, "character_elements", CHARACTERS);
}
