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
