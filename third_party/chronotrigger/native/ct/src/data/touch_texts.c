/*
 * touch_texts.c: what the texts say of the pad's buttons, said anew for a finger.
 *
 * The rest of such a text stays as it is: a line here has the place in it whose words are another's, by its list, its
 * number and the bytes, and what stands there instead. '|' is a new line, in the way the text itself has them. Words in
 * marks, and those with a capital, are the ones on the controls (touch_spot_word). Letters on a lock or a lever of the
 * story are left alone, as their controls show the same; where the Japanese has the levers' colours they get letters.
 */
#include "data/touch_texts.h"
#include "data/field_scripts_tables.h"
#include "data/menu_lists_tables.h"
#include "input/touch.h"
#include "pause/pause_art.h"
#include "system/game.h"
#include "world/text.h"

enum { MENU_NOTICES = DIALOGUE_LISTS };     /* instead of a list of dialogues */

typedef struct NewWords {
    u8 list;
    u16 number, from, bytes;
    const char *words;
} NewWords;

/* By list, number and place. */
static const NewWords words_english[] = {
    { 1, 94, 14, 19, "Touch Drink much times!" },
    { 1, 166, 0, 18, "Touch 1 2 3 4 5 to dance!!" },
    { 1, 166, 19, 13, "Touch Stop to stop." },
    { 2, 3, 24, 34, "Run after him, and touch Talk|to catch him!" },
    { 2, 4, 49, 64, "Stand before the console and touch|Code to access the|secret passage, squeek." },
    { 2, 36, 137, 25, "Touch Time for the time gauge." },
    { 2, 36, 163, 28, "Then touch the era you want." },
    { 2, 40, 68, 25, "Time displays the time gauge." },
    { 2, 40, 94, 50, "Touch a destination in time|to select it." },
    { 2, 40, 145, 52, "Touch Board and Land to board and|get off the device, and Go to|warp through time." },
    { 2, 41, 51, 25, "Time displays the time gauge." },
    { 2, 41, 77, 50, "Touch a destination in time|to select it." },
    { 2, 41, 128, 52, "Touch Board and Land to board and|get off the device, and Go to|warp through time." },
    { 3, 61, 0, 45, "After running and dashing|here and there, I'm pooped!" },
    { 3, 63, 12, 29, "Touch 1, 2, 3 and 4 to dance!" },
    { 6, 94, 0, 18, "Touch Move to move the" },
    { 6, 115, 0, 37, "Hold down Run to|escape from battle!" },
    { 7, 14, 61, 47, "Use the stick to steer.|Touch Boost for a Turbo Boost." },
    { 7, 108, 68, 20, "You can change perspective." },
    { 7, 109, 56, 20, "You can change perspective." },
    { 9, 119, 32, 30, "Touch Party to|switch party members." },
    { 9, 121, 130, 19, "the light and touch Enter." },
    { 20, 25, 0, 28, "Touch Talk while facing the|bell." },
    { 20, 25, 53, 17, "touch Stop!" },
    { 20, 31, 23, 25, "Touch Drink as fast as you can!" },
    { MENU_NOTICES, 0, 14, 27, "then touch|the tick." },
};
static const NewWords words_japanese[] = {
    { 1, 94, 12, 8, "「のむ」をれんだ！" },
    { 1, 166, 0, 9, "1から5でダンス" },
    { 1, 166, 11, 5, "「とまる」でやめる" },
    { 2, 3, 19, 14, "はしっておいかけて|「はなす」で" },
    { 2, 4, 40, 21, "そのまえで|「あんごう」にふれるで" },
    { 2, 36, 121, 9, "「じだい」で" },
    { 2, 36, 146, 16, "いきたいじだいにふれると" },
    { 2, 40, 38, 6, "「じだい」デ" },
    { 2, 40, 56, 35, "タイムゲージノ|イキサキニ フレテ エラブ" },
    { 2, 40, 93, 5, "「のる」「おりる」「いく」デ" },
    { 2, 41, 29, 6, "「じだい」デ" },
    { 2, 41, 47, 35, "タイムゲージノ|イキサキニ フレテ エラブ" },
    { 2, 41, 84, 5, "「のる」「おりる」「いく」デ" },
    { 3, 61, 0, 8, "あちこち" },
    { 3, 63, 14, 8, "1から4で" },
    { 6, 94, 19, 5, "「うごかす」で" },
    { 6, 115, 0, 11, "「にげる」をおしつづけると" },
    { 7, 14, 67, 31, "スティックヲ タオスト|ソノムキニ、イドウスル。" },
    { 7, 14, 99, 12, "ターボハ「ブースト」ニフレロ。" },
    { 7, 108, 42, 4, "" },
    { 7, 109, 33, 4, "" },
    { 9, 119, 11, 5, "「なかま」で" },
    { 9, 121, 107, 9, "「はいる」をおせば" },
    { 12, 155, 7, 3, "Yの" },
    { 12, 156, 7, 3, "Yの" },
    { 12, 157, 7, 3, "Yの" },
    { 12, 158, 7, 3, "Yの" },
    { 12, 159, 4, 4, "Xの" },
    { 12, 160, 7, 3, "Xの" },
    { 12, 161, 7, 3, "Xの" },
    { 12, 162, 4, 4, "Xの" },
    { 20, 25, 7, 9, "「はなす」をおしな。" },
    { 20, 25, 32, 6, "「とまる」だ。" },
    { 20, 31, 18, 8, "「のむ」をれんだ！" },
    { MENU_NOTICES, 3, 0, 15, "チェックにふれてください" },
};

enum { TEXTS_MOST = 40, BYTES_MOST = 8192 };

static BlockSet new_texts;
static struct { u32 starts[TEXTS_MOST + 1]; u8 bytes[BYTES_MOST]; } made;
static struct { u8 list; u16 number; } made_of[TEXTS_MOST];

static const BlockSet *list_of(unsigned number)
{
    return number == MENU_NOTICES ? &menu_notices : &dialogue_texts[number];
}

static u32 add(u32 at, const u8 *from, u32 bytes)
{
    for (u32 n = 0; n < bytes && at < BYTES_MOST; n++) {
        made.bytes[at++] = from[n];
    }
    return at;
}

/* Both kinds of new line lead on; one text has only the one or the other. */
static u8 new_line_of(Bytes text)
{
    for (u32 n = 0; n < text.size; n++) {
        if (text.at[n] == TEXT_LINE_ENDS || text.at[n] == TEXT_LINE_ENDS_INDENTED) {
            return text.at[n];
        }
    }
    return TEXT_LINE_ENDS;
}

void touch_texts_make(void)
{
    const NewWords *next = JP ? words_japanese : words_english;
    const NewWords *end = next + (JP ? COUNT(words_japanese) : COUNT(words_english));
    u32 count = 0, at = 0;

    while (next < end && count < TEXTS_MOST) {
        const NewWords *first = next;
        Bytes text = block(list_of(first->list), first->number);
        u32 read = 0;

        made_of[count].list = first->list;
        made_of[count].number = first->number;
        made.starts[count++] = at;
        for (; next < end && next->list == first->list && next->number == first->number; next++) {
            at = add(at, text.at + read, next->from - read);
            at += art_large_codes(next->words, new_line_of(text), made.bytes + at, BYTES_MOST - at);
            read = next->from + next->bytes;
        }
        at = add(at, text.at + read, text.size - read);
    }
    made.starts[count] = at;
    new_texts = (BlockSet){ made.starts, made.bytes, count };
}

const BlockSet *touch_text(const BlockSet *texts, u16 *number)
{
    for (u16 n = 0; touch_shows() && n < new_texts.count; n++) {
        if (list_of(made_of[n].list) == texts && made_of[n].number == *number) {
            *number = n;
            return &new_texts;
        }
    }
    return texts;
}
