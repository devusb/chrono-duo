/* touch_signs.c: the few pictures of the touch controls that the game has none for, in the colours of its menus'
   hand. */
#include "data/shell_tables.h"
#include "input/touch_art.h"

/* A letter is a colour (colour_for), a point is clear. */
static const char *const signs[TOUCH_SIGNS][TOUCH_SIGN] = {
    [SIGN_BACK] = {
        "................",
        ".....kk.........",
        "....kwk.........",
        "...kwwk.........",
        "..kwwwkkkkkk....",
        ".kwwwwwwwwwwkk..",
        "kwwwwwwwwwwwwwk.",
        ".klwwwwwwwwwwwk.",
        "..klwwkkkkkllwwk",
        "...klwk....klwwk",
        "....klk....klwwk",
        ".....kk....klwwk",
        "..kkkkkkkkkklwlk",
        "..kwwwwwwwwwwlk.",
        "..kllllllllllk..",
        "..kkkkkkkkkkk..."
    },
    [SIGN_DONE] = {
        "................",
        "............kkk.",
        "...........kwwlk",
        "..........kwwwlk",
        ".........kwwwlk.",
        ".kkk....kwwwlk..",
        "kwwlk..kwwwlk...",
        "kwwwlkkwwwlk....",
        ".kwwwwwwwwlk....",
        "..kwwwwwwlk.....",
        "...kwwwwwlk.....",
        "....kwwwlk......",
        ".....kwlk.......",
        "......kk........",
        "................",
        "................"
    },
    [SIGN_ERASE] = {
        "................",
        "................",
        ".....kkkkkkkkkkk",
        "....kwwwwwwwwwwk",
        "...kwwwwwwwwwwwk",
        "..kwwwkkwwkkwwlk",
        ".kwwwwkkkkkkwwlk",
        "kwwwwwwkkkkwwwlk",
        "kwwwwwwkkkkwwwlk",
        ".klwwwkkkkkkwwlk",
        "..klwwkkwwkkwwlk",
        "...klwwwwwwwwwlk",
        "....kllllllllllk",
        ".....kkkkkkkkkkk",
        "................",
        "................"
    },
    [SIGN_KEYBOARD] = {
        "................",
        "................",
        "................",
        "kkkkkkkkkkkkkkkk",
        "kwwwwwwwwwwwwwwk",
        "kwkkwkkwkkwkkwlk",
        "kwkkwkkwkkwkkwlk",
        "kwwwwwwwwwwwwwlk",
        "kwwkkwkkwkkwwwlk",
        "kwwkkwkkwkkwwwlk",
        "kwwwwwwwwwwwwwlk",
        "kwwwkkkkkkkkwwlk",
        "kwlllllllllllllk",
        "kkkkkkkkkkkkkkkk",
        "................",
        "................"
    },
    [SIGN_LESS] = {
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "..kkkkkkkkkkkk..",
        "..kwwwwwwwwwwk..",
        "..kllllllllllk..",
        "..kkkkkkkkkkkk..",
        "................",
        "................",
        "................",
        "................",
        "................",
        "................"
    },
    [SIGN_MORE] = {
        "................",
        "................",
        "......kkkk......",
        "......kwwk......",
        "......kwwk......",
        "......kwwk......",
        "..kkkkkwwkkkkk..",
        "..kwwwwwwwwwwk..",
        "..klllwwwwlllk..",
        "..kkkkkwwkkkkk..",
        "......kwwk......",
        "......kwwk......",
        "......kllk......",
        "......kkkk......",
        "................",
        "................"
    },
    [SIGN_TALK] = {
        "................",
        "...kkkkkkkkkk...",
        "..kwwwwwwwwwwk..",
        ".kwwwwwwwwwwwwk.",
        "kwwwwwwwwwwwwwwk",
        "kwwkkwwkkwwkkwwk",
        "kwwkkwwkkwwkkwwk",
        "kwwwwwwwwwwwwwwk",
        "kwwwwwwwwwwwwwlk",
        ".kwwwwwwwwwwwlk.",
        "..klwwwwwllllk..",
        "...kkkwwlkkkk...",
        ".....kwlk.......",
        ".....klk........",
        ".....kk.........",
        "................"
    },
    [SIGN_DOOR] = {
        ".....kkkkkk.....",
        "...kkwwwwwwkk...",
        "..kwwwllllwwwk..",
        ".kwwlkkkkkklwwk.",
        ".kwlkoboobokwwk.",
        "kwwkoboobobokwwk",
        "kwlkoboobobokllk",
        "kwlkoboobobokllk",
        "kwlkoboobobokllk",
        "kwlkoboobyyokllk",
        "kwlkoboobyyokllk",
        "kwlkoboobobokllk",
        "kwlkoboobobokllk",
        "kwlkoboobobokllk",
        "kllkoboobobokllk",
        "kkkkkkkkkkkkkkkk"
    },
    [SIGN_CLOCK] = {
        ".....kkkkkk.....",
        "...kkyyyyyykk...",
        "..kyywwwwwwyok..",
        ".kywwwwkkwwwwok.",
        ".kywwwwkkwwwwok.",
        "kywwwwwkkwwwwwok",
        "kywwwwwkkwwwwwok",
        "kywwwwwkkwwwwwok",
        "kywwwwwkkkkkwwok",
        "kywwwwwwkkkkwwok",
        "kywwwwwwwwwwwwok",
        ".kywwwwwwwwwwok.",
        ".kyywwwwwwwwook.",
        "..kyywwwwwwook..",
        "...kkooooookk...",
        ".....kkkkkk....."
    },
    [SIGN_CUP] = {
        "................",
        "...kkkkkkkk.....",
        "..kwwwwwwwwk....",
        ".kwwwwwwwwwwk...",
        ".kwwwwlwwwwwkkk.",
        ".klwyywyywylkwwk",
        ".kwyyyyyyyylkkwk",
        ".kwyyyyyyyolk.kk",
        ".kwyyyyyyyolk.kk",
        ".kwyyyyyyyolk.kk",
        ".kwyyyyyyyolkkwk",
        ".kwyyyyyyoolkwwk",
        ".kwoyyyyooolkkk.",
        ".klllllllllkk...",
        "..kkkkkkkkkk....",
        "................"
    },
    [SIGN_BIN] = {
        "......kkkk......",
        "..kkkkwwwwkkkk..",
        ".kwwwwwwwwwwwlk.",
        ".kkkkkkkkkkkkkk.",
        "..kwwwwwwwwwlk..",
        "..kwkwwkwwkwlk..",
        "..kwkwwkwwkwlk..",
        "..kwkwwkwwkwlk..",
        "..kwkwwkwwkwlk..",
        "..kwkwwkwwkwlk..",
        "..kwkwwkwwkwlk..",
        "..kwkwwkwwkwlk..",
        "...kwwwwwwwlk...",
        "...klllllllkk...",
        "....kkkkkkkk....",
        "................"
    },
    [SIGN_RESET] = {
        "......kkkkk.....",
        ".kk.kkwwwwwkk...",
        ".kwkwwwwwwwwwk..",
        ".kwwwwlkkklwwwk.",
        ".kwwwlk...klwwk.",
        ".kwwwwk....klwwk",
        ".kwwwwwk.kk.kwwk",
        ".kkkkkkkkwwkkwwk",
        "........kwlkkwwk",
        "kkkk.....kk.kwwk",
        "kwwk.......klwwk",
        "klwwk.....klwwk.",
        ".klwwkkkkklwwwk.",
        "..klwwwwwwwwlk..",
        "...kkllllllkk...",
        ".....kkkkkk....."
    },
    [SIGN_CLOSE] = {
        "................",
        "..kk........kk..",
        ".kwwk......kwwk.",
        ".kwwwk....kwwlk.",
        "..kwwwk..kwwlk..",
        "...kwwwkkwwlk...",
        "....kwwwwwlk....",
        ".....kwwwlk.....",
        ".....kwwwwk.....",
        "....kwwwwwwk....",
        "...kwwlkkwwwk...",
        "..kwwlk..kwwwk..",
        ".kwwlk....kwwwk.",
        ".kllk......kllk.",
        "..kk........kk..",
        "................"
    },
    [SIGN_TURN] = {
        "................",
        "....kk..........",
        "...kwk..........",
        "..kwwkkkkkk.....",
        ".kwwwwwwwwwkk...",
        "kwwwwwwwwwwwwk..",
        ".klwwllllllwwwk.",
        "..klwkkkkkklwwwk",
        "...klk.....klwwk",
        "....kk......kwwk",
        "............kwwk",
        "...........kwwlk",
        "......kkkkkwwlk.",
        "......kwwwwwlk..",
        "......kllllkk...",
        "......kkkkk....."
    },
    [SIGN_NEARER] = {
        "....kkkkkk......",
        "..kkwwwwwwkk....",
        ".kwwkkkkkkwwk...",
        ".kwkggkkggkwk...",
        "kwkgggkkgggkwk..",
        "kwkgggkkgggkwk..",
        "kwkgkkkkkkgkwk..",
        "kwkgkkkkkkgkwk..",
        "kwkgggkkgggkwk..",
        "kwkgggkkgggkwk..",
        ".kwkggkkggkwk...",
        ".kwwkkkkkkwwwk..",
        "..kkwwwwwwkwwwk.",
        "....kkkkkk.kwwwk",
        "............klwk",
        ".............kk."
    },
    [SIGN_FARTHER] = {
        "....kkkkkk......",
        "..kkwwwwwwkk....",
        ".kwwkkkkkkwwk...",
        ".kwkggggggkwk...",
        "kwkggggggggkwk..",
        "kwkggggggggkwk..",
        "kwkgkkkkkkgkwk..",
        "kwkgkkkkkkgkwk..",
        "kwkggggggggkwk..",
        "kwkggggggggkwk..",
        ".kwkggggggkwk...",
        ".kwwkkkkkkwwwk..",
        "..kkwwwwwwkwwwk.",
        "....kkkkkk.kwwwk",
        "............klwk",
        ".............kk."
    }
};

/* The hand's own white, grey and dark, and what a door, a clock and a cup are made of. */
static u16 colour_for(char letter)
{
    enum { WHITE = 1, GREY = 2, DARK = 3 };
    enum { GLASS = 0x6F16, WOOD = 0x10AD, BRASS_DARK = 0x11F5, BRASS = 0x2B3E };

    switch (letter) {
    case 'k':
        return shell_picture(PICTURE_HAND)->colours[DARK];
    case 'w':
        return shell_picture(PICTURE_HAND)->colours[WHITE];
    case 'l':
        return shell_picture(PICTURE_HAND)->colours[GREY];
    case 'g':
        return GLASS;
    case 'b':
        return WOOD;
    case 'o':
        return BRASS_DARK;
    default:
        return BRASS;
    }
}

void touch_sign(ArtScreen *screen, int x, int y, TouchSign sign, SignTurned turned)
{
    for (int row = 0; row < TOUCH_SIGN; row++) {
        const char *letters = signs[sign][turned == SIGN_UPSIDE_DOWN ? TOUCH_SIGN - 1 - row : row];

        for (int column = 0; column < TOUCH_SIGN; column++) {
            char letter = letters[turned == SIGN_MIRRORED ? TOUCH_SIGN - 1 - column : column];

            if (letter != '.') {
                art_dot(screen, x - TOUCH_SIGN / 2 + column, y - TOUCH_SIGN / 2 + row, colour_for(letter));
            }
        }
    }
}
