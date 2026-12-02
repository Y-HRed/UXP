/* wininfo: list top-level windows (class, title, visibility, rect, pid). */
#include <windows.h>
#include <stdio.h>

static int g_show, g_close, g_kill;

static BOOL CALLBACK cb(HWND h, LPARAM l)
{
    char cls[64], title[80];
    RECT r;
    DWORD pid = 0;
    GetClassNameA(h, cls, sizeof cls);
    GetWindowTextA(h, title, sizeof title);
    GetWindowRect(h, &r);
    GetWindowThreadProcessId(h, &pid);
    if (l || strstr(cls, "Moz") || strstr(cls, "moz"))
        printf("%08lx pid=%08lx %s %-22s (%ld,%ld)-(%ld,%ld) \"%s\"\n", (unsigned long)(DWORD)h,
               (unsigned long)pid, IsWindowVisible(h) ? "VIS" : "hid", cls,
               r.left, r.top, r.right, r.bottom, title);
    if (g_close && !strcmp(cls, "MozillaWindowClass"))
        PostMessageA(h, WM_CLOSE, 0, 0);
    if (g_kill && strstr(cls, "Mozilla")) {
        HANDLE p = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
        if (p) { TerminateProcess(p, 1); CloseHandle(p); printf("killed %08lx\n", (unsigned long)pid); }
    }
    if (g_show && !strcmp(cls, "MozillaWindowClass")) {
        ShowWindow(h, SW_SHOWNORMAL);
        MoveWindow(h, 0, 0, 640, 440, TRUE);
    }
    return TRUE;
}

int main(int argc, char **argv)
{
    /* wininfo [all] [show] */
    int i, all = 0;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "show")) g_show = 1;
        if (!strcmp(argv[i], "close")) g_close = 1;
        if (!strcmp(argv[i], "kill")) g_kill = 1;
        if (!strcmp(argv[i], "all")) all = 1;
    }
    EnumWindows(cb, all);
    return 0;
}
