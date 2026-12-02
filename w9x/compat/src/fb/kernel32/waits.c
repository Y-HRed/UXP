/* RegisterWaitForSingleObject / UnregisterWait(Ex) for Windows 9x:
   one helper thread per registered wait. */
#include "w9xutil.h"

typedef struct {
    DWORD magic;
    HANDLE object;
    WAITORTIMERCALLBACK cb;
    PVOID ctx;
    DWORD timeout;
    ULONG flags;
    HANDLE cancel;   /* set to stop the wait */
    HANDLE thread;
    DWORD tid;
    volatile LONG done;
} W9XWAIT;
#define WAIT_MAGIC 0x57395754

static DWORD WINAPI wait_thread(LPVOID p)
{
    W9XWAIT *w = (W9XWAIT *)p;
    HANDLE hs[2];
    hs[0] = w->cancel;
    hs[1] = w->object;
    for (;;) {
        DWORD r = WaitForMultipleObjects(2, hs, FALSE, w->timeout);
        if (r == WAIT_OBJECT_0)
            break;                                   /* unregistered */
        if (r == WAIT_OBJECT_0 + 1 || r == WAIT_TIMEOUT) {
            w->cb(w->ctx, r == WAIT_TIMEOUT);
            if (w->flags & WT_EXECUTEONLYONCE)
                break;
            continue;
        }
        break;                                       /* bad handle */
    }
    InterlockedExchange(&w->done, 1);
    return 0;
}

BOOL WINAPI w9x_RegisterWaitForSingleObject(PHANDLE out, HANDLE obj, WAITORTIMERCALLBACK cb,
                                            PVOID ctx, ULONG timeout, ULONG flags)
{
    W9XWAIT *w;
    DWORD tid;
    if (!out || !cb) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    w = (W9XWAIT *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof *w);
    if (!w)
        return FALSE;
    w->magic = WAIT_MAGIC;
    w->object = obj;
    w->cb = cb;
    w->ctx = ctx;
    w->timeout = timeout;
    w->flags = flags;
    w->cancel = CreateEventA(0, TRUE, FALSE, 0);
    w->thread = CreateThread(0, 0, wait_thread, w, 0, &tid);
    w->tid = tid;
    if (!w->cancel || !w->thread) {
        if (w->cancel) CloseHandle(w->cancel);
        HeapFree(GetProcessHeap(), 0, w);
        return FALSE;
    }
    *out = (HANDLE)w;
    return TRUE;
}

BOOL WINAPI w9x_UnregisterWaitEx(HANDLE h, HANDLE completion)
{
    W9XWAIT *w = (W9XWAIT *)h;
    if (!w || w->magic != WAIT_MAGIC) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    SetEvent(w->cancel);
    /* Block for running callbacks when asked to (INVALID_HANDLE_VALUE), unless
       we are the wait thread itself. */
    if (GetCurrentThreadId() == w->tid)
        ; /* called from the callback: can't wait for ourselves */
    else if (completion == INVALID_HANDLE_VALUE)
        WaitForSingleObject(w->thread, INFINITE);
    else if (completion && completion != INVALID_HANDLE_VALUE) {
        WaitForSingleObject(w->thread, INFINITE);
        SetEvent(completion);
    }
    /* The thread may still be running if we didn't wait; leak the small block
       in that case rather than free it under the thread. */
    if (w->done) {
        CloseHandle(w->thread);
        CloseHandle(w->cancel);
        w->magic = 0;
        HeapFree(GetProcessHeap(), 0, w);
    }
    return TRUE;
}

BOOL WINAPI w9x_UnregisterWait(HANDLE h)
{
    return w9x_UnregisterWaitEx(h, 0);
}
