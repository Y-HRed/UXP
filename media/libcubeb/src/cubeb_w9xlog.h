/* Darkside: audio trace for Windows 9x debugging. Set DARKSIDE_AUDIO_LOG to a
   file path to append one line per event; flushed per line so it survives
   a hang. Off (one GetEnvironmentVariable call) when unset. */
#ifndef CUBEB_W9XLOG_H
#define CUBEB_W9XLOG_H
#if defined(_WIN32)
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
static void
ds_audio_log(const char * fmt, ...)
{
  static int state = -1;
  static char path[MAX_PATH];
  char b[512];
  int n;
  DWORD w;
  HANDLE h;
  va_list ap;
  if (state < 0) {
    state = GetEnvironmentVariableA("DARKSIDE_AUDIO_LOG", path, sizeof path) > 0;
  }
  if (!state) {
    return;
  }
  n = _snprintf(b, sizeof b - 2, "%lu t%lu ", GetTickCount(), GetCurrentThreadId());
  va_start(ap, fmt);
  n += _vsnprintf(b + n, sizeof b - 2 - n, fmt, ap);
  va_end(ap);
  if (n < 0 || n > (int) sizeof b - 2) {
    n = sizeof b - 2;
  }
  b[n++] = '\r';
  b[n++] = '\n';
  h = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                  OPEN_ALWAYS, 0, NULL);
  if (h != INVALID_HANDLE_VALUE) {
    SetFilePointer(h, 0, NULL, FILE_END);
    WriteFile(h, b, n, &w, NULL);
    FlushFileBuffers(h);
    CloseHandle(h);
  }
}
#else
#define ds_audio_log(...) do {} while (0)
#endif
#endif
