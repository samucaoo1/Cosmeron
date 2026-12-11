#ifndef COSMERON_CONTAINER_ARRAY_COMMON_INC
#define COSMERON_CONTAINER_ARRAY_COMMON_INC

#include "../../../../Core/Memory/Allocator.h"

#if (defined(CONTAINER_DISABLE_FUNCTION_TABLE) ||                               \
     defined(ARRAY_DISABLE_FUNCTION_TABLE))
#ifndef COSMERON_DISABLE_FT_Container_Array
#define COSMERON_DISABLE_FT_Container_Array 1
#endif
#ifndef COSMERON_DISABLE_FT_Array
#define COSMERON_DISABLE_FT_Array 1
#endif
#endif

#include "../../../../Core/Algorithm/Comparison.h"
#include "../../../../Core/Memory/Alloc.h"
#include "../../../../Core/Module/Module.h"
#include "../../../../Core/Condition/Status.h"
#include "../../../../Core/Preprocessor/Compiling.inc"
#include "../../../../Core/Preprocessor/Operations.h"
#include "../../../../Core/Types/Primitive.h"
#include "../../Iterator/Impl/Common.inc"
#define COSMERON_INTERNAL_IN_COMMON_INC 1
#include "../../Iterator/Stream.def"
#include "../../Iterator/Contiguous.def"
#include "../../Iterator/Circular.def"
#undef COSMERON_INTERNAL_IN_COMMON_INC

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ==========================================================================
 * Module Template Forwarding Helper
 * Enables: TEMPLATE_INSTANTIATE(Array, Target, Params...)
 * ========================================================================== */

#ifndef TEMPLATE_Array
#define TEMPLATE_Array(TARGET, ...) NS(TEMPLATE_Array, TARGET)(__VA_ARGS__)
#endif

/* ==========================================================================
 * Array Configuration Constants Table (Row-Tuple Pattern)
 * ========================================================================== */

#define ARRAY_CONFIG_COL_NAME(NAME, VALUE) NAME
#define ARRAY_CONFIG_COL_VALUE(NAME, VALUE) VALUE
#define ARRAY_CONFIG_GET(FIELD, ROW) PP_OP_CAT2(ARRAY_CONFIG_COL_, FIELD) ROW

#define ARRAY_CONFIG_TABLE(X)                                                  \
  X((INITIAL_CAPACITY, 8U))                                                    \
  X((GROWTH_FACTOR, 2U))

/* ==========================================================================
 * Shared Internal Capacity & Buffer Helpers (Zero FunctionTable Overhead)
 * ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Container), Array,
  ENUM_EX(Config, ARRAY_CONFIG_TABLE, QUALIFIED),

  INTERNAL(
    OPERATION(ReserveBuffer,
              (const MODULE_TYPE(Memory, Allocator) *allocator,
               void **inoutData, size_t *inoutCapacity, size_t minCapacity,
               size_t elementSize), {
      if (!inoutData || !inoutCapacity || elementSize == 0U)
        return STATUS_CONST(INVALID_ARGUMENT);
      if (minCapacity <= *inoutCapacity)
        return STATUS_CONST(SUCCESS);
      if (minCapacity > SIZE_MAX / elementSize)
        return STATUS_CONST(OUT_OF_RANGE);
      void *newData = NULL;
      OPSTATUS status = MODULE_FUNC(Memory, Allocator, Realloc)(
          allocator, *inoutData, (*inoutCapacity) * elementSize,
          minCapacity * elementSize, &newData);
      if (status != STATUS_CONST(SUCCESS))
        return status;
      *inoutData = newData;
      *inoutCapacity = minCapacity;
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(EnsureCapacity,
              (const MODULE_TYPE(Memory, Allocator) *allocator,
               void **inoutData, size_t size, size_t *inoutCapacity,
               size_t elementSize), {
      if (!inoutData || !inoutCapacity || elementSize == 0U)
        return STATUS_CONST(INVALID_ARGUMENT);
      if (size < *inoutCapacity)
        return STATUS_CONST(SUCCESS);
      const size_t maxElements = SIZE_MAX / elementSize;
      if (size >= maxElements)
        return STATUS_CONST(OUT_OF_RANGE);
      const size_t initialCap =
          (size_t)MODULE_CONST(Array, Config, INITIAL_CAPACITY);
      const size_t growthFactor =
          (size_t)MODULE_CONST(Array, Config, GROWTH_FACTOR);
      size_t nextCapacity = 0U;
      if (*inoutCapacity == 0U) {
        nextCapacity = (initialCap <= maxElements) ? initialCap : maxElements;
      } else if (*inoutCapacity > maxElements / growthFactor) {
        nextCapacity = maxElements;
      } else {
        nextCapacity = *inoutCapacity * growthFactor;
      }
      if (nextCapacity <= size)
        nextCapacity = size + 1U;
      return MODULE_IFUNC(Array, ReserveBuffer)(
          allocator, inoutData, inoutCapacity, nextCapacity, elementSize);
    }),

    PROCEDURE(FreeBuffer, (void **inoutData), {
      if (inoutData && *inoutData) {
        MODULE_FUNC(Memory, Allocator, Free)(NULL, *inoutData, 0U);
        *inoutData = NULL;
      }
    }),

    OPERATION(ShrinkBuffer,
              (const MODULE_TYPE(Memory, Allocator) *allocator,
               void **inoutData, size_t size, size_t *inoutCapacity,
               size_t elementSize), {
      if (!inoutData || !inoutCapacity || elementSize == 0U)
        return STATUS_CONST(INVALID_ARGUMENT);
      if (size == *inoutCapacity)
        return STATUS_CONST(SUCCESS);
      if (size == 0U) {
        if (*inoutData) {
          MODULE_FUNC(Memory, Allocator, Free)(
              allocator, *inoutData, (*inoutCapacity) * elementSize);
          *inoutData = NULL;
        }
        *inoutCapacity = 0U;
        return STATUS_CONST(SUCCESS);
      }
      if (size > SIZE_MAX / elementSize)
        return STATUS_CONST(OUT_OF_RANGE);
      void *newData = NULL;
      OPSTATUS status = MODULE_FUNC(Memory, Allocator, Realloc)(
          allocator, *inoutData, (*inoutCapacity) * elementSize,
          size * elementSize, &newData);
      if (status != STATUS_CONST(SUCCESS))
        return status;
      *inoutData = newData;
      *inoutCapacity = size;
      return STATUS_CONST(SUCCESS);
    })
  )
));

/* ==========================================================================
 * Shared Contiguous Array Member Macros
 * ========================================================================== */

#define COSMERON_MACRO_INTERNAL_ARRAY_BUFFER_CAPACITY_OPS(TYPE)                \
      OPERATION_INLINE(Reserve, (size_t newCapacity), {                        \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        return MODULE_IFUNC(Array, ReserveBuffer)(                             \
            NULL, (void **)&self->data, &self->capacity, newCapacity,          \
            sizeof(TYPE));                                                     \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(ShrinkToFit, (), {                                      \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        return MODULE_IFUNC(Array, ShrinkBuffer)(                              \
            NULL, (void **)&self->data, self->size, &self->capacity,           \
            sizeof(TYPE));                                                     \
      }),                                                                      \
                                                                               \
      PROCEDURE_INLINE(Clear, (), {                                            \
        if (self)                                                              \
          self->size = 0U;                                                     \
      })

#define COSMERON_MACRO_INTERNAL_ARRAY_ELEMENT_ACCESS(TYPE)                     \
      OPERATION_INLINE(At, (size_t index, TYPE **out), {                       \
        if (!self || !out)                                                     \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (index >= self->size)                                               \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        *out = &self->data[index];                                             \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      CONST_OPERATION_INLINE(ConstAt, (size_t index, const TYPE **out), {      \
        if (!self || !out)                                                     \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (index >= self->size)                                               \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        *out = &self->data[index];                                             \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      CONST_OPERATION_INLINE(Get, (size_t index, TYPE *outValue), {            \
        if (!self || !outValue)                                                \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (index >= self->size)                                               \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        *outValue = self->data[index];                                         \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(Set, (size_t index, TYPE value), {                      \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (index >= self->size)                                               \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        self->data[index] = value;                                             \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(Front, (TYPE **out), {                                  \
        if (!self || !out)                                                     \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (self->size == 0U)                                                  \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        *out = &self->data[0U];                                                \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      CONST_OPERATION_INLINE(ConstFront, (const TYPE **out), {                 \
        if (!self || !out)                                                     \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (self->size == 0U)                                                  \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        *out = &self->data[0U];                                                \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(Back, (TYPE **out), {                                   \
        if (!self || !out)                                                     \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (self->size == 0U)                                                  \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        *out = &self->data[self->size - 1U];                                   \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      CONST_OPERATION_INLINE(ConstBack, (const TYPE **out), {                  \
        if (!self || !out)                                                     \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (self->size == 0U)                                                  \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        *out = &self->data[self->size - 1U];                                   \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(Data, (TYPE **outData), {                               \
        if (!self || !outData)                                                 \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        *outData = self->data;                                                 \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      CONST_OPERATION_INLINE(ConstData, (const TYPE **outData), {              \
        if (!self || !outData)                                                 \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        *outData = self->data;                                                 \
        return STATUS_CONST(SUCCESS);                                          \
      })

#define COSMERON_MACRO_INTERNAL_ARRAY_CAPACITY_QUERIES()                       \
      CONST_PREDICATE_INLINE(IsEmpty, (), {                                    \
        return !self || self->size == 0U;                                      \
      }),                                                                      \
                                                                               \
      CONST_PREDICATE_INLINE(Empty, (), {                                      \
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
      })

#define COSMERON_MACRO_INTERNAL_ARRAY_CONTIGUOUS_FORWARD_ITER(SUFFIX)          \
      OPERATION_INLINE(                                                        \
          Begin,                                                               \
          (struct MODULE_TYPED(Iterator, Contiguous, SUFFIX) *outIter), {      \
            if (!self || !outIter)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            return MODULE_FUNC(Iterator, Contiguous, SUFFIX, FromBuffer)(      \
                outIter, self->data, self->size, 0U, false);                   \
          }),                                                                  \
                                                                               \
      OPERATION_INLINE(                                                        \
          End,                                                                 \
          (struct MODULE_TYPED(Iterator, Contiguous, SUFFIX) *outIter), {      \
            if (!self || !outIter)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            return MODULE_FUNC(Iterator, Contiguous, SUFFIX, FromBuffer)(      \
                outIter, self->data, self->size, self->size, false);           \
          })

#define COSMERON_MACRO_INTERNAL_ARRAY_CONTIGUOUS_BIDIR_ITER(SUFFIX)            \
      COSMERON_MACRO_INTERNAL_ARRAY_CONTIGUOUS_FORWARD_ITER(SUFFIX),           \
                                                                               \
      OPERATION_INLINE(                                                        \
          RBegin,                                                              \
          (struct MODULE_TYPED(Iterator, Contiguous, SUFFIX) *outIter), {      \
            if (!self || !outIter)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            return MODULE_FUNC(Iterator, Contiguous, SUFFIX, FromBuffer)(      \
                outIter, self->data, self->size, 0U, true);                    \
          }),                                                                  \
                                                                               \
      OPERATION_INLINE(                                                        \
          REnd,                                                                \
          (struct MODULE_TYPED(Iterator, Contiguous, SUFFIX) *outIter), {      \
            if (!self || !outIter)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            return MODULE_FUNC(Iterator, Contiguous, SUFFIX, FromBuffer)(      \
                outIter, self->data, self->size, self->size, true);            \
          })

#define COSMERON_MACRO_INTERNAL_ARRAY_FOREACH(TARGET, SUFFIX)                  \
      OPERATION_INLINE(                                                        \
          ForEach,                                                             \
          (MODULE_DELEGATE(Array, TARGET, SUFFIX, Visitor) visitor), {         \
            if (!self || !DELEGATE_IS_VALID(visitor))                          \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            for (size_t i = 0U; i < self->size; ++i) {                         \
              DELEGATE_CALL(visitor, &self->data[i]);                          \
            }                                                                  \
            return STATUS_CONST(SUCCESS);                                      \
          })

#endif /* COSMERON_CONTAINER_ARRAY_COMMON_INC */
