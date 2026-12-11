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
    }),

    OPERATION(ComputeRehashCapacity,
              (size_t size, size_t deleted, size_t capacity, bool haveSlot,
               bool *outNeedRehash, size_t *outNextCap), {
      if (!outNeedRehash || !outNextCap)
        return STATUS_CONST(INVALID_ARGUMENT);
      if (size > SIZE_MAX - deleted)
        return STATUS_CONST(OUT_OF_RANGE);
      const size_t percentBase =
          (size_t)MODULE_CONST(Hash, Config, PERCENT_BASE);
      const size_t loadPercent =
          (size_t)MODULE_CONST(Hash, Config, LOAD_PERCENT);
      const size_t compactPct =
          (size_t)MODULE_CONST(Hash, Config, COMPACT_PERCENT);
      const size_t growth =
          (size_t)MODULE_CONST(Hash, Config, GROWTH_FACTOR);
      size_t used = size + deleted;
      if (used == SIZE_MAX)
        return STATUS_CONST(OUT_OF_RANGE);
      bool needRehash = (capacity == 0U) || !haveSlot;
      if (!needRehash) {
        if ((used + 1U) > SIZE_MAX / percentBase ||
            capacity > SIZE_MAX / loadPercent) {
          needRehash = true;
        } else if ((used + 1U) * percentBase >= capacity * loadPercent) {
          needRehash = true;
        }
      }
      *outNeedRehash = needRehash;
      if (needRehash) {
        size_t nextCap =
            (size_t)MODULE_CONST(Hash, Config, INITIAL_CAPACITY);
        if (capacity > 0U) {
          bool shouldGrow = (size > SIZE_MAX / percentBase) ||
                            (capacity > SIZE_MAX / compactPct) ||
                            (size * percentBase >= capacity * compactPct);
          if (shouldGrow) {
            if (capacity > SIZE_MAX / growth)
              return STATUS_CONST(OUT_OF_RANGE);
            nextCap = capacity * growth;
          } else {
            nextCap = capacity;
          }
        }
        *outNextCap = nextCap;
      } else {
        *outNextCap = capacity;
      }
      return STATUS_CONST(SUCCESS);
    })
  )
));

/* ==========================================================================
 * Shared Hash Table Helpers, Iterators & Lifecycle Macros
 * ========================================================================== */

#define COSMERON_MACRO_INTERNAL_HASH_TABLE_HELPERS(                            \
    TARGET, BUCKET_TARGET, SUFFIX, KEY_TYPE)                                   \
  COSMERON_INTERNAL_DEF_EX(                                                    \
      Hash, NS(TARGET, SUFFIX),                                                \
      FUNCTION(size_t, DefaultHash, (KEY_TYPE key, void *context), {           \
        (void)context;                                                         \
        size_t (*hashPtr)(const void *, size_t) = _Generic((key),              \
            float: MODULE_IFUNC(Hash, HashFloatPtr),                           \
            double: MODULE_IFUNC(Hash, HashDoublePtr),                         \
            long double: MODULE_IFUNC(Hash, HashLongDoublePtr),                \
            default: MODULE_IFUNC(Hash, HashRawBytesPtr));                     \
        return hashPtr(&key, sizeof(KEY_TYPE));                                \
      }),                                                                      \
                                                                               \
      PREDICATE(DefaultEquals, (KEY_TYPE left, KEY_TYPE right, void *context), \
                {                                                              \
                  (void)context;                                               \
                  bool (*eqPtr)(const void *, const void *, size_t) =          \
                      _Generic((left),                                         \
                          float: MODULE_IFUNC(Hash, EqualsFloatPtr),           \
                          double: MODULE_IFUNC(Hash, EqualsDoublePtr),         \
                          long double: MODULE_IFUNC(Hash, EqualsLongDoublePtr),\
                          default: MODULE_IFUNC(Hash, EqualsRawBytesPtr));     \
                  return eqPtr(&left, &right, sizeof(KEY_TYPE));               \
                }),                                                            \
                                                                               \
      FUNCTION(size_t, NextOccupied,                                           \
               (const struct MODULE_ITYPED(Hash, BUCKET_TARGET, SUFFIX)        \
                    *buckets,                                                  \
                size_t capacity, size_t startIndex),                           \
               {                                                               \
                 size_t i = startIndex;                                        \
                 while (i < capacity &&                                        \
                        buckets[i].state !=                                    \
                            MODULE_CONST(Hash, BucketState, OCCUPIED)) {       \
                   i++;                                                        \
                 }                                                             \
                 return i;                                                     \
               }),                                                             \
                                                                               \
      FUNCTION(size_t, FindEmptyForRehash,                                     \
               (const struct MODULE_ITYPED(Hash, BUCKET_TARGET, SUFFIX)        \
                    *buckets,                                                  \
                size_t capacity,                                               \
                MODULE_DELEGATE(Hash, TARGET, SUFFIX, Hasher) hasher,          \
                KEY_TYPE key),                                                 \
               {                                                               \
                 size_t start = DELEGATE_CALL(hasher, key) % capacity;         \
                 for (size_t probe = 0U; probe < capacity; probe++) {          \
                   size_t rem = capacity - start;                              \
                   size_t idx = (probe < rem) ? (start + probe)                \
                                              : (probe - rem);                 \
                   if (buckets[idx].state ==                                   \
                       MODULE_CONST(Hash, BucketState, EMPTY))                 \
                     return idx;                                               \
                 }                                                             \
                 return capacity;                                              \
               }),                                                             \
                                                                               \
      PREDICATE(FindSlot,                                                      \
                (const struct MODULE_ITYPED(Hash, BUCKET_TARGET, SUFFIX)       \
                     *buckets,                                                 \
                 size_t capacity,                                              \
                 MODULE_DELEGATE(Hash, TARGET, SUFFIX, Hasher) hasher,         \
                 MODULE_DELEGATE(Hash, TARGET, SUFFIX, Equals) equals,         \
                 KEY_TYPE key, size_t *outIndex),                              \
                {                                                              \
                  if (!buckets || capacity == 0U ||                            \
                      !DELEGATE_IS_VALID(hasher) ||                            \
                      !DELEGATE_IS_VALID(equals))                              \
                    return false;                                              \
                  size_t start = DELEGATE_CALL(hasher, key) % capacity;        \
                  size_t firstDeleted = capacity;                              \
                  for (size_t probe = 0U; probe < capacity; probe++) {         \
                    size_t rem = capacity - start;                             \
                    size_t idx = (probe < rem) ? (start + probe)               \
                                               : (probe - rem);                \
                    MODULE_ENUM(Hash, BucketState) st = buckets[idx].state;    \
                    if (st == MODULE_CONST(Hash, BucketState, EMPTY)) {        \
                      if (outIndex) {                                          \
                        *outIndex =                                            \
                            (firstDeleted < capacity) ? firstDeleted : idx;    \
                      }                                                        \
                      return false;                                            \
                    }                                                          \
                    if (st == MODULE_CONST(Hash, BucketState, DELETED)) {      \
                      if (firstDeleted == capacity)                            \
                        firstDeleted = idx;                                    \
                    } else if (DELEGATE_CALL(equals, buckets[idx].key, key)) { \
                      if (outIndex)                                            \
                        *outIndex = idx;                                       \
                      return true;                                             \
                    }                                                          \
                  }                                                            \
                  if (outIndex)                                                \
                    *outIndex = firstDeleted;                                  \
                  return false;                                                \
                }))

#define COSMERON_MACRO_INTERNAL_HASH_ITER_OBJECT(                              \
    TARGET, ITER_TARGET, BUCKET_TARGET, SUFFIX, VISITOR_DECL, GET_VALUE_DECLS, \
    NEXT_PARAM, NEXT_ASSIGN, VISIT_ARGS)                                       \
  COSMERON_TEMPLATE_OBJECT(Hash, ITER_TARGET, SUFFIX,                          \
      FIELDS(                                                                  \
          struct MODULE_ITYPED(Hash, BUCKET_TARGET, SUFFIX) *buckets;          \
          size_t capacity;                                                     \
          size_t index;                                                        \
      ),                                                                       \
                                                                               \
      VISITOR_DECL,                                                            \
                                                                               \
      OPERATION_INLINE(                                                        \
          FromBuckets,                                                         \
          (struct MODULE_ITYPED(Hash, BUCKET_TARGET, SUFFIX) *buckets,         \
           size_t capacity, size_t index),                                     \
          {                                                                    \
            if (!self)                                                         \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            MODULE_FUNC(Hash, ITER_TARGET, SUFFIX, Init)(self);                \
            self->buckets = buckets;                                           \
            self->capacity = capacity;                                         \
            self->index = (buckets && index < capacity)                        \
                              ? MODULE_IFUNC(Hash, NS(TARGET, SUFFIX),         \
                                             NextOccupied)(buckets, capacity,  \
                                                           index)              \
                              : capacity;                                      \
            return STATUS_CONST(SUCCESS);                                      \
          }),                                                                  \
                                                                               \
      CONST_PREDICATE_INLINE(IsValid, (), {                                    \
        return self != NULL && self->buckets != NULL &&                        \
               self->index < self->capacity &&                                 \
               self->buckets[self->index].state ==                             \
                   MODULE_CONST(Hash, BucketState, OCCUPIED);                  \
      }),                                                                      \
                                                                               \
      CONST_PREDICATE_INLINE(HasNext, (), {                                    \
        return MODULE_FUNC(Hash, ITER_TARGET, SUFFIX, IsValid)(self);          \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(Reset, (), {                                            \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        self->index = self->buckets                                            \
                          ? MODULE_IFUNC(Hash, NS(TARGET, SUFFIX),             \
                                         NextOccupied)(self->buckets,          \
                                                       self->capacity, 0U)     \
                          : 0U;                                                \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      PP_UNWRAP GET_VALUE_DECLS,                                               \
                                                                               \
      OPERATION_INLINE(StepNext, (), {                                         \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (!MODULE_FUNC(Hash, ITER_TARGET, SUFFIX, IsValid)(self))            \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        self->index = MODULE_IFUNC(Hash, NS(TARGET, SUFFIX), NextOccupied)(    \
            self->buckets, self->capacity, self->index + 1U);                  \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(Next, (PP_UNWRAP NEXT_PARAM), {                         \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (!MODULE_FUNC(Hash, ITER_TARGET, SUFFIX, IsValid)(self))            \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        PP_UNWRAP NEXT_ASSIGN;                                                 \
        self->index = MODULE_IFUNC(Hash, NS(TARGET, SUFFIX), NextOccupied)(    \
            self->buckets, self->capacity, self->index + 1U);                  \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      CONST_PREDICATE_INLINE(                                                  \
          Equals,                                                              \
          (const struct MODULE_TYPED(Hash, ITER_TARGET, SUFFIX) *other), {     \
            if (!self || !other)                                               \
              return false;                                                    \
            return self->buckets == other->buckets &&                          \
                   self->index == other->index;                                \
          }),                                                                  \
                                                                               \
      OPERATION_INLINE(                                                        \
          ForEach,                                                             \
          (MODULE_DELEGATE(Hash, ITER_TARGET, SUFFIX, Visitor) visitor), {     \
            if (!self || !DELEGATE_IS_VALID(visitor))                          \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            while (MODULE_FUNC(Hash, ITER_TARGET, SUFFIX, IsValid)(self)) {    \
              DELEGATE_CALL(visitor, PP_UNWRAP VISIT_ARGS);                    \
              self->index =                                                    \
                  MODULE_IFUNC(Hash, NS(TARGET, SUFFIX), NextOccupied)(        \
                      self->buckets, self->capacity, self->index + 1U);        \
            }                                                                  \
            return STATUS_CONST(SUCCESS);                                      \
          })                                                                   \
  )

#define COSMERON_MACRO_INTERNAL_HASH_COMMON_LIFECYCLE(                         \
    TARGET, BUCKET_TARGET, SUFFIX, KEY_TYPE, COPY_BUCKET_VALUE)                \
      OPERATION_INLINE(                                                        \
          CreateWithHash,                                                      \
          (size_t (*hashFn)(KEY_TYPE key, void *context),                      \
           bool (*equalsFn)(KEY_TYPE left, KEY_TYPE right, void *context),     \
           void *context),                                                     \
          {                                                                    \
            if (!self)                                                         \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            MODULE_FUNC(Hash, TARGET, SUFFIX, Init)(self);                     \
            self->buckets = NULL;                                              \
            self->capacity = 0U;                                               \
            self->size = 0U;                                                   \
            self->deleted = 0U;                                                \
            self->hasher = NS_JOIN(                                            \
                MODULE_DELEGATE_FUNC(Hash, TARGET, SUFFIX, Hasher), Bind)(     \
                hashFn ? hashFn                                                \
                       : MODULE_IFUNC(Hash, NS(TARGET, SUFFIX), DefaultHash),  \
                hashFn ? context : NULL);                                      \
            self->equals = NS_JOIN(                                            \
                MODULE_DELEGATE_FUNC(Hash, TARGET, SUFFIX, Equals), Bind)(     \
                equalsFn                                                       \
                    ? equalsFn                                                 \
                    : MODULE_IFUNC(Hash, NS(TARGET, SUFFIX), DefaultEquals),   \
                equalsFn ? context : NULL);                                    \
            return STATUS_CONST(SUCCESS);                                      \
          }),                                                                  \
                                                                               \
      OPERATION_INLINE(Create, (), {                                           \
        return MODULE_FUNC(Hash, TARGET, SUFFIX, CreateWithHash)(              \
            self, NULL, NULL, NULL);                                           \
      }),                                                                      \
                                                                               \
      PROCEDURE_INLINE(Clear, (), {                                            \
        if (!self)                                                             \
          return;                                                              \
        if (self->buckets) {                                                   \
          for (size_t i = 0U; i < self->capacity; i++)                         \
            self->buckets[i].state = MODULE_CONST(Hash, BucketState, EMPTY);   \
        }                                                                      \
        self->size = 0U;                                                       \
        self->deleted = 0U;                                                    \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(Dispose, (), {                                          \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (self->buckets) {                                                   \
          void *raw = (void *)self->buckets;                                   \
          MODULE_IFUNC(Hash, FreeBuckets)(&raw);                               \
          self->buckets = NULL;                                                \
        }                                                                      \
        self->size = 0U;                                                       \
        self->capacity = 0U;                                                   \
        self->deleted = 0U;                                                    \
        memset(&self->hasher, 0, sizeof(self->hasher));                        \
        memset(&self->equals, 0, sizeof(self->equals));                        \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      PROCEDURE_INLINE(Destroy, (), {                                          \
        (void)MODULE_FUNC(Hash, TARGET, SUFFIX, Dispose)(self);                \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(Rehash, (size_t newCapacity), {                         \
        if (!self || !DELEGATE_IS_VALID(self->hasher) ||                       \
            !DELEGATE_IS_VALID(self->equals))                                  \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        size_t minCap = self->size + 1U;                                       \
        size_t targetCap = MODULE_IFUNC(Hash, NormalizeCapacity)(              \
            newCapacity > minCap ? newCapacity : minCap);                      \
        void *raw = NULL;                                                      \
        OPSTATUS status = MODULE_IFUNC(Hash, AllocBuckets)(                    \
            &raw, targetCap,                                                   \
            sizeof(struct MODULE_ITYPED(Hash, BUCKET_TARGET, SUFFIX)));        \
        if (status != STATUS_CONST(SUCCESS))                                   \
          return status;                                                       \
        struct MODULE_ITYPED(Hash, BUCKET_TARGET, SUFFIX) *newBuckets =        \
            (struct MODULE_ITYPED(Hash, BUCKET_TARGET, SUFFIX) *)raw;          \
        for (size_t i = 0U; i < targetCap; i++)                                \
          newBuckets[i].state = MODULE_CONST(Hash, BucketState, EMPTY);        \
        if (self->buckets) {                                                   \
          for (size_t i = 0U; i < self->capacity; i++) {                       \
            if (self->buckets[i].state ==                                      \
                MODULE_CONST(Hash, BucketState, OCCUPIED)) {                   \
              size_t slot = MODULE_IFUNC(                                      \
                  Hash, NS(TARGET, SUFFIX), FindEmptyForRehash)(               \
                  newBuckets, targetCap, self->hasher, self->buckets[i].key);  \
              newBuckets[slot].key = self->buckets[i].key;                     \
              PP_UNWRAP COPY_BUCKET_VALUE;                                     \
              newBuckets[slot].state =                                         \
                  MODULE_CONST(Hash, BucketState, OCCUPIED);                   \
            }                                                                  \
          }                                                                    \
          void *oldRaw = (void *)self->buckets;                                \
          MODULE_IFUNC(Hash, FreeBuckets)(&oldRaw);                            \
        }                                                                      \
        self->buckets = newBuckets;                                            \
        self->capacity = targetCap;                                            \
        self->deleted = 0U;                                                    \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(Reserve, (size_t minElements), {                        \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        const size_t percentBase =                                             \
            (size_t)MODULE_CONST(Hash, Config, PERCENT_BASE);                  \
        const size_t loadPercent =                                             \
            (size_t)MODULE_CONST(Hash, Config, LOAD_PERCENT);                  \
        if (minElements > (SIZE_MAX - loadPercent) / percentBase)              \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        size_t needed = (minElements * percentBase) / loadPercent + 1U;        \
        if (needed <= self->capacity)                                          \
          return STATUS_CONST(SUCCESS);                                        \
        return MODULE_FUNC(Hash, TARGET, SUFFIX, Rehash)(self, needed);        \
      })

#define COSMERON_MACRO_INTERNAL_HASH_COMMON_TAIL(                              \
    TARGET, ITER_TARGET, SUFFIX, KEY_TYPE, ITER_OP_KIND, VISIT_ARGS)           \
      OPERATION_INLINE(Remove, (KEY_TYPE key), {                               \
        if (!self || !DELEGATE_IS_VALID(self->hasher) ||                       \
            !DELEGATE_IS_VALID(self->equals))                                  \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        size_t slot = 0U;                                                      \
        if (!MODULE_IFUNC(Hash, NS(TARGET, SUFFIX), FindSlot)(                 \
                self->buckets, self->capacity, self->hasher, self->equals,     \
                key, &slot)) {                                                 \
          return STATUS_CONST(NOT_FOUND);                                      \
        }                                                                      \
        self->buckets[slot].state = MODULE_CONST(Hash, BucketState, DELETED);  \
        self->size--;                                                          \
        self->deleted++;                                                       \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(                                                        \
          EraseIter,                                                           \
          (struct MODULE_TYPED(Hash, ITER_TARGET, SUFFIX) *iter), {            \
            if (!self || !iter || iter->buckets != self->buckets ||            \
                iter->capacity != self->capacity ||                            \
                !MODULE_FUNC(Hash, ITER_TARGET, SUFFIX, IsValid)(iter)) {      \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            }                                                                  \
            self->buckets[iter->index].state =                                 \
                MODULE_CONST(Hash, BucketState, DELETED);                      \
            self->size--;                                                      \
            self->deleted++;                                                   \
            iter->index =                                                      \
                MODULE_IFUNC(Hash, NS(TARGET, SUFFIX), NextOccupied)(          \
                    self->buckets, self->capacity, iter->index + 1U);          \
            return STATUS_CONST(SUCCESS);                                      \
          }),                                                                  \
                                                                               \
      CONST_PREDICATE_INLINE(Contains, (KEY_TYPE key), {                       \
        if (!self || !DELEGATE_IS_VALID(self->hasher) ||                       \
            !DELEGATE_IS_VALID(self->equals))                                  \
          return false;                                                        \
        return MODULE_IFUNC(Hash, NS(TARGET, SUFFIX), FindSlot)(               \
            self->buckets, self->capacity, self->hasher, self->equals, key,    \
            NULL);                                                             \
      }),                                                                      \
                                                                               \
      CONST_PREDICATE_INLINE(Empty, (), {                                      \
        return !self || self->size == 0U;                                      \
      }),                                                                      \
                                                                               \
      CONST_PREDICATE_INLINE(IsEmpty, (), {                                    \
        return !self || self->size == 0U;                                      \
      }),                                                                      \
                                                                               \
      CONST_FUNCTION_INLINE(size_t, Size, (), {                                \
        return self ? self->size : 0U;                                         \
      }),                                                                      \
                                                                               \
      CONST_FUNCTION_INLINE(size_t, Count, (), {                               \
        return self ? self->size : 0U;                                         \
      }),                                                                      \
                                                                               \
      CONST_FUNCTION_INLINE(size_t, Capacity, (), {                            \
        return self ? self->capacity : 0U;                                     \
      }),                                                                      \
                                                                               \
      ITER_OP_KIND(                                                            \
          Begin, (struct MODULE_TYPED(Hash, ITER_TARGET, SUFFIX) *outIter), {  \
            if (!self || !outIter)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            return MODULE_FUNC(Hash, ITER_TARGET, SUFFIX, FromBuckets)(        \
                outIter, self->buckets, self->capacity, 0U);                   \
          }),                                                                  \
                                                                               \
      ITER_OP_KIND(                                                            \
          End, (struct MODULE_TYPED(Hash, ITER_TARGET, SUFFIX) *outIter), {    \
            if (!self || !outIter)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            return MODULE_FUNC(Hash, ITER_TARGET, SUFFIX, FromBuckets)(        \
                outIter, self->buckets, self->capacity, self->capacity);       \
          }),                                                                  \
                                                                               \
      ITER_OP_KIND(                                                            \
          FindIter,                                                            \
          (KEY_TYPE key,                                                       \
           struct MODULE_TYPED(Hash, ITER_TARGET, SUFFIX) *outIter),           \
          {                                                                    \
            if (!self || !outIter || !DELEGATE_IS_VALID(self->hasher) ||       \
                !DELEGATE_IS_VALID(self->equals))                              \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            size_t slot = 0U;                                                  \
            if (!MODULE_IFUNC(Hash, NS(TARGET, SUFFIX), FindSlot)(             \
                    self->buckets, self->capacity, self->hasher, self->equals, \
                    key, &slot)) {                                             \
              return STATUS_CONST(NOT_FOUND);                                  \
            }                                                                  \
            MODULE_FUNC(Hash, ITER_TARGET, SUFFIX, FromBuckets)(               \
                outIter, self->buckets, self->capacity, slot);                 \
            return STATUS_CONST(SUCCESS);                                      \
          }),                                                                  \
                                                                               \
      ITER_OP_KIND(                                                            \
          ForEach,                                                             \
          (MODULE_DELEGATE(Hash, TARGET, SUFFIX, Visitor) visitor), {          \
            if (!self || !DELEGATE_IS_VALID(visitor))                          \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            for (size_t i = 0U; i < self->capacity; i++) {                     \
              if (self->buckets[i].state ==                                    \
                  MODULE_CONST(Hash, BucketState, OCCUPIED)) {                 \
                DELEGATE_CALL(visitor, PP_UNWRAP VISIT_ARGS);                  \
              }                                                                \
            }                                                                  \
            return STATUS_CONST(SUCCESS);                                      \
          })

#endif /* COSMERON_CONTAINER_HASH_COMMON_INC */

