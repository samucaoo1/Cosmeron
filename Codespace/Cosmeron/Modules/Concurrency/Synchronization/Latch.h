#pragma once

#include "Condition.h"

/* ========================================================================== */
/* Object Declaration: Concurrency_TLatch                                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(Latch,
        FIELDS(
            MODULE_TYPE(Concurrency, Mutex) mutex;
            MODULE_TYPE(Concurrency, Condition) condition;
            uint32_t count;
            bool initialized;
        ),
        OPERATION(Create, (uint32_t count)),
        OPERATION(Destroy, ()),
        OPERATION(CountDown, ()),
        OPERATION(Wait, ()),
        OPERATION(WaitFor, (MODULE_TYPE(Chrono, Span) timeout)),
        OPERATION(TryWait, (bool *outReady)),
        CONST_FUNCTION(uint32_t, Count, ())
    )
));

#include "Impl/Latch.impl"

/* EOF */
