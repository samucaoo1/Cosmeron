#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Sort_Classical                                        */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Sort,
    PACKAGE(Classical,
        OPERATION(Bubble,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Cocktail,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Comb,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Gnome,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(OddEven,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Selection,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(DoubleSelection,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Shell,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Pancake,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(Quick,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare)),
        OPERATION(QuickThreeWay,
                  (void *data, size_t count, size_t elementSize,
                   TDELEGATE(Comparison) compare))
    )
));

#include "Impl/Classical.impl"

/* EOF */
