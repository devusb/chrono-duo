/* base.h: what the parts of the converter are written with.
 *
 * The converter is native/ct/tools/convert in C, part for part and byte for byte (tools/compare.sh): where the Python
 * programs lean on something of Python's own, its chance, its rounding, its order, that is here, made the same.
 *
 * Memory comes from an arena: get() and the lists below take from it, nothing is given back one by one, and all of it
 * goes at the end of a part. A long loop can give back what it took: size_t m = mark(); ... release(m). What a Pack
 * holds is its own copy. Whatever cannot be is fail(): it never returns, and the conversion ends with that message. */
#ifndef CONVERT_BASE_H
#define CONVERT_BASE_H

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef uint8_t u8;
typedef int8_t s8;
typedef uint16_t u16;
typedef int16_t s16;
typedef uint32_t u32;
typedef int32_t s32;
typedef uint64_t u64;
typedef int64_t s64;

/* Avoid global symbol collisions when linked alongside native/ct in one binary. */
#define map_put           ctconv_map_put
#define race_wide_land    ctconv_race_wide_land
#define text_common_words ctconv_text_common_words
#define text_glyphs       ctconv_text_glyphs

#define COUNT(a) ((int)(sizeof(a) / sizeof *(a)))
#if defined(__MINGW32__)
#define PRINTS(a, b) __attribute__((format(gnu_printf, a, b)))
#else
#define PRINTS(a, b) __attribute__((format(printf, a, b)))
#endif

/* ---- memory ---- */
_Noreturn void fail(const char *form, ...) PRINTS(1, 2);
void *get(size_t bytes);                        /* all zero */
void *get_copy(const void *data, size_t bytes);
#define NEW(type, count) ((type *)get(sizeof(type) * (size_t)(count)))
size_t mark(void);
void release(size_t mark);
void breathe(void);                             /* called now and then in work that takes long: the build may have been cancelled */

/* ---- bytes that grow: the records of a section, written one value after the other, little end first ---- */
typedef struct Bytes { u8 *p; size_t n, room; } Bytes;
void put_u8(Bytes *b, int v);                   /* fails outside -128 to 255; the others in the same way, as struct.pack does */
void put_u16(Bytes *b, int v);
void put_u32(Bytes *b, s64 v);
void put_bytes(Bytes *b, const void *data, size_t n);
void put_zeros(Bytes *b, size_t n);
u32 le16(const u8 *p);
u32 le24(const u8 *p);
u32 le32(const u8 *p);

/* ---- numbers that grow ---- */
typedef struct Ints { int *p; int n, room; } Ints;
void add_int(Ints *l, int v);
int pop_int(Ints *l);
bool has_int(const Ints *l, int v);

/* any other list: struct { T *p; int n, room; } l; *ADD(&l) = value; */
void *more_room(void *p, int n, int *room, size_t element);
#define ADD(l) ((l)->p = more_room((l)->p, (l)->n, &(l)->room, sizeof *(l)->p), &(l)->p[(l)->n++])

/* ---- a dict from numbers to numbers: p[0..n) is in the order in which the keys first came ---- */
typedef struct MapEntry { s64 key, value; } MapEntry;
typedef struct Map { MapEntry *p; int n, room; int *table; int slots; } Map;   /* (nothing is ever taken out) */
s64 *map_find(const Map *m, s64 key);           /* NULL if it is not there; good until the next key is added */
s64 *map_put(Map *m, s64 key, s64 value);       /* sets it */
s64 *map_default(Map *m, s64 key, s64 value);   /* what is there, or this from now on: setdefault */
static inline s64 pair(int a, int b) { return (s64)((u64)(u32)a << 32 | (u32)b); }      /* a tuple as a key */
static inline int pair_a(s64 k) { return (int)(k >> 32); }
static inline int pair_b(s64 k) { return (int)(u32)(u64)k; }

/* the same for blocks of bytes: which number the block has, its own or the next */
typedef struct Blocks { struct { const u8 *data; size_t n; } *p; int n, room; int *table; int slots; } Blocks;
int block_number(Blocks *b, const void *data, size_t n);        /* found, or copied and added at the end */
int block_find(const Blocks *b, const void *data, size_t n);    /* -1 if it is not there */
void block_add(Blocks *b, const void *data, size_t n);          /* a plain list of blocks: added whether it is there or not */

/* ---- Python's own ways ---- */
static inline int floor_div(int a, int b) { int q = a / b; return q - (a % b != 0 && (a < 0) != (b < 0)); }     /* a // b */
static inline int mod(int a, int b) { int r = a % b; return r && (r < 0) != (b < 0) ? r + b : r; }              /* a % b */
double fmod_py(double a, double b);             /* a % b */
s64 round_py(double v);                         /* round(v): a half goes to the even neighbour */
double sum_py(const double *v, int n);          /* sum() of floats, which carries what is lost along, as Python has it since 3.12 */
void sort_py(void *base, int n, size_t size, int (*less_or_more)(const void *, const void *, void *), void *ctx);   /* stable */
int by_int(const void *a, const void *b, void *);       /* for sort_py: ints, and keys (s64) */
int by_key(const void *a, const void *b, void *);
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* random.Random(seed), for a whole number */
typedef struct Random { u32 state[624]; int at; } Random;
void random_seed(Random *r, s64 seed);
double random_random(Random *r);
int random_below(Random *r, int n);             /* randrange(n), and the index that choice() of n things takes */
int random_range(Random *r, int from, int to);  /* randrange(from, to) */
int random_int(Random *r, int from, int to);    /* randint(from, to), the last one too */
double random_uniform(Random *r, double a, double b);
void random_shuffle(Random *r, void *base, int n, size_t size);
void random_sample(Random *r, int n, int k, int *index);        /* sample() of n things: which, in what order */
int random_weighted(Random *r, const double *weights, int n);   /* one of choices(things, weights) with weights that are floats */
int random_weighted_int(Random *r, const int *weights, int n);  /* and with whole ones */
int random_any(Random *r, int n);               /* one of choices(things) without weights: not what choice() takes */

/* The functions of math, the same on every system to the last bit: no system's own are to be used, sqrt, floor, ceil and
 * fabs aside, which are exact everywhere. pow_py is a ** b for floats. */
#define PI_PY 3.141592653589793
double sin_py(double x);
double cos_py(double x);
double atan2_py(double y, double x);
double hypot_py(double x, double y);
double log_py(double x);
double pow_py(double x, double y);

/* ---- cartridge.py ---- */
typedef struct Rom { const u8 *data; bool jp; } Rom;            /* 4 MB */
enum { ROM_BYTES = 0x400000 };
#define VER(rom, us, japanese) ((rom)->jp ? (japanese) : (us))
const u8 *rom_bytes(const Rom *rom, u32 place, size_t size);    /* where it lies in the ROM; fails outside it */
int rom_u8(const Rom *rom, u32 place);                          /* one number; for more: le16(rom_bytes(...) + 2 * n) */
int rom_s8(const Rom *rom, u32 place);
int rom_u16(const Rom *rom, u32 place);
int rom_s16(const Rom *rom, u32 place);
u32 rom_u24(const Rom *rom, u32 place);
u32 rom_u32(const Rom *rom, u32 place);
Bytes rom_unpack(const Rom *rom, u32 place, size_t *packed);    /* `packed`, or NULL: how many packed bytes it is of */

/* ---- pack.py ---- */
enum { NAME_BYTES = 40 };
typedef struct Section { char name[NAME_BYTES]; u32 element, count; u8 *data; size_t bytes; } Section;
typedef struct Pack { Section *at; int n, room; } Pack;
void pack_raw(Pack *pack, const char *name, const void *data, size_t bytes, size_t element);
void pack_bytes(Pack *pack, const char *name, const Bytes *b, size_t element);
void pack_u8(Pack *pack, const char *name, const int *v, int n);        /* pack.numbers, of ints: u8 and s8, u16 and s16 */
void pack_u16(Pack *pack, const char *name, const int *v, int n);
void pack_u32(Pack *pack, const char *name, const int *v, int n);
void pack_blocks(Pack *pack, const char *name, const Blocks *blocks);
Section *pack_section(Pack *pack, const char *name);            /* fails if there is none */
void pack_change(Pack *pack, const char *name, const void *data, size_t bytes);
void pack_add(Pack *pack, const char *name, const void *data, size_t bytes);
void pack_put(Pack *pack, const char *name, u32 number, const void *data, size_t bytes);
void pack_widen(Pack *pack, const char *name, const void *data, size_t bytes, size_t element);
Blocks pack_blocks_of(Pack *pack, const char *name);
void pack_change_blocks(Pack *pack, const char *name, const Blocks *blocks);
void pack_free(Pack *pack);
void share(const char *name);                   /* pack.share(name), called in the build_ function; it may be said twice */
void share_japanese(const char *name);          /* pack.share(name, japanese=True) */

/* ---- pictures.py ---- */
void put_tiles(Bytes *out, const u8 *data, size_t bytes, int planes);
void put_cell(Bytes *out, int word);

/* The parts: build_NAME is convert/NAME.py's build(rom, pack). */
#define PART(name) void build_##name(const Rom *rom, Pack *pack);
#define SOUND_PART(name) PART(name)
#include "data/parts.h"
#undef PART
#undef SOUND_PART

#endif
