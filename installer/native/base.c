/* Memory, and the three functions of trigonometry the helpers need. */
#include "base.h"

extern u8 __heap_base;
static u8 *top;
static void *unused[64];        /* freed blocks, by size class: powers of two */

__attribute__((import_module("env"), import_name("host_fail"))) void host_fail(const char *message, u32 length);

void fail(const char *message)
{
    u32 n = 0;

    while (message[n])
        n++;
    host_fail(message, n);
    __builtin_trap();
}

/* bulk memory instructions of WebAssembly */
void *memcpy(void *to, const void *from, size_t n) { __asm__("local.get %0\nlocal.get %1\nlocal.get %2\nmemory.copy 0, 0" :: "r"(to), "r"(from), "r"(n)); return to; }
void *memmove(void *to, const void *from, size_t n) { return memcpy(to, from, n); }
void *memset(void *to, int value, size_t n) { __asm__("local.get %0\nlocal.get %1\nlocal.get %2\nmemory.fill 0" :: "r"(to), "r"(value), "r"(n)); return to; }

int memcmp(const void *a, const void *b, size_t n)
{
    const u8 *x = a, *y = b;

    for (; n; n--, x++, y++)
        if (*x != *y)
            return *x - *y;
    return 0;
}

/* Each block follows 16 bytes that hold its size class. */
void *EXPORT(block_new)(u32 n)
{
    u32 class = 5, end;
    u8 *p;

    while ((1u << class) < n + 16)
        class++;
    if (unused[class]) {
        p = unused[class];
        unused[class] = *(void **)p;
    } else {
        /* a big block takes its exact size: it is not meant to be freed */
        end = class > 20 ? (n + 31) & ~15u : 1u << class;
        if (!top)
            top = (u8 *)(((u32)&__heap_base + 15) & ~15u);
        p = top + 16;
        top += end;
        while ((u32)top > (u64)__builtin_wasm_memory_size(0) << 16)
            if (__builtin_wasm_memory_grow(0, ((end >> 16) | 15) + 1) == (size_t)-1)
                fail("not enough memory");
        *(u32 *)(p - 16) = class > 20 ? 0 : class;
        return p;                   /* new memory is already zero */
    }
    memset(p, 0, (1u << class) - 16);
    return p;
}

void block_free(void *p)
{
    u32 class = *(u32 *)((u8 *)p - 16);

    if (class) {
        *(void **)p = unused[class];
        unused[class] = p;
    }
}

Output *output_new(u32 length)
{
    Output *o = block_new(length + 4);

    o->length = length;
    return o;
}

/* --- Trigonometry, on sums of two doubles: twice the precision of the result. */
typedef struct {
    double h, l;
} Two;

static Two two_sum(double a, double b)
{
    double s = a + b, t = s - a;

    return (Two){s, (a - (s - t)) + (b - t)};
}

static Two two_product(double a, double b)
{
    double p = a * b, t = a * 134217729., u = b * 134217729.;
    double ah = t - (t - a), al = a - ah, bh = u - (u - b), bl = b - bh;

    return (Two){p, ((ah * bh - p) + ah * bl + al * bh) + al * bl};
}

static Two add(Two a, Two b)
{
    Two s = two_sum(a.h, b.h), t = two_sum(a.l, b.l);

    s = two_sum(s.h, s.l + t.h);
    return two_sum(s.h, s.l + t.l);
}

static Two times(Two a, Two b)
{
    Two p = two_product(a.h, b.h);

    return two_sum(p.h, p.l + (a.h * b.l + a.l * b.h));
}

static Two over(Two a, double n)
{
    double q = a.h / n;
    Two p = two_product(q, n);

    return two_sum(q, (((a.h - p.h) - p.l) + a.l) / n);
}

/* sine or cosine of |r| <= pi / 4 by its series: `k` is 1 or 0 */
static Two series(Two r, int k)
{
    Two square = times(r, r), term = k ? r : (Two){1, 0}, sum = term;

    square.h = -square.h;
    square.l = -square.l;
    for (; k < 28; k += 2) {
        term = over(times(term, square), (k + 1) * (k + 2));
        sum = add(sum, term);
    }
    return sum;
}

void sin_cos(double x, double *sine, double *cosine)
{
    /* pi / 2 in three parts: enough for the few turns used here */
    static const double part[3] = {0x1.921fb54442d18p+0, 0x1.1a62633145c07p-54, -0x1.f1976b7ed8fbcp-110};
    double quarter = floor(x / part[0] + .5), s, c;
    Two r = {x, 0};
    int i;

    for (i = 0; i < 3; i++)
        r = add(r, two_product(-quarter, part[i]));
    s = series(r, 1).h;
    c = series(r, 0).h;
    i = (int)quarter & 3;
    *sine = i == 0 ? s : i == 1 ? c : i == 2 ? -s : -c;
    *cosine = i == 0 ? c : i == 1 ? -s : i == 2 ? -c : s;
}

/* 0 <= x <= 1: a first value, then Newton's steps on the sine */
double arc_sin(double x)
{
    Two y, s, c, d;
    double guess, sine, cosine;
    int i;

    if (x > .8) {                   /* pi / 2 - 2 asin(sqrt((1 - x) / 2)), all in two parts */
        Two h = over(two_sum(1, -x), 2), q;

        guess = sqrt(h.h);
        if (guess == 0)
            return 0x1.921fb54442d18p+0;
        q = two_product(guess, guess);
        q = add(h, (Two){-q.h, -q.l});
        q = two_sum(guess, q.h / (2 * guess));
        y = q;
        for (i = 0; i < 3; i++) {
            s = series(y, 1);
            c = series(y, 0);
            d = add(q, (Two){-s.h, -s.l});
            y = add(y, (Two){d.h / c.h, 0});
        }
        y.h *= -2;
        y.l *= -2;
        return add(add((Two){0x1.921fb54442d18p+0, 0x1.1a62633145c07p-54}, y), (Two){0, 0}).h;
    }
    guess = x * (1 + x * x / 6);
    for (i = 0; i < 4; i++) {
        sin_cos(guess, &sine, &cosine);
        guess += (x - sine) / cosine;
    }
    y = (Two){guess, 0};
    for (i = 0; i < 2; i++) {
        s = series(y, 1);
        c = series(y, 0);
        d = add((Two){x, 0}, (Two){-s.h, -s.l});
        y = add(y, (Two){d.h / c.h, 0});
    }
    return y.h;
}
