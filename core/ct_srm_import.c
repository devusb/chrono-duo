/* ct_srm_import.c: bit-exact SNES 8 KB Chrono Trigger .srm -> native/ct save migrator.
 *
 * Maps the 8 SNES SRAM blocks (from ROM FF:FA7B) and footer ($30:7FE0..$7FFF)
 * directly into native/ct's SavedGame (`game1.sav..game3.sav`) and SavedCommon (`common.sav`).
 */
#include "ct_srm_import.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "system/game.h"

enum {
    SRM_SIZE = 8192,
    SRM_SLOTS = 3,
    SRM_SLOT_STRIDE = 0x0A00,
    SRM_IS_SAVED = 0xE41B,
    CT_FILE_VERSION = 1,
    CT_COMMON_VERSION = 1
};

/* Matches third_party/chronotrigger/native/ct/src/menu/save_files.c exactly. */
typedef struct SavedGame {
    u32 version, size;
    u32 check;
    Game game;
} SavedGame;

typedef struct SavedCommon {
    u32 version;
    u8 new_game_plus, rounds, last_place;
    u8 check;
} SavedCommon;

static u16 rd16(const uint8_t *p) {
    return (u16)(p[0] | ((u16)p[1] << 8));
}

static u32 rd24(const uint8_t *p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16);
}

static u16 srm_slot_checksum(const uint8_t *slot) {
    u32 sum = 0;
    u32 carry = 0;
    for (int off = 0x09FE; off >= 0; off -= 2) {
        u32 w = rd16(slot + off);
        u32 t = sum + w + carry;
        sum = t & 0xFFFFu;
        carry = (t > 0xFFFFu) ? 1u : 0u;
    }
    return (u16)sum;
}

static bool srm_slot_valid(const uint8_t *srm, int idx) {
    u16 mark = rd16(srm + 0x1FF8 + idx * 2);
    if (mark != SRM_IS_SAVED) {
        return false;
    }
    u16 stored = rd16(srm + 0x1FF0 + idx * 2);
    u16 calc = srm_slot_checksum(srm + idx * SRM_SLOT_STRIDE);
    return stored == calc;
}

static u32 native_save_sum(const Game *of) {
    enum { PRIME = 16777619u };
    const u8 *bytes = (const u8 *)of;
    u32 sum = 2166136261u;
    for (size_t i = 0; i < sizeof *of; i++) {
        sum = (sum ^ bytes[i]) * PRIME;
    }
    return sum;
}

static u8 native_common_check(const SavedCommon *c) {
    return (u8)~(c->new_game_plus ^ c->rounds ^ c->last_place);
}

static void unpack_abilities(Abilities *dst, const uint8_t *src) {
    dst->power         = src[0];
    dst->stamina       = src[1];
    dst->speed         = src[2];
    dst->magic         = src[3];
    dst->accuracy      = src[4];
    dst->evasion       = src[5];
    dst->magic_defence = src[6];
}

static void unpack_arrival(Arrival *dst, const uint8_t *src) {
    dst->place  = rd16(src + 0);
    dst->x      = src[2];
    dst->y      = src[3];
    dst->facing = src[4];
}

static void unpack_spot(Spot *dst, const uint8_t *src) {
    dst->x = rd16(src + 0);
    dst->y = rd16(src + 2);
}

static void unpack_srm_slot_to_game(const uint8_t *slot, Game *g) {
    memset(g, 0, sizeof *g);

    /* Block [0]: +0x0000 -> $7E:2400 (len 0x05B0) */
    const uint8_t *b0 = slot + 0x0000;
    memcpy(g->bag_items,  b0 + 0x000, BAG_PLACES);
    memcpy(g->bag_counts, b0 + 0x100, BAG_PLACES);

    for (int i = 0; i < CHARACTERS; i++) {
        const uint8_t *c = b0 + 0x200 + i * 0x50;
        Character *d = &g->characters[i];
        d->number            = c[0];
        d->marks             = c[2];
        d->hp                = rd16(c + 3);
        d->hp_most           = rd16(c + 5);
        d->mp                = rd16(c + 7);
        d->mp_most           = rd16(c + 9);
        unpack_abilities(&d->abilities, c + 11);
        d->level             = c[18];
        d->experience        = rd24(c + 19);
        d->technique_points  = rd24(c + 22);
        d->kind_bits         = c[25];
        d->enemy_kind        = c[26];
        d->own_attack        = c[27];
        memcpy(d->states,      c + 29, 5);
        memcpy(d->guards,      c + 34, 3);
        memcpy(d->gear_states, c + 37, 2);
        d->helmet            = c[39];
        d->armour            = c[40];
        d->weapon            = c[41];
        d->accessory         = c[42];
        d->experience_wanted = rd16(c + 43);
        d->points_wanted     = rd16(c + 45);
        unpack_abilities(&d->raised,    c + 47);
        unpack_abilities(&d->with_gear, c + 54);
        d->attack            = c[61];
        d->defence           = c[62];
        d->hp_most_with_gear = rd16(c + 63);
    }

    memcpy(g->techniques_counted, b0 + 0x430, CHARACTERS);
    memcpy(g->techniques,         b0 + 0x437, TECH_GROUPS);
    memcpy(g->accessories_worn,   b0 + 0x457, 5);
    memcpy(g->march,              b0 + 0x580, MARCHERS);

    /* Settings at $7E:2990 (+0x590) */
    const uint8_t s0 = b0[0x590];
    const uint8_t s1 = b0[0x591];
    const uint8_t s2 = b0[0x592];
    g->settings.battle_speed        = s0 & 0x07u;
    g->settings.mono                = (s0 & 0x08u) != 0;
    g->settings.own_buttons         = (s0 & 0x10u) != 0;
    g->settings.menu_cursor_kept    = (s0 & 0x20u) != 0;
    g->settings.active_mode         = (s0 & 0x40u) != 0;
    g->settings.help_window         = (s0 & 0x80u) != 0;
    g->settings.window_design       = s1 & 0x07u;
    g->settings.message_speed       = (s1 >> 3) & 0x07u;
    g->settings.command_cursor_kept = (s1 & 0x40u) != 0;
    g->settings.list_cursors_kept   = (s1 & 0x80u) != 0;
    g->settings.gauge_form          = s2 & 0x03u;
    memcpy(g->settings.buttons, b0 + 0x593, 8);

    g->times_saved     = rd16(b0 + 0x59C);
    g->rounds_finished = b0[0x59E];
    g->begun           = b0[0x59F] != 0;
    g->number_begun    = b0[0x5AD];
    g->song            = b0[0x5AE];
    g->joined          = b0[0x5AF];

    /* Block [1]: +0x05B0 -> $7E:2C23 (len 0x0033) */
    const uint8_t *b1 = slot + 0x05B0;
    memcpy(g->names, b1, NAMES * NAME_LETTERS);
    g->money = rd24(b1 + 0x30);

    /* Block [2]: +0x05E3 -> $7E:0400 (len 0x0010) */
    const uint8_t *b2 = slot + 0x05E3;
    g->time.frames             = b2[0];
    g->time.seconds            = b2[1];
    g->time.minute_ones        = b2[2];
    g->time.minute_tens        = b2[3];
    g->time.hour_ones          = b2[4];
    g->time.hour_tens          = b2[5];
    g->time.past_hundred_hours = b2[6] != 0;
    memcpy(g->settings.own_layout, b2 + 8, 8);

    /* Block [3]: +0x05F3 -> $00:0100 (len 0x0010) */
    const uint8_t *b3 = slot + 0x05F3;
    unpack_arrival(&g->arrival, b3 + 0);
    unpack_arrival(&g->left,    b3 + 5);
    unpack_arrival(&g->entered, b3 + 10);

    /* Block [4]: +0x0603 -> $7F:0000 (len 0x0200) */
    memcpy(g->story, slot + 0x0603, STORY_BYTES);

    /* Block [5]: +0x0803 -> $00:027E (len 0x0002) */
    g->travel.by        = slot[0x0803];
    g->travel.by_before = slot[0x0804];

    /* Block [6]: +0x0805 -> $00:0290 (len 0x0011) */
    const uint8_t *b6 = slot + 0x0805;
    unpack_spot(&g->travel.epoch, b6 + 0);
    g->travel.epoch_status       = b6[4];
    unpack_spot(&g->travel.other_craft, b6 + 5);
    g->travel.other_craft_status = b6[9];
    unpack_spot(&g->travel.dactyl, b6 + 10);
    g->travel.dactyl_status      = b6[14];
    g->travel.world_of_epoch     = rd16(b6 + 15);

    /* Block [7]: +0x0816 -> $7E:2C7C (len 0x001E) */
    const uint8_t *b7 = slot + 0x0816;
    memcpy(g->kept_cursors.of_character, b7, CHARACTERS * 4);
    g->kept_cursors.item_top = b7[28];
    g->kept_cursors.item_row = b7[29];

    g->names_japanese = false;
}

static bool write_atomic_file(const char *path, const void *data, size_t size) {
    char tmp[1088];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "wb");
    if (!f) return false;
    bool ok = (fwrite(data, 1, size, f) == size);
    if (fclose(f) != 0) ok = false;
    if (!ok) {
        remove(tmp);
        return false;
    }
    if (rename(tmp, path) != 0) {
        remove(tmp);
        return false;
    }
    return true;
}

static bool file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && st.st_size > 0;
}

int ct_srm_count_valid_slots(const uint8_t *srm, size_t size) {
    if (!srm || size != SRM_SIZE) return -1;
    int valid = 0;
    for (int i = 0; i < SRM_SLOTS; i++) {
        if (srm_slot_valid(srm, i)) valid++;
    }
    return valid;
}

int ct_srm_import_to_dir(const uint8_t *srm, size_t size, const char *save_dir) {
    int valid = ct_srm_count_valid_slots(srm, size);
    if (valid <= 0 || !save_dir || !save_dir[0]) return 1;

    static const char *const kFiles[SRM_SLOTS] = { "game1.sav", "game2.sav", "game3.sav" };
    int first_valid = -1;

    for (int i = 0; i < SRM_SLOTS; i++) {
        char path[1024];
        snprintf(path, sizeof path, "%s/%s", save_dir, kFiles[i]);
        if (!srm_slot_valid(srm, i)) {
            remove(path);
            continue;
        }
        if (first_valid < 0) first_valid = i;

        SavedGame sg;
        memset(&sg, 0, sizeof sg);
        sg.version = CT_FILE_VERSION;
        sg.size = (u32)sizeof sg.game;
        unpack_srm_slot_to_game(srm + i * SRM_SLOT_STRIDE, &sg.game);
        sg.check = native_save_sum(&sg.game);

        if (!write_atomic_file(path, &sg, sizeof sg)) {
            return 2;
        }
    }

    SavedCommon common;
    memset(&common, 0, sizeof common);
    common.version       = CT_COMMON_VERSION;
    common.last_place    = (srm[0x1FE0] < SRM_SLOTS && srm_slot_valid(srm, srm[0x1FE0]))
                               ? srm[0x1FE0]
                               : (u8)(first_valid >= 0 ? first_valid : NO_SAVED_PLACE);
    common.rounds        = srm[0x1FE1];
    common.new_game_plus = srm[0x1FE2] != 0 ? 1 : 0;
    common.check         = native_common_check(&common);

    char common_path[1024];
    snprintf(common_path, sizeof common_path, "%s/common.sav", save_dir);
    if (!write_atomic_file(common_path, &common, sizeof common)) {
        return 2;
    }
    return 0;
}

int ct_srm_migrate_v1_if_needed(const char *save_dir) {
    if (!save_dir || !save_dir[0]) return 0;

    char p1[1024], p2[1024], p3[1024];
    snprintf(p1, sizeof p1, "%s/game1.sav", save_dir);
    snprintf(p2, sizeof p2, "%s/game2.sav", save_dir);
    snprintf(p3, sizeof p3, "%s/game3.sav", save_dir);
    if (file_exists(p1) || file_exists(p2) || file_exists(p3)) {
        return 0; /* Already migrated or native saves already exist. */
    }

    char srm_path[1024];
    snprintf(srm_path, sizeof srm_path, "%s/chrono.srm", save_dir);
    if (!file_exists(srm_path)) {
        return 0;
    }

    FILE *f = fopen(srm_path, "rb");
    if (!f) return -1;
    uint8_t srm[SRM_SIZE];
    size_t got = fread(srm, 1, sizeof srm, f);
    fclose(f);
    if (got != SRM_SIZE) return 0;

    int valid = ct_srm_count_valid_slots(srm, got);
    if (valid <= 0) return 0;

    /* Always create an untouched backup of chrono.srm before writing native saves (R12). */
    char bak_path[1024];
    snprintf(bak_path, sizeof bak_path, "%s/chrono.srm.v1.0-backup", save_dir);
    if (!file_exists(bak_path)) {
        if (!write_atomic_file(bak_path, srm, got)) {
            return -1;
        }
    }

    int rc = ct_srm_import_to_dir(srm, got, save_dir);
    return rc == 0 ? 1 : -1;
}
