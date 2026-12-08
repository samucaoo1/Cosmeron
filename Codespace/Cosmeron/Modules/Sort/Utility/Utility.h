#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Sort_Utility                                          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Sort,
    PACKAGE(Utility,
        OPERATION(IsSorted,
                  (const void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare, bool *outSorted)),
        OPERATION(Reverse, (void *data, size_t count, size_t elementSize))
    )
));

#include "Impl/Utility.impl"

/* EOF */
