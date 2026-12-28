/* base.c: memory, lists, the cartridge and the sections (base.h). */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

#include "base.h"
#include "convert_int.h"

/* ---- memory: pieces one behind the other, a new one when the last is full ---- */
enum { PIECE = 1 << 22, PIECES = 4096 };
static struct { u8 *p; size_t size, from; } pieces[PIECES];     /* from: what the pieces before it hold */
static int piece_count;                         /* of those that are there; the last ones may be empty */
static int piece;                               /* the one in use */
static size_t used;                             /* of it */

jmp_buf convert_failed;
char convert_why[512];

void fail(const char *form, ...)
{
    va_list args;

    va_start(args, form);
    vsnprintf(convert_why, sizeof convert_why, form, args);
    va_end(args);
    longjmp(convert_failed, 1);
}

size_t mark(void)
{
    return piece_count ? pieces[piece].from + used : 0;
}

void release(size_t to)
{
    while (piece > 0 && to < pieces[piece].from) {
        piece--;
    }
    used = piece_count ? to - pieces[piece].from : 0;
}

static void drop_pieces_after(int last)
{
    while (piece_count > last + 1) {
        free(pieces[--piece_count].p);
    }
}

void *get(size_t bytes)
{
    void *p;

    bytes = (bytes + 15) & ~(size_t)15;
    if (!piece_count || used + bytes > pieces[piece].size) {
        size_t from = piece_count ? pieces[piece].from + pieces[piece].size : 0;
        int next = piece_count ? piece + 1 : 0;

        if (next >= piece_count || pieces[next].size < bytes) {
            size_t size = bytes > PIECE ? bytes : PIECE;

            drop_pieces_after(next - 1);
            if (next == PIECES || (pieces[next].p = malloc(size)) == NULL) {
                fail("there is not enough memory");
            }
            pieces[next].size = size;
            piece_count = next + 1;
        }
        pieces[next].from = from;
        piece = next;
        used = 0;
    }
    p = pieces[piece].p + used;
    used += bytes;
    return memset(p, 0, bytes);
}

void convert_free_memory(void)
{
    drop_pieces_after(-1);
    piece = 0;
    used = 0;
}

void *get_copy(const void *data, size_t bytes)
{
    void *p = get(bytes);

    return bytes ? memcpy(p, data, bytes) : p;
}

void *more_room(void *p, int n, int *room, size_t element)
{
    void *wider;

    if (n < *room) {
        return p;
    }
    *room = *room ? *room * 2 : 16;
    wider = get((size_t)*room * element);
    if (n) {
        memcpy(wider, p, (size_t)n * element);
    }
    return wider;
}

/* ---- bytes ---- */
static u8 *room_for(Bytes *b, size_t n)
{
    if (b->n + n > b->room) {
        size_t room = b->room ? b->room : 64;
        u8 *p;

        while (room < b->n + n) {
            room *= 2;
        }
        p = get(room);
        if (b->n) {
            memcpy(p, b->p, b->n);
        }
        b->p = p;
        b->room = room;
    }
    b->n += n;
    return b->p + b->n - n;
}

static void put_number(Bytes *b, s64 v, int bytes)
{
    u8 *p = room_for(b, (size_t)bytes);
    int i;

    if (v < -((s64)1 << (bytes * 8 - 1)) || v >= (s64)1 << bytes * 8) {
        fail("%lld is no number of %d bytes", (long long)v, bytes);
    }
    for (i = 0; i < bytes; i++) {
        p[i] = (u8)((u64)v >> 8 * i);
    }
}

void put_u8(Bytes *b, int v) { put_number(b, v, 1); }
void put_u16(Bytes *b, int v) { put_number(b, v, 2); }
void put_u32(Bytes *b, s64 v) { put_number(b, v, 4); }

void put_bytes(Bytes *b, const void *data, size_t n)
{
    if (n) {
        memmove(room_for(b, n), data, n);
    }
}

void put_zeros(Bytes *b, size_t n)
{
    if (n) {
        memset(room_for(b, n), 0, n);
    }
}

u32 le16(const u8 *p) { return p[0] | (u32)p[1] << 8; }
u32 le24(const u8 *p) { return le16(p) | (u32)p[2] << 16; }
u32 le32(const u8 *p) { return le16(p) | le16(p + 2) << 16; }

/* ---- lists and dicts ---- */
void add_int(Ints *l, int v) { *ADD(l) = v; }

int pop_int(Ints *l)
{
    if (!l->n) {
        fail("nothing is left in a list");
    }
    return l->p[--l->n];
}

bool has_int(const Ints *l, int v)
{
    int i;

    for (i = 0; i < l->n; i++) {
        if (l->p[i] == v) {
            return true;
        }
    }
    return false;
}

static u32 mixed(u64 key)
{
    key = (key ^ key >> 31) * 0x9E3779B97F4A7C15u;
    return (u32)(key >> 32);
}

/* The slot of a table (0: empty, else a number and one) where a thing is, or could go. */
static int map_slot(const Map *m, s64 key)
{
    int slot = (int)(mixed((u64)key) & (u32)(m->slots - 1));

    while (m->table[slot] && m->p[m->table[slot] - 1].key != key) {
        slot = (slot + 1) & (m->slots - 1);
    }
    return slot;
}

s64 *map_find(const Map *m, s64 key)
{
    int found = m->n ? m->table[map_slot(m, key)] : 0;

    return found ? &m->p[found - 1].value : NULL;
}

s64 *map_default(Map *m, s64 key, s64 value)
{
    s64 *there = map_find(m, key);

    if (there != NULL) {
        return there;
    }
    if (m->n * 2 >= m->slots) {
        int i;

        m->slots = m->slots ? m->slots * 2 : 32;
        m->table = NEW(int, m->slots);
        for (i = 0; i < m->n; i++) {
            m->table[map_slot(m, m->p[i].key)] = i + 1;
        }
    }
    {
        int slot = map_slot(m, key);

        *ADD(m) = (MapEntry){ key, value };
        m->table[slot] = m->n;
    }
    return &m->p[m->n - 1].value;
}

s64 *map_put(Map *m, s64 key, s64 value)
{
    s64 *there = map_default(m, key, value);

    *there = value;
    return there;
}

static u32 sum_of(const u8 *p, size_t n)
{
    u64 h = 0xCBF29CE484222325u;

    while (n--) {
        h = (h ^ *p++) * 0x100000001B3u;
    }
    return mixed(h);
}

static int block_slot(const Blocks *b, const void *data, size_t n)
{
    int slot = (int)(sum_of(data, n) & (u32)(b->slots - 1));

    while (b->table[slot]) {
        int i = b->table[slot] - 1;

        if (b->p[i].n == n && (n == 0 || memcmp(b->p[i].data, data, n) == 0)) {
            break;
        }
        slot = (slot + 1) & (b->slots - 1);
    }
    return slot;
}

/* The table is made when the first is looked for: a plain list of blocks needs none. */
static void block_table(Blocks *b, int slots)
{
    int i;

    b->slots = slots;
    b->table = NEW(int, slots);
    for (i = 0; i < b->n; i++) {
        int slot = block_slot(b, b->p[i].data, b->p[i].n);

        if (!b->table[slot]) {
            b->table[slot] = i + 1;
        }
    }
}

int block_find(const Blocks *b, const void *data, size_t n)
{
    int i;

    if (b->slots) {
        return b->table[block_slot(b, data, n)] - 1;
    }
    for (i = 0; i < b->n; i++) {
        if (b->p[i].n == n && (n == 0 || memcmp(b->p[i].data, data, n) == 0)) {
            return i;
        }
    }
    return -1;
}

void block_add(Blocks *b, const void *data, size_t n)
{
    const u8 *p = get_copy(data, n);

    ADD(b);
    b->p[b->n - 1].data = p;
    b->p[b->n - 1].n = n;
    if (b->slots) {
        if (b->n * 2 > b->slots) {
            block_table(b, b->slots * 2);
        } else {
            int slot = block_slot(b, p, n);

            if (!b->table[slot]) {
                b->table[slot] = b->n;
            }
        }
    }
}

int block_number(Blocks *b, const void *data, size_t n)
{
    int found;

    if (!b->slots) {
        int slots = 64;

        while (slots < b->n * 2) {
            slots *= 2;
        }
        block_table(b, slots);
    }
    found = block_find(b, data, n);
    if (found < 0) {
        found = b->n;
        block_add(b, data, n);
    }
    return found;
}

/* ---- the cartridge ---- */
static u32 rom_offset(u32 place)
{
    if (place < 0xC00000 || place > 0xFFFFFF) {
        fail("not a place in the cartridge: %06X", (unsigned)place);
    }
    return place - 0xC00000;
}

const u8 *rom_bytes(const Rom *rom, u32 place, size_t size)
{
    u32 at = rom_offset(place);

    if (size > ROM_BYTES - at) {
        fail("%lu bytes from %06X go over the end of the cartridge", (unsigned long)size, (unsigned)place);
    }
    return rom->data + at;
}

int rom_u8(const Rom *rom, u32 place) { return *rom_bytes(rom, place, 1); }
int rom_s8(const Rom *rom, u32 place) { return (s8)*rom_bytes(rom, place, 1); }
int rom_u16(const Rom *rom, u32 place) { return (int)le16(rom_bytes(rom, place, 2)); }
int rom_s16(const Rom *rom, u32 place) { return (s16)le16(rom_bytes(rom, place, 2)); }
u32 rom_u24(const Rom *rom, u32 place) { return le24(rom_bytes(rom, place, 3)); }
u32 rom_u32(const Rom *rom, u32 place) { return le32(rom_bytes(rom, place, 4)); }

/* It begins with a word: how far on, from the block's start and 2 behind it, its first part ends. A part is groups of a
 * byte of flags and eight items, lowest bit first: 0 a byte as it is, 1 a copy, two bytes: how far back, and over that the
 * length less 3. The byte where a part ends says how that word is split (its top two bits clear: 12 bits back and 4 of
 * length, else 11 and 5) and how many items the one group behind it has, 0 at the very end; the word after it says where
 * that group ends. */
Bytes rom_unpack(const Rom *rom, u32 place, size_t *packed)
{
    const u8 *d = rom->data;
    u32 o = rom_offset(place), end = o + 2 + (u32)rom_u16(rom, place), i = o + 2, left = 8;
    bool wide = rom_u8(rom, 0xC00000 + end) & 0xC0;
    u32 back = wide ? 0x7FF : 0xFFF, shift = wide ? 3 : 4;
    Bytes out = { 0 };

    for (;;) {
        u32 items;

        while (i != end) {
            u32 flags, bit;

            if (i > ROM_BYTES - 32) {
                fail("the packed block at %06X has no end", (unsigned)place);
            }
            flags = d[i++];
            items = left;
            left = 8;
            for (bit = 0; bit < items; bit++) {
                if (flags >> bit & 1) {
                    u32 word = le16(d + i), length = (word >> 8 >> shift) + 3, k;
                    size_t from = out.n - (word & back);

                    i += 2;
                    if ((word & back) == 0 || (word & back) > out.n) {
                        fail("the packed block at %06X copies what is not there", (unsigned)place);
                    }
                    for (k = 0; k < length; k++) {
                        u8 byte = out.p[from + k];

                        *room_for(&out, 1) = byte;
                    }
                } else {
                    *room_for(&out, 1) = d[i++];
                }
            }
        }
        items = d[end] & 0x3F;
        if (items == 0) {
            if (packed != NULL) {
                *packed = end + 1 - o;
            }
            return out;
        }
        left = items;
        i = end + 3;
        end = o + le16(d + end + 1);
        if (end > ROM_BYTES - 32) {
            fail("the packed block at %06X has no end", (unsigned)place);
        }
    }
}

/* ---- the sections ---- */
static Section *find(const Pack *pack, const char *name)
{
    int i;

    for (i = 0; i < pack->n; i++) {
        if (strcmp(pack->at[i].name, name) == 0) {
            return &pack->at[i];
        }
    }
    return NULL;
}

Section *pack_section(Pack *pack, const char *name)
{
    Section *s = find(pack, name);

    if (s == NULL) {
        fail("no section of the name %s", name);
    }
    return s;
}

/* The section's own copy; `data` may be what it holds already. */
static void hold(Section *s, const void *data, size_t bytes)
{
    u8 *p = malloc(bytes ? bytes : 1);

    if (p == NULL) {
        fail("there is not enough memory");
    }
    if (bytes) {
        memcpy(p, data, bytes);
    }
    free(s->data);
    s->data = p;
    s->bytes = bytes;
    s->count = (u32)(bytes / s->element);
}

static void whole(const char *name, size_t bytes, size_t element)
{
    if (element == 0 || bytes % element) {
        fail("%s: %lu bytes are not whole elements of %lu", name, (unsigned long)bytes, (unsigned long)element);
    }
}

void pack_raw(Pack *pack, const char *name, const void *data, size_t bytes, size_t element)
{
    Section *s;

    if (find(pack, name) != NULL || strlen(name) >= NAME_BYTES) {
        fail("section name used twice or too long: %s", name);
    }
    whole(name, bytes, element);
    if (pack->n == pack->room) {                /* (not of the arena: a pack outlives it) */
        int room = pack->room ? pack->room * 2 : 128;
        Section *wider = realloc(pack->at, (size_t)room * sizeof *wider);

        if (wider == NULL) {
            fail("there is not enough memory");
        }
        pack->at = wider;
        pack->room = room;
    }
    s = &pack->at[pack->n];
    memset(s, 0, sizeof *s);
    strcpy(s->name, name);
    s->element = (u32)element;
    pack->n++;
    hold(s, data, bytes);
}

void pack_bytes(Pack *pack, const char *name, const Bytes *b, size_t element)
{
    pack_raw(pack, name, b->p, b->n, element);
}

static void pack_numbers(Pack *pack, const char *name, const int *v, int n, int bytes)
{
    Bytes b = { 0 };
    int i;

    for (i = 0; i < n; i++) {
        put_number(&b, v[i], bytes);
    }
    pack_raw(pack, name, b.p, b.n, (size_t)bytes);
}

void pack_u8(Pack *pack, const char *name, const int *v, int n) { pack_numbers(pack, name, v, n, 1); }
void pack_u16(Pack *pack, const char *name, const int *v, int n) { pack_numbers(pack, name, v, n, 2); }
void pack_u32(Pack *pack, const char *name, const int *v, int n) { pack_numbers(pack, name, v, n, 4); }

static void joined(const Blocks *blocks, Bytes *starts, Bytes *all)
{
    int i;

    put_u32(starts, 0);
    for (i = 0; i < blocks->n; i++) {
        put_bytes(all, blocks->p[i].data, blocks->p[i].n);
        put_u32(starts, (s64)all->n);
    }
}

static const char *starts_of(const char *name, char *out)
{
    if (strlen(name) + 7 >= NAME_BYTES) {
        fail("section name too long: %s", name);
    }
    return strcat(strcpy(out, name), ".starts");
}

void pack_blocks(Pack *pack, const char *name, const Blocks *blocks)
{
    Bytes starts = { 0 }, all = { 0 };
    char of[NAME_BYTES];

    joined(blocks, &starts, &all);
    pack_raw(pack, starts_of(name, of), starts.p, starts.n, 4);
    pack_raw(pack, name, all.p, all.n, 1);
}

void pack_change(Pack *pack, const char *name, const void *data, size_t bytes)
{
    Section *s = pack_section(pack, name);

    whole(name, bytes, s->element);
    hold(s, data, bytes);
}

void pack_add(Pack *pack, const char *name, const void *data, size_t bytes)
{
    Section *s = pack_section(pack, name);
    Bytes all = { 0 };

    put_bytes(&all, s->data, s->bytes);
    put_bytes(&all, data, bytes);
    pack_change(pack, name, all.p, all.n);
}

void pack_put(Pack *pack, const char *name, u32 number, const void *data, size_t bytes)
{
    Section *s = pack_section(pack, name);
    size_t at = (size_t)number * s->element;

    if (at + bytes > s->bytes) {
        fail("%s has no element %u", name, (unsigned)number);
    }
    if (bytes) {
        memcpy(s->data + at, data, bytes);
    }
}

void pack_widen(Pack *pack, const char *name, const void *data, size_t bytes, size_t element)
{
    Section *s = pack_section(pack, name);
    u8 *old = s->data;
    int at = (int)(s - pack->at);

    memmove(s, s + 1, (size_t)(pack->n - at - 1) * sizeof *s);
    pack->n--;
    pack_raw(pack, name, data, bytes, element);
    free(old);
}

Blocks pack_blocks_of(Pack *pack, const char *name)
{
    char of[NAME_BYTES];
    const Section *starts = pack_section(pack, starts_of(name, of)), *all = pack_section(pack, name);
    Blocks out = { 0 };
    u32 i;

    for (i = 0; i + 1 < starts->count; i++) {
        u32 from = le32(starts->data + 4 * i);

        block_add(&out, all->data + from, le32(starts->data + 4 * i + 4) - from);
    }
    return out;
}

void pack_change_blocks(Pack *pack, const char *name, const Blocks *blocks)
{
    Bytes starts = { 0 }, all = { 0 };
    char of[NAME_BYTES];

    joined(blocks, &starts, &all);
    pack_change(pack, starts_of(name, of), starts.p, starts.n);
    pack_change(pack, name, all.p, all.n);
}

void pack_free(Pack *pack)
{
    int i;

    for (i = 0; i < pack->n; i++) {
        free(pack->at[i].data);
    }
    free(pack->at);
    memset(pack, 0, sizeof *pack);
}

/* ---- pictures.py ---- */
/* Tiles of 1, 2, 3 or 4 bit planes as a byte a dot: planes in pairs, row by row, an odd last plane on its own. */
void put_tiles(Bytes *out, const u8 *data, size_t bytes, int planes)
{
    size_t tile;

    if (planes < 1 || planes > 4 || bytes % (size_t)(planes * 8)) {
        fail("%lu bytes are not whole tiles of %d planes", (unsigned long)bytes, planes);
    }
    for (tile = 0; tile < bytes; tile += (size_t)planes * 8) {
        int row, plane, dot;

        for (row = 0; row < 8; row++) {
            u8 *to = room_for(out, 8);

            memset(to, 0, 8);
            for (plane = 0; plane < planes; plane++) {
                int first = plane & ~1;
                u8 line = data[tile + (size_t)(first * 8 + (first + 1 == planes ? row : row * 2 + (plane & 1)))];

                for (dot = 0; dot < 8; dot++) {
                    to[dot] |= (u8)((line >> (7 - dot) & 1) << plane);
                }
            }
        }
    }
}

/* A map cell from the cartridge's 16-bit one: tile, palette, priority, flipped across, flipped down. */
void put_cell(Bytes *out, int word)
{
    put_u16(out, word & 0x3FF);
    put_u8(out, word >> 10 & 7);
    put_u8(out, word >> 13 & 1);
    put_u8(out, word >> 14 & 1);
    put_u8(out, word >> 15 & 1);
}
