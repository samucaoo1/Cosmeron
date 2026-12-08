#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Sort_Array                                            */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Sort,
    PACKAGE(Array,
        OPERATION(Sort,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Stable,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(StableWithBuffer,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare, void *buffer,
                   size_t bufferSize)),
        OPERATION(Insertion,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Heap,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Intro,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Merge,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare))
    )
));

#include "Impl/Array.impl"

/* EOF */
