#pragma once

#include "Mutex.h"
#include "../../Chrono/Clock/Clock.h"

#if OS_POSIX
#include <time.h>
#endif

/* ========================================================================== */
/* Object Declaration: Concurrency_TCondition                                 */
/* ========================================================================== */

#if OS_POSIX
#define COSMERON_MACRO_INTERNAL_CONCURRENCY_CONDITION_NATIVE pthread_cond_t
#elif OS_WINDOWS
#define COSMERON_MACRO_INTERNAL_CONCURRENCY_CONDITION_NATIVE CONDITION_VARIABLE
#endif

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(Condition,
        FIELDS(
            COSMERON_MACRO_INTERNAL_CONCURRENCY_CONDITION_NATIVE native;
        ),
        OPERATION(Create, ()),
        OPERATION(Destroy, ()),
        OPERATION(Wait, (MODULE_TYPE(Concurrency, Mutex) *mutex)),
        OPERATION(WaitFor,
                  (MODULE_TYPE(Concurrency, Mutex) *mutex,
                   MODULE_TYPE(Chrono, Span) timeout)),
        OPERATION(WaitUntil,
                  (MODULE_TYPE(Concurrency, Mutex) *mutex,
                   MODULE_TYPE(Chrono, ClockPoint) deadline)),
        OPERATION(NotifyOne, ()),
        OPERATION(NotifyAll, ())
    )
));

#undef COSMERON_MACRO_INTERNAL_CONCURRENCY_CONDITION_NATIVE

#include "Impl/Condition.impl"

/* EOF */
