/* battle_party.c: growth, waits, the battles that play by themselves (src/data/battle_party_tables.h; battle_party.py). */
#include "items.h"
#include "take.h"

enum { PARTY = 3, SHOWS = 3 };
enum { MENU_WAITS = 1, MENU_ANSWERED = 3 };
enum { ORDER_NONE = 0, ORDER_TECHNIQUE = 2 };
enum { BANK = 0xFD0000 };

/* One member's order: menu, kind, target, two partners, number. */
static void put_order(Bytes *b, const u8 *of)
{
    int menu = of[0], kind = of[1], partners = of[5];

    if (menu != 0x41) {
        if (menu != 0x01) {
            fail("a battle that plays by itself has a menu %02X", (unsigned)menu);
        }
        put_u8(b, MENU_WAITS);
        put_u8(b, ORDER_NONE);
        put_u8(b, 0);
        put_u8(b, NONE);
        put_u8(b, NONE);
        put_u8(b, 0);
        return;
    }
    if ((kind & 0xF0) != 0x20) {
        fail("a battle that plays by itself has an order %02X", (unsigned)kind);
    }
    put_u8(b, MENU_ANSWERED);
    put_u8(b, ORDER_TECHNIQUE);
    put_u8(b, of[3]);
    put_u8(b, (partners & 0x0F) == 0x0F ? NONE : partners & 0x0F);
    put_u8(b, partners >> 4 == 0x0F ? NONE : partners >> 4);
    put_u8(b, of[6]);
}

void build_battle_party(const Rom *rom, Pack *pack)
{
    /* The cartridge has magic behind accuracy and evasion. */
    static const u8 growth_order[] = { 0, 1, 2, 5, 3, 4, 6 };
    const u8 *growth = rom_bytes(rom, VER(rom, 0xCC25FA, 0xCC22B7), 7 * CHARACTERS);
    Bytes grown = { 0 }, points = { 0 }, orders = { 0 };
    int i, n;

    share("hit_point_gains");
    share("magic_point_gains");
    share("growth_of_characters");
    share("experience_for_level");
    share("points_for_technique");
    share("wait_added_by_speed");
    share("show_points");
    share("show_orders");
    share("battle_random_numbers");

    take(rom, pack, "hit_point_gains", VER(rom, 0xCC258A, 0xCC2247), CHARACTERS, 8);
    take(rom, pack, "magic_point_gains", VER(rom, 0xCC25C2, 0xCC227F), CHARACTERS, 8);
    for (i = 0; i < CHARACTERS; i++) {
        for (n = 0; n < 7; n++) {
            put_u8(&grown, growth[7 * i + growth_order[n]]);
        }
    }
    pack_bytes(pack, "growth_of_characters", &grown, 7);
    take(rom, pack, "experience_for_level", VER(rom, 0xCC2632, 0xCC22EF), 100, 2);
    take(rom, pack, "points_for_technique", VER(rom, 0xCC26FA, 0xCC23B7), CHARACTERS, 8 * 2);
    take(rom, pack, "wait_added_by_speed", VER(rom, 0xCC2E31, 0xCC2D5B), 8, 16);
    for (i = 0; i < SHOWS; i++) {
        u32 of_points = BANK + (u32)rom_u16(rom, 0xFDB99C + 2 * (u32)i);
        u32 of_orders = BANK + (u32)rom_u16(rom, 0xFDB957 + 2 * (u32)i);

        put_bytes(&points, rom_bytes(rom, of_points, 2 * 4 * CHARACTERS), 2 * 4 * CHARACTERS);
        for (n = 0; n < PARTY; n++) {
            put_order(&orders, rom_bytes(rom, of_orders + 7 * (u32)n, 7));
        }
    }
    pack_bytes(pack, "show_points", &points, 2 * 4 * CHARACTERS);
    pack_bytes(pack, "show_orders", &orders, 6 * PARTY);
    take(rom, pack, "battle_random_numbers", 0xFDBA61, 256, 1);
}
