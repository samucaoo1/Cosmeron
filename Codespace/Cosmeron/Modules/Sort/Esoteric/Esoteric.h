#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Sort_Esoteric                                         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Sort,
    PACKAGE(Esoteric,
        OPERATION(Stalin,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare, size_t *outCount)),
        OPERATION(Bogo,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare, uint64_t seed,
                   size_t maxSteps)),
        OPERATION(Bozo,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare, uint64_t seed,
                   size_t maxSteps)),
        OPERATION(Stooge,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Slow,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Miracle,
                  (const void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare, size_t maxChecks))
    )
));

#include "Impl/Esoteric.impl"

/* EOF */
