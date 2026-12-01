#pragma once

#include "../Condition/Status.h"
#include "../Module/Module.h"
#include "../Preprocessor/Compiling.inc"
#include "../Preprocessor/Operations.h"
#include "Alloc.h"
#include "Allocator.h"
#include "Impl/Common.inc"

/* ========================================================================== */
/* Declarative Module: Memory (Internal PoolNode Struct & TMemory_Pool Object)*/
/* ========================================================================== */

#if defined(MEMORY_DISABLE_FUNCTION_TABLE) &&                                  \
    !defined(COSMERON_DISABLE_FT_Memory)
#define COSMERON_DISABLE_FT_Memory 1
#endif
#if defined(MEMORY_POOL_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_Memory_Pool)
#define COSMERON_DISABLE_FT_Memory_Pool 1
#endif

#define MEMORY_POOL_CONFIG_COL_NAME(NAME, VALUE) NAME
#define MEMORY_POOL_CONFIG_COL_VALUE(NAME, VALUE) VALUE
#define MEMORY_POOL_CONFIG_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(MEMORY_POOL_CONFIG_COL_, FIELD) ROW

#define MEMORY_POOL_CONFIG_TABLE(X)                                            \
  X((POOL_POISON_BYTE, 0xDDU))                                                 \
  X((POOL_BITMAP_WORD_BITS, 64U))

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Memory,
    ENUM_EX(PoolConfig, MEMORY_POOL_CONFIG_TABLE, PLAIN),
    STRUCT(Pool_Config,
        FIELDS(
            MODULE_TYPE(Memory, Allocator) backingAllocator;
            bool enableDebugPoison;
        )
    ),
    ISTRUCT(PoolNode,
        FIELDS(
            struct MODULE_ITYPE(Memory, PoolNode) *next;
        )
    ),
    OBJECT(Pool,
        FIELDS(
            MODULE_TYPE(Memory, Allocator) backingAllocator;
            void *rawBuffer;
            size_t rawSize;
            void *buffer;
            size_t capacity;
            size_t elementSize;
            size_t elementCount;
            size_t initializedCount;
            size_t allocatedCount;
            uint64_t *allocBitmap;
            size_t bitmapWords;
            bool isOwned;
            bool enableDebugPoison;
            MODULE_ITYPE(Memory, PoolNode) *freeList;
        ),
        VARIANT(Create,
            OPERATION((size_t elementSize, size_t elementCount)),
            OPERATION(WithConfig, (size_t elementSize, size_t elementCount, const MODULE_TYPE(Memory, Pool_Config) *config)),
            OPERATION(Buffer, (void *buffer, size_t bufferSize, size_t elementSize))
        ),
        VARIANT(Alloc,
            OPERATION((void *outPointerObject)),
            OPERATION(Zero, (void *outPointerObject))
        ),
        VARIANT(Free,
            OPERATION((void *ptr)),
            OPERATION(Pointer, (void *inoutPointerObject))
        ),
        OPERATION(Reset, ()),
        OPERATION(Destroy, ()),
        CONST_FUNCTION_INLINE(size_t, Capacity, (), { return self ? self->elementCount : 0U; }),
        CONST_FUNCTION_INLINE(size_t, Available, (), { return self ? (self->elementCount - self->allocatedCount) : 0U; }),
        CONST_FUNCTION_INLINE(size_t, Allocated, (), { return self ? self->allocatedCount : 0U; }),
        CONST_FUNCTION_INLINE(size_t, ElementSize, (), { return self ? self->elementSize : 0U; }),
        CONST_PREDICATE(Contains, (const void *ptr)),
        FUNCTION(MODULE_TYPE(Memory, Allocator), AsAllocator, ())
    )
));

#include "Impl/Pool.impl"

/* EOF */
