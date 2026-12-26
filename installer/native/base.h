/* What the helpers use instead of a C library: they are compiled to WebAssembly without one (build.py). */
#ifndef BASE_H
#define BASE_H

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef unsigned long long u64;
typedef long long s64;
typedef unsigned long size_t;

#define EXPORT(name) __attribute__((export_name(#name))) name

void *memcpy(void *to, const void *from, size_t n);
void *memmove(void *to, const void *from, size_t n);
void *memset(void *to, int value, size_t n);
int memcmp(const void *a, const void *b, size_t n);

/* zeroed memory ; given back, it is reused for blocks of the same size only */
void *block_new(u32 n);
void block_free(void *p);
void fail(const char *message) __attribute__((noreturn));

/* the block a helper returns: its length, then its bytes */
typedef struct {
    u32 length;
    u8 bytes[];
} Output;

Output *output_new(u32 length);

#define fabs __builtin_fabs
#define floor __builtin_floor
#define sqrt __builtin_sqrt

/* correctly rounded, but for one case in millions */
void sin_cos(double x, double *sine, double *cosine);
double arc_sin(double x);

#endif
