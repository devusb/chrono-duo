/* world_script.c: the scripts of the world maps, as steps of numbers (data/world_script_tables.h), and the pictures of
 * what goes about on them. Both cartridges have the same ones, but for the signs with the years. */

/* The numbers of all enums are the game's own. What its headers have besides goes by the names of base.h. */
#define Bytes GameBytes
#include "data/world_script_tables.h"
#undef Bytes
#undef COUNT
#undef VER
#include "base.h"

enum {
    ENGINE_BANK = 0xC2, PICTURE_BANK = 0xC3,
    FIRST_STORED = 0x0400,                      /* where the program unpacks a world's scripts to */
    UNPACKED = 0x9000,                          /* and what a script asks for */
    RECORDS = 0xC6FD00, PLACES = 0xC6FFC0, SCRIPTS = 0xC6FFE0,
    RECORD_PLACES = 21, RECORD_SCRIPTS = 22,
    PICTURE_LIST = 0xC3E000,
    NAME_PART_COUNT = 6,
    TRAIL_SCRIPT = 0x4C48,                      /* the Epoch's trail: it reads the way it was left with */
    GROUND_SCRIPT = 0x159E,                     /* of the first world: the one whose numbers are the tilted ground's */
    MOST_BYTES = 10,                            /* of a command */
    MOST_AHEAD = 6,                             /* commands that are looked at together */
    BANK = 0x10000,
    NOBODY = -1                                 /* no routine: nothing is left to do */
};

/* enum WorldEngineScript, in its order, and the trail's */
static const u16 engine_scripts[WORLD_ENGINE_SCRIPTS + 1] = {
    0x2EC1, 0x2EC4, 0x2EC7, 0x2ED0, 0x31A8, 0x4A9B, 0x4AAD, 0x4B8C, 0x4C8F, 0x69F8, 0x69FF, 0x6A0A, 0x74B3, 0x74B8, 0x7504,
    0x74AE, TRAIL_SCRIPT
};

/* The commands by number, with their bytes, and where in them a jump's distance is (0: nowhere). */
#define COMMANDS(C) \
    C(Reset, 1, 0) C(Palette, 2, 0) C(Depth, 2, 0) C(Upload, 10, 0) C(Colours, 6, 0) C(OpenMap, 5, 0) C(Halt, 1, 0) \
    C(SetTile, 5, 0) C(TakeOver, 4, 0) C(StartScript, 4, 0) C(Clear, 2, 0) C(Up, 2, 0) C(Down, 2, 0) C(Set, 3, 0) \
    C(SetBits, 3, 0) C(ClearBits, 3, 0) C(ClearByte, 3, 0) C(UpByte, 3, 0) C(DownByte, 3, 0) C(SetByte, 4, 0) \
    C(SetByteBits, 4, 0) C(ClearByteBits, 4, 0) C(CopyOut, 4, 0) C(CopyIn, 4, 0) C(CopyField, 3, 0) C(CopyByte, 5, 0) \
    C(GoTo, 3, 0) C(Loop, 3, 2) C(IfZero, 3, 2) C(IfNotZero, 3, 2) C(IfNot, 4, 3) C(If, 4, 3) C(IfBits, 4, 3) \
    C(IfNoBits, 4, 3) C(IfByteZero, 4, 3) C(IfByteNotZero, 4, 3) C(IfByteNot, 5, 4) C(IfByte, 5, 4) C(IfByteBits, 5, 4) \
    C(IfNoByteBits, 5, 4) C(FadeOut, 2, 0) C(FadeIn, 2, 0) C(IntoBlocks, 3, 0) C(FromBlocks, 3, 0) C(SetPlace, 5, 0) \
    C(Skip, 2, 0) C(SpeedAcross, 5, 0) C(SpeedDown, 5, 0) C(SetPicture, 2, 0) C(Move, 2, 0) C(ScrollMap, 2, 0) \
    C(SendTiles, 8, 0) C(Run, 3, 0) C(StartObject, 3, 0) C(Call, 3, 0) C(Return, 1, 0) C(Wait, 2, 0) C(Show, 2, 0) \
    C(StopIfOlder, 3, 0) C(Sound, 3, 0) C(SoundOther, 3, 0) C(SongIfFree, 2, 0) C(DrawLayer, 2, 0) C(GoAcross, 5, 0) \
    C(GoDown, 5, 0) C(HaltAgain, 1, 0) C(StartObjectKept, 3, 0) C(StartScriptKept, 4, 0) C(PlaceOn, 3, 0) C(PlaceOff, 3, 0) \
    C(Add, 3, 0) C(Take, 3, 0) C(AddByte, 4, 0) C(TakeByte, 4, 0) C(Song, 2, 0) C(SoundAny, 5, 0) C(IfByteBelow, 5, 4) \
    C(IfByteFrom, 5, 4) C(RunFar, 4, 0) C(CopyTiles, 9, 0) C(ShowTile, 5, 0) C(ScrollLayer, 3, 0) C(End, 1, 0)

#define AS_NUMBER(name, size, jump) DO_##name,
typedef enum Code { COMMANDS(AS_NUMBER) CODES } Code;
#define AS_ROW(name, size, jump) { size, jump },
static const struct { u8 size, jump; } commands[CODES] = { COMMANDS(AS_ROW) };

/* The routines by their places in the US program, with the number that belongs to some. */
typedef struct Routine { u16 place; s16 routine; s16 given; } Routine;
static const Routine routines[] = {
    { 0x26A8, NOBODY, 0 }, { 0x27DE, NOBODY, 0 }, { 0x6400, NOBODY, 0 }, { 0x7B9F, NOBODY, 0 },
    { 0x2F0F, ROUTINE_REGION_SONG, 0 }, { 0x48A9, ROUTINE_EPOCH_SHOW_WAY, 0 }, { 0x48CD, ROUTINE_EPOCH_LEAP_AHEAD, 0 },
    { 0x65B2, ROUTINE_ERA_TILE_MAP, 0 }, { 0x68F4, ROUTINE_ERA_BACKDROP, 0 }, { 0x754D, ROUTINE_PLACE_BELOW, 0 },
    { 0x7575, ROUTINE_PLACE_BELOW_AT_SPOT, 0 }, { 0x7598, ROUTINE_PICK_SPEED, 0 }, { 0x786F, ROUTINE_KEEP_PARTY, 0 },
    { 0x78A1, ROUTINE_IS_ON_SCREEN, 0 }, { 0x7911, ROUTINE_CIRCLE, 0 }, { 0x7957, ROUTINE_START_WINDOW_2, 0 },
    { 0x7981, ROUTINE_SECOND_CIRCLE, 0 }, { 0x79C8, ROUTINE_SPEED_UP_DOWN, 0 }, { 0x79E0, ROUTINE_NUDGE_RIGHT, 0 },
    { 0x7A0C, ROUTINE_PLACE_IN_FIRST_SQUARE, 0 }, { 0x7A31, ROUTINE_PLACE_IN_SECOND_SQUARE, 0 },
    { 0x7A56, ROUTINE_NOISE_START, 0 }, { 0x7AAF, ROUTINE_NOISE_MOVE, 0 }, { 0x7ADA, ROUTINE_NOISE_SHOW, 0 },
    { 0x7AEB, ROUTINE_NOISE_REST, 0 }, { 0x7AFC, ROUTINE_ASK_TILES, 0 }, { 0x7B20, ROUTINE_ASK_LAYER_3, 0 },
    { 0x7B44, ROUTINE_FLAG_A, 0 }, { 0x7B4F, ROUTINE_FLAG_B, 0 }, { 0x7B5A, ROUTINE_ASK_SPRITES, 3 },
    { 0x7BC4, ROUTINE_ASK_FLAG, 0 }, { 0x7BD1, ROUTINE_SONG_PLAYING, 0 }, { 0x7BD8, ROUTINE_MAKE_BLOCK_PATTERN, 0 },
    { 0x7C48, ROUTINE_BYTE_A, 0 }, { 0x7C4F, ROUTINE_BYTE_B, 0 }, { 0x7C56, ROUTINE_SWAY_START, 0 },
    { 0x7C97, ROUTINE_HEAVE_START, 0 }, { 0x7CD8, ROUTINE_SWAY_MOVE, 0 }, { 0x7D5E, ROUTINE_HEAVE_MOVE, 0 }
};
static const Routine far_routines[] = {
    { 0xE000, ROUTINE_START_WINDOW_1, 0 }, { 0xE028, ROUTINE_ASK_SPRITES, 2 }, { 0xE04D, ROUTINE_ASK_COLOURS, 1 },
    { 0xE072, ROUTINE_LIGHT_START, 0 }, { 0xE101, ROUTINE_PLACE_ON_RIM, 0 }, { 0xE170, ROUTINE_GROUND_LIGHT_START, 0 },
    { 0xE1FF, ROUTINE_GROUND_LIGHT_MOVE, 0 }, { 0xE237, ROUTINE_ASK_STORY_NUMBER, 0 }, { 0xE241, ROUTINE_WIPE_START, 0 },
    { 0xE27E, ROUTINE_WIPE_STEP, 0 }, { 0xE2AF, ROUTINE_CLEAR_SHARED, 0 }, { 0xE2B5, ROUTINE_DRIFT_FASTER, 0 },
    { 0xE318, ROUTINE_START_WINDOW_1, 0 }, { 0xE340, ROUTINE_START_WINDOW_2, 0 }, { 0xE368, ROUTINE_FLAT_CIRCLE_1, 0 },
    { 0xE391, ROUTINE_FLAT_CIRCLE_2, 0 }, { 0xE448, ROUTINE_START_WINDOW_1, 0 }, { 0xE470, ROUTINE_START_WINDOW_2, 0 },
    { 0xE498, ROUTINE_LONG_CIRCLE_1, 0 }, { 0xE4BE, ROUTINE_LONG_CIRCLE_2, 0 }, { 0xE568, ROUTINE_LIGHT_MOVE, 0 },
    { 0xE595, ROUTINE_LAYER_1_HEAVE_START, 0 }, { 0xE5C5, ROUTINE_LAYER_1_HEAVE_MOVE, 0 },
    { 0xE63D, ROUTINE_KEEP_SONG_IN_BATTLE, 0 }, { 0xE644, ROUTINE_CHANGE_SONG_IN_BATTLE, 0 }, { 0xE64A, ROUTINE_ASK_SPRITES, 13 },
    { 0xE66F, ROUTINE_ASK_COLOURS, 2 }, { 0xE694, ROUTINE_PLACE_IN_VIEW, 0 }, { 0xE77F, ROUTINE_SPEED_UP_BY_SLOT, 0 },
    { 0xE7FA, ROUTINE_DRAW_WORLD_SMALL, 0 }, { 0xE90F, ROUTINE_GROUND_START, 0 }, { 0xE9F5, ROUTINE_GROUND_DRAW, 0 },
    { 0xEE23, ROUTINE_GROUND_TURN, 0 }, { 0xEE31, ROUTINE_STORY_BYTE, 0 }
};

/* enum WorldObjectKind by the places of their routines */
typedef struct Named { u16 place; u16 number; } Named;
static const Named objects[] = {
    { 0x2F94, OBJECT_MUSIC }, { 0x309E, OBJECT_TRAVEL }, { 0x3264, OBJECT_PLACE_WATCH }, { 0x5628, OBJECT_PLACE_NAME },
    { 0x3404, OBJECT_LEADER }, { 0x3AE2, OBJECT_FOLLOWER }, { 0x42DD, OBJECT_EPOCH }, { 0x495E, OBJECT_EPOCH_SHADOW },
    { 0x49CF, OBJECT_AIR_PLACE_WATCH }, { 0x4CC5, OBJECT_DACTYL }, { 0x504B, OBJECT_DACTYL_SHADOW },
    { 0x5097, OBJECT_WING_DACTYL }, { 0x5494, OBJECT_WING_SHADOW }, { 0x75C3, OBJECT_LAYER_3_DRIFT },
    { 0x75FD, OBJECT_LAYER_3_WAVE_DRIFT }, { 0x7652, OBJECT_LAYER_3_WAVE }, { 0x7702, OBJECT_LAYER_3_SLIDE },
    { 0x7759, OBJECT_LAYER_3_INTERLACE }, { 0x77F2, OBJECT_LAYER_3_SLIDE_FAST }, { 0x7849, OBJECT_LAYER_1_CREEP },
    { 0x67FA, OBJECT_ERA_PARTY }, { 0x683B, OBJECT_ERA_CRAFT }, { 0x68A3, OBJECT_ERA_NAME }
};

/* enum WorldColours by where the program keeps them: the first line of each, how many, the set, and which of its lines it is */
static const struct { u32 first; int count, kind, line; } colour_sets[] = {
    { 0x7EC000, 48, COLOURS_BESIDE, 0 }, { 0x7EC600, 16, COLOURS_OF_ALL, 0 }, { 0x7F8C00, 8, COLOURS_ASKED_FOR, 0 },
    { 0x7F8D00, 8, COLOURS_OF_WORLD, 8 }, { 0xC6F5E0, 3, COLOURS_FIXED, 0 }
};

/* Bytes of the program's memory that are in enum WorldValue. Words: the place of the lower byte. */
static const Named bytes[] = {
    { 0x0000, VALUE_ANSWER }, { 0x0041, VALUE_MAIN }, { 0x0042, VALUE_SUB }, { 0x0043, VALUE_WINDOW_MAIN },
    { 0x0044, VALUE_WINDOW_SUB }, { 0x0047, VALUE_FIXED_BLUE }, { 0x0048, VALUE_FIXED_RED }, { 0x0049, VALUE_FIXED_GREEN },
    { 0x001E, VALUE_MODE }, { 0x00F0, VALUE_BUTTONS }, { 0x00F1, VALUE_OTHER_BUTTONS }, { 0x0102, VALUE_PLACE_X },
    { 0x0103, VALUE_PLACE_Y }, { 0x0104, VALUE_PARTY_WAY }, { 0x027C, VALUE_MAIN_STATE }, { 0x027E, VALUE_TRAVEL_BY },
    { 0x027F, VALUE_TRAVEL_BY_BEFORE }, { 0x028F, VALUE_CRAFT }, { 0x0294, VALUE_EPOCH_STATUS },
    { 0x029E, VALUE_DACTYL_STATUS }, { 0x1B30, VALUE_CHANCE }, { 0x1B43, VALUE_EVENT_OVER }, { 0x1B48, VALUE_MARK },
    { 0x1B58, VALUE_PLACE_NAME }, { 0x1BA6, VALUE_STORY_POINT }, { 0x1BF7, VALUE_STILL }
};
static const Named words[] = {
    { 0x0100, VALUE_PLACE }, { 0x0290, VALUE_EPOCH_X }, { 0x0292, VALUE_EPOCH_Y }, { 0x029F, VALUE_WORLD_OF_EPOCH },
    { 0x02A2, VALUE_AIR_PLACE_X }, { 0x02A4, VALUE_AIR_PLACE_Y }, { 0x02AF, VALUE_CHOSEN_TIME }, { 0x1BF1, VALUE_MOVED_X },
    { 0x1BF3, VALUE_MOVED_Y }, { 0x00E3, VALUE_LAYER_1_COLUMN }, { 0x00E5, VALUE_LAYER_2_COLUMN },
    { 0x00E7, VALUE_LAYER_1_ROW }, { 0x00E9, VALUE_LAYER_2_ROW }, { 0x0920, VALUE_COLOUR }, { 0x0922, VALUE_COLOUR + 1 },
    { 0x0924, VALUE_COLOUR + 2 }, { 0x0926, VALUE_COLOUR + 3 }
};
static const struct { int first, count, number; } runs[] = {
    { 0x1B9B, 11, VALUE_REGION_SONG }, { 0x1BA3, 3, VALUE_PARTY_MEMBER }, { 0x1BA7, 16, VALUE_EVENT_FLAGS }
};

/* The slot's bytes */
enum {
    LOOK = 15, TILE_LOW = 16, TILE_HIGH = 17, X_LOW = 20, X_HIGH = 21, Y_LOW = 24, Y_HIGH = 25, LOOP_BYTE = 30,
    NUMBERS_FROM = 34, NUMBERS = 16, WAY = 40,
    GROUND_TILT = 26, GROUND_SIZE = 36, GROUND_X = 42, GROUND_Y = 44
};

/* a step in the making: `to` may still be the place of another */
typedef struct Step { int command, what, to; s64 x, y; bool to_place; } Step;
typedef struct Steps { Step *p; int n, room; } Steps;
typedef struct Copy { int n[8]; } Copy;
typedef struct Copies { Copy *p; int n, room; } Copies;

/* a command that a script has at a place of its bank */
typedef struct Command { bool found, label, reached; u8 code; u8 data[MOST_BYTES]; } Command;

/* Follows scripts through one bank and turns them into steps. */
typedef struct Script {
    const u8 *stored;                           /* what the bank holds from `first` to `end` */
    int first, end;
    bool engine;                                /* the program's own bank, not a world's */
    bool ground;                                /* some of it is of the tilted ground: those that are `reached` */
    Command *at;                                /* BANK of them */
    Copies *copies;
    Steps *out;
} Script;

static int sign(int byte) { return byte & 0x80 ? byte - 256 : byte; }
static int sign_16(int word) { return word & 0x8000 ? word - 0x10000 : word; }
static int word_of(const Command *c, int n) { return c->data[n] | c->data[n + 1] << 8; }
static int size_of(const Command *c) { return commands[c->code].size; }

static int find_named(const Named *list, int count, int place)
{
    int n;

    for (n = 0; n < count; n++) {
        if (list[n].place == place) {
            return list[n].number;
        }
    }
    return -1;
}

/* ---- following ---- */
static bool is_last(int code) { return code == DO_End || code == DO_Return || code == DO_GoTo; }
static bool shows(int code) { return code == DO_Show || code == DO_Wait || code == DO_Move; }

/* The place of the other step a command names; -1 if it names none. */
static int leads_to(const Command *c, int at)
{
    switch (c->code) {
    case DO_GoTo:
        return word_of(c, 1) + 1;               /* a jump names the byte before */
    case DO_Call: case DO_TakeOver: case DO_StartScript: case DO_StartScriptKept:
        return word_of(c, 1);
    default:
        return commands[c->code].jump ? at + sign(c->data[commands[c->code].jump]) : -1;
    }
}

static Command *place_in(const Script *s, int at)
{
    if (at < s->first || at >= s->end) {
        fail("a world's script goes to %04X", at);
    }
    return &s->at[at];
}

static void follow(Script *s, int start)
{
    Ints todo = { 0 };

    add_int(&todo, start);
    place_in(s, start)->label = true;
    while (todo.n) {
        int at = pop_int(&todo);

        while (!place_in(s, at)->found) {
            Command *c = &s->at[at];
            int target, size;

            c->code = s->stored[at - s->first];
            if (c->code >= CODES) {
                fail("no command %02X at %04X", c->code, at);
            }
            size = size_of(c);
            if (at + size > s->end) {
                fail("a world's script is cut off at %04X", at);
            }
            memcpy(c->data, s->stored + (at - s->first), (size_t)size);
            c->found = true;
            target = leads_to(c, at);
            if (target >= 0) {
                place_in(s, target)->label = true;
                add_int(&todo, target);
            }
            if (is_last(c->code) || (shows(c->code) && c->data[1] == 0)) {
                break;
            }
            at += size;
        }
    }
}

/* Marks what one object does that starts there. */
static void reach(Script *s, int start)
{
    Ints todo = { 0 };

    add_int(&todo, start);
    while (todo.n) {
        int at = pop_int(&todo);

        while (at < BANK && s->at[at].found && !s->at[at].reached) {
            Command *c = &s->at[at];

            c->reached = true;
            if (c->code == DO_GoTo || c->code == DO_Call || commands[c->code].jump) {
                add_int(&todo, leads_to(c, at));
            }
            if (is_last(c->code)) {
                break;
            }
            at += size_of(c);
        }
    }
}

/* ---- names ---- */
/* The value of a byte of the program's memory; *is_word: whether it is a word's lower byte. */
static int of_byte(int place, bool *is_word)
{
    int n, found;

    *is_word = false;
    for (n = 0; n < COUNT(runs); n++) {
        if (runs[n].first <= place && place < runs[n].first + runs[n].count) {
            return runs[n].number + place - runs[n].first;
        }
    }
    found = find_named(words, COUNT(words), place);
    if (found >= 0) {
        *is_word = true;
        return found;
    }
    found = find_named(bytes, COUNT(bytes), place);
    if (found < 0) {
        fail("the byte %04X has no name", place);
    }
    return found;
}

static int byte_named(int place)
{
    bool is_word;

    return of_byte(place, &is_word);
}

static int of_field(const Script *s, int field, int at)
{
    if (s->ground && s->at[at].reached) {
        switch (field) {
        case GROUND_TILT: return VALUE_GROUND_TILT;
        case GROUND_SIZE: return VALUE_GROUND_SIZE;
        case GROUND_X: return VALUE_GROUND_X;
        case GROUND_Y: return VALUE_GROUND_Y;
        default: break;
        }
    }
    if (s->engine && field == WAY) {
        return VALUE_WAY;
    }
    switch (field) {
    case LOOP_BYTE: return VALUE_NUMBER + NUMBERS;
    case X_LOW: return VALUE_X;
    case Y_LOW: return VALUE_Y;
    case TILE_LOW: return VALUE_TILE;
    default: break;
    }
    if (field < NUMBERS_FROM || field >= NUMBERS_FROM + NUMBERS) {
        fail("byte %d of a slot at %04X", field, at);
    }
    return VALUE_NUMBER + field - NUMBERS_FROM;
}

/* Written for the original's machine alone: the flag to send the colours, the sprites' own register, the windows' left
 * edge, which is always the picture's, and what the small world and the rim are read from. */
static bool nothing_left(int place)
{
    switch (place) {
    case 0x003B: case 0x004C: case 0x2101: case 0x0020: case 0x0021: case 0x0026: case 0x0027: case 0x0034: case 0x0036:
        return true;
    default:
        return place >= 0x0010 && place < 0x001B;
    }
}

/* ---- commands ---- */
static void step(const Script *s, int command, int what, int to, s64 x, s64 y)
{
    *ADD(s->out) = (Step){ command, what, to, x, y, false };
}

/* a step that leads to another */
static void step_to(const Script *s, int command, int what, int place, s64 x)
{
    *ADD(s->out) = (Step){ command, what, place, x, 0, true };
}

static void set(const Script *s, int value, int number) { step(s, STEP_SET, value, 0, number, 0); }

static const Routine *routine_of(const Command *c)
{
    const Routine *list = c->code == DO_Run ? routines : far_routines;
    int count = c->code == DO_Run ? COUNT(routines) : COUNT(far_routines), n;

    for (n = 0; n < count; n++) {
        if (list[n].place == word_of(c, 1)) {
            return &list[n];
        }
    }
    fail("no routine %04X", word_of(c, 1));
}

static void run(const Script *s, const Command *c, int given)
{
    const Routine *r = routine_of(c);

    if (r->routine != NOBODY) {
        step(s, STEP_RUN, r->routine, 0, r->given ? r->given : given, 0);
    }
}

static void put_the_tiles(const Script *s, int source, int target, int size)
{
    int asked = source - (0x7F0000 | UNPACKED);

    if (target >= 0x7800) {
        step(s, STEP_PUT_TILES, CELLS_TO_LAYER_3, floor_div(asked, 2), target - 0x7800, size / 2);
    } else if (target >= 0x7000) {
        step(s, STEP_PUT_TILES, TILES_TO_LAYER_3, floor_div(asked, 16), (target - 0x7000) / 8, size / 16);
    } else {                                    /* the flight over the tilted ground has the sprites' tiles at 0x6000 */
        step(s, STEP_PUT_TILES, TILES_TO_SPRITES, floor_div(asked, 32), target % 0x2000 / 16, size / 32);
    }
}

static void colours(const Script *s, const Command *c)
{
    u32 source = (u32)c->data[3] << 16 | (u32)word_of(c, 1);
    int n;

    if (s->engine && c->data[3] == 0x7E) {
        step(s, STEP_COLOURS, c->data[4], floor_div((int)source - 0x7EC000, 32), COLOURS_OF_DIAL, c->data[5]);
        return;
    }
    for (n = 0; n < COUNT(colour_sets); n++) {
        if (colour_sets[n].first <= source && source < colour_sets[n].first + 32 * (u32)colour_sets[n].count) {
            step(s, STEP_COLOURS, c->data[4], colour_sets[n].line + (int)(source - colour_sets[n].first) / 32,
                 colour_sets[n].kind, c->data[5]);
            return;
        }
    }
    fail("no colours at %06X", (unsigned)source);
}

static bool sets_byte(const Command *c) { return c->code == DO_SetByte || c->code == DO_ClearByte; }
static int new_byte(const Command *c) { return c->code == DO_SetByte ? c->data[3] : 0; }

/* A window's bits as the game has them. */
static int window_use(int bits) { return (bits >> 1 & 1) | (bits & 1) << 1 | (bits >> 3 & 1) << 2 | (bits >> 2 & 1) << 3; }

/* All of these give how many commands their steps are for. */
static int set_byte(const Script *s, const Command *const *ahead, int count)
{
    int at = word_of(ahead[0], 1), value = new_byte(ahead[0]), size;

    /* what a routine is given */
    for (size = 1; size <= 2; size++) {
        if (count > size && (ahead[size]->code == DO_Run || ahead[size]->code == DO_RunFar)) {
            int routine = routine_of(ahead[size])->routine;

            if (size == 1 && at == 0x0000 && (routine == ROUTINE_SONG_PLAYING || routine == ROUTINE_BYTE_A
                                              || routine == ROUTINE_BYTE_B || routine == ROUTINE_STORY_BYTE)) {
                run(s, ahead[1], value);
                return 2;
            }
            if (size == 2 && at == 0x0008 && word_of(ahead[1], 1) == 0x0009) {
                int word = value | new_byte(ahead[1]) << 8;

                if (routine == ROUTINE_ASK_TILES || routine == ROUTINE_ASK_LAYER_3) {
                    run(s, ahead[2], word / 3);
                    return 3;
                }
                if (routine == ROUTINE_GROUND_TURN) {
                    run(s, ahead[2], sign_16(word));
                    return 3;
                }
            }
        }
    }
    if (nothing_left(at)) {
        return 1;
    }
    if (find_named(words, COUNT(words), at) >= 0) {
        if (count < 2 || !sets_byte(ahead[1]) || word_of(ahead[1], 1) != at + 1) {
            fail("half a word is set at %04X", at);
        }
        set(s, byte_named(at), value | new_byte(ahead[1]) << 8);
        return 2;
    }

    switch (at) {                               /* the windows and the mathematics */
    case 0x0038:
        set(s, VALUE_WINDOW_USE_1, window_use(value));
        set(s, VALUE_WINDOW_USE_2, window_use(value >> 4));
        break;
    case 0x0039:
        set(s, VALUE_WINDOW_USE_3, window_use(value));
        break;
    case 0x003A:
        set(s, VALUE_WINDOW_USE_SPRITES, window_use(value));
        set(s, VALUE_WINDOW_USE_COLOUR, window_use(value >> 4));
        break;
    case 0x003C:
        set(s, VALUE_WINDOW_ALL, value == 0xFF);
        break;
    case 0x0040:
        set(s, VALUE_WINDOW_JOIN_COLOUR, (value >> 2 & 3) << 4);
        break;
    case 0x0045:
        if (value >> 6) {
            fail("the main screen is made black");
        }
        set(s, VALUE_MATHS_OFF, value >> 4 & 3);
        set(s, VALUE_MATHS_WITH_SUB, value >> 1 & 1);
        break;
    case 0x0046:
        set(s, VALUE_MATHS_SUBTRACT, value >> 7);
        set(s, VALUE_MATHS_HALF, value >> 6 & 1);
        set(s, VALUE_MATHS_LAYERS, value & 0x3F);
        break;
    case 0x0047: case 0x0048: case 0x0049:
        set(s, byte_named(at), value & 0x1F);
        break;
    case 0x004A:
        set(s, VALUE_LINES_1, value >> 1 & 1);
        set(s, VALUE_LINES_2, value >> 2 & 1);
        break;
    default:
        set(s, byte_named(at), value);
    }
    return 1;
}

static int set_field(const Script *s, const Command *const *ahead, int count, int at)
{
    int field = ahead[0]->data[1], value = ahead[0]->code == DO_Set ? ahead[0]->data[2] : 0;

    if (field == TILE_HIGH) {
        set(s, VALUE_UNSORTED, value >> 7);
        return 1;
    }
    if (field == Y_LOW && count > 1 && ahead[1]->code == DO_Set && ahead[1]->data[1] == Y_HIGH) {
        set(s, VALUE_Y, value | ahead[1]->data[2] << 8);
        return 2;
    }
    set(s, of_field(s, field, at), value);
    return 1;
}

static int copy_bytes(const Script *s, const Command *const *ahead, int count)
{
    static const u16 left_place[5][2] = {
        { 0x0105, 0x0100 }, { 0x0106, 0x0101 }, { 0x0107, 0x0102 }, { 0x0108, 0x0103 }, { 0x0109, 0x0104 }
    };
    int pairs = 0, n;

    while (pairs < count && ahead[pairs]->code == DO_CopyByte) {
        pairs++;
    }
    if (word_of(ahead[0], 1) == left_place[0][0] && word_of(ahead[0], 3) == left_place[0][1]) {
        bool whole = pairs >= 5;

        for (n = 2; n < 5 && whole; n++) {
            whole = word_of(ahead[n], 1) == left_place[n][0] && word_of(ahead[n], 3) == left_place[n][1];
        }
        step(s, STEP_RUN, ROUTINE_NOTE_LEFT_PLACE, 0, !whole, 0);
        return whole ? 5 : 2;
    }
    if (pairs < 2 || word_of(ahead[1], 1) != word_of(ahead[0], 1) + 1 || word_of(ahead[1], 3) != word_of(ahead[0], 3) + 1) {
        fail("half a word is copied");
    }
    step(s, STEP_COPY, byte_named(word_of(ahead[0], 1)), byte_named(word_of(ahead[0], 3)), 0, 0);
    return 2;
}

/* IF and the like that ask for a byte of the program's memory */
static void if_byte(const Script *s, const Command *c, int command, int at)
{
    bool is_word;
    int value = of_byte(word_of(c, 1), &is_word), asked = c->data[3];

    if (is_word) {                              /* a world's number, or -1 */
        asked = asked == 0xFF ? 0xFFFF : 0x100 | asked;
    }
    step_to(s, command, value, at + sign(c->data[4]), asked);
}

/* The value of the bit of a slot that a command sets or clears. */
static int bit_named(const Command *c, int at)
{
    if (c->data[1] == LOOK) {
        switch (c->data[2]) {
        case 0x01: return VALUE_IN_FRONT;
        case 0x40: return VALUE_STOPPED;
        case 0x80: return VALUE_ON_MAP;
        default: break;
        }
    } else if (c->data[2] == 0x40) {
        return VALUE_LARGE;
    } else if (c->data[2] == 0x80) {
        return VALUE_UNSORTED;
    }
    fail("bits %02X of a slot at %04X", c->data[2], at);
}

/* The steps for the command there. */
static int convert(const Script *s, const Command *const *ahead, int count, int at)
{
    const Command *c = ahead[0];
    const u8 *d = c->data;
    int n;

    switch (c->code) {
    case DO_ClearByte: case DO_SetByte:
        return set_byte(s, ahead, count);
    case DO_Clear: case DO_Set:
        return set_field(s, ahead, count, at);
    case DO_CopyByte:
        return copy_bytes(s, ahead, count);
    case DO_End:
        step(s, STEP_END, 0, 0, 0, 0);
        break;
    case DO_Reset:
        step(s, STEP_RESET, 0, 0, 0, 0);
        break;
    case DO_Palette:
        step(s, STEP_SET_PALETTE, d[1] >> 1, 0, 0, 0);
        break;
    case DO_Depth:
        step(s, STEP_SET_DEPTH, d[1] >> 4 & 3, d[1] >> 7, d[1] & 1, 0);
        break;
    case DO_Upload:
        put_the_tiles(s, d[3] << 16 | word_of(c, 1), word_of(c, 4), word_of(c, 8) * 32);
        break;
    case DO_SendTiles:
        put_the_tiles(s, d[1] << 16 | word_of(c, 2), word_of(c, 4), word_of(c, 6));
        break;
    case DO_Colours:
        colours(s, c);
        break;
    case DO_OpenMap:
        step(s, STEP_OPEN_MAP, d[2] >> 1, word_of(c, 1) & 0x1FF, d[3], d[4]);
        break;
    case DO_SetTile:
        step(s, STEP_SET_TILE, d[1] - 1, d[4], d[2], d[3]);
        break;
    case DO_CopyTiles:
        *ADD(s->copies) = (Copy){ { d[1] - 1, d[2], d[3], d[4] - 1, d[5], d[6], d[7], d[8] } };
        step(s, STEP_COPY_TILES, 0, s->copies->n - 1, 0, 0);
        break;
    case DO_TakeOver:
        step_to(s, STEP_TAKE_OVER, d[3], word_of(c, 1), 0);
        break;
    case DO_StartScript:
        step_to(s, STEP_START_SCRIPT, 0, word_of(c, 1), 0);
        break;
    case DO_StartScriptKept:
        step_to(s, STEP_START_SCRIPT_KEPT, 0, word_of(c, 1), 0);
        break;
    case DO_StartObject:
        n = find_named(objects, COUNT(objects), word_of(c, 1));
        if (n < 0) {
            fail("no object %04X", word_of(c, 1));
        }
        step(s, STEP_START_OBJECT, n, 0, 0, 0);
        break;
    case DO_Up: case DO_Down: case DO_Add: case DO_Take:
        n = c->code == DO_Up || c->code == DO_Down ? 1 : d[2];
        step(s, STEP_ADD, of_field(s, d[1], at), 0, c->code == DO_Down || c->code == DO_Take ? -n : n, 0);
        break;
    case DO_SetBits: case DO_ClearBits:
        set(s, bit_named(c, at), c->code == DO_SetBits);
        break;
    case DO_UpByte: case DO_DownByte: case DO_AddByte: case DO_TakeByte:
        if (!nothing_left(word_of(c, 1))) {
            n = c->code == DO_UpByte || c->code == DO_DownByte ? 1 : d[3];
            step(s, STEP_ADD, byte_named(word_of(c, 1)), 0, c->code == DO_DownByte || c->code == DO_TakeByte ? -n : n, 0);
        }
        break;
    case DO_SetByteBits: case DO_ClearByteBits:
        if (nothing_left(word_of(c, 1))) {
            break;
        }
        if (word_of(c, 1) == 0x004A) {
            if (d[3] >> 1 & 1) {
                set(s, VALUE_LINES_1, c->code == DO_SetByteBits);
            }
            if (d[3] >> 2 & 1) {
                set(s, VALUE_LINES_2, c->code == DO_SetByteBits);
            }
            break;
        }
        step(s, c->code == DO_SetByteBits ? STEP_SET_BITS : STEP_CLEAR_BITS, byte_named(word_of(c, 1)), 0, d[3], 0);
        break;
    case DO_CopyOut:
        if (d[1] != X_HIGH && d[1] != Y_HIGH) {
            step(s, STEP_COPY, byte_named(word_of(c, 2)), of_field(s, d[1], at), 0, 0);
        }
        break;
    case DO_CopyIn:
        step(s, STEP_COPY, of_field(s, d[1], at), byte_named(word_of(c, 2)), 0, 0);
        break;
    case DO_GoTo:
        step_to(s, STEP_GO_TO, 0, word_of(c, 1) + 1, 0);
        break;
    case DO_Loop:
        step_to(s, STEP_LOOP, of_field(s, d[1], at), at + sign(d[2]), 0);
        break;
    case DO_IfZero: case DO_IfNotZero:
        step_to(s, c->code == DO_IfZero ? STEP_IF : STEP_IF_NOT, of_field(s, d[1], at), at + sign(d[2]), 0);
        break;
    case DO_If: case DO_IfNot: case DO_IfBits:
        step_to(s, c->code == DO_If ? STEP_IF : c->code == DO_IfNot ? STEP_IF_NOT : STEP_IF_BITS, of_field(s, d[1], at),
                at + sign(d[3]), d[2]);
        break;
    case DO_IfByteZero: case DO_IfByteNotZero:
        step_to(s, c->code == DO_IfByteZero ? STEP_IF : STEP_IF_NOT, byte_named(word_of(c, 1)), at + sign(d[3]), 0);
        break;
    case DO_IfByte:
        if_byte(s, c, STEP_IF, at);
        break;
    case DO_IfByteNot:
        if_byte(s, c, STEP_IF_NOT, at);
        break;
    case DO_IfByteBits:
        if_byte(s, c, STEP_IF_BITS, at);
        break;
    case DO_IfNoByteBits:
        if_byte(s, c, STEP_IF_NO_BITS, at);
        break;
    case DO_IfByteBelow:
        if_byte(s, c, STEP_IF_BELOW, at);
        break;
    case DO_IfByteFrom:
        if_byte(s, c, STEP_IF_FROM, at);
        break;
    case DO_Call:
        step_to(s, STEP_CALL, 0, word_of(c, 1), 0);
        break;
    case DO_Return:
        step(s, STEP_RETURN, 0, 0, 0, 0);
        break;
    case DO_FadeOut: case DO_FadeIn:
        step(s, c->code == DO_FadeOut ? STEP_FADE_OUT : STEP_FADE_IN, 0, 0, d[1], 0);
        break;
    case DO_IntoBlocks: case DO_FromBlocks:
        step(s, c->code == DO_IntoBlocks ? STEP_INTO_BLOCKS : STEP_FROM_BLOCKS, d[1], 0, d[2], 0);
        break;
    case DO_SetPlace:
        step(s, STEP_SET_PLACE, 0, 0, sign_16(word_of(c, 1)), sign_16(word_of(c, 3)));
        break;
    case DO_SpeedAcross: case DO_SpeedDown:
        step(s, c->code == DO_SpeedAcross ? STEP_SPEED_ACROSS : STEP_SPEED_DOWN, 0, 0, (s32)le32(d + 1), 0);
        break;
    case DO_SetPicture:
        step(s, STEP_SET_PICTURE, d[1], 0, 0, 0);
        break;
    case DO_Move:
        step(s, STEP_MOVE, 0, 0, d[1], 0);
        break;
    case DO_Show:
        step(s, STEP_SHOW, 0, 0, d[1], 0);
        break;
    case DO_Wait:
        step(s, STEP_WAIT, 0, 0, d[1], 0);
        break;
    case DO_ScrollMap:
        step(s, STEP_SCROLL_MAP, 0, 0, d[1], 0);
        break;
    case DO_ScrollLayer:
        step(s, STEP_SCROLL_LAYER, d[1] - 1, 0, d[2], 0);
        break;
    case DO_DrawLayer:
        step(s, STEP_DRAW_LAYER, d[1] - 1, 0, 0, 0);
        break;
    case DO_GoAcross: case DO_GoDown:
        step(s, c->code == DO_GoAcross ? STEP_GO_ACROSS : STEP_GO_DOWN, d[3], d[4], word_of(c, 1), 0);
        break;
    case DO_PlaceOn: case DO_PlaceOff:
        if (d[1] > LIST_EVENTS) {
            fail("no list of places %d", d[1]);
        }
        step(s, c->code == DO_PlaceOn ? STEP_PLACE_ON : STEP_PLACE_OFF, d[1], d[2], 0, 0);
        break;
    case DO_Sound: case DO_SoundOther:
        step(s, STEP_SOUND, c->code == DO_Sound ? 0x18 : 0x19, 0, word_of(c, 1), 0);
        break;
    case DO_SoundAny:
        step(s, STEP_SOUND, d[1], 0, d[2] | d[3] << 8 | d[4] << 16, 0);
        break;
    case DO_Song: case DO_SongIfFree:
        step(s, STEP_SONG, d[1], c->code == DO_SongIfFree, 0, 0);
        break;
    case DO_Run: case DO_RunFar:
        run(s, c, 0);
        break;
    default:
        fail("command %02X at %04X is used by no script", c->code, at);
    }
    return 1;
}

/* All that was found, as steps behind those that are there. The place of each command: the number of its first step. */
static Map make_steps(const Script *s)
{
    Ints places = { 0 };
    Map begins = { 0 };
    int first = s->out->n, at, i = 0;

    for (at = 0; at < BANK; at++) {
        if (s->at[at].found) {
            add_int(&places, at);
        }
    }
    while (i < places.n) {
        const Command *ahead[MOST_AHEAD] = { &s->at[places.p[i]] }, *last;
        int count = 1, used;

        /* as many as follow each other with nobody coming in between */
        while (count < MOST_AHEAD && i + count < places.n) {
            int later = places.p[i + count];

            if (s->at[later].label || later != places.p[i + count - 1] + size_of(ahead[count - 1])) {
                break;
            }
            ahead[count++] = &s->at[later];
        }
        map_put(&begins, places.p[i], s->out->n);
        used = convert(s, ahead, count, places.p[i]);
        i += used;
        last = &s->at[places.p[i - 1]];
        if (!is_last(last->code) && !(shows(last->code) && last->data[1] == 0)
            && (i == places.n || places.p[i] != places.p[i - 1] + size_of(last))) {
            fail("a script goes on into nothing at %04X", places.p[i - 1] + size_of(last));
        }
    }
    for (i = first; i < s->out->n; i++) {
        Step *made = &s->out->p[i];

        if (made->to_place) {
            const s64 *begin = map_find(&begins, made->to);

            if (begin == NULL) {
                fail("no step begins at %04X", made->to);
            }
            made->to = (int)*begin;
        }
    }
    return begins;
}

static int begin_of(const Map *begins, int place)
{
    const s64 *begin = map_find(begins, place);

    if (begin == NULL) {
        fail("no script begins at %04X", place);
    }
    return (int)*begin;
}

/* The steps of all, and where each script of the lists begins. */
static void scripts(const Rom *rom, Pack *pack)
{
    Steps steps = { 0 };
    Copies copies = { 0 };
    Ints first_steps = { 0 }, event_scripts = { 0 }, engine_steps = { 0 };
    Command *at = NEW(Command, BANK);
    Script script = { .copies = &copies, .out = &steps, .at = at };
    Bytes b = { 0 }, copy_records = { 0 };
    Map begins;
    int world, n, k;

    for (world = 0; world < WORLDS; world++) {
        u32 record = 0xC60000 | (u32)rom_u16(rom, RECORDS + 2 * (u32)world);
        Bytes places = rom_unpack(rom, rom_u24(rom, PLACES + 3 * (u32)rom_u8(rom, record + RECORD_PLACES)), NULL);
        Bytes stored = rom_unpack(rom, rom_u24(rom, SCRIPTS + 3 * (u32)rom_u8(rom, record + RECORD_SCRIPTS)), NULL);
        static const u8 sizes[3] = { 7, 3, 3 };
        size_t list = 0;
        Ints events = { 0 };

        put_zeros(&places, 1);                  /* (room behind the end) */
        for (n = 0; n < COUNT(sizes) && list < places.n; n++) {
            list += 1 + (size_t)places.p[list] * sizes[n];
        }
        if (list >= places.n || list + 1 + 2 * (size_t)places.p[list] > places.n - 1) {
            fail("the places of world %d are cut off", world);
        }
        for (n = 0; n < places.p[list]; n++) {
            add_int(&events, (int)le16(places.p + list + 1 + 2 * n));
        }
        memset(at, 0, BANK * sizeof *at);
        script.stored = stored.p;
        script.first = FIRST_STORED;
        script.end = MIN(FIRST_STORED + (int)stored.n, BANK);
        follow(&script, FIRST_STORED);
        for (n = 0; n < events.n; n++) {
            if (events.p[n]) {
                follow(&script, events.p[n]);
            }
        }
        script.ground = world == 0;
        if (script.ground) {
            reach(&script, GROUND_SCRIPT);
        }
        begins = make_steps(&script);
        add_int(&first_steps, begin_of(&begins, FIRST_STORED));
        for (n = 0; n < 2; n++) {               /* so many at most */
            add_int(&event_scripts, n < events.n && events.p[n] ? begin_of(&begins, events.p[n]) : NO_WORLD_STEP);
        }
    }

    memset(at, 0, BANK * sizeof *at);
    script.stored = rom_bytes(rom, ENGINE_BANK << 16, BANK);
    script.first = 0;
    script.end = BANK;
    script.ground = false;
    script.engine = true;
    for (n = 0; n < COUNT(engine_scripts); n++) {
        follow(&script, engine_scripts[n]);
    }
    begins = make_steps(&script);
    for (n = 0; n < WORLD_ENGINE_SCRIPTS; n++) {
        add_int(&engine_steps, begin_of(&begins, engine_scripts[n]));
    }

    for (n = 0; n < steps.n; n++) {
        put_u8(&b, steps.p[n].command);
        put_u8(&b, steps.p[n].what);
        put_u16(&b, steps.p[n].to);
        put_u32(&b, steps.p[n].x);
        put_u32(&b, steps.p[n].y);
    }
    pack_bytes(pack, "world_steps", &b, 12);
    pack_u16(pack, "world_first_steps", first_steps.p, first_steps.n);
    b = (Bytes){ 0 };
    for (n = 0; n < event_scripts.n; n++) {
        put_u16(&b, event_scripts.p[n]);
    }
    pack_bytes(pack, "world_event_scripts", &b, 4);
    pack_u16(pack, "world_engine_scripts", engine_steps.p, engine_steps.n);
    for (n = 0; n < copies.n; n++) {
        for (k = 0; k < 8; k++) {
            put_u8(&copy_records, copies.p[n].n[k]);
        }
    }
    pack_bytes(pack, "world_tile_copies", &copy_records, 8);
}

/* ---- pictures ---- */
enum { FIELD_CLEAR, FIELD_UP, FIELD_DOWN, GO_BACK, SHOW, NOTHING, SEND, OVER, PICTURE_CODES };
static const u8 picture_bytes[PICTURE_CODES] = { 2, 2, 2, 2, 4, 2, 8, 1 };
enum { KEPT_TILES = 0x7EC800 };

/* a step in the making: one that goes to another has its place for `to` */
typedef struct PictureStep { u32 at; int kind, count; u32 to; int x; } PictureStep;
typedef struct PictureSteps { PictureStep *p; int n, room; } PictureSteps;

static void put_part(Bytes *parts, int x, int y, int word)
{
    put_u8(parts, x);
    put_u8(parts, y);
    put_u8(parts, word >> 14 & 1);
    put_u8(parts, word >> 15);
    put_u16(parts, word & 0x1FF);
}

/* The number of the picture at a place, whose parts are written down when it comes the first time. */
static u32 picture_number(const Rom *rom, u32 place, Map *drawn, Bytes *rows, Bytes *parts)
{
    const s64 *there = map_find(drawn, place);
    int count, n;

    if (there != NULL) {
        return (u32)*there;
    }
    count = rom_u8(rom, place);
    put_u16(rows, (int)(parts->n / 6));
    put_u16(rows, count);
    for (n = 0; n < count; n++) {
        const u8 *part = rom_bytes(rom, place + 1 + 4 * (u32)n, 4);
        int tile = (int)le16(part + 2);

        if (tile & 0x3E00) {
            fail("a part of the picture at %06X has colours of its own", (unsigned)place);
        }
        put_part(parts, (s8)part[0], (s8)part[1], tile);
    }
    map_put(drawn, place, drawn->n);
    return (u32)(drawn->n - 1);
}

static PictureStep picture_step(const Rom *rom, u32 at, Map *drawn, Bytes *rows, Bytes *parts, bool *ends)
{
    const u8 *data = rom_bytes(rom, at, 8);

    *ends = false;
    switch (data[0]) {
    case SHOW:
        *ends = data[3] == 0;
        return (PictureStep){ at, PICTURE_SHOW, 0, picture_number(rom, (at & 0xFF0000) | le16(data + 1), drawn, rows, parts),
                              data[3] };
    case NOTHING:
        return (PictureStep){ at, PICTURE_NOTHING, 0, 0, data[1] };
    case GO_BACK: case OVER:
        *ends = true;
        if (data[0] == GO_BACK && data[1] & 0x80) {
            return (PictureStep){ at, PICTURE_GO_TO, 0, at + (u32)sign(data[1]), 0 };
        }
        return (PictureStep){ at, PICTURE_END, 0, 0, 0 };
    case FIELD_CLEAR: case FIELD_UP: case FIELD_DOWN:
        return (PictureStep){ at, data[0] == FIELD_CLEAR ? PICTURE_CLEAR : PICTURE_ADD, 0,
                              VALUE_NUMBER + (u32)data[1] - NUMBERS_FROM,
                              data[0] == FIELD_CLEAR ? 0 : data[0] == FIELD_UP ? 1 : 0xFFFF };
    default:
        if (data[0] >= PICTURE_CODES) {
            fail("no command %02X in the picture script at %06X", data[0], (unsigned)at);
        }
        return (PictureStep){ at, PICTURE_PUT_TILES, (int)le16(data + 6) / 32,
                              ((u32)data[1] << 16 | le16(data + 2)) / 32 - KEPT_TILES / 32, (int)le16(data + 4) / 16 };
    }
}

static void pictures(const Rom *rom, Pack *pack)
{
    Ints first = { 0 };
    Map place_of = { 0 }, drawn = { 0 };        /* the number of a place's step; the number of a place's picture */
    PictureSteps steps = { 0 };
    Bytes b = { 0 }, rows = { 0 }, parts = { 0 };
    u32 starts[WORLD_PICTURES + 2], names = VER(rom, 0xC257C7, 0xC257D0);
    int n;

    for (n = 0; n < WORLD_PICTURES; n++) {
        starts[n] = PICTURE_BANK << 16 | (u32)rom_u16(rom, PICTURE_LIST + 2 * (u32)n);
    }
    starts[WORLD_PICTURES] = VER(rom, 0xC26A18, 0xC2696C);
    starts[WORLD_PICTURES + 1] = VER(rom, 0xC26A20, 0xC26974);
    for (n = 0; n < COUNT(starts); n++) {
        u32 at = starts[n];
        bool ends = false;

        while (map_find(&place_of, at) == NULL) {
            PictureStep made = picture_step(rom, at, &drawn, &rows, &parts, &ends);

            map_put(&place_of, at, steps.n);
            *ADD(&steps) = made;
            if (ends) {
                break;
            }
            at += picture_bytes[rom_u8(rom, at)];
        }
        if (!ends && at != starts[n]) {         /* it runs on into one that is there */
            *ADD(&steps) = (PictureStep){ 0, PICTURE_GO_TO, 0, at, 0 };
        }
        add_int(&first, (int)*map_find(&place_of, starts[n]));
    }

    add_int(&first, steps.n);
    for (n = 0; n < steps.n; n++) {
        const PictureStep *s = &steps.p[n];
        u32 to = s->to;

        if (s->kind == PICTURE_GO_TO) {
            const s64 *there = map_find(&place_of, to);

            if (there == NULL) {
                fail("a picture script goes back to %06X", (unsigned)to);
            }
            to = (u32)*there;
        }
        put_u8(&b, s->kind);
        put_u8(&b, s->count);
        put_u16(&b, (int)to);
        put_u16(&b, s->x);
    }
    put_u8(&b, PICTURE_SHOW);                   /* the sign with a place's name */
    put_u8(&b, 0);
    put_u16(&b, drawn.n);
    put_u16(&b, 0);
    put_u16(&rows, (int)(parts.n / 6));
    put_u16(&rows, NAME_PART_COUNT);
    for (n = 0; n < NAME_PART_COUNT; n++) {
        const u8 *part = rom_bytes(rom, names + 4 * (u32)n, 4);

        put_part(&parts, (s8)part[0], (s8)part[1], (int)le16(part + 2) & 0x1FF);
    }
    pack_u16(pack, "world_picture_scripts", first.p, first.n);
    pack_bytes(pack, "world_picture_steps", &b, 6);
    pack_bytes(pack, "world_pictures", &rows, 4);
    pack_bytes(pack, "world_parts", &parts, 6);
}

void build_world_script(const Rom *rom, Pack *pack)
{
    pictures(rom, pack);
    if (!rom->jp) {
        scripts(rom, pack);
    }
}
