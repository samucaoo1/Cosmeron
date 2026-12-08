#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Parsing_Slice                                         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Parsing,
    PACKAGE(Slice,
        FUNCTION(MODULE_TYPE(Text, View8), Create,
                 (const char *data, size_t size)),
        PREDICATE(Equal,
                  (MODULE_TYPE(Text, View8) left,
                   MODULE_TYPE(Text, View8) right)),
        OPERATION(U64, (MODULE_TYPE(Text, View8) text, uint64_t *outValue)),
        OPERATION(I64, (MODULE_TYPE(Text, View8) text, int64_t *outValue)),
        OPERATION(F64, (MODULE_TYPE(Text, View8) text, double *outValue)),
        OPERATION(Bool, (MODULE_TYPE(Text, View8) text, bool *outValue))
    )
));

#include "Impl/Slice.impl"

/* EOF */
