#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Random_Mixer                                          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    PACKAGE(Mixer,
        FUNCTION(uint64_t, Jenkins, (uint64_t value)),
        FUNCTION(uint64_t, Knuth, (uint64_t value)),
        FUNCTION(uint64_t, Murmur3, (uint64_t value)),
        FUNCTION(uint64_t, Splitmix64, (uint64_t value)),
        FUNCTION(uint64_t, Stafford, (uint64_t value)),
        FUNCTION(uint64_t, Wang, (uint64_t value)),
        FUNCTION(uint64_t, WyHash, (uint64_t value)),
        FUNCTION(uint64_t, Xorshift, (uint64_t value))
    )
));

#include "Impl/Mixer.impl"

/* EOF */
