#pragma once

#include "../Distribution/Distribution.h"
#include "../Engine/Xoshiro.h"

/* ========================================================================== */
/* Package Declaration: Random_Shuffle                                        */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    PACKAGE(Shuffle,
        OPERATION(ArrayFromSource,
                  (void *array, size_t count, size_t elementSize,
                   MODULE_TYPE(Random, Source) *source)),
        OPERATION(Array, (void *array, size_t count, size_t elementSize))
    )
));

#include "Impl/Shuffle.impl"

/* EOF */
