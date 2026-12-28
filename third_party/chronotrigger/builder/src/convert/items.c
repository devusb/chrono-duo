/* items.c: items, gear, techniques and the characters of a new game (src/data/items_tables.h; items.py). */
#include "items.h"
#include "take.h"

enum { ITEMS = 242 };
enum { FIRST_ARMOUR = 0x5A, FIRST_HELMET = 0x7B, FIRST_ACCESSORY = 0x94, FIRST_USED_ITEM = 0xBC };
enum { ACCESSORIES = FIRST_USED_ITEM - FIRST_ACCESSORY, USED_ITEMS = ITEMS - FIRST_USED_ITEM };
enum { GIVES_STATE = 0x80, RAISES = 0x40, ANSWERS = 0x40 };     /* what an accessory does */
enum { ONE_FRIEND = 0x00 };
enum { FIRST_TRIPLE = 0x66, OWN = 8 };
enum { PAIRS = 15, LEARNING_TRIPLES = 10, TRIPLES = 15, LEARNING = PAIRS + LEARNING_TRIPLES };

int items_fighter_field(int place)
{
    static const u8 places[] = { 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x29, 0x36, 0x37, 0x38, 0x39,
                                 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x12 };
    int i;

    for (i = 0; i < COUNT(places); i++) {
        if (places[i] == place) {
            return i;
        }
    }
    fail("a fighter has no field at %02X", (unsigned)place);
}

const u8 *items_technique_records(const Rom *rom)
{
    return rom_bytes(rom, VER(rom, 0xCC1BEB, 0xCC18A8), TECHNIQUE_BYTES * (TECHNIQUES + CHARACTERS));
}

const u8 *items_added_effects(const Rom *rom)
{
    return rom_bytes(rom, VER(rom, 0xCC2A05, 0xCC27F2), EFFECT_BYTES * ADDED_EFFECT_COUNT);
}

/* ---- items ---- */

static void put_fact(Bytes *b, u32 price, int flags, int wearers, int extras, int strength, int bonus, int bonus_kind)
{
    put_u16(b, (int)price);
    put_u8(b, flags);
    put_u8(b, wearers);
    put_u8(b, extras);
    put_u8(b, strength);
    put_u8(b, bonus);
    put_u8(b, bonus_kind);
}

static void items(const Rom *rom, Pack *pack)
{
    const u8 *general = rom_bytes(rom, 0xCC06A4, 6 * FIRST_ACCESSORY);
    const u8 *accessories = rom_bytes(rom, 0xCC0A1C, 4 * ACCESSORIES);
    const u8 *used = rom_bytes(rom, 0xCC0ABC, 3 * USED_ITEMS);
    const u8 *weapon_effects = rom_bytes(rom, 0xCC0262, 5 * FIRST_ARMOUR);
    const u8 *armour_effects = rom_bytes(rom, 0xCC047E, 3 * (FIRST_ACCESSORY - FIRST_ARMOUR));
    const u8 *accessory_effects = rom_bytes(rom, 0xCC052C, 4 * ACCESSORIES);
    const u8 *use_effects = rom_bytes(rom, 0xCC05CC, 4 * USED_ITEMS);
    const u8 *reaches = rom_bytes(rom, VER(rom, 0xCC1BB5, 0xCC1872), USED_ITEMS);
    const u8 *effects = items_added_effects(rom);
    Bytes facts = { 0 }, weapons = { 0 }, armour = { 0 }, others = { 0 }, uses = { 0 };
    int i;

    for (i = 0; i < FIRST_ACCESSORY; i++) {
        const u8 *g = general + 6 * i;

        put_fact(&facts, le16(g + 1), g[0], g[3], g[4],
                 i < FIRST_ARMOUR ? weapon_effects[5 * i] : armour_effects[3 * (i - FIRST_ARMOUR)], g[5] & 0x0F, g[5] & 0xF0);
    }
    for (i = 0; i < ACCESSORIES; i++) {
        const u8 *a = accessories + 4 * i, *effect = accessory_effects + 4 * i;

        put_fact(&facts, le16(a + 1), a[0], a[3], effect[1] & RAISES ? effect[2] : 0, 0, 0, 0);
    }
    for (i = 0; i < USED_ITEMS; i++) {
        put_fact(&facts, le16(used + 3 * i + 1), used[3 * i], 0, 0, 0, 0, 0);
    }
    pack_bytes(pack, "item_facts", &facts, 8);

    take(rom, pack, "figure_raises", VER(rom, 0xCC29D7, 0xCC2694), 22, 2);
    for (i = 0; i < FIRST_ARMOUR; i++) {
        const u8 *w = weapon_effects + 5 * i;

        put_u8(&weapons, w[0]);                 /* power, chance, effect */
        put_u8(&weapons, w[2]);
        put_u8(&weapons, w[3]);
    }
    pack_bytes(pack, "weapon_records", &weapons, 3);

    for (i = 0; i < FIRST_ACCESSORY - FIRST_ARMOUR; i++) {
        const u8 *a = armour_effects + 3 * i;   /* defence, effect, whether it is one that works while it is worn */

        if (a[2] && a[1] >= ADDED_EFFECT_COUNT) {
            fail("armour has no effect %d", a[1]);
        }
        put_u8(&armour, a[0]);
        put_u8(&armour, a[2] ? items_fighter_field(effects[a[1] * EFFECT_BYTES]) : NONE);
        put_u8(&armour, a[2] ? effects[a[1] * EFFECT_BYTES + 1] : 0);
    }
    pack_bytes(pack, "armour_records", &armour, 3);

    for (i = 0; i < ACCESSORIES; i++) {
        const u8 *a = accessory_effects + 4 * i;        /* uses, starts, which, value */

        put_u8(&others, a[1] & GIVES_STATE ? a[2] : NONE);
        put_u8(&others, a[1] & GIVES_STATE ? a[3] : 0);
        put_u8(&others, a[1] & RAISES ? a[2] : 0);
        put_u8(&others, a[0] & ANSWERS ? a[3] : 0);
    }
    pack_bytes(pack, "accessory_records", &others, 4);

    for (i = 0; i < USED_ITEMS; i++) {
        static const u8 nothing[4];
        const u8 *u = use_effects[4 * i] == NONE ? nothing : use_effects + 4 * i;       /* the last have no record of their own */
        int kind = u[0], gives = kind & 0x40, cures = kind & 0x04;

        put_u8(&uses, kind);
        put_u8(&uses, gives ? 0 : u[1]);
        put_u8(&uses, gives ? 0 : u[2]);
        put_u8(&uses, gives ? 0 : u[3] & 0x3F);
        put_u8(&uses, cures && u[3] & 0x80);
        put_u8(&uses, cures && u[3] & 0x40);
        put_u8(&uses, gives ? u[1] : NONE);
        put_u8(&uses, gives ? u[2] : 0);
        put_u8(&uses, kind == 0 ? ONE_FRIEND : reaches[i]);
    }
    pack_bytes(pack, "item_uses", &uses, 9);
}

/* ---- techniques ---- */

static void technique_records(const Rom *rom, Pack *pack)
{
    enum { TRIOS = 52, COSTS = 0x80 };
    static const u8 own_reach[] = { 7, 0 };
    const u8 *records = items_technique_records(rom);
    const u8 *reaches = rom_bytes(rom, VER(rom, 0xCC1ACB, 0xCC1788), 2 * TECHNIQUES);
    const u8 *who = rom_bytes(rom, VER(rom, 0xCC249F, 0xCC215C), 3 * TRIOS);
    const u8 *costs = rom_bytes(rom, VER(rom, 0xCC253B, 0xCC21F8), COSTS);
    const u8 *waits = rom_bytes(rom, VER(rom, 0xCC2BDC, 0xCC2A4A), TECHNIQUES);
    const u8 *third_waits = rom_bytes(rom, VER(rom, 0xCC2C51, 0xCC2ABF), TECHNIQUES - FIRST_TRIPLE);
    Bytes rows = { 0 };
    int number, i;

    for (number = 0; number < TECHNIQUES + CHARACTERS; number++) {
        const u8 *r = records + TECHNIQUE_BYTES * number;       /* group, how, note, elements, -, three steps, three effects */
        const u8 *reach = number < TECHNIQUES ? reaches + 2 * number : own_reach, *characters = who + 3 * (r[0] & 0x7F);
        int both = number < TECHNIQUES ? waits[number] : 0;

        if ((r[0] & 0x7F) >= TRIOS) {
            fail("technique %d is of nobody", number);
        }
        put_bytes(&rows, characters, 3);
        for (i = 0; i < 3; i++) {
            put_u8(&rows, characters[i] != NONE ? costs[r[5 + i] & 0x7F] : 0);
        }
        put_u8(&rows, both >> 4);
        put_u8(&rows, both & 0x0F);
        put_u8(&rows, FIRST_TRIPLE <= number && number < TECHNIQUES ? third_waits[number - FIRST_TRIPLE] : 0);
        for (i = 0; i < 3; i++) {
            put_u8(&rows, r[5 + i] & 0x80 ? NONE : r[5 + i]);
        }
        put_bytes(&rows, r + 8, 3);
        put_u8(&rows, reach[0]);
        put_u8(&rows, reach[1] & 0x3F);
        put_u8(&rows, r[0] >> 7);
        put_u8(&rows, r[1] & 0x07);
        put_u8(&rows, r[1] >> 6 & 1);
        put_u8(&rows, r[1] >> 5 & 1);
        put_u8(&rows, r[1] >> 7);
        put_u8(&rows, r[2] >> 7);
        put_u8(&rows, r[3]);
    }
    pack_bytes(pack, "technique_records", &rows, 24);
}

/* Who can do techniques together, which ones, and what each of them has to have learnt for it. Five triples need a stone. */
static void technique_groups(const Rom *rom, Pack *pack)
{
    enum { NEEDS = 9 };
    const u8 *members = rom_bytes(rom, VER(rom, 0xCC2963, 0xCC2620) + CHARACTERS, PAIRS + TRIPLES);
    /* bits, first, count, where the needs are */
    const u8 *learning = rom_bytes(rom, VER(rom, 0xCC2778, 0xCC2435), 5 * LEARNING);
    const u8 *stones = rom_bytes(rom, VER(rom, 0xCC2935, 0xCC25F2) + 3 * LEARNING_TRIPLES, 3 * (TRIPLES - LEARNING_TRIPLES));
    int last = learning[5 * (LEARNING - 1) + 1] + 1, group, i, n;
    Bytes rows = { 0 };

    for (group = 0; group < PAIRS + TRIPLES; group++) {
        int characters[CHARACTERS] = { NONE, NONE, NONE }, count = 0, first, techniques, needs[NEEDS] = { 0 };

        for (n = 0; n < CHARACTERS; n++) {
            if (members[group] & 0x80 >> n) {
                characters[count++] = n;
            }
        }
        if (count > 3) {
            fail("a group of %d", count);
        }
        if (group < LEARNING) {
            const u8 *l = learning + 5 * group;

            if (l[0] != members[group]) {
                fail("technique group %d is not of the same members in both lists", group);
            }
            first = l[1];
            techniques = l[2];
            for (i = 0; i < MIN(3 * techniques, NEEDS); i++) {
                needs[i] = rom_u8(rom, 0xCC0000 + le16(l + 3) + (u32)i);
            }
        } else {
            first = last + group - LEARNING;
            techniques = 1;
            for (i = 0; i < 3; i++) {
                for (n = 0; n < 3; n++) {
                    int need = stones[3 * (group - LEARNING) + n] - 1;

                    if (floor_div(need, OWN) == characters[i]) {
                        needs[i] = mod(need, OWN) + 1;
                    }
                }
                if (!needs[i]) {
                    fail("technique group %d needs nothing of one of its members", group);
                }
            }
        }
        for (i = 0; i < 3; i++) {
            put_u8(&rows, characters[i]);
        }
        put_u8(&rows, first);
        put_u8(&rows, techniques);
        for (i = 0; i < NEEDS; i++) {
            put_u8(&rows, needs[i] == NONE ? 0 : needs[i]);
        }
    }
    pack_bytes(pack, "technique_groups", &rows, 14);
}

/* ---- characters ---- */

static void characters(const Rom *rom, Pack *pack)
{
    /* power, stamina, speed, accuracy, evasion, magic, magic defence: magic comes fourth in `Abilities` */
    static const u8 abilities[] = { 0, 1, 2, 5, 3, 4, 6 };
    enum { RECORD = 80 };
    Bytes rows = { 0 };
    int elements[CHARACTERS], number, i;

    for (number = 0; number < CHARACTERS; number++) {
        const u8 *one = rom_bytes(rom, 0xCC0000 + RECORD * (u32)number, RECORD);

        put_u8(&rows, one[0]);
        put_u8(&rows, one[2]);
        put_bytes(&rows, one + 3, 4 * 2 + 7 + 1);
        put_zeros(&rows, 2);
        put_u32(&rows, le24(one + 19));
        put_u32(&rows, le24(one + 22));
        put_bytes(&rows, one + 25, 3);
        put_bytes(&rows, one + 29, 5 + 3 + 2 + 4);
        put_zeros(&rows, 1);
        put_bytes(&rows, one + 43, 2 * 2);
        for (i = 0; i < COUNT(abilities); i++) {
            put_u8(&rows, one[0x2F + abilities[i]]);
        }
        put_bytes(&rows, one + 54, 7 + 2 + 2);
        elements[number] = one[1] & 0xF0;
    }
    pack_bytes(pack, "start_characters", &rows, 68);
    pack_u8(pack, "character_elements", elements, CHARACTERS);
}

void build_items(const Rom *rom, Pack *pack)
{
    static const char *const same[] = {
        "item_facts", "figure_raises", "weapon_records", "armour_records", "accessory_records", "item_uses",
        "technique_records", "technique_groups", "start_characters", "character_elements",
    };

    share_all(same, COUNT(same));
    items(rom, pack);
    technique_records(rom, pack);
    technique_groups(rom, pack);
    characters(rom, pack);
}
