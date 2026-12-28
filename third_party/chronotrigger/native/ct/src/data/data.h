/*
 * data.h: the game's own data. assets/game.dat is made from the player's two
 * cartridges by tools/convert.py: every table as an array of numbers or of
 * the struct the game reads it as, every packed picture, map and layout
 * unpacked. It is read once, at the start.
 *
 * What depends on the language (texts, names, letters, pictures with writing in
 * them, the places on a screen) is in it twice, and data_language says which of
 * the two the pointers below lead to. A list of names has rows as wide as the
 * language with the longer ones needs; the letters used are VER(13, 9) or so.
 * Everything the game goes by is there once.
 *
 * Each part of the game has its tables in data/<part>_tables.{h,c}: a typed,
 * constant pointer for each table, bound to its section by name. Game code reads
 * `enemy_records[n].hit_points`; it never sees a section, an offset in the
 * file, or a place in the cartridge.
 *
 * Data that points into other data (a script's jump, a list of texts) holds an
 * index or an offset into the section it points into, worked out by the
 * converter.
 */
#ifndef CT_DATA_H
#define CT_DATA_H

#include "system/types.h"

/* A run of bytes of its own length: a script, a text, a picture. */
typedef struct Bytes { const u8 *at; u32 size; } Bytes;

/* A section of blocks of different lengths, one after the other. */
typedef struct BlockSet { const u32 *starts; const u8 *bytes; u32 count; } BlockSet;
static inline Bytes block(const BlockSet *set, u32 n)
{
    return (Bytes){ set->bytes + set->starts[n], set->starts[n + 1] - set->starts[n] };
}

void data_load(bool in_japanese);       /* at the start; ends the run with a message when game.dat is missing or an older one */
void data_language(bool in_japanese);   /* from now on; what was read before stays good (system/language.h) */

/* ---- for the quick save (system/state.h) ---- */

u32 data_size(void);
const u8 *data_at(u32 place);   /* by bytes from the data's start */
bool data_holds(const u8 *at, u32 *place);      /* whether a pointer leads into the data, or to its end, and where to */
u32 data_print(void);           /* a number of all its bytes: another for other data */

/* For data/<part>_tables.c alone. The section must hold exactly `count` elements of `size` bytes (count 0: any number, given
   back in *found when it is not NULL); anything else ends the run with the section's name. */
const void *data_section(const char *name, size_t size, u32 count, u32 *found);
BlockSet data_blocks(const char *name, u32 count);
/* One that is there for each language, of the one asked for, whichever the present one is. */
const void *data_section_of(bool japanese, const char *name, size_t size, u32 count);
const void *data_section_optional(bool japanese, const char *name, size_t size, u32 count);
#define DATA_BIND(pointer, name, count) ((pointer) = data_section((name), sizeof *(pointer), (count), NULL))

/* Each part's binding, for one language and then the other. */
#define PART(name) void data_bind_##name(void);
#define SOUND_PART(name) void data_bind_##name(void);
#include "data/parts.h"
#undef PART
#undef SOUND_PART

#endif
