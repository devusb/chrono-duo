/* field_scripts.c: the event scripts of the places and all that is said there (src/data/field_scripts_tables.h;
 * field_scripts.py).
 *
 * A script stays as the cartridge has it, unpacked: a byte that says how many objects it is for, then for each object where its
 * sixteen functions begin, then the commands. Every place in it is counted from behind that first byte, and a jump from its own
 * byte, so nothing has to move. Two kinds of operands led out of the script, and have other bytes of the same number here:
 *
 *   command $B8          the address of a list of texts: the list's number in dialogue_texts, 0, 0
 *   commands $48 to $4E  an address in work RAM: what is meant (EventMemory), and which of them, as a word
 *
 * To find the commands their lengths are needed, and the ways through a script. */
#include <stdio.h>

#include "take.h"
#include "text.h"

enum { SCRIPTS = 513 };
enum { FIRST_WORLD = 0x1F0 };
enum { FUNCTIONS = 16 };
enum { FORWARD = 0x10, BACK = 0x11, FIRST_MEMORY = 0x48, COPY = 0x4E, SET_TEXT = 0xB8 };

/* The bytes of each command; 0 for those whose own bytes say how long they are, and for those that are none. */
static const u8 lengths[256] = {
    /*        0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F */
    /* 00 */  1, 0, 3, 3, 3, 3, 3, 3, 1, 1, 2, 2, 2, 2, 2, 1,
    /* 10 */  2, 2, 5, 6, 5, 5, 5, 1, 3, 2, 3, 1, 3, 1, 2, 2,
    /* 20 */  2, 4, 4, 3, 3, 2, 2, 3, 3, 2, 1, 1, 3, 2, 0, 3,
    /* 30 */  2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 0, 2, 2, 0, 0, 2,
    /* 40 */  2, 2, 2, 2, 2, 0, 0, 2, 5, 5, 5, 6, 5, 5, 0, 3,
    /* 50 */  4, 3, 3, 4, 4, 2, 4, 1, 4, 4, 2, 3, 1, 3, 3, 3,
    /* 60 */  4, 3, 1, 3, 3, 3, 3, 3, 1, 3, 1, 3, 1, 1, 0, 3,
    /* 70 */  0, 2, 2, 2, 0, 2, 2, 2, 0, 0, 4, 5, 2, 2, 1, 2,
    /* 80 */  2, 2, 2, 3, 2, 0, 0, 2, 0, 2, 2, 3, 3, 5, 2, 2,
    /* 90 */  1, 1, 3, 0, 2, 2, 3, 3, 3, 3, 4, 0, 3, 3, 2, 2,
    /* A0 */  3, 3, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1,
    /* B0 */  1, 1, 1, 1, 1, 2, 2, 3, 4, 1, 1, 2, 1, 1, 0, 0,
    /* C0 */  3, 2, 2, 3, 3, 0, 0, 2, 2, 3, 2, 2, 4, 3, 3, 3,
    /* D0 */  2, 2, 3, 2, 2, 3, 2, 3, 3, 7, 1, 0, 5, 5, 5, 5,
    /* E0 */  5, 5, 5, 2, 8, 8, 5, 3, 2, 0, 2, 3, 4, 1, 1, 0,
    /* F0 */  2, 0, 1, 1, 2, 0, 0, 0, 1, 1, 1, 0, 0, 0, 18, 0,
};

/* Where the byte lies in a command that says how far it goes on if what it asks is not so; 0: it asks nothing. */
static const u8 jump_at[256] = {
    [0x12] = 4, [0x13] = 5, [0x14] = 4, [0x15] = 4, [0x16] = 4, [0x18] = 2, [0x1A] = 2, [0x27] = 2, [0x28] = 2, [0xC9] = 2,
    [0xCC] = 3, [0xCF] = 2, [0xD2] = 2,
    [0x2D] = 1, [0x30] = 1, [0x31] = 1, [0x34] = 1, [0x35] = 1, [0x36] = 1, [0x37] = 1, [0x38] = 1, [0x39] = 1, [0x3B] = 1,
    [0x3C] = 1, [0x3F] = 1, [0x40] = 1, [0x41] = 1, [0x42] = 1, [0x43] = 1, [0x44] = 1,
};

/* The lists of texts, for America and for Japan, and how many the scripts use of each. */
static const struct { u32 us, jp; int count; } text_lists[] = {
    { 0xD8D000, 0xDED000, 78 }, { 0xD8DD80, 0xF70290, 254 }, { 0xDEC000, 0xF6AD10, 187 }, { 0xDEE300, 0xDEEE00, 145 },
    { 0xF6A000, 0xF8F000, 106 }, { 0xF6B230, 0xFCBF1C, 144 }, { 0xF70000, 0xF70000, 217 }, { 0xF701B2, 0xF701B2, 110 },
    { 0xF70290, 0xF70608, 128 }, { 0xF74900, 0xF77000, 240 }, { 0xF74AE0, 0xF771E0, 178 }, { 0xF74C44, 0xF77344, 179 },
    { 0xF74DAA, 0xF774AA, 187 }, { 0xF74F20, 0xF77620, 244 }, { 0xF75108, 0xF77808, 175 }, { 0xF84650, 0xF85000, 247 },
    { 0xF84850, 0xF85200, 256 }, { 0xF84A50, 0xF85400, 166 }, { 0xF9B000, 0xF9B000, 197 }, { 0xF9B18A, 0xF9B234, 247 },
    { 0xFCBA00, 0xFCBC00, 203 }, { 0xFCBB96, 0xFCBD96, 196 }, { 0xFF4460, 0xD8F000, 81 }, { 0xFF5860, 0xF9B18A, 85 },
    { 0xFF6B00, 0xF70494, 186 }, { 0xFF8400, 0xDEE700, 39 },
};
enum { OWN_TEXTS = 3 };                         /* an item, money, nothing: what a chest says */

/* EventMemory (src/data/field_scripts_tables.h): the first address and how many bytes, with the number of what they are. */
static const struct { u32 first; int count; } memory_places[] = {
    { 0x002142, 1 }, { 0x7E0105, 5 }, { 0x7E0110, 2 }, { 0x7E011E, 1 }, { 0x7E01FA, 1 }, { 0x7E0200, 8 }, { 0x7E027E, 51 },
    { 0x7E0350, 1 }, { 0x7E0380, 4 }, { 0x7E04FB, 1 }, { 0x7E0520, 60 }, { 0x7E0BD7, 2 }, { 0x7E0BE0, 1 }, { 0x7E1100, 128 },
    { 0x7E1600, 128 }, { 0x7E1680, 128 }, { 0x7E1D1A, 4 }, { 0x7E1D2A, 2 }, { 0x7E1D37, 4 }, { 0x7E1DF9, 1 }, { 0x7E1E10, 1 },
    { 0x7E2000, 1024 }, { 0x7E2600, 560 }, { 0x7E2830, 7 }, { 0x7E2837, 32 }, { 0x7E2980, 9 }, { 0x7E29AC, 1 }, { 0x7E29AE, 1 },
    { 0x7E2A21, 1 }, { 0x7E2C23, 48 }, { 0x7E2C53, 3 }, { 0x7F0000, 512 }, { 0x7F0400, 384 }, { 0x7F1521, 1 },
};

/* The operand for an address: what, and which of them. */
static void put_memory(u8 *operand, u32 address)
{
    int what;

    if ((address & 0xFFFF) < 0x2000 && address >> 16 < 0x40) {
        address = 0x7E0000 | (address & 0xFFFF);
    }
    for (what = 0; what < COUNT(memory_places); what++) {
        u32 first = memory_places[what].first;

        if (first <= address && address < first + (u32)memory_places[what].count) {
            operand[0] = (u8)what;
            operand[1] = (u8)(address - first);
            operand[2] = (u8)((address - first) >> 8);
            return;
        }
    }
    fail("a script reaches for %06X", (unsigned)address);
}

static void put_text_list(u8 *operand, const Rom *rom, u32 address)
{
    int number;

    for (number = 0; number < COUNT(text_lists); number++) {
        if (VER(rom, text_lists[number].us, text_lists[number].jp) == address) {
            operand[0] = (u8)number;
            operand[1] = operand[2] = 0;
            return;
        }
    }
    fail("a script speaks out of a list at %06X", (unsigned)address);
}

/* A script behind its first byte. */
typedef struct Script { u8 *p; int n; } Script;

static int byte_of(const Script *s, int at)
{
    if (at < 0 || at >= s->n) {
        fail("a script goes on behind its end");
    }
    return s->p[at];
}

static int word_of(const Script *s, int at) { return byte_of(s, at) | byte_of(s, at + 1) << 8; }

static int length_of(const Script *s, int at)
{
    int command = byte_of(s, at), kind;

    switch (command) {
    case COPY:
        return 4 + word_of(s, at + 4);
    case 0x2E:
        kind = byte_of(s, at + 1) >> 4;
        return kind == 4 || kind == 5 ? 6 : kind == 8 ? 3 + word_of(s, at + 3) : 2;
    case 0x88:
        kind = byte_of(s, at + 1) >> 4;
        return kind == 8 ? 2 + word_of(s, at + 2) : kind == 2 || kind == 3 ? 4 : kind == 4 || kind == 5 ? 5 : 2;
    case 0xF1:
        return byte_of(s, at + 1) ? 3 : 2;
    case 0xFF:
        return byte_of(s, at + 1) == 0x90 || byte_of(s, at + 1) == 0x97 ? 5 : 2;
    }
    if (!lengths[command]) {
        fail("a script has a command %02X", (unsigned)command);
    }
    return lengths[command];
}

/* Marks where every command begins that any way through the script comes to. */
static bool *commands_of(const Script *s, int objects)
{
    /* Scripts of places that nobody comes to can be too short for their objects. */
    int head = MIN(objects * FUNCTIONS * 2, s->n & ~1), at;
    bool *found = NEW(bool, s->n);
    Ints ways = { 0 };

    for (at = 0; at < head; at += 2) {
        add_int(&ways, word_of(s, at));
    }
    while (ways.n) {
        at = pop_int(&ways);
        while (at < s->n && !found[at]) {
            int command = s->p[at];

            found[at] = true;
            if (command == FORWARD) {
                at += 1 + byte_of(s, at + 1);
            } else if (command == BACK) {
                at += 1 - byte_of(s, at + 1);
                if (at < 0) {
                    fail("a script goes back behind its beginning");
                }
            } else {
                if (jump_at[command]) {
                    int jump = at + jump_at[command];

                    add_int(&ways, jump + byte_of(s, jump));
                }
                at += length_of(s, at);
            }
        }
    }
    return found;
}

/* The scripts that a place is played by: others name places where none is. */
static bool *scripts_used(const Rom *rom)
{
    bool *used = NEW(bool, 0x10000);
    int i;

    for (i = 0; i < FIRST_WORLD; i++) {
        used[rom_u16(rom, 0xF60008 + 14 * (u32)i)] = true;
    }
    return used;
}

static void place_scripts(const Rom *rom, Pack *pack)
{
    const bool *used = scripts_used(rom);
    Blocks scripts = { 0 };
    int number;

    for (number = 0; number < SCRIPTS; number++) {
        Bytes block;
        Script script;
        const bool *found;
        int at;

        /* Places that nobody comes to name scripts that are not there. */
        if (!used[number] || (231 <= number && number <= 235) || (320 <= number && number <= 322 && !rom->jp)) {
            block_add(&scripts, NULL, 0);
            continue;
        }
        block = rom_unpack(rom, rom_u24(rom, VER(rom, 0xFCF9F0, 0xF6A000) + 3 * (u32)number), NULL);
        if (!block.n) {
            fail("the script %d is empty", number);
        }
        script = (Script){ block.p + 1, (int)block.n - 1 };
        found = commands_of(&script, block.p[0]);
        for (at = 0; at < script.n; at++) {
            u8 *operand = script.p + at + 1;
            int command = script.p[at];

            if (found[at] && (command == SET_TEXT || (FIRST_MEMORY <= command && command <= COPY))) {
                if (at + 4 > script.n) {
                    fail("the script %d ends within a command", number);
                }
                if (command == SET_TEXT) {
                    put_text_list(operand, rom, le24(operand));
                } else {
                    put_memory(operand, le24(operand));
                }
            }
        }
        block_add(&scripts, block.p, block.n);
    }
    pack_blocks(pack, "place_scripts", &scripts);
}

void build_field_scripts(const Rom *rom, Pack *pack)
{
    Blocks texts;
    int number;

    share("own_scripts");
    place_scripts(rom, pack);
    take(rom, pack, "own_scripts", 0xC05D37, 25 + 24 + 6, 1);

    for (number = 0; number < COUNT(text_lists); number++) {
        char name[NAME_BYTES];

        texts = text_list(rom, VER(rom, text_lists[number].us, text_lists[number].jp), text_lists[number].count);
        snprintf(name, sizeof name, "dialogue_texts_%02d", number);
        pack_blocks(pack, name, &texts);
    }
    texts = text_list(rom, VER(rom, 0xDEFF00, 0xF6AC10), OWN_TEXTS);
    pack_blocks(pack, "chest_texts", &texts);
}
