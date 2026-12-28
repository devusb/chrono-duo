#ifndef CT_SRM_IMPORT_H
#define CT_SRM_IMPORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Validates an 8 KB Chrono Trigger (SNES) .srm buffer.
 * Returns the number of valid occupied save slots (0..3), or -1 if size != 8192
 * or no valid Chrono Trigger slot / footer exists. */
int ct_srm_count_valid_slots(const uint8_t *srm, size_t size);

/* Imports an 8 KB SNES .srm buffer into native/ct's save directory
 * (`game1.sav`, `game2.sav`, `game3.sav`, `common.sav`).
 * Returns:
 *   0 = imported at least one valid slot cleanly
 *   1 = not a valid Chrono Trigger .srm (or contains 0 occupied slots)
 *   2 = failed to write output file(s) */
int ct_srm_import_to_dir(const uint8_t *srm, size_t size, const char *save_dir);

/* Automatically migrates `<save_dir>/chrono.srm` (from Chrono Duo v1.0) into
 * `<save_dir>/game1.sav..game3.sav` + `common.sav` if no native saves exist yet.
 * Always backs up `chrono.srm` to `chrono.srm.v1.0-backup` before writing anything.
 * Returns 1 if migration ran and imported slots, 0 if skipped (already migrated or
 * no valid slots), or -1 on error. */
int ct_srm_migrate_v1_if_needed(const char *save_dir);

#ifdef __cplusplus
}
#endif

#endif
