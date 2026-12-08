#pragma once

#include "../../../Core/Algorithm/Comparison.h"
#include "../../../Core/Algorithm/Swap.h"
#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Module/Module.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(SORT_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_Sort)
#define COSMERON_DISABLE_FT_Sort 1
#endif
#if defined(SORT_UTILITY_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Sort_Utility)
#define COSMERON_DISABLE_FT_Sort_Utility 1
#endif
#if defined(SORT_ARRAY_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_Sort_Array)
#define COSMERON_DISABLE_FT_Sort_Array 1
#endif
#if defined(SORT_CLASSICAL_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Sort_Classical)
#define COSMERON_DISABLE_FT_Sort_Classical 1
#endif
#if defined(SORT_INTEGER_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Sort_Integer)
#define COSMERON_DISABLE_FT_Sort_Integer 1
#endif
#if defined(SORT_ESOTERIC_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Sort_Esoteric)
#define COSMERON_DISABLE_FT_Sort_Esoteric 1
#endif

/* ========================================================================== */
/* X-Macro Tables (Decoupled Row-Tuple Pattern)                               */
/* ========================================================================== */

#define SORT_ORDER_COL_NAME(NAME, VALUE) NAME
#define SORT_ORDER_COL_VALUE(NAME, VALUE) VALUE
#define SORT_ORDER_GET(FIELD, ROW) PP_OP_CAT2(SORT_ORDER_COL_, FIELD) ROW

#define SORT_ORDER_TABLE(X)                                                    \
  X((ASCENDING, 0))                                                            \
  X((DESCENDING, 1))

#define SORT_LIMIT_COL_NAME(NAME, VALUE) NAME
#define SORT_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define SORT_LIMIT_GET(FIELD, ROW) PP_OP_CAT2(SORT_LIMIT_COL_, FIELD) ROW

#define SORT_LIMIT_TABLE(X)                                                    \
  X((INSERTION_THRESHOLD, 24))                                                 \
  X((STOOGE_LIMIT, 128))                                                       \
  X((SLOW_LIMIT, 20))                                                          \
  X((RADIX_BITS_PER_PASS, 8))                                                  \
  X((RADIX_BUCKETS, 256))                                                      \
  X((RADIX_MASK, 255))

/* ========================================================================== */
/* Shared Enums & Internal Infrastructure                                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Sort,
    ENUM_EX(Order, SORT_ORDER_TABLE, QUALIFIED),

    INTERNAL(
        ENUM(Limit, SORT_LIMIT_TABLE),

        OPERATION(Validate,
                  (const void *data, size_t count, size_t size,
                   bool hasComparator), {
          if (size == 0U || !hasComparator) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          if (count > SIZE_MAX / size) {
            return STATUS_CONST(ARITHMETIC_OVERFLOW);
          }
          if (count != 0U && data == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          return STATUS_CONST(SUCCESS);
        }),

        PROCEDURE(SwapBytes, (void *left, void *right, size_t size), {
          (void)MODULE_FUNC(Algorithm, Swap, Bytes)(left, right, size);
        }),

        PREDICATE(IsOrdered,
                  (const unsigned char *bytes, size_t count, size_t size,
                   TDELEGATE(Comparison) compare), {
          size_t i;
          for (i = 1U; i < count; ++i) {
            if (DELEGATE_CALL(compare, bytes + (i - 1U) * size,
                              bytes + i * size) == COMPARISON_CONST(HIGHER)) {
              return false;
            }
          }
          return true;
        }),

        FUNCTION(uint64_t, NextRandom, (uint64_t *state), {
          uint64_t x = *state;
          x ^= x >> 12U;
          x ^= x << 25U;
          x ^= x >> 27U;
          *state = x;
          return x * UINT64_C(2685821657736338717);
        })
    )
));

/* ========================================================================== */
/* Module Template Forwarding Helper                                          */
/* ========================================================================== */

#ifndef TEMPLATE_Sort
#define TEMPLATE_Sort(TARGET, ...) NS(TEMPLATE_Sort, TARGET)(__VA_ARGS__)
#endif

/* EOF */
