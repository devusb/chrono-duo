/* take.h: small things that the parts have in common: the names of the sections that both versions share, and a section that
 * is a piece of the cartridge as it stands there. (Its numbers are little end first, as those of a section are.) */
#ifndef CONVERT_TAKE_H
#define CONVERT_TAKE_H

#include "base.h"

static inline void share_all(const char *const *names, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        share(names[i]);
    }
}

/* `count` elements of so many bytes each. */
static inline void take(const Rom *rom, Pack *pack, const char *name, u32 place, int count, int element)
{
    size_t bytes = (size_t)count * (size_t)element;

    pack_raw(pack, name, rom_bytes(rom, place, bytes), bytes, (size_t)element);
}

/* And its tiles decoded, in elements of so many of them. */
static inline void take_tiles(const Rom *rom, Pack *pack, const char *name, u32 place, int tiles, int planes, int together)
{
    size_t bytes = (size_t)tiles * (size_t)planes * 8;
    Bytes dots = { 0 };

    put_tiles(&dots, rom_bytes(rom, place, bytes), bytes, planes);
    pack_bytes(pack, name, &dots, (size_t)together * 64);
}

#endif
