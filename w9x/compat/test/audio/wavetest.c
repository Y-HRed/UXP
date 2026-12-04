/* What does waveOut on this machine accept? Mirrors cubeb_winmm's setup. */
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include <process.h>
#include <stdio.h>
#include <stdarg.h>
static void say(const char *fmt, ...);
#define fprintf(f, ...) say(__VA_ARGS__)

static FILE *out;
static unsigned __stdcall thr(void *p) { (void)p; return 0; }
static void CALLBACK cb(HWAVEOUT w, UINT m, DWORD_PTR u, DWORD_PTR a, DWORD_PTR b) {}

static void try_fmt(const char *name, WORD tag, WORD bits, DWORD rate) {
  WAVEFORMATEX f = {0};
  HWAVEOUT h;
  MMRESULT r;
  f.wFormatTag = tag; f.nChannels = 2; f.nSamplesPerSec = rate; f.wBitsPerSample = bits;
  f.nBlockAlign = bits * 2 / 8; f.nAvgBytesPerSec = rate * f.nBlockAlign;
  r = waveOutOpen(NULL, WAVE_MAPPER, &f, 0, 0, WAVE_FORMAT_QUERY);
  fprintf(out, "%-10s %5lu Hz query=%u ...", name, rate, r);
  if (r != MMSYSERR_NOERROR) { fprintf(out, "\n"); return; }
  r = waveOutOpen(&h, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL);
  fprintf(out, " null=%u", r);
  if (r == MMSYSERR_NOERROR) waveOutClose(h);
  {
    HANDLE ev = CreateEventA(NULL, FALSE, FALSE, NULL);
    r = waveOutOpen(&h, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT);
    fprintf(out, " event=%u", r);
    if (r == MMSYSERR_NOERROR) waveOutClose(h);
    CloseHandle(ev);
  }
  r = waveOutOpen(&h, WAVE_MAPPER, &f, (DWORD_PTR)cb, 0, CALLBACK_FUNCTION);
  fprintf(out, " function=%u\n", r);
  if (r == MMSYSERR_NOERROR) waveOutClose(h);
}

static void say(const char *fmt, ...) {
  char b[512]; va_list ap; DWORD n; HANDLE h;
  va_start(ap, fmt); n = (DWORD)_vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
  WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), b, n, &n, NULL);
  h = CreateFileA("C:\\WAVETEST.TXT", GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL);
  if (h != INVALID_HANDLE_VALUE) { SetFilePointer(h, 0, NULL, FILE_END); WriteFile(h, b, (DWORD)strlen(b), &n, NULL); FlushFileBuffers(h); CloseHandle(h); }
}

int main(void) {
  HANDLE t;
  DeleteFileA("C:\\WAVETEST.TXT");
  say("start\n");
  fprintf(out, "devices=%u\n", waveOutGetNumDevs());
  t = (HANDLE)_beginthreadex(NULL, 256 * 1024, thr, NULL, 0x00010000 /* STACK_SIZE_PARAM_IS_A_RESERVATION */, NULL);
  fprintf(out, "_beginthreadex with reservation flag: %s (err %lu)\n", t ? "ok" : "FAILED", GetLastError());
  if (t) { DWORD w = WaitForSingleObject(t, 5000); fprintf(out, "  thread finished: %s\n", w == WAIT_OBJECT_0 ? "yes" : "NO (timeout)"); CloseHandle(t); }
  t = (HANDLE)_beginthreadex(NULL, 256 * 1024, thr, NULL, 0, NULL);
  fprintf(out, "_beginthreadex plain: %s\n", t ? "ok" : "FAILED");
  try_fmt("pcm16", WAVE_FORMAT_PCM, 16, 44100);
  try_fmt("pcm16", WAVE_FORMAT_PCM, 16, 48000);
  try_fmt("float32", WAVE_FORMAT_IEEE_FLOAT, 32, 44100);
  try_fmt("float32", WAVE_FORMAT_IEEE_FLOAT, 32, 48000);
  say("end\n");
  return 0;
}
