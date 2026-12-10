#pragma once

#include "Condition.h"

/* ========================================================================== */
/* Object Declaration: Concurrency_TSemaphore                                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(Semaphore,
        FIELDS(
            MODULE_TYPE(Concurrency, Mutex) mutex;
            MODULE_TYPE(Concurrency, Condition) condition;
            uint32_t value;
        ),
        OPERATION(Create, (uint32_t initialValue)),
        OPERATION(Destroy, ()),
        OPERATION(Wait, ()),
        OPERATION(WaitFor, (MODULE_TYPE(Chrono, Span) timeout)),
        OPERATION(TryWait, (bool *outAcquired)),
        OPERATION(Post, ())
    )
));

#include "Impl/Semaphore.impl"

/* EOF */
