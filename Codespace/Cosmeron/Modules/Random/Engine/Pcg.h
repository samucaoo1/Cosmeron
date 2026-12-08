#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Random_Pcg                                            */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    STRUCT(PcgState,
        FIELDS(
            uint64_t state;
            uint64_t stream;
        )
    ),

    PACKAGE(Pcg,
        PROCEDURE(Seed, (MODULE_TYPE(Random, PcgState) *state, uint64_t seed)),
        FUNCTION(uint64_t, Next, (MODULE_TYPE(Random, PcgState) *state)),
        FUNCTION(const MODULE_TYPE(Random, EngineDescriptor) *, Descriptor,
                 (void))
    )
));

#include "Impl/Pcg.impl"

/* EOF */
