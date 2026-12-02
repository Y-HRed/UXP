// Intentionally left blank for MSVC.
// MinGW has a real pthread.h, which libstdc++ needs.
#if defined(__MINGW32__)
#include_next <pthread.h>
#endif
