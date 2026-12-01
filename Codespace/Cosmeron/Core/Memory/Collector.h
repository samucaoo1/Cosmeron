#pragma once

#include "../Bit/Impl/Common.inc"
#include "../Condition/Status.h"
#include "../Module/Delegate/Delegate.h"
#include "../Module/Module.h"
#include "../Preprocessor/Compiling.inc"
#include "../Preprocessor/Operations.h"
#include "Alloc.h"
#include "Allocator.h"
#include "Impl/Common.inc"

#include <setjmp.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* 1. Constants, Configuration Tables & Delegates                             */
/* ========================================================================== */

#if defined(MEMORY_DISABLE_FUNCTION_TABLE) &&                                  \
    !defined(COSMERON_DISABLE_FT_Memory)
#define COSMERON_DISABLE_FT_Memory 1
#endif
#if defined(MEMORY_COLLECTOR_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Memory_Collector)
#define COSMERON_DISABLE_FT_Memory_Collector 1
#endif

#define MEMORY_COLLECTOR_CONFIG_COL_NAME(NAME, VALUE) NAME
#define MEMORY_COLLECTOR_CONFIG_COL_VALUE(NAME, VALUE) VALUE
#define MEMORY_COLLECTOR_CONFIG_GET(FIELD, ROW)                                \
  PP_OP_CAT2(MEMORY_COLLECTOR_CONFIG_COL_, FIELD) ROW

#define MEMORY_COLLECTOR_CONFIG_TABLE(X)                                       \
  X((PAGE_SIZE, 4096U))                                                        \
  X((PAGE_SHIFT, 12U))                                                         \
  X((MAX_SMALL_SIZE, 2048U))                                                   \
  X((SIZE_CLASS_COUNT, 24U))                                                   \
  X((BITMAP_WORDS, 4U))                                                        \
  X((BITMAP_WORD_BITS, 64U))                                                   \
  X((MAX_CELLS_PER_PAGE, 256U))                                                \
  X((RADIX_LEVEL2_BITS, 12U))                                                  \
  X((RADIX_BUCKETS_COUNT, 256U))                                               \
  X((RADIX_HASH_SHIFT, 16U))                                                   \
  X((RADIX_HASH_MULT, 0x45d9f3bU))                                             \
  X((DEFAULT_INITIAL_THRESHOLD, 65536U))                                       \
  X((DEFAULT_GROWTH_PERCENT, 200U))                                            \
  X((DEFAULT_MAX_CACHED_FREE_PAGES, 16U))                                      \
  X((PAGES_PER_CHUNK, 16U))                                                    \
  X((MIN_PACING_PERCENT, 25U))                                                 \
  X((MAX_PACING_PERCENT, 400U))                                                \
  X((MIN_SURVIVAL_PERCENT, 10U))                                               \
  X((PERCENT_BASE, 100U))                                                      \
  X((WORKLIST_CHUNK_CAPACITY, 512U))                                           \
  X((INITIAL_TYPE_CAPACITY, 32U))                                              \
  X((INITIAL_ROOT_CAPACITY, 64U))                                              \
  X((INITIAL_WEAK_CAPACITY, 64U))                                              \
  X((INITIAL_FINALIZER_CAPACITY, 32U))                                         \
  X((PINNED_ROOT_HASH_THRESHOLD, 64U))                                         \
  X((PINNED_ROOT_HASH_DOWNGRADE_THRESHOLD, 54U))                               \
  X((PINNED_ROOT_INITIAL_HASH_CAPACITY, 128U))                                 \
  X((ROOT_SCOPE_INLINE_CAPACITY, 16U))                                         \
  X((POISON_BYTE, 0xDDU))

#define MEMORY_COLLECTOR_TYPE_ID_COL_NAME(NAME, VALUE) NAME
#define MEMORY_COLLECTOR_TYPE_ID_COL_VALUE(NAME, VALUE) VALUE
#define MEMORY_COLLECTOR_TYPE_ID_GET(FIELD, ROW)                               \
  PP_OP_CAT2(MEMORY_COLLECTOR_TYPE_ID_COL_, FIELD) ROW

#define MEMORY_COLLECTOR_TYPE_ID_TABLE(X)                                      \
  X((COLLECTOR_TYPE_ATOMIC, 0U))                                               \
  X((COLLECTOR_TYPE_CONSERVATIVE, 1U))                                         \
  X((COLLECTOR_TYPE_FIRST_USER, 2U))

#define MEMORY_COLLECTOR_PAGE_STATE_COL_NAME(NAME, VALUE) NAME
#define MEMORY_COLLECTOR_PAGE_STATE_COL_VALUE(NAME, VALUE) VALUE
#define MEMORY_COLLECTOR_PAGE_STATE_GET(FIELD, ROW)                            \
  PP_OP_CAT2(MEMORY_COLLECTOR_PAGE_STATE_COL_, FIELD) ROW

#define MEMORY_COLLECTOR_PAGE_STATE_TABLE(X)                                   \
  X((COLLECTOR_PAGE_ACTIVE, 0U))                                               \
  X((COLLECTOR_PAGE_FULL, 1U))                                                 \
  X((COLLECTOR_PAGE_FREE, 2U))                                                 \
  X((COLLECTOR_PAGE_NEEDS_SWEEP, 3U))

COSMERON_PROTECTED(DELEGATE_PROCEDURE(
    MODULE_INS(Memory, CollectorFinalizer),
    (void *object)
));

COSMERON_PROTECTED(DELEGATE_PROCEDURE(
    MODULE_INS(Memory, CollectorTrace),
    (void *visitor, void *object)
));

struct MODULE_TYPE(Memory, Collector_Stats);

COSMERON_PROTECTED(DELEGATE_PROCEDURE(
    MODULE_INS(Memory, CollectorTelemetry),
    (const struct MODULE_TYPE(Memory, Collector_Stats) *stats)
));

#define MEMORY_COLLECTOR_FINALIZER_DELEGATE                                    \
  TDELEGATE(MODULE_INS(Memory, CollectorFinalizer))

#define MEMORY_COLLECTOR_FINALIZER_BIND(FN, CTX)                               \
  NS(DELEGATE_FUNC(MODULE_INS(Memory, CollectorFinalizer)), Bind)((FN), (CTX))

#define MEMORY_COLLECTOR_TRACE_DELEGATE                                        \
  TDELEGATE(MODULE_INS(Memory, CollectorTrace))

#define MEMORY_COLLECTOR_TRACE_BIND(FN, CTX)                                   \
  NS(DELEGATE_FUNC(MODULE_INS(Memory, CollectorTrace)), Bind)((FN), (CTX))

#define MEMORY_COLLECTOR_TELEMETRY_DELEGATE                                    \
  TDELEGATE(MODULE_INS(Memory, CollectorTelemetry))

#define MEMORY_COLLECTOR_TELEMETRY_BIND(FN, CTX)                               \
  NS(DELEGATE_FUNC(MODULE_INS(Memory, CollectorTelemetry)), Bind)((FN), (CTX))

#define MEMORY_COLLECTOR_FIELD_BIT(TYPE, FIELD)                                \
  (1ULL << (offsetof(TYPE, FIELD) / sizeof(void *)))

/* ========================================================================== */
/* 2. Declarative Module: Memory (Collector Structs, Internals & Object)      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Memory,
    ENUM_EX(CollectorConfig, MEMORY_COLLECTOR_CONFIG_TABLE, PLAIN),
    ENUM_EX(CollectorTypeId, MEMORY_COLLECTOR_TYPE_ID_TABLE, PLAIN),
    ENUM_EX(CollectorPageState, MEMORY_COLLECTOR_PAGE_STATE_TABLE, PLAIN),
    STRUCT(Collector_Descriptor,
        FIELDS(
            size_t size;
            uint64_t pointerBitmap;
            MEMORY_COLLECTOR_TRACE_DELEGATE trace;
            MEMORY_COLLECTOR_FINALIZER_DELEGATE finalizer;
        )
    ),
    STRUCT(Collector_Config,
        FIELDS(
            MODULE_TYPE(Memory, Allocator) backingAllocator;
            const void *stackBottom;
            size_t initialThreshold;
            uint32_t growthPercent;
            size_t maxCachedFreePages;
            bool enableLazySweep;
            bool enableDebugPoison;
            MEMORY_COLLECTOR_TELEMETRY_DELEGATE onCollect;
        )
    ),
    STRUCT(Collector_Stats,
        FIELDS(
            size_t liveBytes;
            size_t totalAllocatedBytes;
            size_t pageCount;
            size_t freePageCount;
            size_t pendingSweepPages;
            size_t largeObjectCount;
            size_t collectionsCount;
            size_t lastReclaimedBytes;
            size_t nextThreshold;
            size_t registeredTypesCount;
            size_t activeWeakRefsCount;
            uint32_t pauseDepth;
        )
    ),
    STRUCT(Collector_WeakRef,
        FIELDS(
            uint32_t slotIndex;
            uint32_t generation;
        )
    ),
    STRUCT(Collector_RootScope,
        FIELDS(
            const void *slots[MODULE_CONST(Memory, ROOT_SCOPE_INLINE_CAPACITY)];
            const void **overflowSlots;
            size_t count;
            size_t overflowCapacity;
            struct MODULE_TYPE(Memory, Collector_RootScope) *previous;
        )
    ),
    ISTRUCT(CollectorChunk,
        FIELDS(
            void *rawBlock;
            size_t rawSize;
            size_t totalPages;
            size_t activePages;
            struct MODULE_ITYPE(Memory, CollectorChunk) *next;
            struct MODULE_ITYPE(Memory, CollectorChunk) *prev;
        )
    ),
    ISTRUCT(CollectorPageHeader,
        FIELDS(
            uint8_t isLargeSpan;
            uint8_t state;
            uint16_t sizeClassIndex;
            uint16_t elementSize;
            uint16_t cellCount;
            uint16_t freeCellCount;
            uint16_t payloadOffset;
            struct MODULE_ITYPE(Memory, CollectorPageHeader) *next;
            struct MODULE_ITYPE(Memory, CollectorPageHeader) *prev;
            MODULE_ITYPE(Memory, CollectorChunk) *ownerChunk;
            uint64_t allocBitmap[MODULE_CONST(Memory, BITMAP_WORDS)];
            uint64_t markBitmap[MODULE_CONST(Memory, BITMAP_WORDS)];
            uint16_t typeIds[MODULE_CONST(Memory, MAX_CELLS_PER_PAGE)];
        )
    ),
    ISTRUCT(CollectorSpan,
        FIELDS(
            uint8_t isLargeSpan;
            uint8_t isMarked;
            uint16_t typeId;
            struct MODULE_ITYPE(Memory, CollectorSpan) *next;
            struct MODULE_ITYPE(Memory, CollectorSpan) *prev;
            size_t pageCount;
            size_t size;
            void *rawBlock;
            size_t rawSize;
            size_t dataOffset;
        )
    ),
    ISTRUCT(CollectorRadixLevel2,
        FIELDS(
            uintptr_t l1Key;
            void *pages[1U << MODULE_CONST(Memory, RADIX_LEVEL2_BITS)];
            struct MODULE_ITYPE(Memory, CollectorRadixLevel2) *next;
        )
    ),
    ISTRUCT(CollectorSizeClass,
        FIELDS(
            MODULE_ITYPE(Memory, CollectorPageHeader) *activePages;
            MODULE_ITYPE(Memory, CollectorPageHeader) *fullPages;
            MODULE_ITYPE(Memory, CollectorPageHeader) *sweepPages;
            size_t elementSize;
        )
    ),
    ISTRUCT(CollectorWorklistChunk,
        FIELDS(
            void *items[MODULE_CONST(Memory, WORKLIST_CHUNK_CAPACITY)];
            size_t count;
            struct MODULE_ITYPE(Memory, CollectorWorklistChunk) *next;
        )
    ),
    ISTRUCT(CollectorWorklist,
        FIELDS(
            MODULE_ITYPE(Memory, CollectorWorklistChunk) *head;
            MODULE_ITYPE(Memory, CollectorWorklistChunk) *freeChunks;
            size_t totalPushed;
            bool overflow;
        )
    ),
    ISTRUCT(CollectorFinalizerEntry,
        FIELDS(
            void *object;
            MEMORY_COLLECTOR_FINALIZER_DELEGATE finalizer;
        )
    ),
    ISTRUCT(CollectorWeakSlot,
        FIELDS(
            void *target;
            uint32_t generation;
            uint32_t nextFree;
            bool active;
        )
    ),
    OBJECT(Collector,
        FIELDS(
            MODULE_TYPE(Memory, Allocator) backingAllocator;
            MODULE_ITYPE(Memory, CollectorRadixLevel2) *radixBuckets[MODULE_CONST(Memory, RADIX_BUCKETS_COUNT)];
            MODULE_ITYPE(Memory, CollectorSizeClass) classes[MODULE_CONST(Memory, SIZE_CLASS_COUNT)];
            MODULE_ITYPE(Memory, CollectorSpan) *largeObjects;
            MODULE_ITYPE(Memory, CollectorPageHeader) *freePages;
            MODULE_ITYPE(Memory, CollectorChunk) *chunks;
            uintptr_t minAddress;
            uintptr_t maxAddress;
            size_t totalAllocatedBytes;
            size_t liveBytes;
            size_t pageCount;
            size_t freePageCount;
            size_t pendingSweepPages;
            size_t maxCachedFreePages;
            size_t largeObjectCount;
            size_t collectionsCount;
            size_t lastReclaimedBytes;
            MODULE_ITYPE(Memory, CollectorWorklist) worklist;
            MODULE_TYPE(Memory, Collector_Descriptor) *types;
            size_t typeCount;
            size_t typeCapacity;
            const void **pinnedRoots;
            size_t pinnedRootCount;
            size_t pinnedRootCapacity;
            uint32_t *pinnedRootIndex;
            size_t pinnedRootIndexCapacity;
            size_t pinnedRootIndexUsed;
            MODULE_TYPE(Memory, Collector_RootScope) *topScope;
            MODULE_ITYPE(Memory, CollectorWeakSlot) *weakSlots;
            size_t weakSlotCount;
            size_t weakSlotCapacity;
            uint32_t weakFreeHead;
            size_t activeWeakRefsCount;
            MODULE_ITYPE(Memory, CollectorFinalizerEntry) *finalizers;
            size_t finalizerCount;
            size_t finalizerCapacity;
            MODULE_ITYPE(Memory, CollectorFinalizerEntry) *pendingFinalizers;
            size_t pendingFinalizerCount;
            size_t pendingFinalizerCapacity;
            const void *stackBottom;
            size_t nextThreshold;
            size_t liveBytesAfterCollect;
            size_t totalAllocatedSinceCollect;
            uint32_t growthPercent;
            uint32_t pauseDepth;
            bool enableLazySweep;
            bool enableDebugPoison;
            bool isInitialized;
            MEMORY_COLLECTOR_TELEMETRY_DELEGATE onCollect;
        ),
        VARIANT(Create,
            OPERATION(()),
            OPERATION(WithConfig, (const MODULE_TYPE(Memory, Collector_Config) *config))
        ),
        OPERATION(Destroy, ()),
        OPERATION(RegisterType, (const MODULE_TYPE(Memory, Collector_Descriptor) *descriptor, uint16_t *outTypeId)),
        VARIANT(Alloc,
            OPERATION((void *outPointerObject, size_t size)),
            OPERATION(Atomic, (void *outPointerObject, size_t size)),
            OPERATION(Typed, (void *outPointerObject, uint16_t typeId))
        ),
        OPERATION(EnterScope, (MODULE_TYPE(Memory, Collector_RootScope) *scope)),
        OPERATION(LeaveScope, (MODULE_TYPE(Memory, Collector_RootScope) *scope)),
        OPERATION(ScopePush, (MODULE_TYPE(Memory, Collector_RootScope) *scope, const void *rootPointerAddress)),
        OPERATION(PinRoot, (const void *rootPointerAddress)),
        OPERATION(UnpinRoot, (const void *rootPointerAddress)),
        PROCEDURE(SetStackBottom, (const void *stackBottom)),
        PROCEDURE(Mark, (void *ptr)),
        OPERATION(CreateWeakRef, (const void *ptr, MODULE_TYPE(Memory, Collector_WeakRef) *outWeak)),
        CONST_FUNCTION(void *, LockWeakRef, (const MODULE_TYPE(Memory, Collector_WeakRef) *weak)),
        OPERATION(ReleaseWeakRef, (MODULE_TYPE(Memory, Collector_WeakRef) *weak)),
        OPERATION(SetFinalizer, (const void *ptr, MEMORY_COLLECTOR_FINALIZER_DELEGATE finalizer)),
        OPERATION(UnsetFinalizer, (const void *ptr)),
        VARIANT(Collect,
            OPERATION(()),
            OPERATION(Lazy, ())
        ),
        OPERATION(SweepStep, (size_t maxPages, size_t *outSweptPages)),
        OPERATION(FinishSweep, ()),
        PROCEDURE(SetTelemetryCallback, (MEMORY_COLLECTOR_TELEMETRY_DELEGATE onCollect)),
        PROCEDURE(Pause, ()),
        PROCEDURE(Resume, ()),
        CONST_PREDICATE_INLINE(IsPaused, (), { return self && self->pauseDepth > 0U; }),
        CONST_PREDICATE(Contains, (const void *ptr)),
        CONST_FUNCTION(MODULE_TYPE(Memory, Collector_Stats), Stats, ()),
        CONST_FUNCTION_INLINE(size_t, LiveBytes, (), { return self ? self->liveBytes : 0U; }),
        CONST_FUNCTION_INLINE(size_t, Threshold, (), { return self ? self->nextThreshold : 0U; }),
        FUNCTION(MODULE_TYPE(Memory, Allocator), AsAllocator, ())
    )
));

#include "Impl/Collector.impl"

/* EOF */
