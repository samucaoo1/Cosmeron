#pragma once

#include "../Condition/Status.h"
#include "../Module/Module.h"
#include "../Preprocessor/Compiling.inc"
#include "Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Memory_Alloc                                          */
/* ========================================================================== */

#if defined(MEMORY_ALLOC_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Memory_Alloc)
#define COSMERON_DISABLE_FT_Memory_Alloc 1
#endif

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Memory,
    PACKAGE(Alloc,
        OPERATION(Bytes, (void *outPointerObject, size_t size)),
        OPERATION(Array, (void *outPointerObject, size_t count, size_t elementSize)),
        VARIANT(Zero,
            OPERATION(Bytes, (void *outPointerObject, size_t size)),
            OPERATION(Array, (void *outPointerObject, size_t count, size_t elementSize))
        ),
        VARIANT(Realloc,
            OPERATION(Bytes, (void *inoutPointerObject, size_t newSize)),
            OPERATION(Array, (void *inoutPointerObject, size_t count, size_t elementSize))
        ),
        OPERATION(Free, (void *inoutPointerObject))
    )
));

#include "Impl/Alloc.impl"

/* EOF */
