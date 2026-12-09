/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

/*
 * A small sampling profiler that works on Windows 9x, where none of the usual
 * tools run. Off unless the environment variable DARKSIDE_PROFILE names an
 * output file:
 *
 *   set DARKSIDE_PROFILE=C:\PROFILE.BIN
 *   set DARKSIDE_PROFILE_MS=20          (sampling interval, default 20 ms)
 *
 * Every interval it suspends each thread of the process in turn, reads its
 * instruction pointer and walks the frame-pointer chain (the build keeps
 * frame pointers), then resumes it. Nothing is allocated and no I/O happens
 * while a thread is suspended, so a thread holding the heap or a file lock
 * cannot deadlock the sampler. The module list is written whenever it
 * changes so addresses can be symbolized later
 * (w9x/tools/profile.py).
 *
 * File format, little-endian records:
 *   'M' u32 base, u32 size, u16 len, char name[len]     module
 *   'S' u32 ms, u32 tid, u16 n, u32 pc[n]               sample, pc[0] = EIP
 */

#include <windows.h>
#include <tlhelp32.h>
#include <string.h>
#include "darksideProfiler.h"

namespace {

const int kMaxFrames = 48;
const int kMaxThreads = 64;
const int kMaxModules = 160;
const DWORD kBufSize = 256 * 1024;

HANDLE sFile = INVALID_HANDLE_VALUE;
char* sBuf;
DWORD sLen;
DWORD sInterval = 20;
DWORD sPid;
DWORD sSelf;
LARGE_INTEGER sFreq, sStart;

struct Module { DWORD base, size; };
Module sModules[kMaxModules];
int sModuleCount;

void
Put(const void* aData, DWORD aLen)
{
  if (sLen + aLen > kBufSize) {
    DWORD w;
    WriteFile(sFile, sBuf, sLen, &w, nullptr);
    // commit, so the file's size on disk is current even if the process
    // never exits cleanly (FAT only records it on close or commit)
    FlushFileBuffers(sFile);
    sLen = 0;
  }
  memcpy(sBuf + sLen, aData, aLen);
  sLen += aLen;
}

void
Flush()
{
  if (sLen) {
    DWORD w;
    WriteFile(sFile, sBuf, sLen, &w, nullptr);
    sLen = 0;
  }
  // commit every few seconds so the file's size on disk stays current when
  // the browser is killed or the machine is switched off
  static DWORD sLastCommit;
  DWORD now = GetTickCount();
  if (now - sLastCommit > 5000) {
    FlushFileBuffers(sFile);
    sLastCommit = now;
  }
}

bool
InCode(DWORD aAddr)
{
  for (int i = 0; i < sModuleCount; i++) {
    if (aAddr - sModules[i].base < sModules[i].size) {
      return true;
    }
  }
  return false;
}

// Re-reads the module list; writes it out if it changed.
void
UpdateModules()
{
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, sPid);
  if (snap == INVALID_HANDLE_VALUE) {
    return;
  }
  Module found[kMaxModules];
  int n = 0;
  MODULEENTRY32 me;
  me.dwSize = sizeof(me);
  bool changed = false;
  for (BOOL ok = Module32First(snap, &me); ok && n < kMaxModules;
       ok = Module32Next(snap, &me)) {
    found[n].base = (DWORD)(DWORD_PTR)me.modBaseAddr;
    found[n].size = me.modBaseSize;
    bool known = false;
    for (int i = 0; i < sModuleCount; i++) {
      if (sModules[i].base == found[n].base && sModules[i].size == found[n].size) {
        known = true;
        break;
      }
    }
    if (!known) {
      changed = true;
      const char* name = me.szExePath;
      WORD len = (WORD)strlen(name);
      Put("M", 1);
      Put(&found[n].base, 4);
      Put(&found[n].size, 4);
      Put(&len, 2);
      Put(name, len);
    }
    n++;
  }
  CloseHandle(snap);
  if (changed || n != sModuleCount) {
    memcpy(sModules, found, n * sizeof(Module));
    sModuleCount = n;
  }
}

DWORD
Now()
{
  LARGE_INTEGER t;
  QueryPerformanceCounter(&t);
  return (DWORD)((t.QuadPart - sStart.QuadPart) * 1000 / sFreq.QuadPart);
}

void
SampleThread(DWORD aTid)
{
  HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT |
                        THREAD_QUERY_INFORMATION, FALSE, aTid);
  if (!h) {
    return;
  }
  DWORD pcs[kMaxFrames];
  WORD n = 0;
  if (SuspendThread(h) != (DWORD)-1) {
    CONTEXT ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
    if (GetThreadContext(h, &ctx)) {
      pcs[n++] = ctx.Eip;
      DWORD fp = ctx.Ebp;
      DWORD lo = ctx.Esp;
      // Walk the EBP chain: [fp] = caller's fp, [fp+4] = return address
      while (n < kMaxFrames && fp >= lo && fp - lo < 4 * 1024 * 1024 &&
             !(fp & 3) && !IsBadReadPtr((void*)(DWORD_PTR)fp, 8)) {
        DWORD next = ((DWORD*)(DWORD_PTR)fp)[0];
        DWORD ret = ((DWORD*)(DWORD_PTR)fp)[1];
        if (!InCode(ret)) {
          break;
        }
        pcs[n++] = ret;
        if (next <= fp) {
          break;
        }
        lo = fp + 8;
        fp = next;
      }
    }
    ResumeThread(h);
  }
  CloseHandle(h);
  if (n) {
    DWORD ms = Now();
    Put("S", 1);
    Put(&ms, 4);
    Put(&aTid, 4);
    Put(&n, 2);
    Put(pcs, n * 4);
  }
}

DWORD WINAPI
ProfilerThread(LPVOID)
{
  DWORD lastModules = 0, lastFlush = 0;
  UpdateModules();
  for (;;) {
    Sleep(sInterval);
    DWORD now = GetTickCount();
    if (now - lastModules > 1000) {
      UpdateModules();
      lastModules = now;
    }
    // Collect thread ids first, then sample: no snapshot held while suspended
    DWORD tids[kMaxThreads];
    int count = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap != INVALID_HANDLE_VALUE) {
      THREADENTRY32 te;
      te.dwSize = sizeof(te);
      for (BOOL ok = Thread32First(snap, &te); ok && count < kMaxThreads;
           ok = Thread32Next(snap, &te)) {
        if (te.th32OwnerProcessID == sPid && te.th32ThreadID != sSelf) {
          tids[count++] = te.th32ThreadID;
        }
      }
      CloseHandle(snap);
    }
    for (int i = 0; i < count; i++) {
      SampleThread(tids[i]);
    }
    if (now - lastFlush > 1000) {
      Flush();
      lastFlush = now;
    }
  }
  return 0;
}

} // namespace

void
DarksideStartProfiler()
{
  char path[MAX_PATH], ms[16];
  if (!GetEnvironmentVariableA("DARKSIDE_PROFILE", path, sizeof(path))) {
    return;
  }
  if (GetEnvironmentVariableA("DARKSIDE_PROFILE_MS", ms, sizeof(ms))) {
    DWORD v = 0;
    for (const char* p = ms; *p >= '0' && *p <= '9'; p++) {
      v = v * 10 + (*p - '0');
    }
    if (v >= 1) {
      sInterval = v;
    }
  }
  sFile = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                      CREATE_ALWAYS, 0, nullptr);
  if (sFile == INVALID_HANDLE_VALUE) {
    return;
  }
  sBuf = (char*)VirtualAlloc(nullptr, kBufSize, MEM_COMMIT, PAGE_READWRITE);
  if (!sBuf) {
    CloseHandle(sFile);
    return;
  }
  QueryPerformanceFrequency(&sFreq);
  QueryPerformanceCounter(&sStart);
  sPid = GetCurrentProcessId();
  HANDLE t = CreateThread(nullptr, 64 * 1024, ProfilerThread, nullptr,
                          CREATE_SUSPENDED, &sSelf);
  if (t) {
    SetThreadPriority(t, THREAD_PRIORITY_TIME_CRITICAL);
    ResumeThread(t);
    CloseHandle(t);
  }
}
