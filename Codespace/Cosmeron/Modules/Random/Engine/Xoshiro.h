#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Random_Xoshiro                                        */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    STRUCT(XoshiroState,
        FIELDS(
            uint64_t state[4];
        )
    ),

    PACKAGE(Xoshiro,
        PROCEDURE(Seed,
                  (MODULE_TYPE(Random, XoshiroState) *state, uint64_t seed)),
        FUNCTION(uint64_t, Next, (MODULE_TYPE(Random, XoshiroState) *state)),
        FUNCTION(const MODULE_TYPE(Random, EngineDescriptor) *, Descriptor,
                 (void))
    )
));

#include "Impl/Xoshiro.impl"

/* EOF */
