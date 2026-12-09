#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Random_Sfc                                            */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    STRUCT(SfcState,
        FIELDS(
            uint64_t a;
            uint64_t b;
            uint64_t c;
            uint64_t counter;
        )
    ),

    PACKAGE(Sfc,
        PROCEDURE(Seed, (MODULE_TYPE(Random, SfcState) *state, uint64_t seed)),
        FUNCTION(uint64_t, Next, (MODULE_TYPE(Random, SfcState) *state)),
        FUNCTION(const MODULE_TYPE(Random, EngineDescriptor) *, Descriptor,
                 (void))
    )
));

#include "Impl/Sfc.impl"

/* EOF */
