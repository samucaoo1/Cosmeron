#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Random_Xoroshiro                                      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    STRUCT(XoroshiroState,
        FIELDS(
            uint64_t state[2];
        )
    ),

    PACKAGE(Xoroshiro,
        PROCEDURE(Seed,
                  (MODULE_TYPE(Random, XoroshiroState) *state, uint64_t seed)),
        FUNCTION(uint64_t, Next, (MODULE_TYPE(Random, XoroshiroState) *state)),
        FUNCTION(const MODULE_TYPE(Random, EngineDescriptor) *, Descriptor,
                 (void))
    )
));

#include "Impl/Xoroshiro.impl"

/* EOF */
