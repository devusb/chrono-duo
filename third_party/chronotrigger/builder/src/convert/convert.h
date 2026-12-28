/* convert.h: the converter, as the Builder's core sees it: the player's two cartridges to game.dat.
 *
 * It is native/ct/tools/convert.py in C and gives the same bytes. The same cartridges give the same data on every
 * system. It is not made for two threads at once. */
#ifndef CONVERT_H
#define CONVERT_H

#include <stddef.h>
#include <stdint.h>

#define CONVERT_ROM_BYTES 0x400000

/* `progress`, or NULL: told how much is done, 0 to 1. It returns 0 for the conversion to stop. */
typedef int (*convert_progress)(void *ctx, double fraction);

/* game.dat of both cartridges, CONVERT_ROM_BYTES each without a copier's header: free() it. NULL, with the reason in
 * `why`, if it could not be made. */
uint8_t *convert_cartridges(const uint8_t *american, const uint8_t *japanese, size_t *bytes, convert_progress progress, void *ctx,
                            char *why, size_t why_bytes);

#endif
