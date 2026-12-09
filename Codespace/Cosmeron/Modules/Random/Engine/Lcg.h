#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Random_Lcg                                            */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    STRUCT(LcgState,
        FIELDS(
            uint64_t value;
        )
    ),

    PACKAGE(Lcg,
        PROCEDURE(Seed, (MODULE_TYPE(Random, LcgState) *state, uint64_t seed)),
        FUNCTION(uint64_t, Next, (MODULE_TYPE(Random, LcgState) *state)),
        FUNCTION(const MODULE_TYPE(Random, EngineDescriptor) *, Descriptor,
                 (void))
    )
));

#include "Impl/Lcg.impl"

/* EOF */
