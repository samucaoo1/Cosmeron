#pragma once

#include "../Distribution/Distribution.h"
#include "../Engine/Xoshiro.h"

/* ========================================================================== */
/* Package Declaration: Random_Quick                                          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    PACKAGE(Quick,
        FUNCTION(uint64_t, U64, (void)),
        FUNCTION(uint64_t, U64FromSeed, (uint64_t seed)),
        FUNCTION(uint64_t, RangeU64, (uint64_t minimum, uint64_t maximum)),
        FUNCTION(int64_t, RangeI64, (int64_t minimum, int64_t maximum)),
        FUNCTION(double, F64, (void)),
        PREDICATE(Bool, (void))
    )
));

#include "Impl/Quick.impl"

/* EOF */
