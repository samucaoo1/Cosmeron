#pragma once

#include "../Impl/Common.inc"
#include "../Impl/AutoLink.inc"

#if OS_POSIX
#include <errno.h>
#include <pthread.h>
#elif OS_WINDOWS
#include <windows.h>
#else
#error "Concurrency native synchronization requires OS_POSIX or OS_WINDOWS (use Cooperative.h on single-threaded targets)"
#endif

/* ========================================================================== */
/* Object Declaration: Concurrency_TMutex                                     */
/* ========================================================================== */

#if OS_POSIX
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(Mutex,
        FIELDS(
            pthread_mutex_t native;
        ),
        OPERATION(Create, ()),
        OPERATION(Destroy, ()),
        OPERATION(Lock, ()),
        OPERATION(TryLock, (bool *outAcquired)),
        OPERATION(Unlock, ())
    )
));
#elif OS_WINDOWS
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(Mutex,
        FIELDS(
            SRWLOCK native;
        ),
        OPERATION(Create, ()),
        OPERATION(Destroy, ()),
        OPERATION(Lock, ()),
        OPERATION(TryLock, (bool *outAcquired)),
        OPERATION(Unlock, ())
    )
));
#endif

#include "Impl/Mutex.impl"

/* EOF */
