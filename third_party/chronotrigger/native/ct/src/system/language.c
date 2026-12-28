/* language.c: the game's language, and changing it (language.h). */
#include <string.h>

#include "btlgfx/btlgfx.h"
#include "data/data.h"
#include "data/shell_tables.h"
#include "field/field.h"
#include "menu/menu.h"
#include "movie/movie.h"
#include "scene/scene.h"
#include "system/language.h"
#include "system/settings.h"
#include "system/system.h"
#include "world/world.h"

bool language_japanese;
static bool own_frame;                  /* a frame of the game itself is under way, none ahead of it */

void language_start(void)
{
    language_japanese = settings_japanese();
    data_load(language_japanese);
}

bool language_waits(void)
{
    return language_japanese != settings_japanese();
}

bool language_may_change(void)
{
    return own_frame && language_waits();
}

bool language_show(bool japanese)
{
    bool before = language_japanese;

    if (japanese != before) {
        language_japanese = japanese;
        data_language(japanese);
    }
    return before;
}

/* The lists are not as wide in both languages, so where a cursor stood in them means nothing in the other. */
void language_change(void)
{
    language_show(settings_japanese());
    language_names_fit(&game);
    MenuForgetCursors();
    BattleGfxForgetCursors();
}

/* The menus see to it themselves, where they can, and the battle says when. */
void language_update(void)
{
    const FrameWork *work = system_frame_work_now();

    own_frame = true;
    if (!language_waits() || movie_shows()) {
        return;
    }
    if (scene_title_shows) {
        language_change();
        system_restart();
    } else if (work == NULL) {
        return;
    } else if (work->run == FieldFrameWork) {
        language_change();
        FieldLanguageChanged();
    } else if (work->run == WorldFrameWork) {
        language_change();
        WorldLanguageChanged();
    } else if (work->run == BattleGfxFrameWork) {
        BattleGfxLanguage();
    }
}

void language_update_ends(void)
{
    own_frame = false;
}

/* ---- names ---- */

static bool is_unset(const u8 name[NAME_LETTERS])
{
    return name[0] == 0;
}

void language_names_begin(Game *of)
{
    memcpy(of->names, first_names, sizeof of->names);
    memset(of->other_names, 0, sizeof of->other_names);
    of->names_japanese = language_japanese;
}

static void exchange_names(u8 now[NAME_LETTERS], u8 other[NAME_LETTERS], const u8 own[NAME_LETTERS])
{
    u8 before[NAME_LETTERS];

    memcpy(before, now, NAME_LETTERS);
    memcpy(now, is_unset(other) ? own : other, NAME_LETTERS);
    memcpy(other, before, NAME_LETTERS);
}

void language_names_fit(Game *of)
{
    if (of->names_japanese == language_japanese) {
        return;
    }
    for (int n = 0; n < NAMES; n++) {
        if (!is_unset(of->names[n])) {      /* they have none before a game has begun */
            exchange_names(of->names[n], of->other_names[n], first_names[n]);
        }
    }
    of->names_japanese = language_japanese;
}

void language_name_given(Game *of, u8 number)
{
    memset(of->other_names[number], 0, NAME_LETTERS);
}
