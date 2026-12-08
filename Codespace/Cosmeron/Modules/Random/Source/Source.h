#pragma once

#include "../Impl/Common.inc"
#include "../Entropy/Entropy.h"

/* ========================================================================== */
/* Package Declaration: Random_Source                                         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    PACKAGE(Source,
        OPERATION(Init,
                  (MODULE_TYPE(Random, Source) *source,
                   const MODULE_TYPE(Random, EngineDescriptor) *engine,
                   uint64_t seed, TCALLABLE(RandomMixer) mixer)),
        OPERATION(InitWithState,
                  (MODULE_TYPE(Random, Source) *source,
                   const MODULE_TYPE(Random, EngineDescriptor) *engine,
                   void *state, size_t stateSize, uint64_t seed,
                   TCALLABLE(RandomMixer) mixer)),
        OPERATION(InitSystem,
                  (MODULE_TYPE(Random, Source) *source,
                   const MODULE_TYPE(Random, EngineDescriptor) *engine,
                   TCALLABLE(RandomMixer) mixer)),
        OPERATION(Reseed,
                  (MODULE_TYPE(Random, Source) *source, uint64_t seed)),
        OPERATION(NextU64,
                  (MODULE_TYPE(Random, Source) *source, uint64_t *out)),
        PROCEDURE(Destroy, (MODULE_TYPE(Random, Source) *source))
    )
));

#include "Impl/Source.impl"

/* EOF */
