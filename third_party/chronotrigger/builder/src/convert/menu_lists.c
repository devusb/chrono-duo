/* menu_lists.c: the menus' help, the words that are drawn as pictures of letters, and the lists the menus go by
 * (src/data/menu_lists_tables.h; menu_lists.py). */
#include "menu_screens.h"
#include "take.h"
#include "text.h"

enum { ITEMS = 242, TECHNIQUES = 117, SHOPS = 24, LEVELS = 100, NUMBER_HEIGHTS = 84, CHAPTERS = 26, PLACES = 512 };
enum { LETTERS_IN_A_NAME_TABLE = 96 };

static void texts(const Rom *rom, Pack *pack, const char *name, u32 place, int count)
{
    Blocks blocks = text_list(rom, place, count);

    pack_blocks(pack, name, &blocks);
}

/* Signs of the menus' own: what kind of thing an item is. The Japanese names have a picture for it. */
static void item_kinds(const Rom *rom, Pack *pack)
{
    Blocks kinds = { 0 };
    int i;

    for (i = 0; i < ITEMS; i++) {
        Bytes letters = { 0 };

        menu_screens_text(rom, 0xFF, (u32)rom_u16(rom, 0xFFB310 + 2 * (u32)i), &letters, false);
        block_add(&kinds, letters.p, letters.n);
    }
    pack_blocks(pack, "menu_item_kinds", &kinds);
}

/* The words over the list of the equipment screen, all as long as each other: weapon, helmet, armour, accessory. */
static void place_names(const Rom *rom, Pack *pack)
{
    enum { WORDS = 4, LETTERS = 10, BLANK = 0xFF };
    int size = VER(rom, LETTERS, 8), i;
    const u8 *words = rom_bytes(rom, VER(rom, 0xC2A3BA, 0xC2A387), (size_t)(WORDS * size));
    Blocks names = { 0 };

    for (i = 0; i < WORDS; i++) {
        u8 name[LETTERS + 1] = { 0 };

        memset(name, BLANK, LETTERS);
        memcpy(name, words + i * size, (size_t)size);
        block_add(&names, name, sizeof name);
    }
    pack_blocks(pack, "menu_place_names", &names);
}

static void shop_wares(const Rom *rom, Pack *pack)
{
    Blocks wares = { 0 };
    int i;

    for (i = 0; i < SHOPS; i++) {
        u32 place = 0xCC0000 | (u32)rom_u16(rom, VER(rom, 0xCC2C6D, 0xCC2ADB) + 2 * (u32)i);
        size_t count = 0;

        while (rom_u8(rom, place + (u32)count)) {
            count++;
        }
        block_add(&wares, rom_bytes(rom, place, count), count);
    }
    pack_blocks(pack, "menu_shop_wares", &wares);
}

void build_menu_lists(const Rom *rom, Pack *pack)
{
    static const char *const same[] = {
        "menu_shop_wares", "menu_shop_wares.starts", "menu_technique_heals", "menu_bare_hand_attack", "menu_chapter_starts",
        "menu_place_eras", "menu_exchange_waves", "menu_number_heights", "menu_first_techniques",
    };
    Bytes heals = { 0 }, eras = { 0 };
    int i;

    share_all(same, COUNT(same));
    /* Letters of the text program (text.c). */
    texts(rom, pack, "menu_item_help", VER(rom, 0xCC2EB1, 0xCC2E3F), ITEMS);
    texts(rom, pack, "menu_technique_help", VER(rom, 0xCC3A09, 0xCC3800), 130);
    texts(rom, pack, "menu_setting_help", VER(rom, 0xFFD3FE, 0xFFD0CD), 50);
    texts(rom, pack, "menu_notices", VER(rom, 0xFFCF3B, 0xFFCD95), VER(rom, 7, 4));
    texts(rom, pack, "menu_chapter_names", VER(rom, 0xFFD03E, 0xFFCE34), VER(rom, 27, 26));
    texts(rom, pack, "menu_era_names", VER(rom, 0xFFD396, 0xFFD090), VER(rom, 8, 9));
    if (!rom->jp) {
        item_kinds(rom, pack);
    }
    place_names(rom, pack);
    take(rom, pack, "menu_name_letters", VER(rom, 0xFFC9AC, 0xFFC7D6), VER(rom, 80, 2 * LETTERS_IN_A_NAME_TABLE), 1);

    shop_wares(rom, pack);
    /* What a technique gives back when it is used in the menu: twelve bytes for each, from number 0 on. */
    for (i = 0; i < TECHNIQUES; i++) {
        const u8 *row = rom_bytes(rom, VER(rom, 0xCC2140, 0xCC1DFD) + 12 * (u32)i, 2);

        put_u8(&heals, row[1] & 0xC0);
        put_u8(&heals, row[0] & 0x1F);
    }
    pack_bytes(pack, "menu_technique_heals", &heals, 2);
    take(rom, pack, "menu_bare_hand_attack", VER(rom, 0xCC2D69, 0xCC2C93), LEVELS, 2);
    take(rom, pack, "menu_chapter_starts", VER(rom, 0xFFD024, 0xFFCE1A), CHAPTERS, 1);
    for (i = 0; i < PLACES; i++) {
        put_u8(&eras, rom_u8(rom, VER(rom, 0xFFD296, 0xFFCF90) + (u32)i / 2) >> (i % 2 * 4) & 15);
    }
    pack_bytes(pack, "menu_place_eras", &eras, 1);
    take(rom, pack, "menu_exchange_waves", VER(rom, 0xFFF759, 0xFFEF8D), 64, 2);
    take(rom, pack, "menu_number_heights", VER(rom, 0xFFCEBA, 0xFFCD14), NUMBER_HEIGHTS, 1);
    /* How many techniques each character knows before anybody has learnt one: those who join later. */
    take(rom, pack, "menu_first_techniques", 0xCC0230, 7, 1);
}
