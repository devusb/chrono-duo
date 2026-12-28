/* battle_attacks.c: what attacks do (src/data/battle_attacks_tables.h; battle_attacks.py). */
#include "items.h"

enum { HEAL, CURE, GIVE_STATE, STRIKE, DRAIN = 5, STEAL, HEAL_FOR_LIFE, STRIKE_AGAIN };
enum { AILMENTS = 1 };                          /* the row of states a blow can give one of */
enum { ONE_ENEMY = 0x07 };
enum { STEP_BYTES = 12, STEP_FIELDS = 24 };     /* in the cartridge, and in struct AttackStep */
enum { STEPS = 69 };                            /* what the party's techniques and plain attacks name, up to the last */
enum { ATTACK_FIELDS = STEP_FIELDS + 5 };

/* enum EffectKind by the kinds of the cartridge; those above 14 hex are what armour does, which is with the armour */
enum { CRITICAL = 1, SCALE = 2, KIND = 3, STATE_FOR_KIND = 7, STATE = 8, SCALE_ELEMENT = 11 };
static const u8 effect_kinds[] = {
    [0x00] = 1, [0x02] = 2, [0x03] = 3, [0x04] = 4, [0x05] = 5, [0x06] = 6, [0x07] = 7, [0x08] = 8, [0x09] = 9, [0x0A] = 10,
    [0x0B] = 11, [0x0C] = 12, [0x0E] = 13, [0x0F] = 14, [0x10] = 15, [0x11] = 16, [0x12] = 18, [0x13] = 19,
};

/* One step's twelve bytes as the fields of struct AttackStep. */
static void put_step(Bytes *b, const u8 *of)
{
    int kind = of[0], first = of[1], second = of[2], accuracy = of[3], evasion = of[4], strength_kind = of[5], defence = of[6];
    int flags = of[7], more = of[8], power = of[9], spared = of[10], looks = of[11];
    int heals = 0, strength = 0, lifts = 0, both = 0, row = NONE, bits = 0, chance = 0, divisor = 0, times = 0;
    bool strikes = kind == STRIKE || kind == STRIKE_AGAIN;

    if (kind == HEAL || kind == HEAL_FOR_LIFE) {
        heals = second;
        strength = first & 0x1F;
    } else if (kind == CURE) {
        heals = second;
        strength = first & 0x1F;
        lifts = first >> 7;
        both = first >> 6 & 1;
    } else if (kind == DRAIN) {
        heals = first;
        strength = second;
    } else if (kind == GIVE_STATE) {
        row = first;
        bits = second;
        chance = strength_kind;
        divisor = defence;
    } else if (kind == STEAL) {
        chance = first;
    } else if (kind == STRIKE_AGAIN) {
        times = first;
    } else if (flags & 0x04 && second) {
        row = AILMENTS;
        bits = second;
        chance = first;
    }
    put_u8(b, kind);
    put_u8(b, heals);
    put_u8(b, strength);
    put_u8(b, lifts);
    put_u8(b, both);
    put_u8(b, row);
    put_u8(b, bits);
    put_u8(b, chance);
    put_u8(b, divisor);
    put_u8(b, times);
    put_u8(b, strikes ? strength_kind : 0);
    put_u8(b, strikes ? power : 0);
    put_u8(b, strikes && accuracy ? items_fighter_field(accuracy) : NONE);
    put_u8(b, strikes && evasion ? items_fighter_field(evasion) : NONE);
    put_u8(b, strikes && defence ? items_fighter_field(defence) : NONE);
    put_u8(b, more & 0x03);
    put_u8(b, flags >> 5 & 1 || (strikes && !accuracy));        /* it always strikes */
    put_u8(b, flags >> 4 & 1);
    put_u8(b, spared);
    put_u8(b, flags >> 7);
    put_u8(b, flags >> 6 & 1);
    put_u8(b, more >> 7);
    put_u8(b, looks >> 7);
    put_u8(b, looks >> 6 & 1);
}

static void put_effect(Bytes *b, int kind, int first, int second)
{
    int number = kind < COUNT(effect_kinds) ? effect_kinds[kind] : 0;
    int chance = 0, times = 0, over = 0, kinds = 0, field = NONE, bits = 0;

    if (kind == 0 && first == 0 && second == 0) {
        number = 0;
    }
    if (number == CRITICAL) {
        times = second;
    } else if (number == SCALE || number == SCALE_ELEMENT) {
        times = first;
        over = second;
    } else if (number == KIND) {
        kinds = first;
        times = second;
        over = 2;
    } else if (number == STATE_FOR_KIND) {
        chance = 80;
        kinds = first;
        bits = second;
    } else if (kind == 0x08 || kind == 0x09 || kind == 0x0C || kind == 0x0E || kind == 0x12) {
        chance = first;
        bits = number == STATE ? second : 0;
    } else if (kind == 0x0F) {
        field = items_fighter_field(first);
        bits = second;
    } else if (kind == 0x10) {
        over = second;
    } else if (kind == 0x11 || kind == 0x13) {  /* the attacker or the target; doubled or the most */
        number += second;
    }
    put_u8(b, number);
    put_u8(b, chance);
    put_u8(b, times);
    put_u8(b, over);
    put_u8(b, kinds);
    put_u8(b, field);
    put_u8(b, bits);
}

/* Their records, how far each reaches (0: all one enemy) and their steps. */
static void enemy_attacks(const Rom *rom, Pack *pack, const char *name, u32 records, u32 reaches, u32 steps, int count)
{
    Bytes rows = { 0 };
    int number;

    for (number = 0; number < count; number++) {
        /* The first byte would say that it never misses, that a miss ends it, and how many pages are added to the first. */
        const u8 *record = rom_bytes(rom, records + 11 * (u32)number, 11);
        const u8 *reach = reaches ? rom_bytes(rom, reaches + 2 * (u32)number, 2) : NULL;

        if (record[4] != number || record[0]) {
            fail("an enemy's attack %d is of another form", number);
        }
        put_step(&rows, rom_bytes(rom, steps + STEP_BYTES * (u32)number, STEP_BYTES));
        put_u8(&rows, record[7]);
        put_u8(&rows, record[2]);
        put_u8(&rows, reach != NULL ? reach[0] : ONE_ENEMY);
        put_u8(&rows, reach != NULL ? reach[1] : 0);
        put_u8(&rows, record[1] >> 4 & 1);
    }
    pack_bytes(pack, name, &rows, ATTACK_FIELDS);
}

static void attack_steps(const Rom *rom, Pack *pack)
{
    const u8 *records = items_technique_records(rom);
    const u8 *steps = rom_bytes(rom, VER(rom, 0xCC213F, 0xCC1DFC), STEP_BYTES * STEPS);
    Bytes rows = { 0 };
    int i, n;

    for (i = 0; i < TECHNIQUES + CHARACTERS; i++) {
        for (n = 5; n < 8; n++) {
            int step = records[TECHNIQUE_BYTES * i + n];

            if (!(step & 0x80) && step >= STEPS) {
                fail("technique %d has a step %d", i, step);
            }
        }
    }
    for (i = 0; i < STEPS; i++) {
        put_step(&rows, steps + STEP_BYTES * i);
    }
    pack_bytes(pack, "attack_steps", &rows, STEP_FIELDS);
}

static void strike_areas(const Rom *rom, Pack *pack)
{
    static const u8 shapes[] = { 0, 1, 1, 2, 0, 2, 3 };         /* line, circle, triangle, row */
    static const u8 middles[] = { 0, 1, 1, 0, 2, 3, 3 };        /* first, target, second, the one who acts */
    u32 places = VER(rom, 0xCC2AB0, 0xCC291E);
    Bytes rows = { 0 };
    int i;

    put_zeros(&rows, 4);
    for (i = 1; i < 12; i++) {
        const u8 *area = rom_bytes(rom, 0xCC0000 + (u32)rom_u16(rom, places + 2 * (u32)i), 5);  /* count, shape, middle, size */

        if (area[0] != 1 || area[1] >= COUNT(shapes) || area[2] >= COUNT(middles)) {
            fail("the area %d of a strike is of another form", i);
        }
        put_u8(&rows, shapes[area[1]]);
        put_u8(&rows, middles[area[2]]);
        put_u8(&rows, area[3] & 0x7F);
        put_u8(&rows, area[3] >> 7);
    }
    pack_bytes(pack, "strike_areas", &rows, 4);
}

void build_battle_attacks(const Rom *rom, Pack *pack)
{
    const u8 *effects = items_added_effects(rom);
    Bytes added = { 0 };
    int i;

    share("attack_steps");
    share("enemy_techniques");
    share("enemy_blows");
    share("added_effects");
    share("strike_areas");
    attack_steps(rom, pack);
    enemy_attacks(rom, pack, "enemy_techniques", VER(rom, 0xCC6FCA, 0xCC6F01), VER(rom, 0xCC86C9, 0xCC8600),
                  VER(rom, 0xCC7AC9, 0xCC7A00), 255);
    enemy_attacks(rom, pack, "enemy_blows", VER(rom, 0xCC88CA, 0xCC8801), 0, VER(rom, 0xCC89C6, 0xCC8908), 22);
    for (i = 0; i < ADDED_EFFECT_COUNT; i++) {
        put_effect(&added, effects[3 * i], effects[3 * i + 1], effects[3 * i + 2]);
    }
    pack_bytes(pack, "added_effects", &added, 7);
    strike_areas(rom, pack);
}
