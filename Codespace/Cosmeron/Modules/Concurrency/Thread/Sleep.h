#pragma once

#include "Thread.h"
#include "../../Chrono/Clock/Clock.h"

/* ========================================================================== */
/* Package Declaration: Concurrency_Sleep                                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    PACKAGE(Sleep,
        OPERATION(For, (MODULE_TYPE(Chrono, Span) span)),
        OPERATION(Until, (MODULE_TYPE(Chrono, ClockPoint) deadline))
    )
));

#include "Impl/Sleep.impl"

/* EOF */
