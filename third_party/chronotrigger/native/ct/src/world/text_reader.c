/* The word, the name or the number that a code has put into a text: its letters are kept with the writer, and drawn one
   after the other before the text itself goes on. */
#include "system/game.h"
#include "world/text.h"

/*
 * @routine C2:5BF5 WorldTextWordLetter
 * @routine C2:5C3E WorldTextDigit
 * WHAT IT DOES: The next letter of the word that is being written.
 */
u16 TextNextLetter(TextWriter *writer)
{
    return writer->word[writer->word_at++];
}

/*
 * @routine C2:5AFC WorldTextSayWord
 * WHAT IT DOES: A word is written next: its letters, up to so many, are taken from so many bytes.
 * HOW: A letter is one byte, or two when the first is 1 or 2: then it is one of the second or the third 256.
 */
void TextSayWord(TextWriter *writer, const u8 *letters, u32 bytes, u32 most)
{
    writer->word_letters = 0;
    writer->word_at = 0;
    for (u32 at = 0; at < bytes && writer->word_letters < most && writer->word_letters < TEXT_WORD_MOST; at++) {
        u16 letter = letters[at];

        if ((letter == 1 || letter == 2) && at + 1 < bytes) {
            letter = (u16)(letter << 8 | letters[++at]);
        }
        writer->word[writer->word_letters++] = letter;
    }
}

/*
 * @routine C2:5D23 WorldTextNameLength
 * @routine C2:5D34 WorldTextLongNameLength
 * WHAT IT DOES: A name is written next, up to the sign that ends it, or so many letters if there is none.
 */
void TextSayName(TextWriter *writer, const u8 *letters, u8 end, u32 most)
{
    u32 count = 0;

    while (count < most && letters[count] != end) {
        count++;
    }
    TextSayWord(writer, letters, count, count);
}

/*
 * @routine C2:5D45 WorldTextGivenNameLength
 * WHAT IT DOES: The name that the player gave is written next, or its first letters.
 */
void TextSayGivenName(TextWriter *writer, u8 character, u32 most)
{
    TextSayName(writer, game.names[character], 0, most);
}
