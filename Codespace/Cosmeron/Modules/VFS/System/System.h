#pragma once

#include "../Mount/Mount.h"

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), VFS,
    ISTRUCT(MountPoint,
        FIELDS(
            char prefix[MODULE_CONST(VFS, Internal, MAX_PATH_BYTES)];
            MODULE_TYPE(VFS, MountBackend) backend;
            int32_t priority;
            uint32_t flags;
            bool active;
        )
    ),

    OBJECT(FileSystem,
        FIELDS(
            MODULE_ITYPE(VFS, MountPoint)
                mounts[MODULE_CONST(VFS, Internal, MAX_MOUNTS)];
            size_t mountCount;
        ),
        OPERATION(Create, ()),
        PROCEDURE(Destroy, ()),
        OPERATION(Mount,
                  (const char *prefix,
                   MODULE_TYPE(VFS, MountBackend) backend, int32_t priority,
                   uint32_t flags)),
        OPERATION(Unmount, (const char *prefix)),
        OPERATION(Open,
                  (const char *path, uint32_t mode,
                   MODULE_TYPE(VFS, FileHandle) *outHandle)),
        OPERATION(ReadAll,
                  (const char *path, uint8_t **outData, size_t *outSize)),
        OPERATION(WriteAll,
                  (const char *path, const void *data, size_t size)),
        OPERATION(Stat,
                  (const char *path, MODULE_TYPE(VFS, FileStat) *outStat)),
        CONST_PREDICATE(Exists, (const char *path)),
        OPERATION(ListDir,
                  (const char *path, MODULE_TYPE(VFS, DirIterator) *outIter)),
        OPERATION(Remove, (const char *path)),
        OPERATION(Mkdir, (const char *path))
    )
));

#include "Impl/System.impl"

/* EOF */
