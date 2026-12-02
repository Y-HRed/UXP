/* w9xcompat: lazy API binding with Windows 9x fallbacks. */
#ifndef W9XCOMPAT_H
#define W9XCOMPAT_H
#include <windows.h>

struct w9x_api {
    const char *dll;
    const char *name;
    char mode;          /* 'u' unicows, 'f' fallback if missing, 'F' fallback on 9x, 's' stub */
    void **slot;        /* import pointer to patch */
    void *fallback;     /* our implementation, or 0 */
    void *fail;         /* returns 0 with ERROR_CALL_NOT_IMPLEMENTED */
};
#endif
