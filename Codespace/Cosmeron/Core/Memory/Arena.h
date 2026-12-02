#pragma once

#include "../Condition/Status.h"
#include "../Module/Module.h"
#include "../Preprocessor/Compiling.inc"
#include "Alloc.h"
#include "Allocator.h"
#include "Impl/Common.inc"

/* ========================================================================== */
/* Object Declaration: Memory_Arena                                           */
/* ========================================================================== */

#if defined(MEMORY_DISABLE_FUNCTION_TABLE) &&                                  \
    !defined(COSMERON_DISABLE_FT_Memory)
#define COSMERON_DISABLE_FT_Memory 1
#endif
#if defined(MEMORY_ARENA_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Memory_Arena)
#define COSMERON_DISABLE_FT_Memory_Arena 1
#endif

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Memory,
    OBJECT(Arena,
        FIELDS(
            uint8_t *buffer;
            size_t capacity;
            size_t offset;
            bool isOwned;
        ),
        VARIANT(Create,
            OPERATION((size_t capacity)),
            OPERATION(Buffer, (void *buffer, size_t capacity))
        ),
        VARIANT(Alloc,
            OPERATION(Bytes, (void *outPointerObject, size_t size)),
            OPERATION(Aligned, (void *outPointerObject, size_t size, size_t alignment)),
            OPERATION(Array, (void *outPointerObject, size_t count, size_t elementSize)),
            OPERATION(ArrayAligned, (void *outPointerObject, size_t count, size_t elementSize, size_t alignment))
        ),
        CONST_OPERATION(Save, (size_t *outMark)),
        OPERATION(Restore, (size_t mark)),
        OPERATION(Reset, ()),
        OPERATION(Destroy, ()),
        CONST_FUNCTION_INLINE(size_t, Capacity, (), { return self ? self->capacity : 0U; }),
        CONST_FUNCTION_INLINE(size_t, Used, (), { return self ? self->offset : 0U; }),
        CONST_FUNCTION_INLINE(size_t, Remaining, (), {
          return (self && self->offset <= self->capacity) ? (self->capacity - self->offset) : 0U;
        }),
        CONST_PREDICATE(Contains, (const void *ptr)),
        FUNCTION(MODULE_TYPE(Memory, Allocator), AsAllocator, ())
    )
));

#include "Impl/Arena.impl"

/* EOF */
