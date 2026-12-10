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
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(Condition,
        FIELDS(
            pthread_cond_t native;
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
#elif OS_WINDOWS
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(Condition,
        FIELDS(
            CONDITION_VARIABLE native;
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
#endif

#include "Impl/Condition.impl"

/* EOF */
