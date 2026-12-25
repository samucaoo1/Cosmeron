#pragma once

#include "../Mount/Mount.h"

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), VFS,
    ISTRUCT(MemNode,
        FIELDS(
            char path[MODULE_CONST(VFS, Internal, MAX_PATH_BYTES)];
            uint8_t *data;
            size_t size;
            size_t capacity;
            MODULE_ENUM(VFS, EntryKind) kind;
            bool active;
        )
    ),

    OBJECT(MemoryMount,
        FIELDS(
            MODULE_ITYPE(VFS, MemNode) *nodes;
            size_t count;
            size_t capacity;
        ),
        OPERATION(Create, (size_t initialCapacity)),
        PROCEDURE(Destroy, ()),
        OPERATION(AddFile,
                  (const char *path, const void *data, size_t size)),
        OPERATION(AddDir, (const char *path)),
        FUNCTION(MODULE_TYPE(VFS, MountBackend), Backend, ())
    )
));

#include "Impl/Memory.impl"

/* EOF */
