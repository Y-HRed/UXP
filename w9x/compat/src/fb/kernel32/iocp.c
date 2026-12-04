/* I/O completion ports for Windows 9x, enough for Chromium's IPC message
   pump (base::MessagePumpForIO): the 9x kernel32 exports these as stubs that
   fail at once, and the pump then spins on its I/O thread at full CPU.

   A port is a semaphore (the returned handle, so CloseHandle works) plus a
   queue of posted packets. PostQueuedCompletionStatus queues a packet and
   releases the semaphore; GetQueuedCompletionStatus waits on it with the
   caller's timeout. Associating a file handle with a port is accepted but
   delivers nothing: 9x has no overlapped I/O on pipes, and Darkside runs
   single-process, so no IPC pipes are opened. */
#include "w9xutil.h"

typedef struct {
    DWORD bytes;
    ULONG_PTR key;
    LPOVERLAPPED ov;
} PACKET;

typedef struct PORT {
    struct PORT *next;
    HANDLE sem;
    CRITICAL_SECTION lock;
    PACKET *q;
    DWORD cap, head, count;
} PORT;

static PORT *ports;
static CRITICAL_SECTION ports_lock;
static volatile LONG ports_init;

static void init_ports(void)
{
    if (InterlockedCompareExchange((LONG *)&ports_init, 1, 0) == 0) {
        InitializeCriticalSection(&ports_lock);
        InterlockedExchange((LONG *)&ports_init, 2);
    }
    while (ports_init != 2)
        Sleep(0);
}

static PORT *find_port(HANDLE h)
{
    PORT *p;
    init_ports();
    EnterCriticalSection(&ports_lock);
    for (p = ports; p && p->sem != h; p = p->next)
        ;
    LeaveCriticalSection(&ports_lock);
    return p;
}

HANDLE WINAPI w9x_CreateIoCompletionPort(HANDLE file, HANDLE existing, ULONG_PTR key, DWORD threads)
{
    PORT *p;
    (void)key; (void)threads;
    if (existing) {
        /* associate a handle with a port: accepted, never completes */
        if (!find_port(existing)) {
            SetLastError(ERROR_INVALID_PARAMETER);
            return NULL;
        }
        return existing;
    }
    if (file != INVALID_HANDLE_VALUE) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    p = (PORT *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof *p);
    if (!p)
        return NULL;
    p->cap = 64;
    p->q = (PACKET *)HeapAlloc(GetProcessHeap(), 0, p->cap * sizeof(PACKET));
    p->sem = CreateSemaphoreA(NULL, 0, 0x7fffffff, NULL);
    if (!p->q || !p->sem) {
        if (p->sem) CloseHandle(p->sem);
        if (p->q) HeapFree(GetProcessHeap(), 0, p->q);
        HeapFree(GetProcessHeap(), 0, p);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    InitializeCriticalSection(&p->lock);
    init_ports();
    EnterCriticalSection(&ports_lock);
    p->next = ports;
    ports = p;
    LeaveCriticalSection(&ports_lock);
    return p->sem;
}

BOOL WINAPI w9x_PostQueuedCompletionStatus(HANDLE port, DWORD bytes, ULONG_PTR key, LPOVERLAPPED ov)
{
    PORT *p = find_port(port);
    if (!p) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    EnterCriticalSection(&p->lock);
    if (p->count == p->cap) {
        DWORD i, ncap = p->cap * 2;
        PACKET *nq = (PACKET *)HeapAlloc(GetProcessHeap(), 0, ncap * sizeof(PACKET));
        if (!nq) {
            LeaveCriticalSection(&p->lock);
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
            return FALSE;
        }
        for (i = 0; i < p->count; i++)
            nq[i] = p->q[(p->head + i) % p->cap];
        HeapFree(GetProcessHeap(), 0, p->q);
        p->q = nq;
        p->cap = ncap;
        p->head = 0;
    }
    p->q[(p->head + p->count) % p->cap].bytes = bytes;
    p->q[(p->head + p->count) % p->cap].key = key;
    p->q[(p->head + p->count) % p->cap].ov = ov;
    p->count++;
    LeaveCriticalSection(&p->lock);
    ReleaseSemaphore(p->sem, 1, NULL);
    return TRUE;
}

BOOL WINAPI w9x_GetQueuedCompletionStatus(HANDLE port, LPDWORD bytes, PULONG_PTR key,
                                          LPOVERLAPPED *ov, DWORD timeout)
{
    PORT *p = find_port(port);
    DWORD r;
    if (!p) {
        if (ov) *ov = NULL;
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    r = WaitForSingleObject(p->sem, timeout);
    if (r != WAIT_OBJECT_0) {
        if (ov) *ov = NULL;
        SetLastError(r == WAIT_TIMEOUT ? WAIT_TIMEOUT : ERROR_INVALID_HANDLE);
        return FALSE;
    }
    EnterCriticalSection(&p->lock);
    if (bytes) *bytes = p->q[p->head].bytes;
    if (key) *key = p->q[p->head].key;
    if (ov) *ov = p->q[p->head].ov;
    p->head = (p->head + 1) % p->cap;
    p->count--;
    LeaveCriticalSection(&p->lock);
    return TRUE;
}
