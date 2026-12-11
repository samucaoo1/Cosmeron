#pragma once

#include "../../../Module/Module.h"
#include "../../../Condition/Status.h"
#include "../../Alloc.h"
#include "../../Impl/Common.inc"

#if defined(POINTER_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_Pointer)
#define COSMERON_DISABLE_FT_Pointer 1
#endif
#if defined(POINTER_UNIQUE_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_Pointer_Unique)
#define COSMERON_DISABLE_FT_Pointer_Unique 1
#endif
#if defined(POINTER_SHARED_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_Pointer_Shared)
#define COSMERON_DISABLE_FT_Pointer_Shared 1
#endif
#if defined(POINTER_WEAK_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_Pointer_Weak)
#define COSMERON_DISABLE_FT_Pointer_Weak 1
#endif
#if defined(POINTER_INTRUSIVE_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_Pointer_Intrusive)
#define COSMERON_DISABLE_FT_Pointer_Intrusive 1
#endif
#if defined(POINTER_ATOMICSHARED_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_Pointer_AtomicShared)
#define COSMERON_DISABLE_FT_Pointer_AtomicShared 1
#endif
#if defined(POINTER_ATOMICWEAK_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_Pointer_AtomicWeak)
#define COSMERON_DISABLE_FT_Pointer_AtomicWeak 1
#endif

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ========================================================================== */
/* Internal Control Blocks & Helpers for Shared/Weak Smart Pointers           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Pointer,
    STRUCT(IntrusiveHeader,
        FIELDS(
            size_t refCount;
        )
    )
));

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Memory,
    ISTRUCT(SharedControlBlock,
        FIELDS(
            size_t strongCount;
            size_t weakCount;
            void *managedPointer;
        )
    ),
    ISTRUCT(SharedControlBlockAtomic,
        FIELDS(
            atomic_uintptr_t strongCount;
            atomic_uintptr_t weakCount;
            void *managedPointer;
        )
    ),

    INTERNAL(
        OPERATION(SharedControlCreate,
                  (void *rawPtr,
                   MODULE_ITYPE(Memory, SharedControlBlock) **outControl),
                  {
          if (!outControl) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          void *cbRaw = NULL;
          OPSTATUS status = MODULE_FUNC(Memory, Alloc, Bytes)(
              &cbRaw, sizeof(MODULE_ITYPE(Memory, SharedControlBlock)));
          if (status != STATUS_CONST(SUCCESS)) {
            return status;
          }
          MODULE_ITYPE(Memory, SharedControlBlock) *cb =
              (MODULE_ITYPE(Memory, SharedControlBlock) *)cbRaw;
          cb->strongCount = 1U;
          cb->weakCount = 1U;
          cb->managedPointer = rawPtr;
          *outControl = cb;
          return STATUS_CONST(SUCCESS);
        }),

        PROCEDURE(SharedControlReleaseWeak,
                  (MODULE_ITYPE(Memory, SharedControlBlock) *control), {
          if (!control) {
            return;
          }
          if (control->weakCount > 0U) {
            control->weakCount--;
          }
          if (control->weakCount == 0U) {
            void *cbRaw = (void *)control;
            MODULE_FUNC(Memory, Alloc, Free)(&cbRaw);
          }
        }),

        PROCEDURE(SharedControlReleaseStrong,
                  (MODULE_ITYPE(Memory, SharedControlBlock) *control), {
          if (!control) {
            return;
          }
          if (control->strongCount > 0U) {
            control->strongCount--;
          }
          if (control->strongCount == 0U) {
            void *rawPtr = control->managedPointer;
            control->managedPointer = NULL;
            if (rawPtr != NULL) {
              MODULE_FUNC(Memory, Alloc, Free)(&rawPtr);
            }
            MODULE_IFUNC(Memory, SharedControlReleaseWeak)(control);
          }
        }),

        PROCEDURE(SharedControlRetainStrong,
                  (MODULE_ITYPE(Memory, SharedControlBlock) *control), {
          if (control) {
            control->strongCount++;
          }
        }),

        PROCEDURE(SharedControlRetainWeak,
                  (MODULE_ITYPE(Memory, SharedControlBlock) *control), {
          if (control) {
            control->weakCount++;
          }
        }),

        OPERATION(SharedControlTryUpgrade,
                  (MODULE_ITYPE(Memory, SharedControlBlock) *control,
                   void **outPtr),
                  {
          if (!control || !outPtr || control->strongCount == 0U) {
            return STATUS_CONST(NOT_FOUND);
          }
          control->strongCount++;
          *outPtr = control->managedPointer;
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION(size_t, SharedControlStrongCount,
                 (const MODULE_ITYPE(Memory, SharedControlBlock) *control), {
          return control ? control->strongCount : 0U;
        }),

        OPERATION(AtomicControlCreate,
                  (void *rawPtr,
                   MODULE_ITYPE(Memory, SharedControlBlockAtomic) **outControl),
                  {
          if (!outControl) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          void *cbRaw = NULL;
          OPSTATUS status = MODULE_FUNC(Memory, Alloc, Bytes)(
              &cbRaw, sizeof(MODULE_ITYPE(Memory, SharedControlBlockAtomic)));
          if (status != STATUS_CONST(SUCCESS)) {
            return status;
          }
          MODULE_ITYPE(Memory, SharedControlBlockAtomic) *cb =
              (MODULE_ITYPE(Memory, SharedControlBlockAtomic) *)cbRaw;
          atomic_init(&cb->strongCount, 1U);
          atomic_init(&cb->weakCount, 1U);
          cb->managedPointer = rawPtr;
          *outControl = cb;
          return STATUS_CONST(SUCCESS);
        }),

        PROCEDURE(AtomicControlReleaseWeak,
                  (MODULE_ITYPE(Memory, SharedControlBlockAtomic) *control), {
          if (!control) {
            return;
          }
          if (atomic_fetch_sub_explicit(&control->weakCount, 1U,
                                        memory_order_acq_rel) == 1U) {
            void *cbRaw = (void *)control;
            MODULE_FUNC(Memory, Alloc, Free)(&cbRaw);
          }
        }),

        PROCEDURE(AtomicControlReleaseStrong,
                  (MODULE_ITYPE(Memory, SharedControlBlockAtomic) *control), {
          if (!control) {
            return;
          }
          if (atomic_fetch_sub_explicit(&control->strongCount, 1U,
                                        memory_order_acq_rel) == 1U) {
            void *rawPtr = control->managedPointer;
            control->managedPointer = NULL;
            if (rawPtr != NULL) {
              MODULE_FUNC(Memory, Alloc, Free)(&rawPtr);
            }
            MODULE_IFUNC(Memory, AtomicControlReleaseWeak)(control);
          }
        }),

        PROCEDURE(AtomicControlRetainStrong,
                  (MODULE_ITYPE(Memory, SharedControlBlockAtomic) *control), {
          if (control) {
            atomic_fetch_add_explicit(&control->strongCount, 1U,
                                      memory_order_relaxed);
          }
        }),

        PROCEDURE(AtomicControlRetainWeak,
                  (MODULE_ITYPE(Memory, SharedControlBlockAtomic) *control), {
          if (control) {
            atomic_fetch_add_explicit(&control->weakCount, 1U,
                                      memory_order_relaxed);
          }
        }),

        OPERATION(AtomicControlTryUpgrade,
                  (MODULE_ITYPE(Memory, SharedControlBlockAtomic) *control,
                   void **outPtr),
                  {
          if (!control || !outPtr) {
            return STATUS_CONST(NOT_FOUND);
          }
          uintptr_t current = atomic_load_explicit(&control->strongCount,
                                                   memory_order_relaxed);
          while (current != 0U) {
            if (atomic_compare_exchange_weak_explicit(
                    &control->strongCount, &current, current + 1U,
                    memory_order_acq_rel, memory_order_relaxed)) {
              *outPtr = control->managedPointer;
              return STATUS_CONST(SUCCESS);
            }
          }
          return STATUS_CONST(NOT_FOUND);
        }),

        FUNCTION(size_t, AtomicControlStrongCount,
                 (MODULE_ITYPE(Memory, SharedControlBlockAtomic) *control), {
          if (!control) {
            return 0U;
          }
          return (size_t)atomic_load_explicit(&control->strongCount,
                                              memory_order_acquire);
        })
    )
));

#ifndef TEMPLATE_Pointer
#define TEMPLATE_Pointer(TARGET, ...) NS(TEMPLATE_Pointer, TARGET)(__VA_ARGS__)
#endif

#define COSMERON_MACRO_INTERNAL_POINTER_SHARED_TEMPLATE(                       \
    SHARED_TARGET, WEAK_TARGET, CTRL_TYPE, CTRL_PREFIX, SEMI_PREFIX, SUFFIX,   \
    TYPE)                                                                      \
  FORWARD_TEMPLATE_OBJECT(Pointer, WEAK_TARGET, SUFFIX);                       \
  COSMERON_TEMPLATE_OBJECT(Pointer, SHARED_TARGET, SUFFIX,                     \
      FIELDS(                                                                  \
          TYPE *ptr;                                                           \
          MODULE_ITYPE(Memory, CTRL_TYPE) *control;                            \
      ),                                                                       \
                                                                               \
      VARIANT(From,                                                            \
          OPERATION_INLINE(Pointer, (TYPE *rawPtr), {                          \
            if (!self) {                                                       \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            }                                                                  \
            MODULE_FUNC(Pointer, SHARED_TARGET, SUFFIX, Init)(self);           \
            if (rawPtr == NULL) {                                              \
              if (self->control != NULL) {                                     \
                MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, ReleaseStrong))(  \
                    self->control);                                            \
                self->ptr = NULL;                                              \
                self->control = NULL;                                          \
              }                                                                \
              return STATUS_CONST(SUCCESS);                                    \
            }                                                                  \
            if (self->ptr == rawPtr && self->control != NULL) {                \
              return STATUS_CONST(SUCCESS);                                    \
            }                                                                  \
            MODULE_ITYPE(Memory, CTRL_TYPE) *cb = NULL;                        \
            OPSTATUS status =                                                  \
                MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, Create))(         \
                    (void *)rawPtr, &cb);                                      \
            if (status != STATUS_CONST(SUCCESS)) {                             \
              return status;                                                   \
            }                                                                  \
            if (self->control != NULL) {                                       \
              MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, ReleaseStrong))(    \
                  self->control);                                              \
            }                                                                  \
            self->ptr = rawPtr;                                                \
            self->control = cb;                                                \
            return STATUS_CONST(SUCCESS);                                      \
          }),                                                                  \
                                                                               \
          OPERATION_INLINE(                                                    \
              Weak,                                                            \
              (const struct MODULE_TYPED(Pointer, WEAK_TARGET, SUFFIX) *weak), \
              {                                                                \
                if (!self || !weak) {                                          \
                  return STATUS_CONST(INVALID_ARGUMENT);                       \
                }                                                              \
                MODULE_FUNC(Pointer, SHARED_TARGET, SUFFIX, Init)(self);       \
                void *rawPtr = NULL;                                           \
                OPSTATUS status =                                              \
                    MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, TryUpgrade))( \
                        weak->control, &rawPtr);                               \
                if (status != STATUS_CONST(SUCCESS)) {                         \
                  return status;                                               \
                }                                                              \
                MODULE_ITYPE(Memory, CTRL_TYPE) *cb = weak->control;           \
                if (self->control != NULL) {                                   \
                  MODULE_IFUNC(Memory,                                         \
                               PP_OP_CAT2(CTRL_PREFIX, ReleaseStrong))(        \
                      self->control);                                          \
                }                                                              \
                self->ptr = (TYPE *)rawPtr;                                    \
                self->control = cb;                                            \
                return STATUS_CONST(SUCCESS);                                  \
              })                                                               \
      ),                                                                       \
                                                                               \
      VARIANT(Reset,                                                           \
          OPERATION_INLINE((), {                                               \
            if (!self) {                                                       \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            }                                                                  \
            if (self->control != NULL) {                                       \
              MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, ReleaseStrong))(    \
                  self->control);                                              \
              self->ptr = NULL;                                                \
              self->control = NULL;                                            \
            }                                                                  \
            return STATUS_CONST(SUCCESS);                                      \
          }),                                                                  \
                                                                               \
          OPERATION_INLINE(WithPointer, (TYPE *newPtr), {                      \
            return MODULE_FUNC(Pointer, SHARED_TARGET, SUFFIX, FromPointer)(   \
                self, newPtr);                                                 \
          })                                                                   \
      ),                                                                       \
                                                                               \
      PROCEDURE_INLINE(Free, (), {                                             \
        if (self) {                                                            \
          MODULE_FUNC(Pointer, SHARED_TARGET, SUFFIX, Reset)(self);            \
        }                                                                      \
      }),                                                                      \
                                                                               \
      VARIANT(Alloc,                                                           \
          OPERATION_INLINE((TYPE value), {                                     \
            if (!self) {                                                       \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            }                                                                  \
            void *valRaw = NULL;                                               \
            OPSTATUS status =                                                  \
                MODULE_FUNC(Memory, Alloc, Bytes)(&valRaw, sizeof(TYPE));      \
            if (status != STATUS_CONST(SUCCESS)) {                             \
              return status;                                                   \
            }                                                                  \
            *(TYPE *)valRaw = value;                                           \
            status = MODULE_FUNC(Pointer, SHARED_TARGET, SUFFIX, FromPointer)( \
                self, (TYPE *)valRaw);                                         \
            if (status != STATUS_CONST(SUCCESS)) {                             \
              MODULE_FUNC(Memory, Alloc, Free)(&valRaw);                       \
              return status;                                                   \
            }                                                                  \
            return STATUS_CONST(SUCCESS);                                      \
          }),                                                                  \
                                                                               \
          OPERATION_INLINE(Zero, (), {                                         \
            if (!self) {                                                       \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            }                                                                  \
            void *valRaw = NULL;                                               \
            OPSTATUS status =                                                  \
                MODULE_FUNC(Memory, Alloc, ZeroBytes)(&valRaw, sizeof(TYPE));  \
            if (status != STATUS_CONST(SUCCESS)) {                             \
              return status;                                                   \
            }                                                                  \
            status = MODULE_FUNC(Pointer, SHARED_TARGET, SUFFIX, FromPointer)( \
                self, (TYPE *)valRaw);                                         \
            if (status != STATUS_CONST(SUCCESS)) {                             \
              MODULE_FUNC(Memory, Alloc, Free)(&valRaw);                       \
              return status;                                                   \
            }                                                                  \
            return STATUS_CONST(SUCCESS);                                      \
          })                                                                   \
      ),                                                                       \
                                                                               \
      CONST_OPERATION_INLINE(                                                  \
          Clone,                                                               \
          (struct MODULE_TYPED(Pointer, SHARED_TARGET, SUFFIX) *outShared),    \
          {                                                                    \
            if (!self || !outShared) {                                         \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            }                                                                  \
            MODULE_FUNC(Pointer, SHARED_TARGET, SUFFIX, Init)(outShared);      \
            if (self == outShared) {                                           \
              return STATUS_CONST(SUCCESS);                                    \
            }                                                                  \
            if (self->control != NULL) {                                       \
              MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, RetainStrong))(     \
                  self->control);                                              \
            }                                                                  \
            MODULE_FUNC(Pointer, SHARED_TARGET, SUFFIX, Reset)(outShared);     \
            outShared->ptr = self->ptr;                                        \
            outShared->control = self->control;                                \
            return STATUS_CONST(SUCCESS);                                      \
          }),                                                                  \
                                                                               \
      OPERATION_INLINE(                                                        \
          Move,                                                                \
          (struct MODULE_TYPED(Pointer, SHARED_TARGET, SUFFIX) *other),        \
          {                                                                    \
            if (!self || !other) {                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            }                                                                  \
            MODULE_FUNC(Pointer, SHARED_TARGET, SUFFIX, Init)(self);           \
            if (self == other) {                                               \
              return STATUS_CONST(SUCCESS);                                    \
            }                                                                  \
            MODULE_FUNC(Pointer, SHARED_TARGET, SUFFIX, Free)(self);           \
            self->ptr = other->ptr;                                            \
            self->control = other->control;                                    \
            other->ptr = NULL;                                                 \
            other->control = NULL;                                             \
            return STATUS_CONST(SUCCESS);                                      \
          }),                                                                  \
                                                                               \
      CONST_PREDICATE_INLINE(IsValid, (), {                                    \
        if (!self || !self->ptr) {                                             \
          return false;                                                        \
        }                                                                      \
        return MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, StrongCount))(     \
                   self->control) > 0U;                                        \
      }),                                                                      \
                                                                               \
      VARIANT(Get,                                                             \
          CONST_FUNCTION_INLINE(const TYPE *, (), {                            \
            return self ? self->ptr : NULL;                                    \
          }),                                                                  \
                                                                               \
          FUNCTION_INLINE(TYPE *, Mutable, (), {                               \
            return self ? self->ptr : NULL;                                    \
          })                                                                   \
      ),                                                                       \
                                                                               \
      CONST_FUNCTION_INLINE(size_t, UseCount, (), {                            \
        return MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, StrongCount))(     \
            self ? self->control : NULL);                                      \
      }),                                                                      \
                                                                               \
      CONST_PREDICATE_INLINE(Unique, (), {                                     \
        return MODULE_FUNC(Pointer, SHARED_TARGET, SUFFIX, UseCount)(self) ==  \
               1U;                                                             \
      }),                                                                      \
                                                                               \
      CONST_OPERATION_INLINE(                                                  \
          Downgrade,                                                           \
          (struct MODULE_TYPED(Pointer, WEAK_TARGET, SUFFIX) *outWeak),        \
          {                                                                    \
            if (!self || !outWeak) {                                           \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            }                                                                  \
            MODULE_FUNC(Pointer, WEAK_TARGET, SUFFIX, Init)(outWeak);          \
            if (self->control != NULL) {                                       \
              MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, RetainWeak))(       \
                  self->control);                                              \
            }                                                                  \
            MODULE_FUNC(Pointer, WEAK_TARGET, SUFFIX, Reset)(outWeak);         \
            outWeak->ptr = self->ptr;                                          \
            outWeak->control = self->control;                                  \
            return STATUS_CONST(SUCCESS);                                      \
          }),                                                                  \
                                                                               \
      PROCEDURE_INLINE(                                                        \
          Swap,                                                                \
          (struct MODULE_TYPED(Pointer, SHARED_TARGET, SUFFIX) *other),        \
          {                                                                    \
            if (!self || !other || self == other) {                            \
              return;                                                          \
            }                                                                  \
            TYPE *tempPtr = self->ptr;                                         \
            MODULE_ITYPE(Memory, CTRL_TYPE) *tempCb = self->control;           \
            self->ptr = other->ptr;                                            \
            self->control = other->control;                                    \
            other->ptr = tempPtr;                                              \
            other->control = tempCb;                                           \
          })                                                                   \
  );                                                                           \
  OBJECT_OPERATION_IMPLEMENT_EX(                                               \
      MODULE_NS(Pointer, WEAK_TARGET, SUFFIX), Upgrade,                        \
      (struct MODULE_TYPED(Pointer, SHARED_TARGET, SUFFIX) *outShared)) {      \
    return MODULE_FUNC(Pointer, SHARED_TARGET, SUFFIX, FromWeak)(outShared,    \
                                                                 self);        \
  }                                                                            \
  typedef int NS(SEMI_PREFIX, SUFFIX, __LINE__)

#define COSMERON_MACRO_INTERNAL_POINTER_WEAK_TEMPLATE(                         \
    WEAK_TARGET, SHARED_TARGET, CTRL_TYPE, CTRL_PREFIX, SUFFIX, TYPE)          \
  FORWARD_TEMPLATE_OBJECT(Pointer, SHARED_TARGET, SUFFIX);                     \
  COSMERON_TEMPLATE_OBJECT(Pointer, WEAK_TARGET, SUFFIX,                       \
      FIELDS(                                                                  \
          TYPE *ptr;                                                           \
          MODULE_ITYPE(Memory, CTRL_TYPE) *control;                            \
      ),                                                                       \
                                                                               \
      OPERATION_INLINE(Reset, (), {                                            \
        if (!self)                                                             \
          return STATUS_CONST(INVALID_ARGUMENT);                               \
        if (self->control != NULL) {                                           \
          MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, ReleaseWeak))(          \
              self->control);                                                  \
          self->ptr = NULL;                                                    \
          self->control = NULL;                                                \
        }                                                                      \
        return STATUS_CONST(SUCCESS);                                          \
      }),                                                                      \
                                                                               \
      PROCEDURE_INLINE(Free, (), {                                             \
        if (self) {                                                            \
          MODULE_FUNC(Pointer, WEAK_TARGET, SUFFIX, Reset)(self);              \
        }                                                                      \
      }),                                                                      \
                                                                               \
      CONST_OPERATION_INLINE(                                                  \
          Clone,                                                               \
          (struct MODULE_TYPED(Pointer, WEAK_TARGET, SUFFIX) *outWeak), {      \
            if (!self || !outWeak)                                             \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            MODULE_FUNC(Pointer, WEAK_TARGET, SUFFIX, Init)(outWeak);          \
            if (self == outWeak)                                               \
              return STATUS_CONST(SUCCESS);                                    \
            if (self->control != NULL) {                                       \
              MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, RetainWeak))(       \
                  self->control);                                              \
            }                                                                  \
            MODULE_FUNC(Pointer, WEAK_TARGET, SUFFIX, Reset)(outWeak);         \
            outWeak->ptr = self->ptr;                                          \
            outWeak->control = self->control;                                  \
            return STATUS_CONST(SUCCESS);                                      \
          }),                                                                  \
                                                                               \
      OPERATION_INLINE(                                                        \
          Move,                                                                \
          (struct MODULE_TYPED(Pointer, WEAK_TARGET, SUFFIX) *other), {        \
            if (!self || !other)                                               \
              return STATUS_CONST(INVALID_ARGUMENT);                           \
            MODULE_FUNC(Pointer, WEAK_TARGET, SUFFIX, Init)(self);             \
            if (self == other)                                                 \
              return STATUS_CONST(SUCCESS);                                    \
            MODULE_FUNC(Pointer, WEAK_TARGET, SUFFIX, Free)(self);             \
            self->ptr = other->ptr;                                            \
            self->control = other->control;                                    \
            other->ptr = NULL;                                                 \
            other->control = NULL;                                             \
            return STATUS_CONST(SUCCESS);                                      \
          }),                                                                  \
                                                                               \
      CONST_PREDICATE_INLINE(IsExpired, (), {                                  \
        return MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, StrongCount))(     \
                   self ? self->control : NULL) == 0U;                         \
      }),                                                                      \
                                                                               \
      CONST_PREDICATE_INLINE(IsValid, (), {                                    \
        return MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, StrongCount))(     \
                   self ? self->control : NULL) > 0U;                          \
      }),                                                                      \
                                                                               \
      CONST_FUNCTION_INLINE(size_t, UseCount, (), {                            \
        return MODULE_IFUNC(Memory, PP_OP_CAT2(CTRL_PREFIX, StrongCount))(     \
            self ? self->control : NULL);                                      \
      }),                                                                      \
                                                                               \
      CONST_OPERATION(                                                         \
          Upgrade,                                                             \
          (struct MODULE_TYPED(Pointer, SHARED_TARGET, SUFFIX) *outShared)),   \
                                                                               \
      PROCEDURE_INLINE(                                                        \
          Swap,                                                                \
          (struct MODULE_TYPED(Pointer, WEAK_TARGET, SUFFIX) *other), {        \
            if (!self || !other || self == other)                              \
              return;                                                          \
            TYPE *tempPtr = self->ptr;                                         \
            MODULE_ITYPE(Memory, CTRL_TYPE) *tempCb = self->control;           \
            self->ptr = other->ptr;                                            \
            self->control = other->control;                                    \
            other->ptr = tempPtr;                                              \
            other->control = tempCb;                                           \
          })                                                                   \
  )

/* EOF */
