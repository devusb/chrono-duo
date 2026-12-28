/* scene_core.c: what all scenes share: the scripts of their two objects, the sines, the letters made of sprites. */
#include "scene_program.h"

enum { SINES = 0xC0F900 };                      /* 1024 sizes without sign, a full turn */

/* enum SceneRoutine of data/scene_core_tables.h from 1 on, by their places in the US program */
static const u16 routines[] = {
    0x3176, 0x347A, 0x3495, 0x34AB, 0x34C2, 0x34E3, 0x3749, 0x3754, 0x37FA, 0x380B, 0x3843, 0x388B, 0x3D72, 0x3F59, 0x416D,
    0x424D, 0x4283, 0x428B, 0x42BD, 0x42CE, 0x4339, 0x43F2, 0x4447, 0x449C, 0x44CE, 0x44FE, 0x4643, 0x464D, 0x4677, 0x4755,
    0x485D, 0x4D0D, 0x4F54, 0x5221, 0x55F9, 0x5640, 0x564D, 0x5654, 0x56A9, 0x56EB, 0x579B, 0x5855, 0x5B99, 0x5BBF, 0x5BCF,
    0x5C57, 0x5C98, 0x5D01, 0x5D20, 0x5D32, 0x5D71, 0x5DA7, 0x5DB4, 0x5DE9, 0x5E1E, 0x5FFE, 0x6212, 0x63D5, 0x63F5, 0x63FE,
    0x6403, 0x6422, 0x6439, 0x64BF, 0x65DD, 0x66DD, 0x6844, 0x69AF, 0x6A23, 0x6A51, 0x6A74, 0x6A97, 0x6BE5, 0x7193, 0x7286,
    0x72FF, 0x7325, 0x737E, 0x73AA, 0x73C6, 0x76A5, 0x7721, 0x783C, 0x7868, 0x78AB, 0x79F8, 0x7A35, 0x7BF2, 0x7ED1, 0x7EE8,
    0x7F58, 0x7FC4, 0x7FCB, 0x8079, 0x81C4, 0x81F1, 0x8205, 0x824A, 0x82F5, 0x831F, 0x835B, 0x8790, 0x87CC, 0x8850, 0x891B,
    0x89C0, 0x8A01, 0x8AF5, 0x8B52, 0x8BAF, 0x8C05, 0x8C14, 0x8CD0, 0x8D56, 0x8DF3, 0x8E44, 0x8E88, 0x9080, 0x90C1, 0x96FB,
    0x9702, 0x9897, 0x98AC, 0x98F6, 0x98FB, 0x9900, 0x9919, 0x992A, 0x996F, 0x997D, 0x999C, 0x99B5, 0x99FA, 0x9A0C, 0x9ABD,
    0x9AF3, 0x9B4F, 0x9BF9, 0x9C58, 0x9CE2, 0x9D45, 0x9D48, 0x9DBC, 0x9E19, 0x9E2B, 0x9E7B, 0x9EFC, 0x9F2B, 0x9F39, 0x9F47,
    0x9F73, 0x9F8A, 0x9FA9, 0x9FC8, 0x9FEA,
};
enum { RACE_GOES_ON = 0x3F59 };                 /* the race's first script goes on where chance sends it */

/* where the scripts begin: enum SceneScript, in its order */
static const u16 begins[] = {
    0x5B05, 0x5B51,                                                     /* title */
    0x552A, 0x5568, 0x5604, 0x5635,                                     /* turning picture */
    0x633D, 0x63A6,                                                     /* future refused */
    0x7157, 0x71A5, 0x72A4, 0x72C3, 0x72E4, 0x72FC,                     /* whirl */
    0x6902, 0x693A, 0x6898, 0x68A1,                                     /* warp */
    0x7C73, 0x7CF3,                                                     /* craft */
    0x3F14, 0x400A, 0x3F6A, 0x3FAC, 0x404D, 0x40C3, 0x415E, 0x41A6, 0x4211,     /* race */
    0x90CF, 0x9341, 0x9450, 0x97A6, 0x9613, 0x970F, 0x9317,             /* ending flight */
    0x93E3, 0x9417,                                                     /* staff roll */
};

enum {
    SET, ADD_TO, SET_FROM, ADD_FROM, LOOP, LOOP_FRAMES, RUN, FRAME_TASK, NO_FRAME_TASK, BLANK_TASK, NO_BLANK_TASK, PUT,
    OTHER_WORD, OTHER_SCRIPT, SCREEN, CALL, RETURN, WAIT_MARK, SOUND, FRAME_ENDS, GO_ON_NEXT_FRAME, GO_ON, SCENE_ENDS
};

static const int objects[] = { 0x0A00, 0x0B00 };        /* the pages of the two objects' words */
enum { SCRIPT_PLACE = 0x20 };
/* enum SceneNumber: what a script writes outside of its objects */
static const int numbers[] = {
    0x21, 0x44, 0x49, 0x4A, 0x4B, 0x4C, 0x4E, 0x64, 0x6B, 0x6E, 0x72, 0x7B, 0x7D, 0x7F, 0x81, 0x85, 0x9F, 0xA3, 0x350, 0x384,
    0x38A, 0x38C, 0x38D, 0x38E, 0x390, 0x396, 0x521, 0x523,
};
/* enum SceneScreen: the picture's settings a script changes */
static const int screen_settings[] = { 0x1A, 0x25, 0x26, 0x27, 0x2C, 0x2D, 0x2E, 0x31, 0x33 };

enum { NO_TARGET = -1 };
typedef struct Command { int place, does, word, value, last, target; } Command;

/* Follows the scripts from their beginnings and gives each command a number. */
typedef struct Reader {
    const Program *program;
    struct { Command *p; int n, room; } found;
    u8 *seen;                                   /* by place */
    Ints todo;
} Reader;

static int index_of(const int *list, int n, int value)
{
    int i;

    for (i = 0; i < n; i++) {
        if (list[i] == value) {
            return i;
        }
    }
    fail("a scene's script has the place %04X, which has no number", (unsigned)value);
}

static int routine(int place)
{
    int i;

    for (i = 0; i < COUNT(routines); i++) {
        if (routines[i] == place) {
            return i + 1;
        }
    }
    fail("a scene's script runs %04X, which has no number", (unsigned)place);
}

static void put(Command *c, int place, int value)
{
    int n;

    c->value = value;
    for (n = 0; n < COUNT(objects); n++) {
        if (objects[n] <= place && place < objects[n] + SCRIPT_PLACE) {
            c->does = OTHER_WORD;
            c->word = n << 4 | (place - objects[n]) >> 1;
            return;
        }
    }
    c->does = PUT;
    c->word = index_of(numbers, COUNT(numbers), place);
}

/* Notes one command and the place it leads to. Gives the next place, or -1 where the script does not go on there. */
static int command(Reader *r, int at)
{
    const Program *p = r->program;
    int code = program_u8(p, at), size = 1;
    bool ends = false;
    Command c = { at, 0, 0, 0, 0, NO_TARGET };

#define BYTE(n) program_u8(p, at + (n))
#define WORD(n) program_u16(p, at + (n))
#define NUMBER(n) program_s16(p, at + (n))
    if (code < 0x80) {
        c.word = code & 0x0F;
        if (code & 0x20) {
            size = 2;
            c.does = (code & 0xF0) == 0x20 ? SET_FROM : ADD_FROM;
            c.value = (BYTE(1) & 0x1E) >> 1;
        } else {
            size = 3;
            c.does = (code & 0xF0) == 0 ? SET : ADD_TO;
            c.value = NUMBER(1);
        }
    } else if (code < 0xA0) {
        size = 5;
        c.does = code < 0x90 ? LOOP : LOOP_FRAMES;
        c.word = code & 0x0F;
        c.value = WORD(1);
        c.target = WORD(3);
    } else {
        switch (code) {
        case 0xF0:
            size = 3;
            c.does = RUN;
            c.value = routine(WORD(1));
            ends = WORD(1) == RACE_GOES_ON;
            break;
        case 0xF1:
            size = 4;
            put(&c, WORD(1), BYTE(3));
            break;
        case 0xF2:
            size = 5;
            if (WORD(1) == objects[0] + SCRIPT_PLACE || WORD(1) == objects[1] + SCRIPT_PLACE) {
                c.does = OTHER_SCRIPT;
                c.word = WORD(1) == objects[1] + SCRIPT_PLACE;
                c.target = WORD(3);
            } else {
                put(&c, WORD(1), NUMBER(3));
            }
            break;
        case 0xF3:
            size = 3;
            c.does = CALL;
            c.target = WORD(1);
            break;
        case 0xF4:
            c.does = RETURN;
            ends = true;
            break;
        case 0xF5:
            size = 2;
            c.does = WAIT_MARK;
            c.value = BYTE(1);
            break;
        case 0xF6:
            size = 5;
            c.does = SOUND;
            c.word = BYTE(1);
            c.value = NUMBER(2);
            c.last = BYTE(4);
            break;
        case 0xF7:
        case 0xF8:
        case 0xF9:
        case 0xFA:
            size = 3;
            c.does = code == 0xF7 ? NO_BLANK_TASK : code == 0xF8 ? BLANK_TASK : code == 0xF9 ? NO_FRAME_TASK : FRAME_TASK;
            c.value = routine(WORD(1));
            break;
        case 0xFB:
            size = 3;
            c.does = SCREEN;
            c.word = index_of(screen_settings, COUNT(screen_settings), BYTE(2));
            c.value = BYTE(1);
            break;
        case 0xFC:
            c.does = FRAME_ENDS;
            break;
        case 0xFD:
        case 0xFE:
            c.does = code == 0xFD ? GO_ON_NEXT_FRAME : GO_ON;
            c.target = WORD(1);
            ends = true;
            break;
        case 0xFF:
            c.does = SCENE_ENDS;
            ends = true;
            break;
        default:
            fail("no script command at %04X", (unsigned)at);
        }
    }
#undef BYTE
#undef WORD
#undef NUMBER
    *ADD(&r->found) = c;
    r->seen[at] = 1;
    if (c.target != NO_TARGET) {
        add_int(&r->todo, c.target);
    }
    return ends ? -1 : at + size;
}

static int by_place(const void *a, const void *b, void *none)
{
    (void)none;
    return ((const Command *)a)->place - ((const Command *)b)->place;
}

static void scripts(Pack *pack, const Program *program)
{
    Reader r = { program, { 0 }, get(0x10010), { 0 } };
    int *number = NEW(int, 0x10010), n, starts[COUNT(begins)];
    Bytes rows = { 0 };

    for (n = 0; n < COUNT(begins); n++) {
        add_int(&r.todo, begins[n]);
        while (r.todo.n) {
            int at = pop_int(&r.todo);

            while (at >= 0 && !r.seen[at]) {
                at = command(&r, at);
            }
        }
    }
    sort_py(r.found.p, r.found.n, sizeof(Command), by_place, NULL);
    for (n = 0; n < r.found.n; n++) {
        number[r.found.p[n].place] = n;
    }
    for (n = 0; n < r.found.n; n++) {
        const Command *c = &r.found.p[n];

        put_u8(&rows, c->does);
        put_u8(&rows, c->word);
        put_u16(&rows, c->value);
        put_u16(&rows, c->target == NO_TARGET ? c->last : number[c->target]);
    }
    pack_bytes(pack, "scene_scripts", &rows, 6);
    for (n = 0; n < COUNT(begins); n++) {
        starts[n] = number[begins[n]];
    }
    pack_u16(pack, "scene_script_starts", starts, COUNT(starts));
}

/* Those of sprites: a width and a tile for each code from the letter A on. */
static void letters(Pack *pack, const Program *program)
{
    const int first = 0x41, count = 32;         /* behind Z a stop, nothing, and four pairs of letters in one */

    program_pack_u8(program, pack, "scene_letter_widths", 0x662F + first, count);
    program_pack_u8(program, pack, "scene_letter_tiles", 0x664F + first, count);
}

/* The five sprites a number is drawn with, the last digit's first. */
static void digits(Pack *pack, const Program *program)
{
    Part parts[5];
    int n;

    for (n = 0; n < 5; n++) {
        parts[n] = program_part(program, 0x3A7E + 4 * n, 0);
    }
    scene_pack_parts(pack, "scene_digits", parts, 5);
}

void build_scene_core(const Rom *rom, Pack *pack)
{
    Program program = program_open(rom);

    /* the scripts are the same in both but for the title's first, whose tasks go by the language themselves */
    share("scene_scripts");
    share("scene_script_starts");
    share("scene_sines");
    if (!rom->jp) {
        scripts(pack, &program);
    }
    letters(pack, &program);
    digits(pack, &program);
    pack_raw(pack, "scene_sines", rom_bytes(rom, SINES, 1024), 1024, 1);
}
