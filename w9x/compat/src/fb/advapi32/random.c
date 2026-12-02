/* RtlGenRandom (advapi32!SystemFunction036) for Windows 9x via CryptoAPI. */
#include "w9xutil.h"
#include <wincrypt.h>

BOOLEAN WINAPI w9x_SystemFunction036(PVOID buf, ULONG len)
{
    static HCRYPTPROV prov;
    unsigned char *p = (unsigned char *)buf;
    ULONG i;
    if (!prov && !CryptAcquireContextA(&prov, 0, 0, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT | CRYPT_SILENT) &&
        !CryptAcquireContextA(&prov, 0, 0, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT))
        prov = 0;
    if (prov && CryptGenRandom(prov, len, p))
        return TRUE;
    {
        /* Last resort: a time-seeded xorshift. Not cryptographic. */
        static ULONG s;
        LARGE_INTEGER q;
        QueryPerformanceCounter(&q);
        s ^= q.LowPart ^ GetTickCount() ^ (GetCurrentThreadId() << 16);
        for (i = 0; i < len; i++) {
            s ^= s << 13; s ^= s >> 17; s ^= s << 5;
            p[i] = (unsigned char)s;
        }
    }
    return TRUE;
}

/* CryptAcquireContextW: unicows' version fails on flags older CryptoAPI
   doesn't know (CRYPT_SILENT). Convert the names and retry without it. */
BOOL WINAPI w9x_CryptAcquireContextW(HCRYPTPROV *prov, LPCWSTR cont, LPCWSTR provname,
                                     DWORD type, DWORD flags)
{
    char c[MAX_PATH], p[MAX_PATH];
    LPCSTR ca = 0, pa = 0;
    if (cont) {
        WideCharToMultiByte(CP_ACP, 0, cont, -1, c, sizeof c, 0, 0);
        ca = c;
    }
    if (provname) {
        WideCharToMultiByte(CP_ACP, 0, provname, -1, p, sizeof p, 0, 0);
        pa = p;
    }
    if (CryptAcquireContextA(prov, ca, pa, type, flags))
        return TRUE;
    if ((flags & CRYPT_SILENT) && CryptAcquireContextA(prov, ca, pa, type, flags & ~CRYPT_SILENT))
        return TRUE;
    {
        DWORD e = GetLastError();
        w9xu_logf("CryptAcquireContextW-failed", ca ? ca : "", e);
        SetLastError(e);
    }
    return FALSE;
}
