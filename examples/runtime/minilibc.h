#ifndef MINILIBC_H
#define MINILIBC_H

#include <Windows.h>

static inline size_t strlen(const char *s) {
    size_t n = 0;
    while (s[n] != '\0') ++n;
    return n;
}

static inline void *memset(void *dst, const int value, const size_t n) {
    unsigned char *d = (unsigned char *) dst;
    for (size_t i = 0; i < n; ++i)
        d[i] = (unsigned char) value;
    return dst;
}

static inline int memcmp(const void *a, const void *b, const size_t n) {
    const unsigned char *x = (const unsigned char *) a;
    const unsigned char *y = (const unsigned char *) b;
    for (size_t i = 0; i < n; ++i) {
        if (x[i] != y[i])
            return x[i] - y[i];
    }
    return 0;
}

static inline void print(const char *s) {
    DWORD written = 0;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), s, (DWORD) strlen(s), &written, NULL);
}

static inline void print_u64(unsigned long long value) {
    char digits[24];
    int n = 0;
    do {
        digits[n++] = (char) ('0' + value % 10);
        value /= 10;
    } while (value != 0);

    char text[24];
    for (int i = 0; i < n; ++i)
        text[i] = digits[n - 1 - i];

    DWORD written = 0;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, (DWORD) n, &written, NULL);
}

static int g_failures = 0;

static inline void check(const int condition, const char *name) {
    print(condition ? "PASS  " : "FAIL  ");
    print(name);
    print("\n");
    if (!condition) ++g_failures;
}

#endif
