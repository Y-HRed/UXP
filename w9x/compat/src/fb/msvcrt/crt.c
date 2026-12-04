/* msvcrt.dll functions missing from the Windows 98/Me msvcrt (6.x).
   All cdecl. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <wchar.h>
#include <errno.h>
#include <time.h>
#include "w9xutil.h"

void *w9x__aligned_malloc(size_t size, size_t align)
{
    char *raw, *p;
    if (align < sizeof(void *)) align = sizeof(void *);
    if (align & (align - 1)) { errno = EINVAL; return 0; }
    raw = (char *)malloc(size + align + sizeof(void *));
    if (!raw) return 0;
    p = (char *)(((size_t)raw + sizeof(void *) + align - 1) & ~(align - 1));
    ((void **)p)[-1] = raw;
    return p;
}

void w9x__aligned_free(void *p)
{
    if (p) free(((void **)p)[-1]);
}

static unsigned __int64 parse_u64(const void *s, int wide, const void **end, int base, int *neg)
{
#define CH(i) (wide ? (int)((const wchar_t *)s)[i] : (int)(unsigned char)((const char *)s)[i])
    int i = 0, d, any = 0;
    unsigned __int64 v = 0;
    *neg = 0;
    while (CH(i) == ' ' || (CH(i) >= 9 && CH(i) <= 13)) i++;
    if (CH(i) == '-') { *neg = 1; i++; } else if (CH(i) == '+') i++;
    if ((base == 0 || base == 16) && CH(i) == '0' && (CH(i + 1) == 'x' || CH(i + 1) == 'X')) { i += 2; base = 16; }
    else if (base == 0 && CH(i) == '0') base = 8;
    else if (base == 0) base = 10;
    for (;; i++) {
        int c = CH(i);
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'z') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'Z') d = c - 'A' + 10;
        else break;
        if (d >= base) break;
        v = v * base + d;
        any = 1;
    }
    if (end) *end = any ? (wide ? (const void *)((const wchar_t *)s + i) : (const void *)((const char *)s + i)) : s;
    return v;
#undef CH
}

__int64 w9x__strtoi64(const char *s, char **end, int base)
{
    int neg;
    unsigned __int64 v = parse_u64(s, 0, (const void **)end, base, &neg);
    return neg ? -(__int64)v : (__int64)v;
}

__int64 w9x__wcstoi64(const wchar_t *s, wchar_t **end, int base)
{
    int neg;
    unsigned __int64 v = parse_u64(s, 1, (const void **)end, base, &neg);
    return neg ? -(__int64)v : (__int64)v;
}

long w9x__time32(long *t)
{
    long now = (long)time(0);
    if (t) *t = now;
    return now;
}

int w9x__vscwprintf(const wchar_t *fmt, va_list ap)
{
    size_t cap = 256;
    for (;;) {
        wchar_t *buf = (wchar_t *)malloc(cap * sizeof(wchar_t));
        int n;
        if (!buf) return -1;
        n = _vsnwprintf(buf, cap, fmt, ap);
        free(buf);
        if (n >= 0 && (size_t)n < cap) return n;
        if (cap > (1u << 24)) return -1;
        cap *= 2;
    }
}

int w9x__vsnwprintf_s(wchar_t *buf, size_t size, size_t count, const wchar_t *fmt, va_list ap)
{
    size_t max;
    int n;
    if (!buf || !size || !fmt) { errno = EINVAL; return -1; }
    max = size - 1;
    if (count != (size_t)-1 && count < max) max = count;
    n = _vsnwprintf(buf, max, fmt, ap);
    if (n < 0 || (size_t)n >= max) {
        buf[max] = 0;
        if (count == (size_t)-1 || (n < 0 && count >= size - 1)) return -1;
        return n < 0 ? -1 : n;
    }
    buf[n] = 0;
    return n;
}

int w9x_fopen_s(FILE **f, const char *name, const char *mode)
{
    if (!f) return EINVAL;
    *f = fopen(name, mode);
    return *f ? 0 : errno;
}

int w9x__wfopen_s(FILE **f, const wchar_t *name, const wchar_t *mode)
{
    char an[MAX_PATH * 2], am[32];
    if (!f || !name || !mode) return EINVAL;
    *f = 0;
    if (!WideCharToMultiByte(CP_ACP, 0, name, -1, an, sizeof an, 0, 0) ||
        !WideCharToMultiByte(CP_ACP, 0, mode, -1, am, sizeof am, 0, 0))
        return EINVAL;
    *f = fopen(an, am);
    return *f ? 0 : errno;
}

int w9x_strcpy_s(char *dst, size_t size, const char *src)
{
    size_t n;
    if (!dst || !size) return EINVAL;
    if (!src) { dst[0] = 0; return EINVAL; }
    n = strlen(src);
    if (n >= size) { dst[0] = 0; return ERANGE; }
    memcpy(dst, src, n + 1);
    return 0;
}

wchar_t *w9x_wcstok_s(wchar_t *s, const wchar_t *delim, wchar_t **ctx)
{
    wchar_t *p;
    if (!ctx || !delim) return 0;
    p = s ? s : *ctx;
    if (!p) return 0;
    while (*p && wcschr(delim, *p)) p++;
    if (!*p) { *ctx = p; return 0; }
    s = p;
    while (*p && !wcschr(delim, *p)) p++;
    if (*p) *p++ = 0;
    *ctx = p;
    return s;
}

static int copy_part(wchar_t *dst, size_t size, const wchar_t *src, size_t len)
{
    if (!dst) return 0;
    if (len >= size) { if (size) dst[0] = 0; return ERANGE; }
    memcpy(dst, src, len * sizeof(wchar_t));
    dst[len] = 0;
    return 0;
}

int w9x__wsplitpath_s(const wchar_t *path, wchar_t *drive, size_t ndrive, wchar_t *dir, size_t ndir,
                      wchar_t *fname, size_t nfname, wchar_t *ext, size_t next)
{
    const wchar_t *p = path, *lastslash = 0, *dot = 0, *q;
    int r = 0;
    if (!path) return EINVAL;
    if (path[0] && path[1] == L':') {
        r |= copy_part(drive, ndrive, path, 2);
        p = path + 2;
    } else if (drive && ndrive) drive[0] = 0;
    for (q = p; *q; q++) {
        if (*q == L'\\' || *q == L'/') { lastslash = q; dot = 0; }
        else if (*q == L'.') dot = q;
    }
    if (lastslash) {
        r |= copy_part(dir, ndir, p, lastslash + 1 - p);
        p = lastslash + 1;
    } else if (dir && ndir) dir[0] = 0;
    if (!dot) dot = q;
    r |= copy_part(fname, nfname, p, dot - p);
    r |= copy_part(ext, next, dot, q - dot);
    return r ? ERANGE : 0;
}

void *w9x__aligned_realloc(void *p, size_t size, size_t align)
{
    void *n;
    size_t old;
    if (!p) return w9x__aligned_malloc(size, align);
    if (!size) { w9x__aligned_free(p); return 0; }
    n = w9x__aligned_malloc(size, align);
    if (!n) return 0;
    /* Copy what the old block can hold: its usable size from the raw block. */
    old = _msize(((void **)p)[-1]) - ((char *)p - (char *)((void **)p)[-1]);
    memcpy(n, p, old < size ? old : size);
    w9x__aligned_free(p);
    return n;
}

unsigned __int64 w9x__strtoui64(const char *s, char **end, int base)
{
    int neg;
    unsigned __int64 v = parse_u64(s, 0, (const void **)end, base, &neg);
    return neg ? (unsigned __int64)(-(__int64)v) : v;
}

int w9x__vsnprintf_s(char *buf, size_t size, size_t count, const char *fmt, va_list ap)
{
    size_t max;
    int n;
    if (!buf || !size || !fmt) { errno = EINVAL; return -1; }
    max = size - 1;
    if (count != (size_t)-1 && count < max) max = count;
    n = _vsnprintf(buf, max, fmt, ap);
    if (n < 0 || (size_t)n >= max) {
        buf[max] = 0;
        return (n < 0 || count == (size_t)-1) ? -1 : n;
    }
    buf[n] = 0;
    return n;
}

int w9x__snprintf_s(char *buf, size_t size, size_t count, const char *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = w9x__vsnprintf_s(buf, size, count, fmt, ap);
    va_end(ap);
    return r;
}

int w9x__snwprintf_s(wchar_t *buf, size_t size, size_t count, const wchar_t *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = w9x__vsnwprintf_s(buf, size, count, fmt, ap);
    va_end(ap);
    return r;
}

int w9x_swprintf_s(wchar_t *buf, size_t size, const wchar_t *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = w9x__vsnwprintf_s(buf, size, (size_t)-1, fmt, ap);
    va_end(ap);
    return r < 0 ? -1 : r;
}

int w9x_wcscpy_s(wchar_t *dst, size_t size, const wchar_t *src)
{
    size_t n;
    if (!dst || !size) return EINVAL;
    if (!src) { dst[0] = 0; return EINVAL; }
    n = wcslen(src);
    if (n >= size) { dst[0] = 0; return ERANGE; }
    memcpy(dst, src, (n + 1) * sizeof(wchar_t));
    return 0;
}

int w9x_wcsncpy_s(wchar_t *dst, size_t size, const wchar_t *src, size_t count)
{
    size_t n = 0;
    if (!dst || !size) return EINVAL;
    if (!src) { dst[0] = 0; return EINVAL; }
    while (n < count && src[n] && count != 0) n++;
    if (count == (size_t)-1 /* _TRUNCATE */) {
        n = wcslen(src);
        if (n >= size) n = size - 1;
    } else if (n >= size) { dst[0] = 0; return ERANGE; }
    memcpy(dst, src, n * sizeof(wchar_t));
    dst[n] = 0;
    return 0;
}

int w9x_mbstowcs_s(size_t *conv, wchar_t *dst, size_t size, const char *src, size_t count)
{
    size_t n;
    if (!src) return EINVAL;
    if (!dst) {
        n = mbstowcs(0, src, 0);
        if (conv) *conv = n == (size_t)-1 ? 0 : n + 1;
        return n == (size_t)-1 ? EILSEQ : 0;
    }
    if (!size) return EINVAL;
    if (count != (size_t)-1 && count < size - 1) size = count + 1;
    n = mbstowcs(dst, src, size - 1);
    if (n == (size_t)-1) { dst[0] = 0; if (conv) *conv = 0; return EILSEQ; }
    dst[n] = 0;
    if (conv) *conv = n + 1;
    return 0;
}

/* msvcrt's _beginthreadex hands its thread-id pointer straight to
   CreateThread, which on Windows 9x fails with ERROR_INVALID_PARAMETER when
   that pointer is NULL (libvpx, FFmpeg, libwebp, dav1d and cubeb all pass
   NULL), and STACK_SIZE_PARAM_IS_A_RESERVATION is NT-only. */
uintptr_t w9x__beginthreadex(void *sec, unsigned stack, unsigned (__stdcall *fn)(void *),
                             void *arg, unsigned flags, unsigned *tid)
{
    typedef uintptr_t (__cdecl *fn_t)(void *, unsigned, unsigned (__stdcall *)(void *),
                                      void *, unsigned, unsigned *);
    static fn_t real;
    unsigned dummy;
    if (!real)
        real = (fn_t)w9xu_real("msvcrt.dll", "_beginthreadex");
    return real(sec, stack, fn, arg, flags & ~0x00010000u, tid ? tid : &dummy);
}
