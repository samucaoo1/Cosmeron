#pragma once

#include "../Impl/Common.inc"
#include "../Impl/AutoLink.inc"
#include "../../../Core/Memory/Alloc.h"

#if OS_POSIX
#include <pthread.h>
#include <sched.h>
#elif OS_WINDOWS
#include <windows.h>
#else
#error "Concurrency native threading requires OS_POSIX or OS_WINDOWS (use Cooperative.h on single-threaded targets)"
#endif

/* ========================================================================== */
/* Delegate & Struct Declaration: Concurrency_TThreadId                       */
/* ========================================================================== */

COSMERON_PROTECTED(DELEGATE_PROCEDURE(ConcurrencyThreadEntry, ()));

#if OS_POSIX
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    STRUCT(ThreadId,
        FIELDS(
            pthread_t native;
        )
    ),

    OBJECT(Thread,
        FIELDS(
            MODULE_TYPE(Concurrency, ThreadId) id;
            bool joinable;
        ),
        OPERATION(Create, (TDELEGATE(ConcurrencyThreadEntry) entry)),
        OPERATION(Join, ()),
        OPERATION(Detach, ()),
        CONST_PREDICATE_INLINE(IsJoinable, (), {
          return self != NULL && self->joinable;
        })
    )
));
#elif OS_WINDOWS
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    STRUCT(ThreadId,
        FIELDS(
            DWORD native;
        )
    ),

    OBJECT(Thread,
        FIELDS(
            HANDLE handle;
            MODULE_TYPE(Concurrency, ThreadId) id;
            bool joinable;
        ),
        OPERATION(Create, (TDELEGATE(ConcurrencyThreadEntry) entry)),
        OPERATION(Join, ()),
        OPERATION(Detach, ()),
        CONST_PREDICATE_INLINE(IsJoinable, (), {
          return self != NULL && self->joinable;
        })
    )
));
#endif

/* ========================================================================== */
/* Package Declaration: Concurrency_CurrentThread                             */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    PACKAGE(CurrentThread,
        PROCEDURE(Yield, ()),
        FUNCTION(MODULE_TYPE(Concurrency, ThreadId), Id, ()),
        PREDICATE(Equal,
                  (MODULE_TYPE(Concurrency, ThreadId) first,
                   MODULE_TYPE(Concurrency, ThreadId) second))
    )
));

#include "Impl/Thread.impl"

/* EOF */
