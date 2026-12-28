/*
 * text.h: the text program: the letters of every window of text, a step at a time, for the field, the world map, the
 * menus and the battle.
 *
 * Each window has a TextWriter of its own. It sets the canvas, which is one line of letters in a tile set, the margin
 * and how many letters a step writes, starts the writer on a text of a list, and steps it. When a step has ended
 * writer.stop says why, and at a new line or a new page the window gives the canvas another place, or clears it, before
 * the next step.
 *
 *     static TextWriter writer;
 *     STATE_LINK(writer.texts);
 *     STATE_LINK(writer.canvas.tiles);
 *
 *     writer.canvas = (TextCanvas){ &field_over_tiles, first, 32, 32 };
 *     writer.margin = TEXT_MARGIN_WINDOW;
 *     writer.letters_a_step = 1;
 *     TextStart(&writer, &dialogue_texts, number);
 *     ...
 *     TextStep(&writer);                  once a frame, until writer.stop is not TEXT_STEP_DONE
 *
 * A list of texts is a BlockSet that `texts` of tools/convert/text.py makes from the cartridge's.
 */
#ifndef CT_TEXT_H
#define CT_TEXT_H

#include "data/data.h"
#include "video/picture.h"

/* Why a step ended ($7E0215). But for the last they are the text's own codes; the next step goes on by them. */
typedef enum TextStop {
    TEXT_OVER = 0,
    TEXT_PAUSE = 3,                     /* stands for writer.pause, in the window's own unit; then on the same line */
    TEXT_BEGINS = 4,                    /* nothing is written yet; also a stop in the text, on the same line */
    TEXT_LINE_ENDS = 5,                 /* a new line */
    TEXT_LINE_ENDS_INDENTED,            /* a new line whose letters are set in */
    TEXT_LINE_WAITS,                    /* the same two once the button has been pressed */
    TEXT_LINE_WAITS_INDENTED,
    TEXT_PAGE_ENDS,                     /* a new page, by the same four */
    TEXT_PAGE_ENDS_INDENTED,
    TEXT_PAGE_WAITS,
    TEXT_PAGE_WAITS_INDENTED,
    TEXT_STEP_DONE = 16                 /* so many letters as were asked for; more to come */
} TextStop;
static inline bool text_new_line(u8 stop) { return stop >= TEXT_LINE_ENDS && stop <= TEXT_LINE_WAITS_INDENTED; }
static inline bool text_new_page(u8 stop) { return stop >= TEXT_PAGE_ENDS && stop <= TEXT_PAGE_WAITS_INDENTED; }

/* A line of letters: two rows of tiles, `columns` in each, one tile behind the other. Letters are 12 rows of dots, of
   the 16 from the fifth on, in the values 0 to 3 of the tiles' palette. */
enum { TEXT_LINE_ROWS = 16, TEXT_FIRST_ROW = 4 };
typedef struct TextCanvas {
    TileSet *tiles;
    u16 first;                          /* the upper row's first tile */
    u16 row_apart;                      /* the lower row's is so many further on */
    u8 columns;                         /* what does not fit is not drawn */
} TextCanvas;
void TextCanvasClear(const TextCanvas *canvas);

typedef enum TextMargin {               /* $7E0214 */
    TEXT_MARGIN_WINDOW,                 /* 0, 1: 8 dots before every line, more before one that is set in */
    TEXT_MARGIN_FROM_SECOND_LINE,       /* bit 7: the first line begins at the edge */
    TEXT_MARGIN_NONE                    /* 2: one line, at the edge */
} TextMargin;

enum { TEXT_INSERTS = 8, TEXT_WORD_MOST = 16 };

typedef struct TextWriter {
    /* set before the start, and between steps */
    TextCanvas canvas;
    u8 margin;                          /* TextMargin */
    u8 letters_a_step;                  /* $7E0213 */
    u32 inserts[TEXT_INSERTS];          /* $7E0200: the numbers that the text puts in, one after the other: an amount,
                                           or a character, a technique or an enemy to be named */
    u8 item;                            /* $7F0200: the item that the text names */

    /* what a step leaves */
    u8 stop;                            /* TextStop */
    u8 pause;                           /* $7E0216: how long the text asks to stand; 0: until the window closes */
    u16 dots;                           /* $7E0234: where in the line the next letter goes */
    u8 letters_in_line;                 /* $7E0217 */

    /* the program's own */
    const BlockSet *texts;
    u16 number;                         /* $7E020C */
    u32 at;                             /* $7E0231: where in the text it reads on */
    u8 inserts_used;                    /* $7E023D */
    u16 word[TEXT_WORD_MOST];           /* $7E0237: the letters of a word, a name or a number that the text puts in */
    u8 word_letters, word_at;           /* $7E023A: how many, and the next */
} TextWriter;

/* Begins a text of a list: the next step draws its first letter. The canvas, the margin and the inserts are set
   already. */
void TextStart(TextWriter *writer, const BlockSet *texts, u16 number);
/* So many letters more, or up to the next stop. A text that is over stays as it is. */
void TextStep(TextWriter *writer);

/* ---- between its own files ---- */

bool TextResume(TextWriter *writer);                    /* text_start.c: false when the text is over */
bool TextReadOn(TextWriter *writer);                    /* text_codes.c: up to the next letter; false at a stop */
u16 TextNextLetter(TextWriter *writer);                 /* text_reader.c: of the word that is being written */
void TextSayWord(TextWriter *writer, const u8 *letters, u32 bytes, u32 most);
void TextSayName(TextWriter *writer, const u8 *letters, u8 end, u32 most);
void TextSayGivenName(TextWriter *writer, u8 character, u32 most);
void TextPutIn(TextWriter *writer, u8 code);            /* text_inserts.c: the codes that name somebody or something */
void TextExtraCode(TextWriter *writer, u8 code);
void TextSayNumber(TextWriter *writer, u32 number);     /* text_digits.c */
void TextDrawLetter(TextWriter *writer, u16 letter);    /* text_glyphs.c */

#endif
