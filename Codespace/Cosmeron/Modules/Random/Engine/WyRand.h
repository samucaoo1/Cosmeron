#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Random_WyRand                                         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    STRUCT(WyRandState,
        FIELDS(
            uint64_t value;
        )
    ),

    PACKAGE(WyRand,
        PROCEDURE(Seed,
                  (MODULE_TYPE(Random, WyRandState) *state, uint64_t seed)),
        FUNCTION(uint64_t, Next, (MODULE_TYPE(Random, WyRandState) *state)),
        FUNCTION(const MODULE_TYPE(Random, EngineDescriptor) *, Descriptor,
                 (void))
    )
));

#include "Impl/WyRand.impl"

/* EOF */
