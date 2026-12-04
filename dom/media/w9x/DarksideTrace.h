/* Darkside: media trace for Windows 9x debugging, where MOZ_LOG writes
   nothing. Set DARKSIDE_MEDIA_LOG to a file path; one line per event,
   flushed per line. Off when unset. */
#ifndef DarksideTrace_h
#define DarksideTrace_h
#ifdef XP_WIN
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
static inline void
DarksideTraceV(const char* aPath, const char* aFmt, va_list ap)
{
  char b[512];
  int n = _snprintf(b, sizeof b - 2, "%lu t%lu ", GetTickCount(), GetCurrentThreadId());
  n += _vsnprintf(b + n, sizeof b - 2 - n, aFmt, ap);
  if (n < 0 || n > (int)sizeof b - 2) {
    n = sizeof b - 2;
  }
  b[n++] = '\r';
  b[n++] = '\n';
  HANDLE h = CreateFileA(aPath, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                         OPEN_ALWAYS, 0, nullptr);
  if (h != INVALID_HANDLE_VALUE) {
    DWORD w;
    SetFilePointer(h, 0, nullptr, FILE_END);
    WriteFile(h, b, n, &w, nullptr);
    CloseHandle(h);
  }
}
// Note: msvcrt on 9x has no %lld; print 64-bit values as %ld of a long.
static inline void
DarksideTrace(const char* aFmt, ...)
{
  static int sState = -1;
  static char sPath[MAX_PATH];
  if (sState < 0) {
    sState = GetEnvironmentVariableA("DARKSIDE_MEDIA_LOG", sPath, sizeof sPath) > 0;
  }
  if (sState) {
    va_list ap;
    va_start(ap, aFmt);
    DarksideTraceV(sPath, aFmt, ap);
    va_end(ap);
  }
}
static inline void
DarksideAudioTrace(const char* aFmt, ...)
{
  static int sState = -1;
  static char sPath[MAX_PATH];
  if (sState < 0) {
    sState = GetEnvironmentVariableA("DARKSIDE_AUDIO_LOG", sPath, sizeof sPath) > 0;
  }
  if (sState) {
    va_list ap;
    va_start(ap, aFmt);
    DarksideTraceV(sPath, aFmt, ap);
    va_end(ap);
  }
}
#define DS_TRACE(...) DarksideTrace(__VA_ARGS__)
#define DS_ATRACE(...) DarksideAudioTrace(__VA_ARGS__)
#else
#define DS_TRACE(...) do {} while (0)
#define DS_ATRACE(...) do {} while (0)
#endif
#endif
