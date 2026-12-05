#pragma once

#include "../Impl/Common.inc"
#include "../Stream/Stream.h"
#include "../Entry/Entry.h"

/* ========================================================================== */
/* Package Declaration: File_Content                                          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    PACKAGE(Content,
        VARIANT(Load,
            OPERATION((const char *path, void **outData, size_t *outSize)),
            OPERATION(WithAllocator,
                      (const char *path,
                       const MODULE_TYPE(Memory, Allocator) *allocator,
                       void **outData, size_t *outSize)),
            OPERATION(Text,
                      (const char *path, char **outText, size_t *outSize)),
            OPERATION(TextWithAllocator,
                      (const char *path,
                       const MODULE_TYPE(Memory, Allocator) *allocator,
                       char **outText, size_t *outSize))
        ),
        OPERATION(Save, (const char *path, const void *data, size_t size)),
        OPERATION(Append, (const char *path, const void *data, size_t size)),
        OPERATION(SaveAtomic,
                  (const char *path, const void *data, size_t size))
    )
));

#include "Impl/Content.impl"

/* EOF */
