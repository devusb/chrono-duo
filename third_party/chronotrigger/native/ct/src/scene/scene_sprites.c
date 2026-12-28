/* scene_sprites.c: the list of sprites that a scene draws anew each frame, and what it is drawn from: lists of parts,
   numbers, texts. */
#include <string.h>

#include "scene/scene_routines.h"
#include "scene/scene_state.h"

enum { LISTS = 2 };

/* The picture has one of the two lists while the other is drawn. */
static Sprite lists[LISTS][SCENE_SPRITES];
static u16 drawn_count;
static u8 drawn;

/* Behind those that are there. */
void SceneSpriteAdd(Sprite sprite)
{
    if (drawn_count < SCENE_SPRITES) {
        sprite.shown = true;
        lists[drawn][drawn_count++] = sprite;
    }
}

void SceneSpritesClear(void)
{
    drawn_count = 0;
}

/*
 * @routine 7E:380B SceneSendSprites
 * @routine 7E:3843 SceneHideSprites
 * @routine 7E:3870 SceneFinishHighTable
 * WHAT IT DOES: A blank task: shows the sprites that were drawn and begins a new list.
 * HOW: The original hid all sprites of the new list in a task of its own.
 */
void SceneSendSprites(void)
{
    unsigned first = drawn_count < SPRITES ? drawn_count : SPRITES;

    memset(picture.sprites, 0, sizeof picture.sprites);
    memcpy(picture.sprites, lists[drawn], first * sizeof(Sprite));
    picture.side_sprites = &lists[drawn][first];
    picture.side_sprite_count = drawn_count - first;
    drawn ^= 1;
    SceneSpritesClear();
}

/*
 * @routine C3:0DBC SceneDrawPart
 * WHAT IT DOES: Draws one sprite of a list, moved to a place.
 */
void SceneDrawPart(const ScenePart *part, int x, int y)
{
    SceneSpriteAdd((Sprite){
        .x = (s16)(x + part->x), .y = (s16)(y + part->y), .tile = part->tile,
        .palette = part->palette, .priority = part->priority, .hflip = part->hflip, .vflip = part->vflip,
        .large = part->large
    });
}

/*
 * @routine C3:0D0E SceneDrawParts
 * @routine C3:0D5E SceneDrawLargeParts
 * @routine 7E:3A92 ScenePartsDone
 * @routine 7E:3A97 SceneDrawPartsClipped
 * WHAT IT DOES: Draws a list of sprites, all moved to the same place.
 * HOW: The original had a routine for small sprites, one for large ones and one for lists with both that may hang over
 * the screen's edges. Here every part knows its size, and one that hangs over the edge is seen as far as the picture
 * goes.
 */
void SceneDrawParts(ScenePartList list, int x, int y)
{
    for (u32 i = 0; i < list.count; i++) {
        SceneDrawPart(&list.parts[i], x, y);
    }
}

/*
 * @routine 7E:39F5 SceneDrawNumber
 * WHAT IT DOES: Draws a number of up to five digits, without the zeros in front.
 * HOW: The list of its sprites goes from the last digit to the first, so that those in front are simply left out.
 */
void SceneDrawNumber(u16 number, int x, int y)
{
    enum { ZERO_TILE = 0x20 };

    for (unsigned i = 0; i < SCENE_DIGITS && (i == 0 || number != 0); i++) {
        ScenePart part = scene_digits[i];

        part.tile = (u16)(part.tile + ZERO_TILE + number % 10);
        SceneDrawPart(&part, x, y);
        number /= 10;
    }
}

/*
 * @routine 7E:64CA SceneTextDraw
 * @routine 7E:64C5 SceneTextEnd
 * WHAT IT DOES: Draws a text with sprites, letter by letter.
 * HOW: 0 sets the place of the text by the two bytes after it, a stroke begins the next line at the same column, a
 * space is 8 dots, and an at sign ends the text. A text that names no place goes where the last one began, for which
 * the caller keeps the two numbers. A wide letter is one large sprite; a narrow one is two small ones, one below the
 * other.
 */
const u8 *SceneTextDraw(const u8 *text, u8 *column, u8 *line, u16 first_tile, u8 palette)
{
    enum { LINE_HEIGHT = 16, SPACE_WIDTH = 8, NARROW = 9, NEXT_ROW = 0x10 };
    int x = *column, y = *line;
    u8 code;

    while ((code = *text++) != TEXT_ENDS) {
        Sprite letter = { .palette = palette, .priority = 3 };
        unsigned number = code - LETTER_FIRST;

        if (code == TEXT_PLACE) {
            x = *column = *text++;
            y = *line = *text++;
        } else if (code == TEXT_NEXT_LINE) {
            x = *column;
            y += LINE_HEIGHT;
        } else if (code == TEXT_SPACE) {
            x += SPACE_WIDTH;
        } else if (number < LETTERS_OF_SPRITES) {
            letter.x = (s16)x;
            letter.y = (s16)y;
            letter.tile = (u16)(first_tile + scene_letter_tiles[number]);
            letter.large = scene_letter_widths[number] >= NARROW;
            SceneSpriteAdd(letter);
            if (!letter.large) {
                letter.y += 8;
                letter.tile += NEXT_ROW;
                SceneSpriteAdd(letter);
            }
            x += scene_letter_widths[number] + 1;
        }
    }
    return text;
}
