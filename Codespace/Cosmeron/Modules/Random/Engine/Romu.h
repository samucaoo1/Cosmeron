#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Random_Romu                                           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    STRUCT(RomuState,
        FIELDS(
            uint64_t x;
            uint64_t y;
            uint64_t z;
        )
    ),

    PACKAGE(Romu,
        PROCEDURE(Seed, (MODULE_TYPE(Random, RomuState) *state, uint64_t seed)),
        FUNCTION(uint64_t, Next, (MODULE_TYPE(Random, RomuState) *state)),
        FUNCTION(const MODULE_TYPE(Random, EngineDescriptor) *, Descriptor,
                 (void))
    )
));

#include "Impl/Romu.impl"

/* EOF */
