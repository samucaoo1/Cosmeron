#pragma once

#include "../Impl/Common.inc"

#include <errno.h>
#include <time.h>

#if OS_WINDOWS
#include <windows.h>
#include <bcrypt.h>
#elif OS_LINUX || OS_WASI
#include <sys/random.h>
#elif OS_MAC || OS_BSD || OS_SOLARIS || OS_UNIX
#include <fcntl.h>
#include <unistd.h>
#if OS_MAC || OS_FREEBSD || OS_SOLARIS
#include <pthread.h>
#endif
#endif

#if OS_WINDOWS
typedef NTSTATUS (WINAPI *MODULE_ITYPE(Random, BCryptGenRandomFn))(
    BCRYPT_ALG_HANDLE, PUCHAR, ULONG, ULONG);

typedef struct MODULE_ITYPE(Random, BCryptAPIState) {
  HMODULE module;
  MODULE_ITYPE(Random, BCryptGenRandomFn) genRandom;
} MODULE_ITYPE(Random, BCryptAPIState);
#endif

/* ========================================================================== */
/* Package Declarations: Random_EntropyPool & Random_Entropy                  */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    PACKAGE(EntropyPool,
        OPERATION(Init, (MODULE_TYPE(Random, EntropyPool) *pool)),
        OPERATION(Add,
                  (MODULE_TYPE(Random, EntropyPool) *pool, uint64_t value)),
        OPERATION(Finalize,
                  (const MODULE_TYPE(Random, EntropyPool) *pool,
                   uint64_t *outValue))
    ),

    PACKAGE(Entropy,
        OPERATION(System, (void *destination, size_t size)),
        FUNCTION(uint64_t, Address, (void)),
        FUNCTION(uint64_t, Clock, (void)),
        FUNCTION(uint64_t, Jitter, (void)),
        FUNCTION(uint64_t, Thread, (void)),
        FUNCTION(uint64_t, Time, (void)),
        FUNCTION(uint64_t, Collect, (void))
    )
));

#include "Impl/Entropy.impl"

/* EOF */
