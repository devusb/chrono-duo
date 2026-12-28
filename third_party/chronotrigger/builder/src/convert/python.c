/* python.c: Python's chance, its rounding, sums and sorting, and the functions of math (base.h).
 *
 * The parts draw scenery with sines and by chance, and round to whole dots. A system's own sine may differ from
 * another's in the last bit, and a dot with it, so none is used: these work with twice the digits of a double and round
 * once, which is the nearest double all but always, on every system alike. The compiler must not join a product and a
 * sum into one step for that (-ffp-contract=off, build.sh). */
#include <math.h>

#include "base.h"

/* ---- numbers ---- */
double fmod_py(double a, double b)
{
    double r = fmod(a, b);                      /* (exact by definition) */

    if (r == 0) {
        return copysign(0, b);
    }
    return (r < 0) != (b < 0) ? r + b : r;
}

s64 round_py(double v)
{
    double down = floor(v), rest = v - down;

    if (rest > 0.5 || (rest == 0.5 && fmod(down, 2) != 0)) {
        down += 1;
    }
    return (s64)down;
}

double sum_py(const double *v, int n)
{
    double sum = 0, lost = 0;
    int i;

    for (i = 0; i < n; i++) {
        double next = sum + v[i];

        lost += fabs(sum) >= fabs(v[i]) ? (sum - next) + v[i] : (v[i] - next) + sum;
        sum = next;
    }
    return sum + lost;
}

int by_int(const void *a, const void *b, void *none)
{
    int x = *(const int *)a, y = *(const int *)b;

    (void)none;
    return (x > y) - (x < y);
}

int by_key(const void *a, const void *b, void *none)
{
    s64 x = *(const s64 *)a, y = *(const s64 *)b;

    (void)none;
    return (x > y) - (x < y);
}

void sort_py(void *base, int n, size_t size, int (*compare)(const void *, const void *, void *), void *ctx)
{
    size_t m = mark(), count = n > 0 ? (size_t)n : 0, run;
    u8 *from = base, *to = get(count * size);

    for (run = 1; run < count; run *= 2) {
        size_t start;
        u8 *other;

        for (start = 0; start < count; start += 2 * run) {
            size_t a = start, a_end = MIN(start + run, count), b = a_end, b_end = MIN(b + run, count), at = start;

            while (a < a_end || b < b_end) {
                bool second = a == a_end || (b < b_end && compare(from + b * size, from + a * size, ctx) < 0);
                size_t *next = second ? &b : &a;

                memcpy(to + at++ * size, from + (*next)++ * size, size);
            }
        }
        other = from;
        from = to;
        to = other;
    }
    if (from != (u8 *)base && count) {
        memcpy(base, from, count * size);
    }
    release(m);
}

/* ---- random.Random: the Mersenne twister, seeded as Python seeds it ---- */
void random_seed(Random *r, s64 seed)
{
    u64 whole = seed < 0 ? 0 - (u64)seed : (u64)seed;
    u32 key[2] = { (u32)whole, (u32)(whole >> 32) };
    int length = key[1] ? 2 : 1, i, j, k;
    u32 *s = r->state;

    s[0] = 19650218;
    for (i = 1; i < 624; i++) {
        s[i] = 1812433253u * (s[i - 1] ^ s[i - 1] >> 30) + (u32)i;
    }
    i = 1;
    j = 0;
    for (k = 624; k; k--) {
        s[i] = (s[i] ^ (s[i - 1] ^ s[i - 1] >> 30) * 1664525u) + key[j] + (u32)j;
        if (++i == 624) {
            s[0] = s[623];
            i = 1;
        }
        j = (j + 1) % length;
    }
    for (k = 623; k; k--) {
        s[i] = (s[i] ^ (s[i - 1] ^ s[i - 1] >> 30) * 1566083941u) - (u32)i;
        if (++i == 624) {
            s[0] = s[623];
            i = 1;
        }
    }
    s[0] = 0x80000000u;
    r->at = 624;
}

static u32 next_bits(Random *r)
{
    u32 y;

    if (r->at == 624) {
        int i;

        for (i = 0; i < 624; i++) {
            y = (r->state[i] & 0x80000000u) | (r->state[(i + 1) % 624] & 0x7FFFFFFFu);
            r->state[i] = r->state[(i + 397) % 624] ^ y >> 1 ^ (y & 1 ? 0x9908B0DFu : 0);
        }
        r->at = 0;
    }
    y = r->state[r->at++];
    y ^= y >> 11;
    y ^= y << 7 & 0x9D2C5680u;
    y ^= y << 15 & 0xEFC60000u;
    return y ^ y >> 18;
}

double random_random(Random *r)
{
    u32 a = next_bits(r) >> 5, b = next_bits(r) >> 6;

    return (a * 67108864.0 + b) * (1.0 / 9007199254740992.0);
}

int random_below(Random *r, int n)
{
    int bits = 0;
    u32 v;

    if (n <= 0) {
        fail("nothing to choose from");
    }
    while (n >> bits) {
        bits++;
    }
    do {
        v = next_bits(r) >> (32 - bits);
    } while (v >= (u32)n);
    return (int)v;
}

int random_range(Random *r, int from, int to) { return from + random_below(r, to - from); }
int random_int(Random *r, int from, int to) { return from + random_below(r, to + 1 - from); }
double random_uniform(Random *r, double a, double b) { return a + (b - a) * random_random(r); }

void random_shuffle(Random *r, void *base, int n, size_t size)
{
    size_t m = mark();
    u8 *p = base, *held = get(size);
    int i;

    for (i = n - 1; i > 0; i--) {
        int j = random_below(r, i + 1);

        memcpy(held, p + (size_t)i * size, size);
        memmove(p + (size_t)i * size, p + (size_t)j * size, size);
        memcpy(p + (size_t)j * size, held, size);
    }
    release(m);
}

void random_sample(Random *r, int n, int k, int *index)
{
    s64 small = 21;
    int i;

    if (k < 0 || k > n) {
        fail("a sample larger than what there is");
    }
    if (k > 5) {                                /* 4 ** ceil(log(3 * k, 4)) */
        s64 power = 1;

        while (power < (s64)k * 3) {
            power *= 4;
        }
        small += power;
    }
    if (n <= small) {
        size_t m = mark();
        int *pool = NEW(int, n);

        for (i = 0; i < n; i++) {
            pool[i] = i;
        }
        for (i = 0; i < k; i++) {
            int j = random_below(r, n - i);

            index[i] = pool[j];
            pool[j] = pool[n - i - 1];
        }
        release(m);
    } else {
        size_t m = mark();
        u8 *taken = get((size_t)n);

        for (i = 0; i < k; i++) {
            int j = random_below(r, n);

            while (taken[j]) {
                j = random_below(r, n);
            }
            taken[j] = 1;
            index[i] = j;
        }
        release(m);
    }
}

int random_weighted(Random *r, const double *weights, int n)
{
    double all = 0, at;
    int i;

    for (i = 0; i < n; i++) {
        all += weights[i];
    }
    if (n <= 0 || !(all > 0)) {
        fail("nothing to choose from");
    }
    at = random_random(r) * all;
    all = 0;
    for (i = 0; i < n - 1; i++) {
        all += weights[i];
        if (at < all) {
            break;
        }
    }
    return i;
}

int random_weighted_int(Random *r, const int *weights, int n)
{
    size_t m = mark();
    double *as_floats = NEW(double, n);
    int i;

    for (i = 0; i < n; i++) {
        as_floats[i] = weights[i];
    }
    i = random_weighted(r, as_floats, n);
    release(m);
    return i;
}

int random_any(Random *r, int n) { return (int)floor(random_random(r) * n); }

/* ---- math, with numbers of two doubles, the second far smaller than the first ---- */
typedef struct Two { double a, b; } Two;

static Two quick(double a, double b)            /* a is the larger one */
{
    double s = a + b;

    return (Two){ s, b - (s - a) };
}

static Two plus(double a, double b)
{
    double s = a + b, t = s - a;

    return (Two){ s, (a - (s - t)) + (b - t) };
}

static Two times(double a, double b)
{
    double p = a * b, t = 134217729.0 * a, u = 134217729.0 * b;
    double a1 = t - (t - a), a2 = a - a1, b1 = u - (u - b), b2 = b - b1;

    return (Two){ p, ((a1 * b1 - p) + a1 * b2 + a2 * b1) + a2 * b2 };
}

static Two add2(Two x, Two y)
{
    Two s = plus(x.a, y.a), t = plus(x.b, y.b);

    s = quick(s.a, s.b + t.a);
    return quick(s.a, s.b + t.b);
}

static Two minus2(Two x) { return (Two){ -x.a, -x.b }; }

static Two mul2(Two x, Two y)
{
    Two p = times(x.a, y.a);

    return quick(p.a, p.b + (x.a * y.b + x.b * y.a));
}

static Two div2(Two x, Two y)
{
    double q = x.a / y.a, r, s;
    Two rest = add2(x, minus2(mul2(y, (Two){ q, 0 })));

    r = rest.a / y.a;
    rest = add2(rest, minus2(mul2(y, (Two){ r, 0 })));
    s = rest.a / y.a;
    return add2(quick(q, r), (Two){ s, 0 });
}

static Two sqrt2(Two x)
{
    double q;
    Two rest;

    if (x.a <= 0) {
        return (Two){ 0, 0 };
    }
    q = sqrt(x.a);
    rest = add2(x, minus2(times(q, q)));
    return quick(q, rest.a / (2 * q));
}

static double one(Two x) { return x.a + x.b; }

static const Two half_pi = { 1.5707963267948966, 6.123233995736766e-17 };
static const double half_pi_rest = -1.4973849048591833e-33;
static const Two log_2 = { 0.6931471805599453, 2.3190468138462996e-17 };

/* Sine and cosine of a small number, by their series. */
static Two series(Two x, bool cosine)
{
    Two square = minus2(mul2(x, x)), term = cosine ? (Two){ 1, 0 } : x, sum = term;
    int n;

    for (n = cosine ? 1 : 2; n < 40 && fabs(term.a) > 1e-34; n += 2) {
        term = div2(mul2(term, square), (Two){ (double)n * (n + 1), 0 });
        sum = add2(sum, term);
    }
    return sum;
}

/* x less so many quarter turns: what is left is at most an eighth of a turn. Good for all the angles there are here. */
static Two sine_of(double x, int quarters_on)
{
    double turns = floor(x / half_pi.a + 0.5);
    Two rest = add2((Two){ x, 0 }, minus2(times(turns, half_pi.a)));
    int quarter;

    rest = add2(rest, minus2(times(turns, half_pi.b)));
    rest = add2(rest, (Two){ -turns * half_pi_rest, 0 });
    quarter = (int)((s64)turns + quarters_on) & 3;
    rest = series(rest, quarter & 1);
    return quarter & 2 ? minus2(rest) : rest;
}

double sin_py(double x) { return x == 0 ? x : one(sine_of(x, 0)); }
double cos_py(double x) { return one(sine_of(x, 1)); }

/* The angle whose tangent is y / x, for both above 0 and y the smaller: a first guess, turned by what it is off. */
static Two arc(Two y, Two x)
{
    double guess = 0, t = y.a / x.a;
    Two s, c, up, across;
    int n;

    /* the guess by halving: atan(t) = 2 atan(t / (1 + sqrt(1 + t t))), then the series' first terms */
    for (n = 0; n < 4; n++) {
        t = t / (1 + sqrt(1 + t * t));
    }
    guess = 16 * (t - t * t * t / 3 + t * t * t * t * t / 5 - t * t * t * t * t * t * t / 7);
    s = series((Two){ guess, 0 }, false);
    c = series((Two){ guess, 0 }, true);
    up = add2(mul2(y, c), minus2(mul2(x, s)));
    across = add2(mul2(x, c), mul2(y, s));
    t = up.a / across.a;                        /* so small that its cube says all that is missing */
    return add2((Two){ guess, 0 }, add2(div2(up, across), (Two){ -t * t * t / 3, 0 }));
}

double atan2_py(double y, double x)
{
    double up = fabs(y), across = fabs(x);
    Two a;

    if (y == 0) {
        return copysign(signbit(x) ? PI_PY : 0, y);
    }
    if (up <= across) {
        a = arc((Two){ up, 0 }, (Two){ across, 0 });
    } else {
        a = add2(half_pi, minus2(arc((Two){ across, 0 }, (Two){ up, 0 })));
    }
    if (x < 0) {
        a = add2((Two){ 2 * half_pi.a, 2 * half_pi.b }, minus2(a));
    }
    return copysign(one(a), y);
}

double hypot_py(double x, double y)
{
    return one(sqrt2(add2(times(x, x), times(y, y))));
}

static Two power_of_e(Two x)
{
    double twos = floor(x.a / log_2.a + 0.5);
    Two rest = add2(x, minus2(mul2(log_2, (Two){ twos, 0 }))), term = { 1, 0 }, sum = { 1, 0 };
    int n;

    for (n = 1; n < 40 && fabs(term.a) > 1e-34; n++) {
        term = div2(mul2(term, rest), (Two){ n, 0 });
        sum = add2(sum, term);
    }
    return (Two){ ldexp(sum.a, (int)twos), ldexp(sum.b, (int)twos) };
}

static Two log_of(double x)
{
    int twos;
    double part = frexp(x, &twos), t, guess;
    Two power, off;

    if (part < 0.7071067811865476) {
        part *= 2;
        twos--;
    }
    t = (part - 1) / (part + 1);
    guess = 2 * t * (1 + t * t * (1.0 / 3 + t * t * (1.0 / 5 + t * t * (1.0 / 7 + t * t * (1.0 / 9 + t * t / 11)))));
    /* log(part) = guess + log(1 + off), off so small that three terms say all */
    power = power_of_e((Two){ -guess, 0 });
    off = add2(mul2(power, (Two){ part, 0 }), (Two){ -1, 0 });
    off = add2(off, add2((Two){ off.a * off.a * off.a / 3, 0 }, minus2(mul2(mul2(off, off), (Two){ 0.5, 0 }))));
    return add2(mul2(log_2, (Two){ twos, 0 }), add2((Two){ guess, 0 }, off));
}

double log_py(double x)
{
    if (!(x > 0)) {
        fail("the logarithm of what is not above 0");
    }
    return x == 1 ? 0 : one(log_of(x));
}

double pow_py(double x, double y)
{
    if (y == 0 || x == 1) {
        return 1;
    }
    if (y == 1) {
        return x;
    }
    if (y == 2) {
        return x * x;
    }
    if (x == 0) {
        return 0;
    }
    if (y == 0.5) {
        return sqrt(x);
    }
    if (x < 0) {
        double power = pow_py(-x, y);           /* (Python would give a complex number for a y that is not whole) */

        if (floor(y) != y) {
            fail("a power that is no number");
        }
        return fmod(y, 2) != 0 ? -power : power;
    }
    return one(power_of_e(mul2(log_of(x), (Two){ y, 0 })));
}
