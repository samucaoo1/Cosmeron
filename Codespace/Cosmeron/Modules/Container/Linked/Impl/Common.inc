#ifndef COSMERON_CONTAINER_LINKED_COMMON_INC
#define COSMERON_CONTAINER_LINKED_COMMON_INC

#if (defined(CONTAINER_DISABLE_FUNCTION_TABLE) ||                               \
     defined(LINKED_DISABLE_FUNCTION_TABLE)) &&                                \
    !defined(COSMERON_DISABLE_FT_Container_Linked)
#define COSMERON_DISABLE_FT_Container_Linked 1
#endif
#if (defined(CONTAINER_DISABLE_FUNCTION_TABLE) ||                               \
     defined(LINKED_DISABLE_FUNCTION_TABLE)) &&                                \
    !defined(COSMERON_DISABLE_FT_Linked)
#define COSMERON_DISABLE_FT_Linked 1
#endif

#include "../../../../Core/Memory/Allocator.h"
#include "../../../../Core/Module/Module.h"
#include "../../../../Core/Condition/Status.h"
#include "../../../../Core/Preprocessor/Compiling.inc"
#include "../../../../Core/Preprocessor/Operations.h"
#include "../../../../Core/Types/Primitive.h"
#include "../../Iterator/Impl/Common.inc"
#define COSMERON_INTERNAL_IN_COMMON_INC 1
#include "../SingleNode.def"
#include "../DoubleNode.def"
#include "../../Iterator/Stream.def"
#include "../../Iterator/Forward.def"
#include "../../Iterator/Bidirectional.def"
#undef COSMERON_INTERNAL_IN_COMMON_INC

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ==========================================================================
 * Module Template Forwarding Helper
 * Enables: TEMPLATE_INSTANTIATE(Linked, Target, Params...)
 * ========================================================================== */

#ifndef TEMPLATE_Linked
#define TEMPLATE_Linked(TARGET, ...) NS(TEMPLATE_Linked, TARGET)(__VA_ARGS__)
#endif

/* ==========================================================================
 * Shared Internal Node Allocation Helpers (Zero FunctionTable Overhead)
 * ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Container), Linked,
  INTERNAL(
    OPERATION(AllocNode, (void **outNode, size_t nodeSize), {
      if (!outNode || nodeSize == 0U)
        return STATUS_CONST(INVALID_ARGUMENT);
      return MODULE_FUNC(Memory, Allocator, Alloc)(NULL, nodeSize, outNode);
    }),

    PROCEDURE(FreeNode, (void **nodePtr), {
      if (nodePtr && *nodePtr) {
        MODULE_FUNC(Memory, Allocator, Free)(NULL, *nodePtr, 0U);
        *nodePtr = NULL;
      }
    })
  )
));

/* ==========================================================================
 * Shared Doubly-Linked & Singly-Linked Member Macros
 * ========================================================================== */

#define COSMERON_MACRO_INTERNAL_LINKED_DOUBLE_LIFECYCLE(TARGET, SUFFIX, TYPE)  \
      OPERATION_INLINE(Create, (), {                                           \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        MODULE_FUNC(Linked, TARGET, SUFFIX, Init)(self);                       \
        self->head = NULL;                                                     \
        self->tail = NULL;                                                     \
        self->size = 0U;                                                       \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      PROCEDURE_INLINE(Clear, (), {                                            \
        if (!self)                                                             \
          return;                                                              \
        struct MODULE_TYPED(Linked, DoubleNode, SUFFIX) *curr = self->head;    \
        while (curr != NULL) {                                                 \
          struct MODULE_TYPED(Linked, DoubleNode, SUFFIX) *next = curr->next;  \
          void *raw = (void *)curr;                                            \
          MODULE_IFUNC(Linked, FreeNode)(&raw);                                \
          curr = next;                                                         \
        }                                                                      \
        self->head = NULL;                                                     \
        self->tail = NULL;                                                     \
        self->size = 0U;                                                       \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(Dispose, (), {                                          \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        MODULE_FUNC(Linked, TARGET, SUFFIX, Clear)(self);                      \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      PROCEDURE_INLINE(Destroy, (), {                                          \
        (void)MODULE_FUNC(Linked, TARGET, SUFFIX, Dispose)(self);              \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(PushFront, (TYPE value), {                              \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        void *raw = NULL;                                                      \
        OPSTATUS status = MODULE_IFUNC(Linked, AllocNode)(                     \
            &raw, sizeof(struct MODULE_TYPED(Linked, DoubleNode, SUFFIX)));    \
        if (status != STATUS_CONST(SUCCESS))                                   \
          return status;                                                       \
        struct MODULE_TYPED(Linked, DoubleNode, SUFFIX) *node =                \
            (struct MODULE_TYPED(Linked, DoubleNode, SUFFIX) *)raw;            \
        node->value = value;                                                   \
        node->prev = NULL;                                                     \
        node->next = self->head;                                               \
        if (self->head) {                                                      \
          self->head->prev = node;                                             \
        } else {                                                               \
          self->tail = node;                                                   \
        }                                                                      \
        self->head = node;                                                     \
        self->size++;                                                          \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(PushBack, (TYPE value), {                               \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        void *raw = NULL;                                                      \
        OPSTATUS status = MODULE_IFUNC(Linked, AllocNode)(                     \
            &raw, sizeof(struct MODULE_TYPED(Linked, DoubleNode, SUFFIX)));    \
        if (status != STATUS_CONST(SUCCESS))                                   \
          return status;                                                       \
        struct MODULE_TYPED(Linked, DoubleNode, SUFFIX) *node =                \
            (struct MODULE_TYPED(Linked, DoubleNode, SUFFIX) *)raw;            \
        node->value = value;                                                   \
        node->next = NULL;                                                     \
        node->prev = self->tail;                                               \
        if (self->tail) {                                                      \
          self->tail->next = node;                                             \
        } else {                                                               \
          self->head = node;                                                   \
        }                                                                      \
        self->tail = node;                                                     \
        self->size++;                                                          \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(PopFront, (TYPE *outValue), {                           \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (!self->head)                                                       \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        struct MODULE_TYPED(Linked, DoubleNode, SUFFIX) *node = self->head;    \
        if (outValue)                                                          \
          *outValue = node->value;                                             \
        self->head = node->next;                                               \
        if (self->head) {                                                      \
          self->head->prev = NULL;                                             \
        } else {                                                               \
          self->tail = NULL;                                                   \
        }                                                                      \
        void *raw = (void *)node;                                              \
        MODULE_IFUNC(Linked, FreeNode)(&raw);                                  \
        self->size--;                                                          \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(PopBack, (TYPE *outValue), {                            \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (!self->tail)                                                       \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        struct MODULE_TYPED(Linked, DoubleNode, SUFFIX) *node = self->tail;    \
        if (outValue)                                                          \
          *outValue = node->value;                                             \
        self->tail = node->prev;                                               \
        if (self->tail) {                                                      \
          self->tail->next = NULL;                                             \
        } else {                                                               \
          self->head = NULL;                                                   \
        }                                                                      \
        void *raw = (void *)node;                                              \
        MODULE_IFUNC(Linked, FreeNode)(&raw);                                  \
        self->size--;                                                          \
        return STATUS_CONST(SUCCESS);                                          \
      })

#define COSMERON_MACRO_INTERNAL_LINKED_DOUBLE_ACCESS_ITER(TARGET, SUFFIX, TYPE)\
      OPERATION_INLINE(Front, (TYPE **out), {                                  \
        if (!self || !out)                                                     \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (!self->head)                                                       \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        *out = &self->head->value;                                             \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(Back, (TYPE **out), {                                   \
        if (!self || !out)                                                     \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (!self->tail)                                                       \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        *out = &self->tail->value;                                             \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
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
      OPERATION_INLINE(                                                        \
          Begin,                                                               \
          (struct MODULE_TYPED(Iterator, Bidirectional, SUFFIX) *outIter), {   \
            if (!self || !outIter)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            return MODULE_FUNC(Iterator, Bidirectional, SUFFIX, FromNodes)(    \
                outIter, self->head, self->tail, self->head, false);           \
          }),                                                                  \
                                                                               \
      OPERATION_INLINE(                                                        \
          End,                                                                 \
          (struct MODULE_TYPED(Iterator, Bidirectional, SUFFIX) *outIter), {   \
            if (!self || !outIter)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            return MODULE_FUNC(Iterator, Bidirectional, SUFFIX, FromNodes)(    \
                outIter, self->head, self->tail, NULL, false);                 \
          }),                                                                  \
                                                                               \
      OPERATION_INLINE(                                                        \
          RBegin,                                                              \
          (struct MODULE_TYPED(Iterator, Bidirectional, SUFFIX) *outIter), {   \
            if (!self || !outIter)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            return MODULE_FUNC(Iterator, Bidirectional, SUFFIX, FromNodes)(    \
                outIter, self->head, self->tail, self->tail, true);            \
          }),                                                                  \
                                                                               \
      OPERATION_INLINE(                                                        \
          REnd,                                                                \
          (struct MODULE_TYPED(Iterator, Bidirectional, SUFFIX) *outIter), {   \
            if (!self || !outIter)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            return MODULE_FUNC(Iterator, Bidirectional, SUFFIX, FromNodes)(    \
                outIter, self->head, self->tail, NULL, true);                  \
          }),                                                                  \
                                                                               \
      OPERATION_INLINE(                                                        \
          ForEach,                                                             \
          (MODULE_DELEGATE(Linked, TARGET, SUFFIX, Visitor) visitor), {        \
            if (!self || !DELEGATE_IS_VALID(visitor))                          \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            struct MODULE_TYPED(Linked, DoubleNode, SUFFIX) *curr =            \
                self->head;                                                    \
            while (curr != NULL) {                                             \
              DELEGATE_CALL(visitor, &curr->value);                            \
              curr = curr->next;                                               \
            }                                                                  \
            return STATUS_CONST(SUCCESS);                                      \
          })

#define COSMERON_MACRO_INTERNAL_LINKED_SINGLE_HT_LIFECYCLE(TARGET, SUFFIX)     \
      OPERATION_INLINE(Create, (), {                                           \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        MODULE_FUNC(Linked, TARGET, SUFFIX, Init)(self);                       \
        self->head = NULL;                                                     \
        self->tail = NULL;                                                     \
        self->size = 0U;                                                       \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      PROCEDURE_INLINE(Clear, (), {                                            \
        if (!self)                                                             \
          return;                                                              \
        struct MODULE_TYPED(Linked, SingleNode, SUFFIX) *curr = self->head;    \
        while (curr != NULL) {                                                 \
          struct MODULE_TYPED(Linked, SingleNode, SUFFIX) *next = curr->next;  \
          void *raw = (void *)curr;                                            \
          MODULE_IFUNC(Linked, FreeNode)(&raw);                                \
          curr = next;                                                         \
        }                                                                      \
        self->head = NULL;                                                     \
        self->tail = NULL;                                                     \
        self->size = 0U;                                                       \
      }),                                                                      \
                                                                               \
      OPERATION_INLINE(Dispose, (), {                                          \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        MODULE_FUNC(Linked, TARGET, SUFFIX, Clear)(self);                      \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      PROCEDURE_INLINE(Destroy, (), {                                          \
        (void)MODULE_FUNC(Linked, TARGET, SUFFIX, Dispose)(self);              \
      })

#define COSMERON_MACRO_INTERNAL_LINKED_SINGLE_PUSH_BACK(                       \
    TARGET, SUFFIX, TYPE, METHOD_NAME)                                         \
      OPERATION_INLINE(METHOD_NAME, (TYPE value), {                            \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        void *raw = NULL;                                                      \
        OPSTATUS status = MODULE_IFUNC(Linked, AllocNode)(                     \
            &raw, sizeof(struct MODULE_TYPED(Linked, SingleNode, SUFFIX)));    \
        if (status != STATUS_CONST(SUCCESS))                                   \
          return status;                                                       \
        struct MODULE_TYPED(Linked, SingleNode, SUFFIX) *node =                \
            (struct MODULE_TYPED(Linked, SingleNode, SUFFIX) *)raw;            \
        node->value = value;                                                   \
        node->next = NULL;                                                     \
        if (self->tail) {                                                      \
          self->tail->next = node;                                             \
        } else {                                                               \
          self->head = node;                                                   \
        }                                                                      \
        self->tail = node;                                                     \
        self->size++;                                                          \
        return STATUS_CONST(SUCCESS);                                          \
      })

#define COSMERON_MACRO_INTERNAL_LINKED_SINGLE_POP_FRONT(                       \
    TARGET, SUFFIX, TYPE, METHOD_NAME)                                         \
      OPERATION_INLINE(METHOD_NAME, (TYPE *outValue), {                        \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (!self->head)                                                       \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        struct MODULE_TYPED(Linked, SingleNode, SUFFIX) *node = self->head;    \
        if (outValue)                                                          \
          *outValue = node->value;                                             \
        self->head = node->next;                                               \
        if (!self->head)                                                       \
          self->tail = NULL;                                                   \
        void *raw = (void *)node;                                              \
        MODULE_IFUNC(Linked, FreeNode)(&raw);                                  \
        self->size--;                                                          \
        return STATUS_CONST(SUCCESS);                                          \
      })

#define COSMERON_MACRO_INTERNAL_LINKED_SINGLE_FRONT(TYPE, METHOD_NAME)         \
      OPERATION_INLINE(METHOD_NAME, (TYPE **out), {                            \
        if (!self || !out)                                                     \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (!self->head)                                                       \
          return STATUS_CONST(OUT_OF_RANGE);                                   \
        *out = &self->head->value;                                             \
        return STATUS_CONST(SUCCESS);                                          \
      })

#define COSMERON_MACRO_INTERNAL_LINKED_SINGLE_QUERY_ITER(TARGET, SUFFIX)       \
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
      OPERATION_INLINE(                                                        \
          Begin,                                                               \
          (struct MODULE_TYPED(Iterator, Forward, SUFFIX) *outIter), {         \
            if (!self || !outIter)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            return MODULE_FUNC(Iterator, Forward, SUFFIX, FromNodes)(          \
                outIter, self->head, self->size);                              \
          }),                                                                  \
                                                                               \
      OPERATION_INLINE(                                                        \
          End,                                                                 \
          (struct MODULE_TYPED(Iterator, Forward, SUFFIX) *outIter), {         \
            if (!self || !outIter)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            return MODULE_FUNC(Iterator, Forward, SUFFIX, FromNodes)(          \
                outIter, NULL, 0U);                                            \
          }),                                                                  \
                                                                               \
      OPERATION_INLINE(                                                        \
          ForEach,                                                             \
          (MODULE_DELEGATE(Linked, TARGET, SUFFIX, Visitor) visitor), {        \
            if (!self || !DELEGATE_IS_VALID(visitor))                          \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            struct MODULE_TYPED(Linked, SingleNode, SUFFIX) *curr =            \
                self->head;                                                    \
            while (curr != NULL) {                                             \
              DELEGATE_CALL(visitor, &curr->value);                            \
              curr = curr->next;                                               \
            }                                                                  \
            return STATUS_CONST(SUCCESS);                                      \
          })

#endif /* COSMERON_CONTAINER_LINKED_COMMON_INC */

