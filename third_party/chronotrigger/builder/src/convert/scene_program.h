/* scene_program.h: the scenes' program, a packed piece of the cartridge that holds their scripts, sprite lists and small
 * tables, and the packed pieces of art beside it (scene_program.c).
 *
 * Places in the program are written as the US version has them; the functions find the same thing in the Japanese one. */
#ifndef CONVERT_SCENE_PROGRAM_H
#define CONVERT_SCENE_PROGRAM_H

#include "base.h"

typedef struct Program { const Rom *rom; Bytes data; } Program;

/* where a packed piece stands in the table of their places, three for each */
typedef struct Piece { int us, jp; } Piece;

/* a sprite of a list: struct ScenePart */
typedef struct Part { int x, y, tile, palette, priority, flip_x, flip_y, large; } Part;
typedef struct Parts { Part *p; int n, room; } Parts;
/* how a part is read: with places on both sides of a middle; with the bit for its size taken from the priority's; large */
enum { PART_SIGNED = 1, PART_CLIPPED = 2, PART_LARGE = 4 };

Program program_open(const Rom *rom);
const u8 *program_at(const Program *p, int place, int bytes);
int program_u8(const Program *p, int place);
int program_u16(const Program *p, int place);
int program_s16(const Program *p, int place);
void program_pack_u8(const Program *p, Pack *pack, const char *name, int place, int count);     /* so many, as a section */
void program_pack_u16(const Program *p, Pack *pack, const char *name, int place, int count);
int program_own(const Program *p, int address);         /* an address found in this version's program, as the US version's */
Bytes program_piece(const Program *p, Piece piece);     /* a packed piece unpacked */
Bytes program_plain(const Program *p, Piece piece, int size);   /* one that is not packed */
Part program_part(const Program *p, int place, int how);
Parts program_parts(const Program *p, int place, int how);      /* a list: a count, one more than its parts, then these */

void scene_put_part(Bytes *b, const Part *part);
void scene_pack_parts(Pack *pack, const char *name, const Part *parts, int n);
void scene_pack_part_lists(Pack *pack, const char *name, const Parts *lists, int n);    /* one behind the other, and NAME_starts:
                                                                                         * where each begins, and the last ends */
Bytes scene_dots(const u8 *data, size_t bytes, int planes);     /* tiles of 4 or 8 planes as a byte a dot */
Bytes scene_dots_of_four(const u8 *data, size_t bytes);         /* tiles of 4 colours, widened with empty planes */
Ints scene_words(Bytes data);
Bytes scene_map_cells(Bytes data);
void scene_pack_words(Pack *pack, const char *name, Bytes data);

#endif
