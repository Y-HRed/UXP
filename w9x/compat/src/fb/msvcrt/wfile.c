/* msvcrt wide-character file functions for Windows 9x. The 9x msvcrt has
   them, but they call Unicode kernel32 APIs that are only stubs there.
   Convert to the ANSI code page and call the narrow versions. All cdecl. */
#include <windows.h>
#include <stdarg.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

/* narrow msvcrt imports, declared by symbol to avoid header struct variants */
extern int __cdecl n_access(const char *, int) __asm__("__access");
extern int __cdecl n_chmod(const char *, int) __asm__("__chmod");
extern FILE *__cdecl n_fopen(const char *, const char *) __asm__("_fopen");
extern char *__cdecl n_fullpath(char *, const char *, size_t) __asm__("__fullpath");
extern char *__cdecl n_getcwd(char *, int) __asm__("__getcwd");
extern char *__cdecl n_getdcwd(int, char *, int) __asm__("__getdcwd");
extern int __cdecl n_sopen(const char *, int, int, ...) __asm__("__sopen");
extern int __cdecl n_stat(const char *, void *) __asm__("__stat");

static int to_a(const wchar_t *w, char *a, int n)
{
    if (!w) { errno = EINVAL; return 0; }
    if (!WideCharToMultiByte(CP_ACP, 0, w, -1, a, n, 0, 0)) { errno = ENAMETOOLONG; return 0; }
    return 1;
}

static int to_w(const char *a, wchar_t *w, int n)
{
    return MultiByteToWideChar(CP_ACP, 0, a, -1, w, n) > 0;
}

int w9x__waccess(const wchar_t *p, int mode)
{
    char a[MAX_PATH * 2];
    return to_a(p, a, sizeof a) ? n_access(a, mode) : -1;
}

int w9x__wchmod(const wchar_t *p, int mode)
{
    char a[MAX_PATH * 2];
    return to_a(p, a, sizeof a) ? n_chmod(a, mode) : -1;
}

FILE *w9x__wfopen(const wchar_t *p, const wchar_t *mode)
{
    char a[MAX_PATH * 2], m[32];
    if (!to_a(p, a, sizeof a) || !to_a(mode, m, sizeof m)) return 0;
    return n_fopen(a, m);
}

wchar_t *w9x__wfullpath(wchar_t *buf, const wchar_t *p, size_t n)
{
    char a[MAX_PATH * 2], r[MAX_PATH * 2];
    int len;
    if (!to_a(p, a, sizeof a) || !n_fullpath(r, a, sizeof r)) return 0;
    len = MultiByteToWideChar(CP_ACP, 0, r, -1, 0, 0);
    if (!buf) {
        buf = (wchar_t *)malloc(len * sizeof(wchar_t));
        if (!buf) return 0;
        n = len;
    }
    if ((size_t)len > n) { errno = ERANGE; return 0; }
    to_w(r, buf, (int)n);
    return buf;
}

static wchar_t *cwd_result(const char *r, wchar_t *buf, int n)
{
    int len = MultiByteToWideChar(CP_ACP, 0, r, -1, 0, 0);
    if (!buf) {
        if (n < len) n = len;
        buf = (wchar_t *)malloc(n * sizeof(wchar_t));
        if (!buf) { errno = ENOMEM; return 0; }
    } else if (len > n) {
        errno = ERANGE;
        return 0;
    }
    to_w(r, buf, n);
    return buf;
}

wchar_t *w9x__wgetcwd(wchar_t *buf, int n)
{
    char r[MAX_PATH * 2];
    if (!n_getcwd(r, sizeof r)) return 0;
    return cwd_result(r, buf, n);
}

wchar_t *w9x__wgetdcwd(int drive, wchar_t *buf, int n)
{
    char r[MAX_PATH * 2];
    if (!n_getdcwd(drive, r, sizeof r)) return 0;
    return cwd_result(r, buf, n);
}

int w9x__wsopen(const wchar_t *p, int oflag, int shflag, ...)
{
    char a[MAX_PATH * 2];
    int pmode = 0;
    va_list ap;
    va_start(ap, shflag);
    if (oflag & 0x0100 /* _O_CREAT */) pmode = va_arg(ap, int);
    va_end(ap);
    return to_a(p, a, sizeof a) ? n_sopen(a, oflag, shflag, pmode) : -1;
}

int w9x__wopen(const wchar_t *p, int oflag, ...)
{
    int pmode = 0;
    va_list ap;
    va_start(ap, oflag);
    if (oflag & 0x0100) pmode = va_arg(ap, int);
    va_end(ap);
    return w9x__wsopen(p, oflag, 0x40 /* _SH_DENYNO */, pmode);
}

int w9x__wstat(const wchar_t *p, void *st)
{
    char a[MAX_PATH * 2];
    return to_a(p, a, sizeof a) ? n_stat(a, st) : -1;
}
