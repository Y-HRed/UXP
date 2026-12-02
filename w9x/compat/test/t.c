#include <windows.h>
#include <stdio.h>
int main(void){
  LARGE_INTEGER li; HANDLE h; BOOL ok;
  ULONGLONG t = GetTickCount64();
  h = CreateFileA("C:\\WINDOWS\\WIN.INI", GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
  ok = GetFileSizeEx(h, &li);
  printf("tick64=%lu ok=%d err=%lu\n", (unsigned long)t, ok, GetLastError());
  MessageBoxW(0, L"Unicode via unicows", L"w9xcompat", 0);
  return 0;
}
