#pragma once

#if !OS_WINDOWS
#include <dlfcn.h>

/* POSIX dlsym represents function addresses as void pointers. memcpy avoids
 * ISO C object-pointer/function-pointer cast diagnostics. */
#define COSMERON_MACRO_INTERNAL_INPUT_DLSYM(LIBRARY, TARGET, NAME)             \
  do {                                                                         \
    void *cosmeronInputAddr_ = dlsym((LIBRARY), (NAME));                       \
    _Static_assert(sizeof(cosmeronInputAddr_) == sizeof(TARGET),               \
                   "POSIX function pointer size");                             \
    memcpy(&(TARGET), &cosmeronInputAddr_, sizeof(cosmeronInputAddr_));        \
  } while (0)
#endif

/* EOF */
