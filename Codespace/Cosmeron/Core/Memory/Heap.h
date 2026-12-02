#pragma once

#include "../Bit/Impl/Common.inc"
#include "../Condition/Status.h"
#include "../Module/Module.h"
#include "../Preprocessor/Compiling.inc"
#include "../Preprocessor/Operations.h"
#include "Alloc.h"
#include "Allocator.h"
#include "Impl/Common.inc"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ========================================================================== */
/* 1. X-Macro Configuration Tables and Enums                                  */
/* ========================================================================== */

#define HEAP_PAGE_STATE_COL_NAME(NAME, VALUE, DESC) NAME
#define HEAP_PAGE_STATE_COL_VALUE(NAME, VALUE, DESC) VALUE
#define HEAP_PAGE_STATE_COL_DESC(NAME, VALUE, DESC) DESC
#define HEAP_PAGE_STATE_GET(FIELD, ROW) PP_OP_CAT2(HEAP_PAGE_STATE_COL_, FIELD) ROW

#define HEAP_PAGE_STATE_TABLE(X)                                               \
  X((ACTIVE, 0U, "Page has free cells available"))                             \
  X((FULL, 1U, "All cells currently allocated"))                               \
  X((FREE, 2U, "Page completely reclaimed and cached"))

#define COSMERON_MACRO_INTERNAL_HEAP_PAGE_STATE_DISP(TARGET, ENUM_NAME, ROW)   \
  MODULE_CONST(MEMORY, HEAP, PAGE_STATE, HEAP_PAGE_STATE_GET(NAME, ROW)) =     \
      HEAP_PAGE_STATE_GET(VALUE, ROW),

COSMERON_PROTECTED(ENUM_DEF_EX(MODULE_NS(Memory, Heap), PageState,
                               HEAP_PAGE_STATE_TABLE,
                               COSMERON_MACRO_INTERNAL_HEAP_PAGE_STATE_DISP))
#undef COSMERON_MACRO_INTERNAL_HEAP_PAGE_STATE_DISP

#define HEAP_CONFIG_COL_NAME(NAME, VALUE) NAME
#define HEAP_CONFIG_COL_VALUE(NAME, VALUE) VALUE
#define HEAP_CONFIG_GET(FIELD, ROW) PP_OP_CAT2(HEAP_CONFIG_COL_, FIELD) ROW

#define HEAP_CONFIG_TABLE(X)                                                   \
  X((PAGE_SIZE, 4096U))                                                        \
  X((PAGE_MASK, 4095U))                                                        \
  X((PAGE_SHIFT, 12U))                                                         \
  X((MAX_SMALL_SIZE, 2048U))                                                   \
  X((SIZE_CLASS_COUNT, 24U))                                                   \
  X((BITMAP_WORDS, 4U))                                                        \
  X((RADIX_LEVEL2_BITS, 12U))                                                  \
  X((RADIX_BUCKETS_COUNT, 256U))                                               \
  X((PAGES_PER_CHUNK, 16U))                                                    \
  X((DEFAULT_MAX_CACHED_FREE_PAGES, 16U))                                      \
  X((POISON_BYTE, 0xDDU))

#define COSMERON_MACRO_INTERNAL_HEAP_CONFIG_DISP(TARGET, ENUM_NAME, ROW)       \
  MODULE_CONST(MEMORY, HEAP, HEAP_CONFIG_GET(NAME, ROW)) =                     \
      HEAP_CONFIG_GET(VALUE, ROW),

COSMERON_PROTECTED(ENUM_DEF_EX(MODULE_NS(Memory, Heap), Config,
                               HEAP_CONFIG_TABLE,
                               COSMERON_MACRO_INTERNAL_HEAP_CONFIG_DISP))
#undef COSMERON_MACRO_INTERNAL_HEAP_CONFIG_DISP

/* ========================================================================== */
/* 2. Declarative Module, Internal BiBOP Structures and TMemory_Heap Object   */
/* ========================================================================== */

#if defined(MEMORY_DISABLE_FUNCTION_TABLE) &&                                  \
    !defined(COSMERON_DISABLE_FT_Memory)
#define COSMERON_DISABLE_FT_Memory 1
#endif
#if defined(MEMORY_HEAP_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_Memory_Heap)
#define COSMERON_DISABLE_FT_Memory_Heap 1
#endif

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Memory,
    STRUCT(Heap_Config,
        FIELDS(
            MODULE_TYPE(Memory, Allocator) backingAllocator;
            size_t maxCachedFreePages;
            bool enableDebugPoison;
        )
    ),
    STRUCT(Heap_Stats,
        FIELDS(
            size_t liveBytes;
            size_t totalAllocatedBytes;
            size_t pageCount;
            size_t freePageCount;
            size_t largeObjectCount;
        )
    ),
    ISTRUCT(HeapChunk,
        FIELDS(
            void *rawBlock;
            size_t rawSize;
            size_t totalPages;
            size_t activePages;
            struct MODULE_ITYPE(Memory, HeapChunk) *next;
            struct MODULE_ITYPE(Memory, HeapChunk) *prev;
        )
    ),
    ISTRUCT(HeapPageHeader,
        FIELDS(
            uint8_t isLargeSpan;
            uint8_t state;
            uint16_t sizeClassIndex;
            uint16_t elementSize;
            uint16_t cellCount;
            uint16_t freeCellCount;
            uint16_t payloadOffset;
            MODULE_ITYPE(Memory, HeapPageHeader) *next;
            MODULE_ITYPE(Memory, HeapPageHeader) *prev;
            MODULE_ITYPE(Memory, HeapChunk) *ownerChunk;
            uint64_t allocBitmap[MODULE_CONST(MEMORY, HEAP, BITMAP_WORDS)];
        )
    ),
    ISTRUCT(HeapSpan,
        FIELDS(
            uint8_t isLargeSpan;
            MODULE_ITYPE(Memory, HeapSpan) *next;
            MODULE_ITYPE(Memory, HeapSpan) *prev;
            size_t pageCount;
            size_t size;
            void *rawBlock;
            size_t rawSize;
            size_t dataOffset;
        )
    ),
    ISTRUCT(HeapRadixLevel2,
        FIELDS(
            uintptr_t l1Key;
            void *pages[1U << MODULE_CONST(MEMORY, HEAP, RADIX_LEVEL2_BITS)];
            MODULE_ITYPE(Memory, HeapRadixLevel2) *next;
        )
    ),
    ISTRUCT(HeapSizeClass,
        FIELDS(
            MODULE_ITYPE(Memory, HeapPageHeader) *activePages;
            MODULE_ITYPE(Memory, HeapPageHeader) *fullPages;
            size_t elementSize;
        )
    ),
    OBJECT(Heap,
        FIELDS(
            MODULE_TYPE(Memory, Allocator) backingAllocator;
            MODULE_ITYPE(Memory, HeapRadixLevel2) *radixBuckets[MODULE_CONST(MEMORY, HEAP, RADIX_BUCKETS_COUNT)];
            MODULE_ITYPE(Memory, HeapSizeClass) classes[MODULE_CONST(MEMORY, HEAP, SIZE_CLASS_COUNT)];
            MODULE_ITYPE(Memory, HeapSpan) *largeObjects;
            MODULE_ITYPE(Memory, HeapPageHeader) *freePages;
            MODULE_ITYPE(Memory, HeapChunk) *chunks;
            uintptr_t minAddress;
            uintptr_t maxAddress;
            size_t totalAllocatedBytes;
            size_t liveBytes;
            size_t pageCount;
            size_t freePageCount;
            size_t largeObjectCount;
            size_t maxCachedFreePages;
            bool enableDebugPoison;
            bool isInitialized;
        ),
        VARIANT(Create,
            OPERATION(()),
            OPERATION(WithConfig, (const MODULE_TYPE(Memory, Heap_Config) *config))
        ),
        OPERATION(Destroy, ()),
        OPERATION(Reset, ()),
        OPERATION(Trim, ()),
        VARIANT(Alloc,
            OPERATION((void *outPointerObject, size_t size)),
            OPERATION(Small, (void *outPointerObject, size_t sizeClassIndex)),
            OPERATION(Large, (void *outPointerObject, size_t size)),
            OPERATION(Array, (void *outPointerObject, size_t count, size_t elementSize))
        ),
        OPERATION(Realloc, (void *inoutPointerObject, size_t newSize)),
        VARIANT(Free,
            OPERATION((void *ptr)),
            OPERATION(Pointer, (void *inoutPointerObject))
        ),
        CONST_FUNCTION(void *, LookupEntry, (const void *ptr)),
        CONST_PREDICATE(ResolvePointer, (const void *interiorPtr, void **outBasePtr, size_t *outSize)),
        CONST_FUNCTION(MODULE_TYPE(Memory, Heap_Stats), Stats, ()),
        CONST_FUNCTION_INLINE(size_t, TotalAllocated, (), { return self ? self->totalAllocatedBytes : 0U; }),
        CONST_FUNCTION_INLINE(size_t, LiveBytes, (), { return self ? self->liveBytes : 0U; }),
        CONST_FUNCTION_INLINE(size_t, PageCount, (), { return self ? self->pageCount : 0U; }),
        CONST_FUNCTION_INLINE(size_t, FreePageCount, (), { return self ? self->freePageCount : 0U; }),
        CONST_PREDICATE(Contains, (const void *ptr)),
        FUNCTION(MODULE_TYPE(Memory, Allocator), AsAllocator, ())
    )
));

#include "Impl/Heap.impl"

/* EOF */
