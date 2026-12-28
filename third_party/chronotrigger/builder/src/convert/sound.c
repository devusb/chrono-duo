/* sound.c: songs and effects as events, and the instruments as 16-bit sound. */
#include "base.h"

/* The kinds of an event, in the order of SoundEventKind (src/data/sound_tables.h). */
enum {
    NOTE, TIE, REST, END, VOLUME, VOLUME_FADE, PAN, PAN_FADE, SLIDE, VIBRATO, VIBRATO_OFF, TREMOLO, TREMOLO_OFF, PAN_LOOP,
    PAN_LOOP_OFF, NOISE_RATE, NOISE_RATE_STEP, NOISE, PITCH_MOD, ECHO, OCTAVE, OCTAVE_STEP, TRANSPOSE, TRANSPOSE_STEP, DETUNE,
    INSTRUMENT, ATTACK, DECAY, SUSTAIN_LEVEL, SUSTAIN_RATE, ENVELOPE_RESET, LOOP_START, LOOP_END, SLUR_ON, SLUR_OFF, ROLL_ON,
    ROLL_OFF, LENGTH, EFFECT_TRACK, TEMPO, TEMPO_FADE, ECHO_VOLUME, ECHO_VOLUME_FADE, SONG_VOLUME, JUMP_ON_PASS, JUMP,
    ECHO_FEEDBACK, ECHO_FILTER, MARK, JUMP_AT_LEVEL, PERCUSSION, EXPRESSION
};
enum { EVENT_BYTES = 12, SONG_BYTES = 132, EFFECT_BYTES = 12, INSTRUMENT_BYTES = 20 };  /* SoundEvent, SoundSong and so on */
static const u32 no_track = 0xFFFFFFFFu;

enum {
    LENGTHS = 14,                               /* a note's byte is its semitone times this and its length */
    FIRST_TIE = 0xA8, FIRST_REST = 0xB6, FIRST_COMMAND = 0xC4,
    SEMITONES = 12,                             /* an octave is kept as so many */
    NOISE_RATES = 32                            /* a noise's byte from here on is a change of the rate there is */
};

/* A command's kind and what its bytes are: t ticks, v value, r rate, L the depth and shape of a vibrato or tremolo, a a
 * place in the song (two bytes), e an effect whose first or second track goes on. Without them: the value itself. */
static const struct { u8 kind; const char *layout; u8 value; } commands[0x100 - FIRST_COMMAND] = {
#define AT(code) [(code) - FIRST_COMMAND]
    AT(0xC4) = { VOLUME, "v", 0 }, AT(0xC5) = { VOLUME_FADE, "tv", 0 }, AT(0xC6) = { PAN, "v", 0 },
    AT(0xC7) = { PAN_FADE, "tv", 0 }, AT(0xC8) = { SLIDE, "tv", 0 }, AT(0xC9) = { VIBRATO, "trL", 0 },
    AT(0xCA) = { VIBRATO_OFF, "", 0 }, AT(0xCB) = { TREMOLO, "trL", 0 }, AT(0xCC) = { TREMOLO_OFF, "", 0 },
    AT(0xCD) = { PAN_LOOP, "tv", 0 }, AT(0xCE) = { PAN_LOOP_OFF, "", 0 }, AT(0xCF) = { NOISE_RATE, "v", 0 },
    AT(0xD0) = { NOISE, "", 1 }, AT(0xD1) = { NOISE, "", 0 }, AT(0xD2) = { PITCH_MOD, "", 1 }, AT(0xD3) = { PITCH_MOD, "", 0 },
    AT(0xD4) = { ECHO, "", 1 }, AT(0xD5) = { ECHO, "", 0 }, AT(0xD6) = { OCTAVE, "v", 0 },
    AT(0xD7) = { OCTAVE_STEP, "", SEMITONES }, AT(0xD8) = { OCTAVE_STEP, "", 0x100 - SEMITONES },
    AT(0xD9) = { TRANSPOSE, "v", 0 }, AT(0xDA) = { TRANSPOSE_STEP, "v", 0 }, AT(0xDB) = { DETUNE, "v", 0 },
    AT(0xDC) = { INSTRUMENT, "v", 0 }, AT(0xDD) = { ATTACK, "v", 0 }, AT(0xDE) = { DECAY, "v", 0 },
    AT(0xDF) = { SUSTAIN_LEVEL, "v", 0 }, AT(0xE0) = { SUSTAIN_RATE, "v", 0 }, AT(0xE1) = { ENVELOPE_RESET, "", 0 },
    AT(0xE2) = { LOOP_START, "v", 0 }, AT(0xE3) = { LOOP_END, "", 0 }, AT(0xE4) = { SLUR_ON, "", 0 },
    AT(0xE5) = { SLUR_OFF, "", 0 }, AT(0xE6) = { ROLL_ON, "", 0 }, AT(0xE7) = { ROLL_OFF, "", 0 },
    AT(0xE8) = { LENGTH, "t", 0 },
    AT(0xE9) = { EFFECT_TRACK, "e", 0 }, AT(0xEA) = { EFFECT_TRACK, "e", 0 }, AT(0xEB) = { END, "", 0 },
    AT(0xEC) = { END, "", 0 }, AT(0xED) = { END, "", 0 }, AT(0xEE) = { END, "", 0 }, AT(0xEF) = { END, "", 0 },
    AT(0xF0) = { TEMPO, "v", 0 },
    AT(0xF1) = { TEMPO_FADE, "tv", 0 }, AT(0xF2) = { ECHO_VOLUME, "v", 0 }, AT(0xF3) = { ECHO_VOLUME_FADE, "tv", 0 },
    AT(0xF4) = { SONG_VOLUME, "v", 0 }, AT(0xF5) = { JUMP_ON_PASS, "va", 0 }, AT(0xF6) = { JUMP, "a", 0 },
    AT(0xF7) = { ECHO_FEEDBACK, "tv", 0 }, AT(0xF8) = { ECHO_FILTER, "tv", 0 }, AT(0xF9) = { MARK, "v", 0 },
    AT(0xFA) = { JUMP_AT_LEVEL, "va", 0 }, AT(0xFB) = { PERCUSSION, "", 1 }, AT(0xFC) = { PERCUSSION, "", 0 },
    AT(0xFD) = { EXPRESSION, "v", 0 }, AT(0xFE) = { END, "", 0 }, AT(0xFF) = { END, "", 0 },
#undef AT
};

/* The parts the sound program was made of: each has its length in front. Their places in the sound memory are what the
 * effects' own addresses are counted from. */
typedef struct Places { u32 us, jp; } Places;
static const Places program_place = { 0xC724C3, 0xC72431 }, effect_sets[] = { { 0xC74309, 0xC74277 }, { 0xC75B0B, 0xC75A79 } };
static const Places fixed_samples = { 0xC740B4, 0xC74022 }, fixed_places = { 0xC742B7, 0xC74225 };
static const Places fixed_envelopes = { 0xC742DD, 0xC7424B }, fixed_tunings = { 0xC742F3, 0xC74261 };
enum {
    PROGRAM_AT = 0x0200, EFFECTS_AT = 0x2F00, FIXED_SAMPLES_AT = 0x4700,
    NOTE_PITCHES_AT = 0x1D6D, VIBRATO_RANGES_AT = 0x1D87, ECHO_FILTERS_AT = 0x1D93, NOTE_LENGTHS_AT = 0x1DB3,
    PULSE_WAVE_AT = 0x1DC2, PULSE_WAVE_BYTES = 45, PULSE_WAVE_LOOP = 9,
    EFFECTS_OF_A_SET = 256, VIBRATO_RANGES = 12
};
static const u8 pulse_wave_tuning[] = { 0xE1, 0x00 }, pulse_wave_envelope[] = { 0xFF, 0xE0 };   /* (from the program) */

/* The songs and what they play. */
static const Places short_songs = { 0xC70A98, 0xC70A98 }, song_count = { 0xC70AE9, 0xC70AE9 };
static const Places song_places = { 0xC70D18, 0xC70D18 }, song_samples = { 0xC70E11, 0xC70E0B };
static const Places song_settings = { 0xC7241D, 0xC7238F }, drum_kits = { 0xC71871, 0xC7182B };
enum {
    SAMPLE_PLACES = 0xC70AEA, SAMPLE_LOOPS = 0xC70BA4, SAMPLE_TUNINGS = 0xC70C20, SAMPLE_ENVELOPES = 0xC70C9C,
    SAMPLES = 62, FIXED_INSTRUMENTS = 9,
    TRACKS_OF_A_SONG = 16, SAMPLES_OF_A_SONG = 16, DRUMS = 12,
    SONG_HEADER = 36,                           /* where it was written for, the end, two sets of eight tracks */
    BLOCK_BYTES = 9, BLOCK_VALUES = 16,
    MOST_PASSES = 1000                          /* of a loop, until it comes round to where it was */
};

/* Bytes of the cartridge, their number known. */
typedef struct Data { const u8 *p; int n; } Data;

static int byte_at(Data data, int at)
{
    if (at < 0 || at >= data.n) {
        fail("the sound has nothing at %04X", (unsigned)at);
    }
    return data.p[at];
}

static int word_at(Data data, int at)
{
    return byte_at(data, at) | byte_at(data, at + 1) << 8;
}

static const u8 *bytes_at(Data data, int at, int count)
{
    if (at < 0 || count < 0 || at + count > data.n) {
        fail("the sound has no %d bytes at %04X", count, (unsigned)at);
    }
    return data.p + at;
}

static u32 place_of(const Rom *rom, Places places)
{
    return VER(rom, places.us, places.jp);
}

static Data block_with_length(const Rom *rom, u32 place)
{
    int size = rom_u16(rom, place);

    return (Data){ rom_bytes(rom, place + 2, (size_t)size), size };
}

/* ---- the events ---- */

/* `to`: the event it leads to, or, while the tracks are followed, the place, NOWHERE for none. */
typedef struct Event { int to; u8 kind, value, ticks, rate, shape; u8 size; } Event;
enum { NOWHERE = -1, BYTES = 0x10000 };

/* All events, one song or set of effects after the other. The first is an end. */
typedef struct Tracks {
    const u8 *lengths;
    struct { Event *p; int n, room; } rows;
    int *number;                                /* of the song or set that was followed last, by place: its event, and one */
    int base;
} Tracks;

/* For a set of effects: where each one's two tracks begin. */
typedef struct Effects { int named[EFFECTS_OF_A_SET * 2]; } Effects;

/* What a value byte means where the event holds something plainer: a pan and an expression are doubled, a loop is played
 * once more than its byte says unless that is 0, and the rest have bits without a meaning. */
static int value_of(int kind, int v)
{
    switch (kind) {
    case VOLUME:
    case VOLUME_FADE:
        return v & 0x7F;
    case PAN:
    case PAN_FADE:
    case EXPRESSION:
        return v * 2 & 0xFF;
    case OCTAVE:
        return v * SEMITONES & 0xFF;
    case ATTACK:
    case MARK:
    case JUMP_AT_LEVEL:
        return v & 0x0F;
    case DECAY:
    case SUSTAIN_LEVEL:
        return v & 7;
    case SUSTAIN_RATE:
        return v & 0x1F;
    case LOOP_START:
        return v ? (v + 1) & 0xFF : 0;
    case TEMPO:
    case TEMPO_FADE:
        /* The driver counts 5.25 ms a step where the songs' tempos were written for 4.875, and adds 20/256 for it. The
         * fastest come out over 255 and start again from the slowest. */
        return (v + (v * 20 >> 8)) & 0xFF;
    case ECHO_FILTER:
        return v & 3;
    default:
        return v;
    }
}

static int offset(const Tracks *t, int place)
{
    return (place - t->base) & 0xFFFF;
}

/* The event at a place, with how many bytes it takes and the place it leads to. */
static Event event(const Tracks *t, Data data, int at, const Effects *effects)
{
    int code = byte_at(data, at), size = 1;
    Event e = { NOWHERE, 0, 0, 0, 0, 0, 0 };
    const char *part;

    if (code < FIRST_COMMAND) {
        e.kind = code < FIRST_TIE ? NOTE : code < FIRST_REST ? TIE : REST;
        e.value = (u8)(e.kind == NOTE ? code / LENGTHS : 0);
        e.ticks = t->lengths[code % LENGTHS];
        e.size = 1;
        return e;
    }
    e.kind = commands[code - FIRST_COMMAND].kind;
    e.value = commands[code - FIRST_COMMAND].value;
    for (part = commands[code - FIRST_COMMAND].layout; *part; part++) {
        int byte = byte_at(data, at + size++), place;

        switch (*part) {
        case 'a':
            e.to = offset(t, byte | byte_at(data, at + size++) << 8);
            break;
        case 'e':
            if (effects == NULL) {
                fail("a song goes on as an effect");
            }
            place = effects->named[byte * 2 + (code == 0xEA)];
            if (place >> 8) {
                e.to = offset(t, place);
            } else {
                e.kind = END;                   /* it goes on with nothing: that is its end */
            }
            break;
        case 'L':
            e.value = (u8)(byte ? (byte & 0x3F) + 1 : 0);       /* 0 as a whole: none */
            e.shape = byte >= 0xC0 ? 2 : byte >= 0x80 ? 1 : 0;
            break;
        case 'v':
            e.value = (u8)value_of(e.kind, byte);
            break;
        case 't':
            e.ticks = (u8)byte;
            break;
        default:
            e.rate = (u8)byte;
            break;
        }
    }
    if (e.kind == NOISE_RATE && e.value >= NOISE_RATES) {
        e.kind = NOISE_RATE_STEP;
        e.value %= NOISE_RATES;
    }
    e.size = (u8)size;
    return e;
}

static bool last_of_track(int kind)
{
    return kind == END || kind == JUMP || kind == EFFECT_TRACK;
}

/* Follows the tracks from `starts` through every jump. `base` is the place of the first byte of `data` as its own jumps
 * count places, which start again from 0 after 0xFFFF. Afterwards number_of() gives the event at a place. */
static void add_tracks(Tracks *t, Data data, int base, const int *starts, int count, const Effects *effects)
{
    size_t m;
    Event *found;
    Ints to_do = { 0 };
    int n, at, before = -1, first = t->rows.n, events = 0;

    /* room for all of them now: what the list takes must outlast the rest */
    while (t->rows.room - t->rows.n < BYTES) {
        int there = t->rows.n;

        t->rows.n = t->rows.room;
        ADD(&t->rows);
        t->rows.n = there;
    }
    m = mark();
    found = NEW(Event, BYTES);
    t->base = base;
    memset(t->number, 0, BYTES * sizeof *t->number);
    for (n = 0; n < count; n++) {
        add_int(&to_do, offset(t, starts[n]));
    }
    while (to_do.n) {
        at = pop_int(&to_do);
        while (!t->number[at]) {
            t->number[at] = 1;
            found[at] = event(t, data, at, effects);
            if (found[at].to != NOWHERE) {
                add_int(&to_do, found[at].to);
            }
            if (last_of_track(found[at].kind)) {
                break;
            }
            at += found[at].size;
        }
    }
    for (at = 0; at < BYTES; at++) {
        if (t->number[at]) {
            t->number[at] = first + events++ + 1;
        }
    }
    for (at = 0; at < BYTES; at++) {
        if (t->number[at]) {
            Event e = found[at];

            if (before >= 0 && !last_of_track(found[before].kind) && before + found[before].size != at) {
                fail("two readings of the same track at offset %04X", (unsigned)before);
            }
            before = at;
            e.to = e.to == NOWHERE ? 0 : t->number[e.to] - 1;
            *ADD(&t->rows) = e;
        }
    }
    release(m);
}

static u32 number_of(const Tracks *t, int place)
{
    return (u32)(t->number[offset(t, place)] - 1);
}

/* Whether an effect's track never comes to an end: it runs into a loop that is played for ever. */
static bool endless(const Tracks *t, u32 start)
{
    size_t m = mark();
    u8 *seen = NEW(u8, t->rows.n);
    int at = (int)start;
    bool out;

    for (;;) {
        const Event *e = &t->rows.p[at];

        if (e->kind == END) {
            out = false;
            break;
        }
        if (e->kind == LOOP_START && e->value == 0) {
            out = true;
            break;
        }
        if (e->kind == JUMP || e->kind == EFFECT_TRACK) {
            if (seen[at]) {
                out = true;
                break;
            }
            seen[at] = 1;
            at = e->to;
        } else {
            at++;
        }
    }
    release(m);
    return out;
}

static void songs(const Rom *rom, Tracks *tracks, Bytes *rows)
{
    int count = rom_u8(rom, place_of(rom, song_count)), n, i;
    const u8 *samples = rom_bytes(rom, place_of(rom, song_samples), (size_t)(count * SAMPLES_OF_A_SONG * 2));
    const u8 *settings = rom_bytes(rom, place_of(rom, song_settings), (size_t)(count * 2));
    const u8 *kits = rom_bytes(rom, place_of(rom, drum_kits), (size_t)(count * DRUMS * 3));

    for (n = 0; n < count; n++) {
        Data data = block_with_length(rom, rom_u24(rom, place_of(rom, song_places) + 3 * (u32)n));
        int base = word_at(data, 0), none = word_at(data, 2);   /* its first event's address, and what is no track */
        int named[TRACKS_OF_A_SONG], starts[TRACKS_OF_A_SONG], there = 0;

        for (i = 0; i < TRACKS_OF_A_SONG; i++) {
            named[i] = word_at(data, 4 + i * 2);
            if (named[i] != none) {
                starts[there++] = named[i];
            }
        }
        add_tracks(tracks, data, base - SONG_HEADER, starts, there, NULL);
        for (i = 0; i < TRACKS_OF_A_SONG; i++) {
            put_u32(rows, named[i] != none ? number_of(tracks, named[i]) : no_track);
        }
        for (i = 0; i < SAMPLES_OF_A_SONG; i++) {
            put_u8(rows, samples[(n * SAMPLES_OF_A_SONG + i) * 2]);
        }
        for (i = 0; i < DRUMS; i++) {
            const u8 *drum = kits + (n * DRUMS + i) * 3;        /* instrument, note, pan */

            put_u8(rows, drum[0]);
            put_u8(rows, drum[1]);
            put_u8(rows, drum[2] * 2 & 0xFF);
            put_u8(rows, drum[2] < 0x80);
        }
        put_u8(rows, settings[n * 2 + 1]);
        put_u8(rows, settings[n * 2] & 0x0F);
        put_zeros(rows, 2);
    }
}

static void effects(const Rom *rom, Tracks *tracks, Bytes *rows)
{
    int set, n;

    for (set = 0; set < COUNT(effect_sets); set++) {
        Data data = block_with_length(rom, place_of(rom, effect_sets[set]));
        Effects *all = NEW(Effects, 1);
        Ints starts = { 0 };

        for (n = 0; n < EFFECTS_OF_A_SET * 2; n++) {
            all->named[n] = word_at(data, n * 2);
            if (all->named[n] >> 8) {
                add_int(&starts, all->named[n]);
            }
        }
        add_tracks(tracks, data, EFFECTS_AT, starts.p, starts.n, all);
        for (n = 0; n < EFFECTS_OF_A_SET * 2; n += 2) {
            bool goes_on = false;
            int second;

            for (second = 0; second < 2; second++) {
                int place = all->named[n + second];
                u32 start = place >> 8 ? number_of(tracks, place) : no_track;

                put_u32(rows, start);
                goes_on = goes_on || (start != no_track && endless(tracks, start));
            }
            put_u8(rows, goes_on);
            put_zeros(rows, 3);
        }
    }
}

/* ---- the instruments ---- */

typedef struct Decoder { int before, before_that; } Decoder;    /* the last two values */

/* Adds the 15-bit values of whole packed blocks. */
static void decode(Decoder *d, Data data, Ints *out)
{
    int at, n, before = d->before, before_that = d->before_that;

    for (at = 0; at < data.n; at += BLOCK_BYTES) {
        int head = data.p[at], shift = head >> 4, way = head >> 2 & 3;

        for (n = 0; n < BLOCK_VALUES; n++) {
            int nibble = n % 2 ? data.p[at + 1 + n / 2] & 15 : data.p[at + 1 + n / 2] >> 4, value;

            nibble = nibble >= 8 ? nibble - 16 : nibble;
            value = shift <= 12 ? nibble * (1 << shift) >> 1 : nibble < 0 ? -0x800 : 0;
            if (way == 1) {
                value += before + (-before >> 4);
            } else if (way == 2) {
                value += 2 * before + (-before * 3 >> 5) - before_that + (before_that >> 4);
            } else if (way == 3) {
                value += 2 * before + (-before * 13 >> 6) - before_that + (before_that * 3 >> 4);
            }
            value = value < -32768 ? -32768 : value > 32767 ? 32767 : value;
            value = (s16)(u16)(value * 2) >> 1;
            add_int(out, value);
            before_that = before;
            before = value;
        }
    }
    d->before = before;
    d->before_that = before_that;
}

/* An instrument's sound from its packed blocks at `at`: its values, and gives where the loop starts in them (their number
 * for none). `loop` counts bytes.
 *
 * A block is made from the two values before it, so a loop comes out differently on each pass until it has the same two
 * before it again. So all of the passes are written out, and the loop goes round where the sound itself does. A sound
 * without a loop stops as its last block begins. */
static int sample(Data data, int at, int loop, Ints *values)
{
    int size = BLOCK_BYTES, pass;
    Decoder d = { 0, 0 };
    Data blocks, again;
    Map passes = { 0 };                         /* where a pass began, by the two values before it */

    while (!(byte_at(data, at + size - BLOCK_BYTES) & 1)) {
        size += BLOCK_BYTES;
    }
    blocks = (Data){ bytes_at(data, at, size), size };
    decode(&d, blocks, values);
    if (!(blocks.p[size - BLOCK_BYTES] & 2)) {
        values->n -= BLOCK_VALUES;
        return values->n;
    }
    if (loop < 0 || loop >= size || (size - loop) % BLOCK_BYTES) {
        fail("an instrument's loop begins at %d of %d bytes", loop, size);
    }
    again = (Data){ blocks.p + loop, size - loop };
    map_put(&passes, pair(d.before, d.before_that), values->n);
    for (pass = 0; pass < MOST_PASSES; pass++) {
        const s64 *began;

        decode(&d, again, values);
        began = map_find(&passes, pair(d.before, d.before_that));
        if (began != NULL) {
            return (int)*began;
        }
        map_put(&passes, pair(d.before, d.before_that), values->n);
    }
    fail("a loop that does not come round");
}

typedef struct Instruments { Bytes values, rows; } Instruments;

/* `tuning` and `envelope` are the two bytes of each as they stand. */
static void add_instrument(Instruments *made, Data data, int at, int loop, const u8 *tuning, const u8 *envelope)
{
    Ints values = { 0 };
    int start = sample(data, at, loop, &values), n;

    if (!(envelope[0] & 0x80)) {
        fail("an instrument without an envelope");
    }
    put_u32(&made->rows, (s64)(made->values.n / 2) + 1);
    put_u32(&made->rows, values.n);
    put_u32(&made->rows, start);
    put_u16(&made->rows, tuning[0] << 8 | tuning[1]);
    put_u8(&made->rows, envelope[0] & 15);
    put_u8(&made->rows, envelope[0] >> 4 & 7);
    put_u8(&made->rows, envelope[1] >> 5);
    put_u8(&made->rows, envelope[1] & 31);
    put_zeros(&made->rows, 2);
    put_u16(&made->values, 0);
    for (n = 0; n < values.n; n++) {
        put_u16(&made->values, values.p[n] * 2);
    }
    for (n = start; n < start + 3; n++) {       /* and how it goes on */
        put_u16(&made->values, n < values.n ? values.p[n] * 2 : 0);
    }
}

/* The fixed ones, the pulse wave, then the songs' samples from number 1 on. */
static Instruments instruments(const Rom *rom, Data program)
{
    Instruments made = { 0 };
    Data fixed = block_with_length(rom, place_of(rom, fixed_samples));
    Data places = block_with_length(rom, place_of(rom, fixed_places));
    Data envelopes = block_with_length(rom, place_of(rom, fixed_envelopes));
    Data tunings = block_with_length(rom, place_of(rom, fixed_tunings));
    Data wave = { bytes_at(program, PULSE_WAVE_AT - PROGRAM_AT, PULSE_WAVE_BYTES), PULSE_WAVE_BYTES };
    int n;

    for (n = 0; n < FIXED_INSTRUMENTS; n++) {
        int at = word_at(places, n * 4), loop = word_at(places, n * 4 + 2);

        add_instrument(&made, fixed, at - FIXED_SAMPLES_AT, loop - at, bytes_at(tunings, n * 2, 2),
                       bytes_at(envelopes, n * 2, 2));
    }
    add_instrument(&made, wave, 0, PULSE_WAVE_LOOP, pulse_wave_tuning, pulse_wave_envelope);
    for (n = 0; n < SAMPLES; n++) {
        Data data = block_with_length(rom, rom_u24(rom, SAMPLE_PLACES + 3 * (u32)n));

        add_instrument(&made, data, 0, rom_u16(rom, SAMPLE_LOOPS + 2 * (u32)n), rom_bytes(rom, SAMPLE_TUNINGS + 2 * (u32)n, 2),
                       rom_bytes(rom, SAMPLE_ENVELOPES + 2 * (u32)n, 2));
    }
    return made;
}

static void pack_events(Pack *pack, const Tracks *tracks)
{
    int count = tracks->rows.n, n;
    u8 *out = NEW(u8, (size_t)count * EVENT_BYTES);

    for (n = 0; n < count; n++) {
        const Event *e = &tracks->rows.p[n];
        u8 *row = out + (size_t)n * EVENT_BYTES;

        row[0] = (u8)e->to;
        row[1] = (u8)(e->to >> 8);
        row[2] = (u8)(e->to >> 16);
        row[3] = (u8)(e->to >> 24);
        row[4] = e->kind;
        row[5] = e->value;
        row[6] = e->ticks;
        row[7] = e->rate;
        row[8] = e->shape;
    }
    pack_raw(pack, "sound_events", out, (size_t)count * EVENT_BYTES, EVENT_BYTES);
}

void build_sound(const Rom *rom, Pack *pack)
{
    Data program = block_with_length(rom, place_of(rom, program_place));
    Tracks tracks = { bytes_at(program, NOTE_LENGTHS_AT - PROGRAM_AT, LENGTHS), { 0 }, NEW(int, BYTES), 0 };
    Bytes song_rows = { 0 }, effect_rows = { 0 };
    Instruments made;

    /* The US version has two songs more, and the others are the same: one record for both languages. */
    share("sound_events");
    share("sound_songs");
    share("sound_effects");
    *ADD(&tracks.rows) = (Event){ 0, END, 0, 0, 0, 0, 0 };
    songs(rom, &tracks, &song_rows);
    effects(rom, &tracks, &effect_rows);
    pack_events(pack, &tracks);
    pack_bytes(pack, "sound_songs", &song_rows, SONG_BYTES);
    pack_bytes(pack, "sound_effects", &effect_rows, EFFECT_BYTES);

    made = instruments(rom, program);
    pack_bytes(pack, "sound_instruments", &made.rows, INSTRUMENT_BYTES);
    pack_bytes(pack, "sound_sample_values", &made.values, 2);
    pack_raw(pack, "note_pitches", bytes_at(program, NOTE_PITCHES_AT - PROGRAM_AT, 24), 24, 2);
    pack_raw(pack, "vibrato_ranges", bytes_at(program, VIBRATO_RANGES_AT - PROGRAM_AT, VIBRATO_RANGES), VIBRATO_RANGES, 1);
    pack_raw(pack, "sound_echo_filters", bytes_at(program, ECHO_FILTERS_AT - PROGRAM_AT, 32), 32, 8);

    pack_raw(pack, "short_song_requests", rom_bytes(rom, place_of(rom, short_songs), 64), 64, 4);
}
