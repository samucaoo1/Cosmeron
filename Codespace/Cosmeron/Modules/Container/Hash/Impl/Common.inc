#ifndef COSMERON_CONTAINER_HASH_COMMON_INC
#define COSMERON_CONTAINER_HASH_COMMON_INC

#if (defined(CONTAINER_DISABLE_FUNCTION_TABLE) ||                               \
     defined(HASH_DISABLE_FUNCTION_TABLE)) &&                                  \
    !defined(COSMERON_DISABLE_FT_Container_Hash)
#define COSMERON_DISABLE_FT_Container_Hash 1
#endif
#if (defined(CONTAINER_DISABLE_FUNCTION_TABLE) ||                               \
     defined(HASH_DISABLE_FUNCTION_TABLE)) &&                                  \
    !defined(COSMERON_DISABLE_FT_Hash)
#define COSMERON_DISABLE_FT_Hash 1
#endif

#include "../../../../Core/Memory/Allocator.h"
#include "../../../../Core/Module/Module.h"
#include "../../../../Core/Condition/Status.h"
#include "../../../../Core/Preprocessor/Compiling.inc"
#include "../../../../Core/Preprocessor/Operations.h"
#include "../../../../Core/Types/Primitive.h"
#include "../../Impl/Common.inc"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ==========================================================================
 * Module Template Forwarding Helper
 * Enables: TEMPLATE_INSTANTIATE(Hash, Target, Params...)
 * ========================================================================== */

#ifndef TEMPLATE_Hash
#define TEMPLATE_Hash(TARGET, ...) NS(TEMPLATE_Hash, TARGET)(__VA_ARGS__)
#endif

/* ==========================================================================
 * Hash Enums & Config Tables (Row-Tuple X-Macro Pattern)
 * ========================================================================== */

#define HASH_BUCKET_STATE_COL_NAME(NAME, VALUE) NAME
#define HASH_BUCKET_STATE_COL_VALUE(NAME, VALUE) VALUE
#define HASH_BUCKET_STATE_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(HASH_BUCKET_STATE_COL_, FIELD) ROW

#define HASH_BUCKET_STATE_TABLE(X)                                             \
  X((EMPTY, 0))                                                                \
  X((OCCUPIED, 1))                                                             \
  X((DELETED, 2))

#define HASH_CONFIG_COL_NAME(NAME, VALUE) NAME
#define HASH_CONFIG_COL_VALUE(NAME, VALUE) VALUE
#define HASH_CONFIG_GET(FIELD, ROW) PP_OP_CAT2(HASH_CONFIG_COL_, FIELD) ROW

#define HASH_CONFIG_TABLE(X)                                                   \
  X((INITIAL_CAPACITY, 16U))                                                   \
  X((LOAD_PERCENT, 75U))                                                       \
  X((COMPACT_PERCENT, 35U))                                                    \
  X((GROWTH_FACTOR, 2U))                                                       \
  X((PERCENT_BASE, 100U))

/* ==========================================================================
 * Shared Internal Bucket & Hashing Helpers (Zero FunctionTable Overhead)
 * ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Container), Hash,
  ENUM_EX(BucketState, HASH_BUCKET_STATE_TABLE, QUALIFIED),
  ENUM_EX(Config, HASH_CONFIG_TABLE, QUALIFIED),

  INTERNAL(
    OPERATION(AllocBuckets, (void **outBuckets, size_t count, size_t elemSize), {
      if (!outBuckets || count == 0U || elemSize == 0U)
        return STATUS_CONST(INVALID_ARGUMENT);
      if (count > SIZE_MAX / elemSize)
        return STATUS_CONST(OUT_OF_RANGE);
      return MODULE_FUNC(Memory, Allocator, Alloc)(NULL, count * elemSize, outBuckets);
    }),

    PROCEDURE(FreeBuckets, (void **inoutBuckets), {
      if (inoutBuckets && *inoutBuckets) {
        MODULE_FUNC(Memory, Allocator, Free)(NULL, *inoutBuckets, 0U);
        *inoutBuckets = NULL;
      }
    }),

    FUNCTION(size_t, HashBytes, (const void *data, size_t length), {
      if (!data && length > 0U)
        return 0U;
      static const uint64_t fnvOffsetBasis = 14695981039346656037ULL;
      static const uint64_t fnvPrime = 1099511628211ULL;
      const unsigned char *bytes = (const unsigned char *)data;
      uint64_t hash = fnvOffsetBasis;
      for (size_t i = 0U; i < length; i++) {
        hash ^= (uint64_t)bytes[i];
        hash *= fnvPrime;
      }
      return (size_t)hash;
    }),

    FUNCTION(size_t, HashRawBytesPtr, (const void *data, size_t length), {
      return MODULE_IFUNC(Hash, HashBytes)(data, length);
    }),

    FUNCTION(size_t, HashFloatPtr, (const void *data, size_t length), {
      (void)length;
      float val = 0.0f;
      memcpy(&val, data, sizeof(val));
      if (val == 0.0f)
        val = 0.0f;
      else if (val != val)
        return (size_t)0x7FC00000U;
      return MODULE_IFUNC(Hash, HashBytes)(&val, sizeof(val));
    }),

    FUNCTION(size_t, HashDoublePtr, (const void *data, size_t length), {
      (void)length;
      double val = 0.0;
      memcpy(&val, data, sizeof(val));
      if (val == 0.0)
        val = 0.0;
      else if (val != val)
        return (size_t)0x7FF8000000000000ULL;
      return MODULE_IFUNC(Hash, HashBytes)(&val, sizeof(val));
    }),

    FUNCTION(size_t, HashLongDoublePtr, (const void *data, size_t length), {
      (void)length;
      long double val = 0.0L;
      memcpy(&val, data, sizeof(val));
      double norm = (val == 0.0L) ? 0.0 : (double)val;
      if (val != val)
        return (size_t)0x7FF8000000000000ULL;
      return MODULE_IFUNC(Hash, HashBytes)(&norm, sizeof(norm));
    }),

    PREDICATE(EqualsRawBytesPtr,
              (const void *left, const void *right, size_t length), {
      return memcmp(left, right, length) == 0;
    }),

    PREDICATE(EqualsFloatPtr,
              (const void *left, const void *right, size_t length), {
      (void)length;
      float a = 0.0f;
      float b = 0.0f;
      memcpy(&a, left, sizeof(a));
      memcpy(&b, right, sizeof(b));
      return (a == b) || (a != a && b != b);
    }),

    PREDICATE(EqualsDoublePtr,
              (const void *left, const void *right, size_t length), {
      (void)length;
      double a = 0.0;
      double b = 0.0;
      memcpy(&a, left, sizeof(a));
      memcpy(&b, right, sizeof(b));
      return (a == b) || (a != a && b != b);
    }),

    PREDICATE(EqualsLongDoublePtr,
              (const void *left, const void *right, size_t length), {
      (void)length;
      long double a = 0.0L;
      long double b = 0.0L;
      memcpy(&a, left, sizeof(a));
      memcpy(&b, right, sizeof(b));
      return (a == b) || (a != a && b != b);
    }),

    FUNCTION(size_t, NormalizeCapacity, (size_t requested), {
      size_t cap = (size_t)MODULE_CONST(Hash, Config, INITIAL_CAPACITY);
      const size_t growthFactor = (size_t)MODULE_CONST(Hash, Config, GROWTH_FACTOR);
      while (cap < requested) {
        if (cap > SIZE_MAX / growthFactor)
          return requested;
        cap *= growthFactor;
      }
      return cap;
    })
  )
));

#endif /* COSMERON_CONTAINER_HASH_COMMON_INC */

