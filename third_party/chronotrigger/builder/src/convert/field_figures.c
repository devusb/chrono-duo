/* field_figures.c: what everybody on a place's map looks like (src/data/field_figures_tables.h): the figures' tiles, the poses
 * put together from them, the animations, the colours, and who has which (field_figures.py).
 *
 * The cartridge has four lists of 256 places in bank E4: tiles, poses, animations' poses and their times. A record of looks
 * names an entry of each. It is the same in both versions. */
#include "take.h"

enum { FIGURES = 248, POSE_SETS = 231, ANIMATIONS = 192, COLOURS = 253 };
enum { SIZES = 4 };
static const int sprites_of[SIZES] = { 4, 8, 12, 24 };  /* by the two bits of a figure's size */
enum { CHARACTER_TILES = 7 };                           /* these are not packed */
enum { TILE = 0x7FF, FLIPPED = 0x4000 };
enum { POSES_FROM = 0x3000, POSES_END = 0xA800 };       /* the animations' poses in bank E4, and behind them their times */
enum { TIMES_END = 0xCD00 };
enum { PLACES = 256, SPRITE_BYTES = 10 };
enum { TILE_LIST = 0xE42000, POSE_LIST = 0xE42300, ANIMATION_LIST = 0xE42600, TIME_LIST = 0xE42800 };

static u32 listed_place(const Rom *rom, u32 list, int number) { return rom_u24(rom, list + 3 * (u32)number); }

/* Bytes up to the next thing there, tiles or poses, or the bank's end. */
static u32 room_at(const Rom *rom, u32 place)
{
    u32 end = (place & 0xFF0000) + 0x10000;
    int i;

    for (i = 0; i < FIGURES + POSE_SETS; i++) {
        u32 start = i < FIGURES ? listed_place(rom, TILE_LIST, i) : listed_place(rom, POSE_LIST, i - FIGURES);

        if (start > place && start < end) {
            end = start;
        }
    }
    return end - place;
}

static void figure_tiles(const Rom *rom, Pack *pack)
{
    Blocks blocks = { 0 };
    int figure;

    for (figure = 0; figure < FIGURES; figure++) {
        u32 place = listed_place(rom, TILE_LIST, figure);
        Bytes data = { 0 }, dots = { 0 };

        if (figure < CHARACTER_TILES) {
            size_t bytes = MIN(room_at(rom, place), (TILE + 1) * 32) & ~31u;

            put_bytes(&data, rom_bytes(rom, place, bytes), bytes);
        } else {
            data = rom_unpack(rom, place, NULL);
            put_zeros(&data, (32 - data.n % 32) % 32);
        }
        put_tiles(&dots, data.p, data.n, 4);
        block_add(&blocks, dots.p, dots.n);
    }
    pack_blocks(pack, "figure_tiles", &blocks);
}

/* ---- poses ---- */

/* The words of a pose that are the four tiles of one of its sprites: upper left, upper right, lower left, lower right. A pose
 * lists its tiles in rows of 16, but in rows of 8 where there are only four sprites side by side. */
static void sprite_words(int size, int sprite, int *words)
{
    int upper, below = size == 0 || size == 2 ? 8 : 16;

    if (size == 0) {
        upper = sprite * 2;
    } else if (size == 2) {
        upper = sprite / 4 * 16 + sprite % 4 * 2;
    } else {
        upper = sprite / 8 * 32 + sprite % 8 * 2;
    }
    words[0] = upper;
    words[1] = upper + 1;
    words[2] = upper + below;
    words[3] = upper + below + 1;
}

/* A PoseSprite (src/data/field_figures_tables.h) for each sprite of each pose. */
static Bytes pose_set(const Rom *rom, u32 place, int size, int count)
{
    int sprites = sprites_of[size], pose, sprite, i;
    const u8 *data = rom_bytes(rom, place, (size_t)(count * sprites * SPRITE_BYTES));
    Bytes out = { 0 };

    for (pose = 0; pose < count; pose++, data += sprites * SPRITE_BYTES) {
        const u8 *apart = data + sprites * 8;

        for (sprite = 0; sprite < sprites; sprite++) {
            int words[4];

            sprite_words(size, sprite, words);
            put_bytes(&out, apart + sprite * 2, 2);
            for (i = 0; i < 4; i++) {
                put_u16(&out, (int)le16(data + 2 * words[i]) & (TILE | FLIPPED));
            }
        }
    }
    return out;
}

/* A record of looks: tiles, poses, colours, animation, size; of an enemy five bytes more. */
enum { CHARACTERS = 7, PERSONS = 256, ENEMIES = 256, LOOKS = CHARACTERS + PERSONS + ENEMIES };

static const u8 *look_of(const Rom *rom, int number)
{
    if (number < CHARACTERS + PERSONS) {
        return rom_bytes(rom, 0xE4F000 + 5 * (u32)number, 5);
    }
    return rom_bytes(rom, 0xE4F600 + 10 * (u32)(number - CHARACTERS - PERSONS), 10);
}

/* How many poses an animation needs a set to have. */
static int poses_named(const Rom *rom, int animation)
{
    int from = rom_u16(rom, ANIMATION_LIST + 2 * (u32)animation), end = rom_u16(rom, ANIMATION_LIST + 2 * (u32)animation + 2);
    int most = 0;

    for (; from < end; from++) {
        int pose = rom_u8(rom, 0xE40000 + (u32)from);

        if (pose != 0xFF) {
            most = MAX(most, pose);
        }
    }
    return most + 1;
}

/* A set is there once for every size it is used in: first all sets in the smallest of theirs, then the others.
 * number_of: the block of each set and size. */
static void figure_poses(const Rom *rom, Pack *pack, int number_of[PLACES][SIZES])
{
    int counts[PLACES][SIZES] = { { 0 } }, first[PLACES], poses, size, i;
    Blocks blocks = { 0 };

    for (i = 0; i < LOOKS; i++) {
        const u8 *look = look_of(rom, i);
        int *count = &counts[look[1]][look[4] & 3];
        int whole = (int)room_at(rom, listed_place(rom, POSE_LIST, look[1])) / (sprites_of[look[4] & 3] * SPRITE_BYTES);

        if (look[3] >= ANIMATIONS) {
            fail("a figure has the animation %d", look[3]);
        }
        *count = MAX(*count, MAX(poses_named(rom, look[3]), MIN(256, whole)));
    }
    for (poses = 0; poses < PLACES; poses++) {
        for (size = 0; size < SIZES && !counts[poses][size]; size++) {
        }
        first[poses] = size;
        if (poses < POSE_SETS) {
            Bytes set = { 0 };

            if (size < SIZES) {
                number_of[poses][size] = blocks.n;
                set = pose_set(rom, listed_place(rom, POSE_LIST, poses), size, counts[poses][size]);
            }
            block_add(&blocks, set.p, set.n);
        } else if (size < SIZES) {
            fail("a figure has the poses %d", poses);
        }
    }
    for (poses = 0; poses < POSE_SETS; poses++) {
        for (size = first[poses] + 1; size < SIZES; size++) {
            if (counts[poses][size]) {
                Bytes set = pose_set(rom, listed_place(rom, POSE_LIST, poses), size, counts[poses][size]);

                number_of[poses][size] = blocks.n;
                block_add(&blocks, set.p, set.n);
            }
        }
    }
    pack_blocks(pack, "figure_poses", &blocks);
}

/* ---- */

static void figure_animations(const Rom *rom, Pack *pack)
{
    Bytes rows = { 0 };
    u32 i;

    for (i = 0; i < ANIMATIONS; i++) {
        int from = rom_u16(rom, ANIMATION_LIST + 2 * i), end = rom_u16(rom, ANIMATION_LIST + 2 * i + 2);

        put_u16(&rows, from - POSES_FROM);
        put_u16(&rows, (end - from) >> 2);
        put_u16(&rows, rom_u16(rom, TIME_LIST + 2 * i) - POSES_END);
    }
    pack_bytes(pack, "figure_animations", &rows, 6);
    take(rom, pack, "figure_animation_poses", 0xE40000 + POSES_FROM, POSES_END - POSES_FROM, 1);
    take(rom, pack, "figure_animation_times", 0xE40000 + POSES_END, TIMES_END - POSES_END, 1);
}

static void looks(const Rom *rom, Pack *pack, const char *name, int from, int count, int number_of[PLACES][SIZES])
{
    Bytes rows = { 0 };
    int i;

    for (i = from; i < from + count; i++) {
        const u8 *look = look_of(rom, i);

        put_u8(&rows, look[0]);
        put_u8(&rows, look[2]);
        put_u16(&rows, number_of[look[1]][look[4] & 3]);
        put_u8(&rows, look[3]);
        put_u8(&rows, look[4] & 3);
        put_u8(&rows, look[4] & 0xFC);
        put_zeros(&rows, 1);
    }
    pack_bytes(pack, name, &rows, 8);
}

void build_field_figures(const Rom *rom, Pack *pack)
{
    static const char *const same[] = {
        "figure_tiles", "figure_tiles.starts", "figure_poses", "figure_poses.starts", "figure_animations",
        "figure_animation_poses", "figure_animation_times", "figure_colours", "character_looks", "person_looks", "enemy_looks",
        "enemy_bodies",
    };
    int number_of[PLACES][SIZES] = { { 0 } }, i;
    Bytes bodies = { 0 };

    share_all(same, COUNT(same));
    figure_tiles(rom, pack);
    figure_poses(rom, pack, number_of);
    figure_animations(rom, pack);
    take(rom, pack, "figure_colours", 0xE40000, COLOURS, 24);
    looks(rom, pack, "character_looks", 0, CHARACTERS, number_of);
    looks(rom, pack, "person_looks", CHARACTERS, PERSONS, number_of);
    looks(rom, pack, "enemy_looks", CHARACTERS + PERSONS, ENEMIES, number_of);
    /* The rest of an enemy's record is for the battle's display. */
    for (i = 0; i < ENEMIES; i++) {
        const u8 *look = look_of(rom, CHARACTERS + PERSONS + i);

        put_bytes(&bodies, look + 5, 4);
        put_u8(&bodies, look[9] & 7);
        put_u8(&bodies, look[9] >> 4);
    }
    pack_bytes(pack, "enemy_bodies", &bodies, 6);
}
