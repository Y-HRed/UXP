/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

/*
 * Darkside start-up splash screen (Windows).
 *
 * Startup on Windows 9x machines can take a long time, so the launcher shows
 * a Netscape/Mozilla Suite style splash with an animated throbber from the
 * moment it starts. The splash lives on its own thread with its own message
 * loop, so it keeps animating while the main thread is busy loading
 * libraries and the profile. It closes itself as soon as any visible
 * Mozilla window of this process appears (the browser window, the profile
 * manager, an error dialog), or after a long timeout.
 *
 * Plain ANSI Win32 and GDI only, so it runs on Windows 95/98/Me as well as NT.
 */

#include <windows.h>
#include <string.h>
#include "darksideSplash.h"

namespace {

const char kClassName[] = "DarksideSplashWindow";
const UINT_PTR kAnimTimer = 1;
const UINT_PTR kCheckTimer = 2;
const UINT kFrameMs = 70;
const UINT kCheckMs = 150;
const DWORD kMaxLifetimeMs = 15 * 60 * 1000;

// Where the throbber goes on the splash bitmap, and its frame size
const int kThrobberX = 12;
const int kThrobberYFromBottom = 27;
const int kThrobberSize = 20;

HINSTANCE sInstance;
HBITMAP sSplash;
HBITMAP sThrobber;
int sSplashW, sSplashH, sFrames, sFrame;
DWORD sStartTick;
DWORD sPid;
HANDLE sThread;
HWND sWindow;

struct FindState {
  bool found;
};

BOOL CALLBACK
FindAppWindow(HWND aWnd, LPARAM aParam)
{
  DWORD pid = 0;
  GetWindowThreadProcessId(aWnd, &pid);
  if (pid != sPid || aWnd == sWindow || !IsWindowVisible(aWnd)) {
    return TRUE;
  }
  char cls[64];
  if (!GetClassNameA(aWnd, cls, sizeof(cls))) {
    return TRUE;
  }
  // MozillaWindowClass, MozillaDialogClass, ...; also plain dialogs (#32770)
  // such as "profile in use" message boxes
  if (strncmp(cls, "Mozilla", 7) == 0 || strcmp(cls, "#32770") == 0) {
    RECT r;
    GetWindowRect(aWnd, &r);
    if (r.right - r.left >= 120 && r.bottom - r.top >= 60) {
      reinterpret_cast<FindState*>(aParam)->found = true;
      return FALSE;
    }
  }
  return TRUE;
}

void
Paint(HDC aDC)
{
  HDC mem = CreateCompatibleDC(aDC);
  if (!mem) {
    return;
  }
  HGDIOBJ old = SelectObject(mem, sSplash);
  BitBlt(aDC, 0, 0, sSplashW, sSplashH, mem, 0, 0, SRCCOPY);
  if (sThrobber && sFrames > 0) {
    SelectObject(mem, sThrobber);
    BitBlt(aDC, kThrobberX, sSplashH - kThrobberYFromBottom, kThrobberSize,
           kThrobberSize, mem, sFrame * kThrobberSize, 0, SRCCOPY);
  }
  SelectObject(mem, old);
  DeleteDC(mem);
}

LRESULT CALLBACK
SplashProc(HWND aWnd, UINT aMsg, WPARAM aW, LPARAM aL)
{
  switch (aMsg) {
    case WM_PAINT: {
      PAINTSTRUCT ps;
      HDC dc = BeginPaint(aWnd, &ps);
      Paint(dc);
      EndPaint(aWnd, &ps);
      return 0;
    }
    case WM_ERASEBKGND:
      return 1;
    case WM_TIMER:
      if (aW == kAnimTimer && sFrames > 0) {
        sFrame = (sFrame + 1) % sFrames;
        RECT r = { kThrobberX, sSplashH - kThrobberYFromBottom,
                   kThrobberX + kThrobberSize,
                   sSplashH - kThrobberYFromBottom + kThrobberSize };
        InvalidateRect(aWnd, &r, FALSE);
      } else if (aW == kCheckTimer) {
        FindState st = { false };
        EnumWindows(FindAppWindow, reinterpret_cast<LPARAM>(&st));
        if (st.found || GetTickCount() - sStartTick > kMaxLifetimeMs) {
          DestroyWindow(aWnd);
        }
      }
      return 0;
    case WM_LBUTTONDOWN:
      // a click dismisses it, as on the old Netscape splash
      DestroyWindow(aWnd);
      return 0;
    case WM_DESTROY:
      KillTimer(aWnd, kAnimTimer);
      KillTimer(aWnd, kCheckTimer);
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcA(aWnd, aMsg, aW, aL);
}

DWORD WINAPI
SplashThread(LPVOID)
{
  WNDCLASSA wc;
  memset(&wc, 0, sizeof(wc));
  wc.lpfnWndProc = SplashProc;
  wc.hInstance = sInstance;
  wc.hCursor = LoadCursorA(nullptr, (LPCSTR)IDC_APPSTARTING);
  wc.lpszClassName = kClassName;
  if (!RegisterClassA(&wc)) {
    return 0;
  }

  // Centre on the work area of the primary monitor
  RECT work;
  if (!SystemParametersInfoA(SPI_GETWORKAREA, 0, &work, 0)) {
    work.left = work.top = 0;
    work.right = GetSystemMetrics(SM_CXSCREEN);
    work.bottom = GetSystemMetrics(SM_CYSCREEN);
  }
  int x = work.left + ((work.right - work.left) - sSplashW) / 2;
  int y = work.top + ((work.bottom - work.top) - sSplashH) / 2;

  sWindow = CreateWindowExA(WS_EX_TOOLWINDOW, kClassName, "Darkside",
                            WS_POPUP | WS_BORDER, x, y, sSplashW + 2,
                            sSplashH + 2, nullptr, nullptr, sInstance,
                            nullptr);
  if (!sWindow) {
    return 0;
  }
  // WS_BORDER takes a pixel each side; keep the bitmap at the client origin
  RECT cr;
  GetClientRect(sWindow, &cr);
  SetWindowPos(sWindow, nullptr, 0, 0,
               sSplashW + (sSplashW + 2 - cr.right),
               sSplashH + (sSplashH + 2 - cr.bottom),
               SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  ShowWindow(sWindow, SW_SHOWNORMAL);
  UpdateWindow(sWindow);
  SetTimer(sWindow, kAnimTimer, kFrameMs, nullptr);
  SetTimer(sWindow, kCheckTimer, kCheckMs, nullptr);

  MSG msg;
  while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessageA(&msg);
  }
  sWindow = nullptr;
  DeleteObject(sSplash);
  if (sThrobber) {
    DeleteObject(sThrobber);
  }
  sSplash = sThrobber = nullptr;
  return 0;
}

bool
ArgPresent(int argc, char** argv, const char* aName)
{
  for (int i = 1; i < argc; i++) {
    const char* a = argv[i];
    if (*a == '-' || *a == '/') {
      a++;
      if (*a == '-') {
        a++;
      }
      if (_stricmp(a, aName) == 0) {
        return true;
      }
    }
  }
  return false;
}

} // namespace

void
DarksideShowSplash(int argc, char** argv, const char* aRemoteWindowClass)
{
  if (ArgPresent(argc, argv, "nosplash") || ArgPresent(argc, argv, "silent") ||
      ArgPresent(argc, argv, "headless") || ArgPresent(argc, argv, "h") ||
      ArgPresent(argc, argv, "help") || ArgPresent(argc, argv, "v") ||
      ArgPresent(argc, argv, "version") || ArgPresent(argc, argv, "?")) {
    return;
  }
  // Already running: this process only hands the command line over and exits
  if (aRemoteWindowClass && FindWindowA(aRemoteWindowClass, nullptr)) {
    return;
  }

  sInstance = GetModuleHandleA(nullptr);
  sSplash = (HBITMAP)LoadImageA(sInstance, MAKEINTRESOURCEA(IDB_DS_SPLASH),
                                IMAGE_BITMAP, 0, 0, 0);
  if (!sSplash) {
    return;
  }
  BITMAP bm;
  GetObjectA(sSplash, sizeof(bm), &bm);
  sSplashW = bm.bmWidth;
  sSplashH = bm.bmHeight;

  sThrobber = (HBITMAP)LoadImageA(sInstance, MAKEINTRESOURCEA(IDB_DS_THROBBER),
                                  IMAGE_BITMAP, 0, 0, 0);
  if (sThrobber && GetObjectA(sThrobber, sizeof(bm), &bm)) {
    sFrames = bm.bmWidth / kThrobberSize;
  }

  sPid = GetCurrentProcessId();
  sStartTick = GetTickCount();
  DWORD tid;
  sThread = CreateThread(nullptr, 0, SplashThread, nullptr, 0, &tid);
  if (sThread) {
    CloseHandle(sThread);
    sThread = nullptr;
  } else {
    DeleteObject(sSplash);
    sSplash = nullptr;
  }
}
