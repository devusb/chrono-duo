/* battle_enemies.c: the kinds of enemies and their scripts (src/data/battle_enemies_tables.h; battle_enemies.py). */
#include "items.h"

enum { KINDS = 256 };
enum { END_OF_LIST = 0xFE, END = 0xFF };
enum { SET, ADD_TO, TAKE_FROM };
enum { WITH_ALL, WITH_HALF, WITH_LEFT };

/* enum TargetChoice by the numbers of the cartridge, and one more, so that 0 is none */
enum { FIRST_PLACE = 16 };
#define PLACE_TARGET(n) [0x27 + (n)] = FIRST_PLACE + (n) + 1
static const u8 targets[] = {
    [0x00] = 1, [0x01] = 2, [0x03] = 3, [0x04] = 4, [0x05] = 5, [0x06] = 6, [0x07] = 7, [0x08] = 8, [0x37] = 9, [0x0E] = 10,
    [0x15] = 11, [0x16] = 12, [0x17] = 13, [0x18] = 14, [0x38] = 15, [0x19] = 16,
    PLACE_TARGET(0), PLACE_TARGET(1), PLACE_TARGET(2), PLACE_TARGET(3),
    PLACE_TARGET(4), PLACE_TARGET(5), PLACE_TARGET(6), PLACE_TARGET(7),
};
enum { PARTY = 1, ALL_ENEMIES = 11 };

enum {
    ALWAYS, HALF_LIFE, IN_STATE, IS_KIND, PRESENT, FEW_ENEMIES, COUNTER, HP_AT_MOST, AT_LEAST, AT_MOST, IS, WITHIN_32, WITHIN_48,
    NOT_ON_THE_LEFT, HIT_BY_TECHNIQUE, HIT_BY_NUMBER, HIT_BY_SPECIAL, HIT_BY_ELEMENT, CHANCE, ONLY_KIND, FEW_MEMBERS, STRUCK_DOWN,
};

enum { WALK, ATTACK, TECHNIQUE, ONE_OF_FOUR, REPLACE, DIE, CHANGE, COUNT_UP, COUNT_FROM_ZERO, RAISE };
/* the bytes of each action by its number in the cartridge */
static const u8 action_bytes[] = {
    [0x00] = 4, [0x01] = 4, [0x02] = 6, [0x04] = 1, [0x07] = 4, [0x0A] = 3, [0x0B] = 5, [0x0C] = 4, [0x0D] = 3, [0x0F] = 2,
    [0x10] = 4, [0x11] = 10, [0x12] = 16, [0x14] = 10, [0x15] = 16, [0x16] = 12,
};

static int target(int number)
{
    if (number >= COUNT(targets) || !targets[number]) {
        fail("an enemy's script has a target %02X", (unsigned)number);
    }
    return targets[number] - 1;
}

static void must(bool holds, const char *what, int number)
{
    if (!holds) {
        fail("%s %02X is of another form", what, (unsigned)number);
    }
}

/* One condition of four bytes: kind, who, field, otherwise, special, number. */
static void put_condition(Bytes *b, const u8 *of)
{
    int number = of[0], first = of[1], second = of[2], third = of[3];
    int kind = 0, who = 0, field = NONE, otherwise = 0, special = 0, value = 0;

    switch (number) {
    case 0x00:
        kind = ALWAYS;
        break;
    case 0x01:
        kind = HALF_LIFE;
        who = target(first);
        break;
    case 0x02:
        kind = IN_STATE;
        who = first ? ALL_ENEMIES : PARTY;
        field = items_fighter_field(0x1D + second);
        value = third;
        break;
    case 0x03:
        kind = IS_KIND;
        who = target(first);
        value = second;
        break;
    case 0x04:
        kind = PRESENT;
        value = second;
        otherwise = third;
        break;
    case 0x05:
        kind = FEW_ENEMIES;
        value = first;
        break;
    case 0x07:
        must(second != 1, "condition", number);
        kind = COUNTER;
        value = first;
        break;
    case 0x08:
        kind = HP_AT_MOST;
        who = target(first);
        value = second | third << 8;
        break;
    case 0x09:
    case 0x0B:
        kind = number == 0x09 ? AT_LEAST : AT_MOST;
        who = target(first);
        field = items_fighter_field(second);
        value = third;
        break;
    case 0x0C:
    case 0x1F:
        kind = number == 0x0C ? WITHIN_32 : WITHIN_48;
        who = target(first);
        otherwise = second;
        break;
    case 0x10:
        must(second == 1 && third == 1, "condition", number);
        kind = NOT_ON_THE_LEFT;
        break;
    case 0x11:
    case 0x12:
    case 0x13:
        must(!third, "condition", number);
        kind = HIT_BY_TECHNIQUE + number - 0x11;
        special = first;
        value = number == 0x12 ? second : 0;
        break;
    case 0x15:
        must(!third, "condition", number);
        kind = HIT_BY_ELEMENT;
        value = first;
        break;
    case 0x17:
        kind = CHANCE;
        value = first;
        break;
    case 0x18:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
        kind = IS;
        who = target(second);
        field = items_fighter_field(third);
        value = first;
        break;
    case 0x1A:
        must(!third && second <= 1, "condition", number);
        kind = ONLY_KIND;
        special = second;
        value = first;
        break;
    case 0x1B:
        kind = FEW_MEMBERS;
        value = first;
        break;
    case 0x20:
        kind = STRUCK_DOWN;
        break;
    default:
        fail("condition %02X", (unsigned)number);
    }
    put_u8(b, kind);
    put_u8(b, who);
    put_u8(b, field);
    put_u8(b, otherwise);
    put_u8(b, special);
    put_zeros(b, 1);
    put_u16(b, value);
}

enum { MOST_CHANGES = 5 };
typedef struct Changes { struct { u8 field, how, value; } at[MOST_CHANGES]; int n; } Changes;

/* The figures an action changes, by pairs of a place and a value, without those that change nothing and those named twice. */
static Changes changes(const u8 *pairs, int count, bool added)
{
    Changes found = { 0 };
    int i, k;

    for (i = 0; i < count; i++) {
        int field = items_fighter_field(pairs[2 * i]), value = pairs[2 * i + 1], how = SET;

        if (added) {
            how = value & 0x80 ? TAKE_FROM : ADD_TO;
            value &= 0x7F;
        }
        for (k = 0; k < found.n && (found.at[k].field != field || found.at[k].how != how || found.at[k].value != value); k++) {
        }
        if (k == found.n && !(how == ADD_TO && value == 0)) {
            found.at[found.n].field = (u8)field;
            found.at[found.n].how = (u8)how;
            found.at[found.n++].value = (u8)value;
        }
    }
    return found;
}

/* One action, whose bytes behind its number are `rest`. */
static void put_action(Bytes *b, int number, const u8 *rest, int count)
{
    int last = count ? rest[count - 1] : 0, i;
    int kind = 0, who = 0, value = 0, move = 0, line = 0, called = 0, comes_with = 0, partners[2] = { 0, 0 };
    Changes changed = { 0 };

    switch (number) {
    case 0x00:
        kind = WALK;
        who = target(rest[1]);
        move = rest[2];
        break;
    case 0x01:
        kind = ATTACK;
        value = rest[0];
        who = target(rest[1]);
        move = rest[2];
        break;
    case 0x02:
    case 0x12:
    case 0x15:
        kind = TECHNIQUE;
        value = rest[0];
        who = target(rest[1]);
        line = last;
        partners[0] = target(rest[2]);
        partners[1] = target(rest[3]);
        changed = changes(rest + 4, (count - 5) / 2, number == 0x15);
        break;
    case 0x04:
        kind = ONE_OF_FOUR;
        break;
    case 0x07:
        kind = REPLACE;
        called = rest[0];
        value = rest[1];
        comes_with = rest[2] ? WITH_ALL : WITH_LEFT;
        break;
    case 0x0A:
        kind = DIE;
        value = rest[0];
        line = rest[1];
        break;
    case 0x0B:
        must(!rest[2], "action", number);
        kind = CHANGE;
        changed = changes(rest, 1, false);
        line = rest[3];
        break;
    case 0x0C:
    case 0x14:
    case 0x11:
        kind = CHANGE;
        changed = changes(rest, (count - 1) / 2, number != 0x11);
        line = last;
        break;
    case 0x0D:
        must(rest[0] == 0x04 || rest[0] == 0x40, "action", number);
        kind = rest[0] == 0x04 ? COUNT_UP : COUNT_FROM_ZERO;
        line = rest[1];
        break;
    case 0x0F:
        kind = CHANGE;
        line = rest[0];
        break;
    case 0x10:
        kind = RAISE;
        value = rest[1];
        line = rest[2];
        comes_with = rest[0] ? WITH_HALF : WITH_ALL;
        break;
    case 0x16:
        must(!rest[0], "action", number);
        kind = RAISE;
        value = rest[1];
        changed = changes(rest + 2, (count - 3) / 2, false);
        line = last;
        break;
    }
    put_u8(b, kind);
    put_u8(b, who);
    put_u8(b, value);
    put_u8(b, move);
    put_u8(b, partners[0]);
    put_u8(b, partners[1]);
    put_u8(b, line);
    put_u8(b, called);
    put_u8(b, comes_with);
    put_u8(b, changed.n);
    for (i = 0; i < MOST_CHANGES; i++) {
        put_u8(b, i < changed.n ? changed.at[i].field : NONE);
        put_u8(b, i < changed.n ? changed.at[i].how : 0);
        put_u8(b, i < changed.n ? changed.at[i].value : 0);
    }
}

static void scripts(const Rom *rom, Pack *pack)
{
    enum { PART_BYTES = 6, CONDITION_BYTES = 8, ACTION_BYTES = 10 + 3 * MOST_CHANGES };
    const u8 *places = rom_bytes(rom, VER(rom, 0xCC8B08, 0xCC8A58), 2 * KINDS);
    Bytes parts = { 0 }, conditions = { 0 }, actions = { 0 }, rows = { 0 };
    bool broken = false;                        /* (as the last list that was read left it) */
    int kind;

    for (kind = 0; kind < KINDS + 2; kind++) {
        u32 at = 0xCC0000 + (kind < KINDS ? le16(places + 2 * kind) : kind == KINDS ? (u32)VER(rom, 0x8D08, 0x8C58)
                                                                                    : (u32)VER(rom, 0x8D1E, 0x8C6E));
        int first = (int)(parts.n / PART_BYTES), counts[2] = { 0, 0 }, list;

        for (list = 0; list < 2; list++) {
            while (rom_u8(rom, at) != END) {
                size_t first_condition = conditions.n / CONDITION_BYTES, first_action = actions.n / ACTION_BYTES;

                for (; rom_u8(rom, at) != END_OF_LIST; at += 4) {
                    put_condition(&conditions, rom_bytes(rom, at, 4));
                }
                at++;
                while (rom_u8(rom, at) != END_OF_LIST && rom_u8(rom, at) != END) {
                    int number = rom_u8(rom, at), length = number < COUNT(action_bytes) ? action_bytes[number] : 0;

                    if (length == 0) {
                        fail("action %02X", (unsigned)number);
                    }
                    put_action(&actions, number, rom_bytes(rom, at, (size_t)length) + 1, length - 1);
                    at += (u32)length;
                }
                broken = rom_u8(rom, at) == END;        /* one kind that nobody meets has no end to its last list */
                put_u16(&parts, (int)first_condition);
                put_u16(&parts, (int)first_action);
                put_u8(&parts, (int)(conditions.n / CONDITION_BYTES - first_condition));
                put_u8(&parts, (int)(actions.n / ACTION_BYTES - first_action));
                counts[list]++;
                if (broken) {
                    break;
                }
                at++;
            }
            at++;
            if (broken) {
                break;
            }
        }
        put_u16(&rows, first);
        put_u8(&rows, counts[0]);
        put_u8(&rows, counts[1]);
    }
    pack_bytes(pack, "enemy_scripts", &rows, 4);
    pack_bytes(pack, "script_parts", &parts, PART_BYTES);
    pack_bytes(pack, "script_conditions", &conditions, CONDITION_BYTES);
    pack_bytes(pack, "script_actions", &actions, ACTION_BYTES);
}

/* Records of the cartridge with a byte behind each, which makes them of an even length. */
static void take_padded(const Rom *rom, Pack *pack, const char *name, u32 place, int bytes)
{
    Bytes rows = { 0 };
    int i;

    for (i = 0; i < KINDS; i++) {
        put_bytes(&rows, rom_bytes(rom, place + (u32)(bytes * i), (size_t)bytes), (size_t)bytes);
        put_zeros(&rows, 1);
    }
    pack_bytes(pack, name, &rows, (size_t)bytes + 1);
}

void build_battle_enemies(const Rom *rom, Pack *pack)
{
    share("enemy_records");
    share("enemy_loot");
    share("enemy_scripts");
    share("script_parts");
    share("script_conditions");
    share("script_actions");
    take_padded(rom, pack, "enemy_records", VER(rom, 0xCC4700, 0xCC4800), 23);
    take_padded(rom, pack, "enemy_loot", VER(rom, 0xCC5E00, 0xCC6000), 7);
    scripts(rom, pack);
}
