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
/* Object Declaration: Concurrency_TRWLock                                    */
/* ========================================================================== */

#if OS_POSIX
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(RWLock,
        FIELDS(
            pthread_rwlock_t native;
        ),
        OPERATION(Create, ()),
        OPERATION(Destroy, ()),
        OPERATION(ReadLock, ()),
        OPERATION(TryReadLock, (bool *outAcquired)),
        OPERATION(ReadUnlock, ()),
        OPERATION(WriteLock, ()),
        OPERATION(TryWriteLock, (bool *outAcquired)),
        OPERATION(WriteUnlock, ())
    )
));
#elif OS_WINDOWS
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(RWLock,
        FIELDS(
            SRWLOCK native;
        ),
        OPERATION(Create, ()),
        OPERATION(Destroy, ()),
        OPERATION(ReadLock, ()),
        OPERATION(TryReadLock, (bool *outAcquired)),
        OPERATION(ReadUnlock, ()),
        OPERATION(WriteLock, ()),
        OPERATION(TryWriteLock, (bool *outAcquired)),
        OPERATION(WriteUnlock, ())
    )
));
#endif

#include "Impl/RWLock.impl"

/* EOF */
