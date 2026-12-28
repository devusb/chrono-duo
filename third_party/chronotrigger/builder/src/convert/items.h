/* items.h: what the battle's parts know of the items' and techniques' records (items.c). */
#ifndef CONVERT_ITEMS_H
#define CONVERT_ITEMS_H

#include "base.h"

enum { NONE = 0xFF };
enum { TECHNIQUES = 117, CHARACTERS = 7 };
enum { TECHNIQUE_BYTES = 11, EFFECT_BYTES = 3, ADDED_EFFECT_COUNT = 57 };

/* A field of enum FighterField, by its place in the cartridge's records. */
int items_fighter_field(int place);
/* The records of all techniques and, behind them, of the characters' plain attacks; and the effects that gear adds. */
const u8 *items_technique_records(const Rom *rom);
const u8 *items_added_effects(const Rom *rom);

#endif
