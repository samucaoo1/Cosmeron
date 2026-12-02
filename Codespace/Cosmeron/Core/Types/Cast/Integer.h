#pragma once

#include "../../Condition/Status.h"
#include "../../Module/Module.h"
#include "../../Preprocessor/Compiling.inc"
#include "Converting.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

/* ========================================================================== */
/* Package Declaration: Cast_Integer                                          */
/* ========================================================================== */

#if defined(CAST_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_Cast)
#define COSMERON_DISABLE_FT_Cast 1
#endif
#if defined(CAST_INTEGER_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Cast_Integer)
#define COSMERON_DISABLE_FT_Cast_Integer 1
#endif

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Cast,
    PACKAGE(Integer,
        /* 1. Unsigned 64-bit conversions */
        COSMERON_CONVERTING_OPERATIONS(Uint64, TO_EX(32, uint32_t, UNSIGNED, UINT32_MAX),
                              TO_EX(16, uint16_t, UNSIGNED, UINT16_MAX),
                              TO_EX(8, uint8_t, UNSIGNED, UINT8_MAX),
                              TO_EX(I64, int64_t, UNSIGNED, INT64_MAX),
                              TO_EX(I32, int32_t, UNSIGNED, INT32_MAX),
                              TO_EX(I16, int16_t, UNSIGNED, INT16_MAX),
                              TO_EX(I8, int8_t, UNSIGNED, INT8_MAX),
                              TO_EX(Size, size_t, UNSIGNED, SIZE_MAX)),

        /* 2. Unsigned 32-bit conversions */
        COSMERON_CONVERTING_OPERATIONS(Uint32, TO_EX(16, uint16_t, UNSIGNED, UINT16_MAX),
                              TO_EX(8, uint8_t, UNSIGNED, UINT8_MAX),
                              TO(I64, int64_t, SIGNED),
                              TO_EX(I32, int32_t, UNSIGNED, INT32_MAX),
                              TO_EX(I16, int16_t, UNSIGNED, INT16_MAX),
                              TO_EX(I8, int8_t, UNSIGNED, INT8_MAX)),

        /* 3. Unsigned 16-bit conversions */
        COSMERON_CONVERTING_OPERATIONS(Uint16, TO_EX(8, uint8_t, UNSIGNED, UINT8_MAX),
                              TO(I64, int64_t, SIGNED),
                              TO(I32, int32_t, SIGNED),
                              TO_EX(I16, int16_t, UNSIGNED, INT16_MAX),
                              TO_EX(I8, int8_t, UNSIGNED, INT8_MAX)),

        /* 4. Unsigned 8-bit conversions */
        COSMERON_CONVERTING_OPERATIONS(Uint8, TO(I64, int64_t, SIGNED),
                              TO(I32, int32_t, SIGNED),
                              TO(I16, int16_t, SIGNED),
                              TO_EX(I8, int8_t, UNSIGNED, INT8_MAX)),

        /* 5. Signed 64-bit conversions */
        COSMERON_CONVERTING_OPERATIONS(Int64,
                              TO_EX(32, int32_t, SIGNED, INT32_MIN, INT32_MAX),
                              TO_EX(16, int16_t, SIGNED, INT16_MIN, INT16_MAX),
                              TO_EX(8, int8_t, SIGNED, INT8_MIN, INT8_MAX),
                              TO(U64, uint64_t, UNSIGNED),
                              TO_EX(U32, uint32_t, UNSIGNED, UINT32_MAX),
                              TO_EX(U16, uint16_t, UNSIGNED, UINT16_MAX),
                              TO_EX(U8, uint8_t, UNSIGNED, UINT8_MAX),
                              TO_EX(Size, size_t, UNSIGNED, SIZE_MAX)),

        /* 6. Signed 32-bit conversions */
        COSMERON_CONVERTING_OPERATIONS(Int32,
                              TO_EX(16, int16_t, SIGNED, INT16_MIN, INT16_MAX),
                              TO_EX(8, int8_t, SIGNED, INT8_MIN, INT8_MAX),
                              TO(U64, uint64_t, UNSIGNED),
                              TO(U32, uint32_t, UNSIGNED),
                              TO_EX(U16, uint16_t, UNSIGNED, UINT16_MAX),
                              TO_EX(U8, uint8_t, UNSIGNED, UINT8_MAX),
                              TO_EX(Size, size_t, UNSIGNED, SIZE_MAX)),

        /* 7. Signed 16-bit conversions */
        COSMERON_CONVERTING_OPERATIONS(Int16,
                              TO_EX(8, int8_t, SIGNED, INT8_MIN, INT8_MAX),
                              TO(U64, uint64_t, UNSIGNED),
                              TO(U32, uint32_t, UNSIGNED),
                              TO(U16, uint16_t, UNSIGNED),
                              TO_EX(U8, uint8_t, UNSIGNED, UINT8_MAX)),

        /* 8. Signed 8-bit conversions */
        COSMERON_CONVERTING_OPERATIONS(Int8,
                              TO(U64, uint64_t, UNSIGNED),
                              TO(U32, uint32_t, UNSIGNED),
                              TO(U16, uint16_t, UNSIGNED),
                              TO(U8, uint8_t, UNSIGNED)),

        /* 9. Size (size_t) conversions */
        COSMERON_CONVERTING_OPERATIONS(Size,
                              TO_EX(U64, uint64_t, UNSIGNED, UINT64_MAX),
                              TO_EX(U32, uint32_t, UNSIGNED, UINT32_MAX),
                              TO_EX(U16, uint16_t, UNSIGNED, UINT16_MAX),
                              TO_EX(U8, uint8_t, UNSIGNED, UINT8_MAX),
                              TO_EX(I64, int64_t, UNSIGNED, INT64_MAX),
                              TO_EX(I32, int32_t, UNSIGNED, INT32_MAX))
    )
));

#include "Impl/Integer.impl"
/* EOF */

