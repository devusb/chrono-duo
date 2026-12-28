/* cloud_field.h: a wide sheet of clouds out of the small square that the cartridge has (cloud_field.c). */
#ifndef CONVERT_CLOUD_FIELD_H
#define CONVERT_CLOUD_FIELD_H

#include "base.h"

enum { CLOUD_SIDE = 64 };                       /* of the square */

/* `art`: `high` rows of CLOUD_SIDE dots, which go round sideways; from the row `flat_from` on they come again every
 * CLOUD_SIDE rows. `colour_of`: by a dot, 256 of them: its 15-bit colour. The sheet, as many rows, `wide` dots long, which
 * goes round. */
u8 *cloud_field(const u8 *art, int high, int wide, int flat_from, const int *colour_of);

#endif
