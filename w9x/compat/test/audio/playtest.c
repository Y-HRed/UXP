/* Does waveOut actually play here? Writes 2 s of a tone and polls the
   position, first plain, then with cubeb's open/pause/write/restart order. */
#include <windows.h>
#include <mmsystem.h>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static void say(const char *fmt, ...) {
  char b[512]; va_list ap; DWORD n; HANDLE h;
  va_start(ap, fmt); n = (DWORD)_vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
  WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), b, n, &n, NULL);
  h = CreateFileA("C:\\PLAYTEST.TXT", GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL);
  if (h != INVALID_HANDLE_VALUE) { SetFilePointer(h, 0, NULL, FILE_END); WriteFile(h, b, (DWORD)strlen(b), &n, NULL); FlushFileBuffers(h); CloseHandle(h); }
}

static short buf[44100 * 2 * 2];

static void run(int pause_first) {
  WAVEFORMATEX f = {0}; HWAVEOUT h; WAVEHDR hdr = {0}; MMRESULT r; MMTIME t; int i; DWORD t0;
  f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = 44100; f.wBitsPerSample = 16;
  f.nBlockAlign = 4; f.nAvgBytesPerSec = 44100 * 4;
  t0 = GetTickCount();
  r = waveOutOpen(&h, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL);
  say("%s: open=%u (%lu ms)\n", pause_first ? "pause/write/restart" : "plain write", r, GetTickCount() - t0);
  if (r) return;
  if (pause_first) say("  pause=%u\n", waveOutPause(h));
  hdr.lpData = (LPSTR)buf; hdr.dwBufferLength = sizeof buf;
  say("  prepare=%u", waveOutPrepareHeader(h, &hdr, sizeof hdr));
  say(" write=%u\n", waveOutWrite(h, &hdr, sizeof hdr));
  if (pause_first) say("  restart=%u\n", waveOutRestart(h));
  for (i = 0; i < 10; i++) {
    Sleep(500);
    t.wType = TIME_BYTES; waveOutGetPosition(h, &t, sizeof t);
    say("  %4lu ms: pos=%lu done=%d\n", GetTickCount() - t0, t.u.cb, (hdr.dwFlags & WHDR_DONE) != 0);
  }
  waveOutReset(h); waveOutUnprepareHeader(h, &hdr, sizeof hdr); waveOutClose(h);
}

int main(void) {
  int i;
  DeleteFileA("C:\\PLAYTEST.TXT");
  for (i = 0; i < 44100 * 2; i++) buf[2 * i] = buf[2 * i + 1] = (short)(8000 * sin(i * 2 * 3.14159265 * 440 / 44100));
  run(0);
  run(1);
  say("end\n");
  return 0;
}
