#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Random_Splitmix                                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    STRUCT(SplitmixState,
        FIELDS(
            uint64_t value;
        )
    ),

    PACKAGE(Splitmix,
        PROCEDURE(Seed,
                  (MODULE_TYPE(Random, SplitmixState) *state, uint64_t seed)),
        FUNCTION(uint64_t, Next, (MODULE_TYPE(Random, SplitmixState) *state)),
        FUNCTION(const MODULE_TYPE(Random, EngineDescriptor) *, Descriptor,
                 (void))
    )
));

#include "Impl/Splitmix.impl"

/* EOF */
