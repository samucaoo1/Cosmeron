#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Atomic Capability Detection                                                */
/* ========================================================================== */

#if COMPILER_GCC || COMPILER_CLANG

#if defined(__GCC_ATOMIC_INT_LOCK_FREE) && __GCC_ATOMIC_INT_LOCK_FREE == 2
#define CONCURRENCY_HAS_ATOMIC_U32 1
#else
#define CONCURRENCY_HAS_ATOMIC_U32 0
#endif

#if defined(__GCC_ATOMIC_LLONG_LOCK_FREE) && __GCC_ATOMIC_LLONG_LOCK_FREE == 2
#define CONCURRENCY_HAS_ATOMIC_U64 1
#else
#define CONCURRENCY_HAS_ATOMIC_U64 0
#endif

#if defined(__GCC_ATOMIC_POINTER_LOCK_FREE) &&                                 \
    __GCC_ATOMIC_POINTER_LOCK_FREE == 2
#define CONCURRENCY_HAS_ATOMIC_PTR 1
#else
#define CONCURRENCY_HAS_ATOMIC_PTR 0
#endif

#if !CONCURRENCY_HAS_ATOMIC_U32
#error "Concurrency requires lock-free 32-bit atomics"
#endif
#if !CONCURRENCY_HAS_ATOMIC_PTR
#error "Concurrency requires lock-free pointer atomics"
#endif

#elif COMPILER_MSVC

#include <intrin.h>
#include <windows.h>

#define CONCURRENCY_HAS_ATOMIC_U32 1
#define CONCURRENCY_HAS_ATOMIC_PTR 1
#if PROCESSOR_X64 || PROCESSOR_ARM64
#define CONCURRENCY_HAS_ATOMIC_U64 1
#else
#define CONCURRENCY_HAS_ATOMIC_U64 0
#endif

#else
#error "Concurrency/Atomic requires a supported compiler backend"
#endif

/* ========================================================================== */
/* MemoryOrder X-Macro Table & Enum                                           */
/* ========================================================================== */

#define CONCURRENCY_MEMORY_ORDER_COL_NAME(NAME, VALUE) NAME
#define CONCURRENCY_MEMORY_ORDER_COL_VALUE(NAME, VALUE) VALUE
#define CONCURRENCY_MEMORY_ORDER_GET(FIELD, ROW)                               \
  PP_OP_CAT2(CONCURRENCY_MEMORY_ORDER_COL_, FIELD) ROW

#if COMPILER_GCC || COMPILER_CLANG
#define CONCURRENCY_MEMORY_ORDER_TABLE(X)                                      \
  X((RELAXED, __ATOMIC_RELAXED))                                               \
  X((ACQUIRE, __ATOMIC_ACQUIRE))                                               \
  X((RELEASE, __ATOMIC_RELEASE))                                               \
  X((ACQ_REL, __ATOMIC_ACQ_REL))                                               \
  X((SEQ_CST, __ATOMIC_SEQ_CST))
#elif COMPILER_MSVC
#define CONCURRENCY_MEMORY_ORDER_TABLE(X)                                      \
  X((RELAXED, 0))                                                              \
  X((ACQUIRE, 1))                                                              \
  X((RELEASE, 2))                                                              \
  X((ACQ_REL, 3))                                                              \
  X((SEQ_CST, 4))
#endif

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    ENUM_EX(MemoryOrder, CONCURRENCY_MEMORY_ORDER_TABLE, QUALIFIED)
));

/* ========================================================================== */
/* Atomic POD Structs                                                         */
/* ========================================================================== */

#if COMPILER_GCC || COMPILER_CLANG

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    STRUCT(AtomicU32,
        FIELDS(
            uint32_t value;
        )
    ),
    STRUCT(AtomicPtr,
        FIELDS(
            uintptr_t value;
        )
    ),
    STRUCT(AtomicBool,
        FIELDS(
            uint32_t value;
        )
    )
));

#if CONCURRENCY_HAS_ATOMIC_U64
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    STRUCT(AtomicU64,
        FIELDS(
            _Alignas(8) uint64_t value;
        )
    )
));
#endif

#elif COMPILER_MSVC

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    STRUCT(AtomicU32,
        FIELDS(
            volatile LONG value;
        )
    ),
    STRUCT(AtomicPtr,
        FIELDS(
            void *volatile value;
        )
    ),
    STRUCT(AtomicBool,
        FIELDS(
            volatile LONG value;
        )
    )
));

#if CONCURRENCY_HAS_ATOMIC_U64
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    STRUCT(AtomicU64,
        FIELDS(
            _Alignas(8) volatile LONG64 value;
        )
    )
));
#endif

#endif

/* ========================================================================== */
/* Atomic Packages                                                            */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    PACKAGE(AtomicU32,
        FUNCTION(uint32_t, Load,
                 (const MODULE_TYPE(Concurrency, AtomicU32) *atomic,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        PROCEDURE(Store,
                  (MODULE_TYPE(Concurrency, AtomicU32) *atomic,
                   uint32_t value,
                   MODULE_ENUM(Concurrency, MemoryOrder) order)),
        FUNCTION(uint32_t, Exchange,
                 (MODULE_TYPE(Concurrency, AtomicU32) *atomic,
                  uint32_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        PREDICATE(CompareExchange,
                  (MODULE_TYPE(Concurrency, AtomicU32) *atomic,
                   uint32_t *expected,
                   uint32_t desired,
                   MODULE_ENUM(Concurrency, MemoryOrder) success,
                   MODULE_ENUM(Concurrency, MemoryOrder) failure)),
        FUNCTION(uint32_t, FetchAdd,
                 (MODULE_TYPE(Concurrency, AtomicU32) *atomic,
                  uint32_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        FUNCTION(uint32_t, FetchSub,
                 (MODULE_TYPE(Concurrency, AtomicU32) *atomic,
                  uint32_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        FUNCTION(uint32_t, FetchAnd,
                 (MODULE_TYPE(Concurrency, AtomicU32) *atomic,
                  uint32_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        FUNCTION(uint32_t, FetchOr,
                 (MODULE_TYPE(Concurrency, AtomicU32) *atomic,
                  uint32_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        FUNCTION(uint32_t, FetchXor,
                 (MODULE_TYPE(Concurrency, AtomicU32) *atomic,
                  uint32_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order))
    ),

    PACKAGE(AtomicPtr,
        FUNCTION(uintptr_t, Load,
                 (const MODULE_TYPE(Concurrency, AtomicPtr) *atomic,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        PROCEDURE(Store,
                  (MODULE_TYPE(Concurrency, AtomicPtr) *atomic,
                   uintptr_t value,
                   MODULE_ENUM(Concurrency, MemoryOrder) order)),
        FUNCTION(uintptr_t, Exchange,
                 (MODULE_TYPE(Concurrency, AtomicPtr) *atomic,
                  uintptr_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        PREDICATE(CompareExchange,
                  (MODULE_TYPE(Concurrency, AtomicPtr) *atomic,
                   uintptr_t *expected,
                   uintptr_t desired,
                   MODULE_ENUM(Concurrency, MemoryOrder) success,
                   MODULE_ENUM(Concurrency, MemoryOrder) failure))
    ),

    PACKAGE(AtomicBool,
        PREDICATE(Load,
                  (const MODULE_TYPE(Concurrency, AtomicBool) *atomic,
                   MODULE_ENUM(Concurrency, MemoryOrder) order)),
        PROCEDURE(Store,
                  (MODULE_TYPE(Concurrency, AtomicBool) *atomic,
                   bool value,
                   MODULE_ENUM(Concurrency, MemoryOrder) order)),
        PREDICATE(Exchange,
                  (MODULE_TYPE(Concurrency, AtomicBool) *atomic,
                   bool value,
                   MODULE_ENUM(Concurrency, MemoryOrder) order)),
        PREDICATE(CompareExchange,
                  (MODULE_TYPE(Concurrency, AtomicBool) *atomic,
                   bool *expected,
                   bool desired,
                   MODULE_ENUM(Concurrency, MemoryOrder) success,
                   MODULE_ENUM(Concurrency, MemoryOrder) failure))
    ),

    PACKAGE(AtomicFence,
        PROCEDURE(ThreadFence, (MODULE_ENUM(Concurrency, MemoryOrder) order)),
        PROCEDURE(SignalFence, (MODULE_ENUM(Concurrency, MemoryOrder) order))
    )
));

#if CONCURRENCY_HAS_ATOMIC_U64
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    PACKAGE(AtomicU64,
        FUNCTION(uint64_t, Load,
                 (const MODULE_TYPE(Concurrency, AtomicU64) *atomic,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        PROCEDURE(Store,
                  (MODULE_TYPE(Concurrency, AtomicU64) *atomic,
                   uint64_t value,
                   MODULE_ENUM(Concurrency, MemoryOrder) order)),
        FUNCTION(uint64_t, Exchange,
                 (MODULE_TYPE(Concurrency, AtomicU64) *atomic,
                  uint64_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        PREDICATE(CompareExchange,
                  (MODULE_TYPE(Concurrency, AtomicU64) *atomic,
                   uint64_t *expected,
                   uint64_t desired,
                   MODULE_ENUM(Concurrency, MemoryOrder) success,
                   MODULE_ENUM(Concurrency, MemoryOrder) failure)),
        FUNCTION(uint64_t, FetchAdd,
                 (MODULE_TYPE(Concurrency, AtomicU64) *atomic,
                  uint64_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        FUNCTION(uint64_t, FetchSub,
                 (MODULE_TYPE(Concurrency, AtomicU64) *atomic,
                  uint64_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        FUNCTION(uint64_t, FetchAnd,
                 (MODULE_TYPE(Concurrency, AtomicU64) *atomic,
                  uint64_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        FUNCTION(uint64_t, FetchOr,
                 (MODULE_TYPE(Concurrency, AtomicU64) *atomic,
                  uint64_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order)),
        FUNCTION(uint64_t, FetchXor,
                 (MODULE_TYPE(Concurrency, AtomicU64) *atomic,
                  uint64_t value,
                  MODULE_ENUM(Concurrency, MemoryOrder) order))
    )
));
#endif

#if COMPILER_GCC || COMPILER_CLANG
#include "Impl/Atomic.impl"
#elif COMPILER_MSVC
#include "Impl/MSVC.impl"
#endif

/* EOF */
