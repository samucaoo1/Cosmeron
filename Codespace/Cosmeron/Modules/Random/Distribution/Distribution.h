#pragma once

#include "../Source/Source.h"

/* ========================================================================== */
/* Package Declaration: Random_Distribution                                   */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    PACKAGE(Distribution,
        OPERATION(U64,
                  (MODULE_TYPE(Random, Source) *source, uint64_t minimum,
                   uint64_t maximum, uint64_t *outValue)),
        OPERATION(I64,
                  (MODULE_TYPE(Random, Source) *source, int64_t minimum,
                   int64_t maximum, int64_t *outValue)),
        OPERATION(F64, (MODULE_TYPE(Random, Source) *source, double *outValue)),
        OPERATION(F64Range,
                  (MODULE_TYPE(Random, Source) *source, double minimum,
                   double maximum, double *outValue)),
        OPERATION(Bool, (MODULE_TYPE(Random, Source) *source, bool *outValue)),
        OPERATION(Bytes,
                  (MODULE_TYPE(Random, Source) *source, void *destination,
                   size_t size))
    )
));

#include "Impl/Distribution.impl"

/* EOF */
