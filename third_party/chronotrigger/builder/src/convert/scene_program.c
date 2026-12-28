/* scene_program.c: the scenes' program, a packed piece of the cartridge that holds their scripts, sprite lists and small
 * tables, and the packed pieces of art beside it. For the scenes' parts (scene_core.c and its like); no part itself. */
#include <stdio.h>

#include "scene_program.h"

enum {
    PROGRAM = 0xC31313,
    PIECES = 0xFE0000,                          /* 73 places of packed pieces, 3 bytes each */
    START = 0x3000
};
/* how much nearer to the start the Japanese program has what comes from a place on */
static const struct { int first, less; } moved[] = { { 0x5B11, 0x0C }, { 0x5D32, 0x37 }, { 0x61D9, 0x70 } };

Program program_open(const Rom *rom)
{
    return (Program){ rom, rom_unpack(rom, PROGRAM, NULL) };
}

const u8 *program_at(const Program *p, int place, int bytes)
{
    int back = 0, n;

    for (n = 0; p->rom->jp && n < COUNT(moved); n++) {
        if (place >= moved[n].first) {
            back = moved[n].less;
        }
    }
    place -= back + START;
    if (place < 0 || bytes < 0 || (size_t)place + (size_t)bytes > p->data.n) {
        fail("the scenes' program has no %d bytes at %04X", bytes, (unsigned)(place + START));
    }
    return p->data.p + place;
}

int program_u8(const Program *p, int place) { return *program_at(p, place, 1); }
int program_u16(const Program *p, int place) { return (int)le16(program_at(p, place, 2)); }
int program_s16(const Program *p, int place) { return (s16)le16(program_at(p, place, 2)); }

void program_pack_u8(const Program *p, Pack *pack, const char *name, int place, int count)
{
    pack_raw(pack, name, program_at(p, place, count), (size_t)count, 1);
}

void program_pack_u16(const Program *p, Pack *pack, const char *name, int place, int count)
{
    pack_raw(pack, name, program_at(p, place, 2 * count), 2 * (size_t)count, 2);
}

int program_own(const Program *p, int address)
{
    int n;

    for (n = COUNT(moved) - 1; p->rom->jp && n >= 0; n--) {
        if (address + moved[n].less >= moved[n].first) {
            return address + moved[n].less;
        }
    }
    return address;
}

static u32 piece_place(const Program *p, Piece piece)
{
    return rom_u24(p->rom, PIECES + (u32)VER(p->rom, piece.us, piece.jp));
}

Bytes program_piece(const Program *p, Piece piece)
{
    return rom_unpack(p->rom, piece_place(p, piece), NULL);
}

Bytes program_plain(const Program *p, Piece piece, int size)
{
    Bytes out = { 0 };

    put_bytes(&out, rom_bytes(p->rom, piece_place(p, piece), (size_t)size), (size_t)size);
    return out;
}

/* ---- lists of sprites ---- */

Part program_part(const Program *p, int place, int how)
{
    const u8 *at = program_at(p, place, 4);
    int looks = at[1];
    Part part = { at[2], at[3], at[0] | (looks & 1) << 8, 0, 0, 0, 0, (how & PART_LARGE) != 0 };

    if (how & PART_SIGNED) {
        part.x = (s8)at[2];
        part.y = (s8)at[3];
    }
    if (how & PART_CLIPPED) {
        part.large = (looks & 0x10) != 0;
        looks &= ~0x10;
    }
    part.palette = looks >> 1 & 7;
    part.priority = looks >> 4 & 3;
    part.flip_x = looks >> 6 & 1;
    part.flip_y = looks >> 7;
    return part;
}

Parts program_parts(const Program *p, int place, int how)
{
    int count = program_u8(p, place) - 1, n;
    Parts parts = { 0 };

    for (n = 0; n < count; n++) {
        *ADD(&parts) = program_part(p, place + 1 + 4 * n, how);
    }
    return parts;
}

void scene_put_part(Bytes *b, const Part *part)
{
    put_u16(b, part->x);
    put_u16(b, part->y);
    put_u16(b, part->tile);
    put_u8(b, part->palette);
    put_u8(b, part->priority);
    put_u8(b, part->flip_x);
    put_u8(b, part->flip_y);
    put_u8(b, part->large);
    put_u8(b, 0);
}

void scene_pack_parts(Pack *pack, const char *name, const Part *parts, int n)
{
    Bytes b = { 0 };
    int i;

    for (i = 0; i < n; i++) {
        scene_put_part(&b, &parts[i]);
    }
    pack_bytes(pack, name, &b, 12);
}

void scene_pack_part_lists(Pack *pack, const char *name, const Parts *lists, int n)
{
    Ints starts = { 0 };
    Bytes b = { 0 };
    char of[NAME_BYTES + 8];
    int i, k;

    add_int(&starts, 0);
    for (i = 0; i < n; i++) {
        for (k = 0; k < lists[i].n; k++) {
            scene_put_part(&b, &lists[i].p[k]);
        }
        add_int(&starts, (int)(b.n / 12));
    }
    snprintf(of, sizeof of, "%s_starts", name);
    pack_u16(pack, of, starts.p, starts.n);
    pack_bytes(pack, name, &b, 12);
}

/* ---- art ---- */

Bytes scene_dots(const u8 *data, size_t bytes, int planes)
{
    Bytes low = { 0 };
    size_t tile, n;

    if (planes == 4) {
        put_tiles(&low, data, bytes, 4);
        return low;
    }
    for (tile = 0; tile + 64 <= bytes; tile += 64) {
        Bytes high = { 0 };

        put_tiles(&low, data + tile, 32, 4);
        put_tiles(&high, data + tile + 32, 32, 4);
        for (n = 0; n < 64; n++) {
            low.p[low.n - 64 + n] |= (u8)(high.p[n] << 4);
        }
    }
    return low;
}

Bytes scene_dots_of_four(const u8 *data, size_t bytes)
{
    Bytes wide = { 0 };
    size_t at;

    for (at = 0; at < bytes; at += 16) {
        put_bytes(&wide, data + at, MIN(bytes - at, 16));
        put_zeros(&wide, 16);
    }
    return scene_dots(wide.p, wide.n, 4);
}

Ints scene_words(Bytes data)
{
    Ints out = { 0 };
    size_t at;

    for (at = 0; at + 2 <= data.n; at += 2) {
        add_int(&out, (int)le16(data.p + at));
    }
    return out;
}

Bytes scene_map_cells(Bytes data)
{
    Bytes out = { 0 };
    size_t at;

    for (at = 0; at + 2 <= data.n; at += 2) {
        put_cell(&out, (int)le16(data.p + at));
    }
    return out;
}

void scene_pack_words(Pack *pack, const char *name, Bytes data)
{
    pack_raw(pack, name, data.p, data.n & ~(size_t)1, 2);
}
