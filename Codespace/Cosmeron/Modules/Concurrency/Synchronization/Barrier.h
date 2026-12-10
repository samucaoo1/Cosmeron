#pragma once

#include "Condition.h"

/* ========================================================================== */
/* Object Declaration: Concurrency_TBarrier                                   */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(Barrier,
        FIELDS(
            MODULE_TYPE(Concurrency, Mutex) mutex;
            MODULE_TYPE(Concurrency, Condition) condition;
            uint32_t threshold;
            uint32_t waiting;
            uint32_t generation;
            bool broken;
        ),
        OPERATION(Create, (uint32_t count)),
        OPERATION(Destroy, ()),
        OPERATION(Wait, ()),
        OPERATION(WaitEx, (bool *outIsLeader))
    )
));

#include "Impl/Barrier.impl"

/* EOF */
