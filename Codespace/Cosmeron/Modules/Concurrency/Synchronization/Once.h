#pragma once

#include "../Impl/Common.inc"
#include "../Impl/AutoLink.inc"

#if OS_POSIX
#include <pthread.h>
#elif OS_WINDOWS
#include <windows.h>
#else
#error "Concurrency native synchronization requires OS_POSIX or OS_WINDOWS (use Cooperative.h on single-threaded targets)"
#endif

/* ========================================================================== */
/* Callable, Struct & Package Declaration: Concurrency_TOnce                  */
/* ========================================================================== */

COSMERON_PROTECTED(CALLABLE_PROCEDURE(ConcurrencyOnce, ()));

#if OS_POSIX
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    STRUCT(Once,
        FIELDS(
            pthread_once_t native;
        )
    )
));
#define CONCURRENCY_ONCE_INIT { PTHREAD_ONCE_INIT }
#elif OS_WINDOWS
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    STRUCT(Once,
        FIELDS(
            INIT_ONCE native;
        )
    )
));
#define CONCURRENCY_ONCE_INIT { INIT_ONCE_STATIC_INIT }
#endif

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    PACKAGE(Once,
        OPERATION(Call,
                  (MODULE_TYPE(Concurrency, Once) *once,
                   TCALLABLE(ConcurrencyOnce) callback))
    )
));

#include "Impl/Once.impl"

/* EOF */
