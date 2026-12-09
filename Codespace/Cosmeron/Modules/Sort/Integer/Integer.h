#pragma once

#include "../Impl/Common.inc"

#define COSMERON_MACRO_INTERNAL_SORT_RADIX_DECL(SUFFIX, TYPE)                  \
  OPERATION(PP_OP_CAT2(Radix_, SUFFIX),                                        \
            (TYPE *data, size_t count, MODULE_ENUM(Sort, Order) order)),       \
  OPERATION(PP_OP_CAT2(RadixWithBuffer_, SUFFIX),                              \
            (TYPE *data, size_t count, MODULE_ENUM(Sort, Order) order,         \
             TYPE *buffer, size_t bufferCount))

/* ========================================================================== */
/* Package Declaration: Sort_Integer                                          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Sort,
    PACKAGE(Integer,
        COSMERON_MACRO_INTERNAL_SORT_RADIX_DECL(U32, uint32_t),
        COSMERON_MACRO_INTERNAL_SORT_RADIX_DECL(I32, int32_t),
        COSMERON_MACRO_INTERNAL_SORT_RADIX_DECL(U64, uint64_t),
        COSMERON_MACRO_INTERNAL_SORT_RADIX_DECL(I64, int64_t)
    )
));

#undef COSMERON_MACRO_INTERNAL_SORT_RADIX_DECL

#include "Impl/Integer.impl"

/* EOF */
