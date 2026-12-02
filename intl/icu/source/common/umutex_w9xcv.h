// Win9x/MinGW: std::condition_variable for GCC's win32 thread model when
// targeting pre-Vista Windows, where libstdc++ only offers it on Vista+.
// Semaphore-based; callers must re-check their predicate (ICU always does).
#ifndef UMUTEX_W9XCV_H
#define UMUTEX_W9XCV_H
#include <mutex>
#include <windows.h>

namespace std {
class condition_variable {
    CRITICAL_SECTION fLock;
    HANDLE fSem;
    long fWaiters;
public:
    condition_variable() : fWaiters(0) {
        InitializeCriticalSection(&fLock);
        fSem = CreateSemaphoreA(nullptr, 0, 0x7fffffff, nullptr);
    }
    ~condition_variable() {
        CloseHandle(fSem);
        DeleteCriticalSection(&fLock);
    }
    condition_variable(const condition_variable&) = delete;
    condition_variable& operator=(const condition_variable&) = delete;

    void wait(unique_lock<mutex>& lk) {
        EnterCriticalSection(&fLock);
        ++fWaiters;
        LeaveCriticalSection(&fLock);
        lk.unlock();
        WaitForSingleObject(fSem, INFINITE);
        lk.lock();
    }
    template <class Pred> void wait(unique_lock<mutex>& lk, Pred p) {
        while (!p()) wait(lk);
    }
    void notify_one() {
        EnterCriticalSection(&fLock);
        if (fWaiters > 0) { --fWaiters; ReleaseSemaphore(fSem, 1, nullptr); }
        LeaveCriticalSection(&fLock);
    }
    void notify_all() {
        EnterCriticalSection(&fLock);
        if (fWaiters > 0) { ReleaseSemaphore(fSem, fWaiters, nullptr); fWaiters = 0; }
        LeaveCriticalSection(&fLock);
    }
};
}  // namespace std
#endif
