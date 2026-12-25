#pragma once

#include "../Mount/Mount.h"
#include "../../Compression/Zip/Zip.h"

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), VFS,
    OBJECT(ZipMount,
        FIELDS(
            MODULE_TYPE(Compression, ZipReader) reader;
            bool opened;
        ),
        OPERATION(Open, (const void *data, size_t size)),
        PROCEDURE(Close, ()),
        FUNCTION(MODULE_TYPE(VFS, MountBackend), Backend, ())
    ),

    ISTRUCT(TarEntry,
        FIELDS(
            char path[MODULE_CONST(VFS, Internal, MAX_PATH_BYTES)];
            const uint8_t *data;
            size_t size;
            MODULE_ENUM(VFS, EntryKind) kind;
        )
    ),

    OBJECT(TarMount,
        FIELDS(
            MODULE_ITYPE(VFS, TarEntry) *entries;
            size_t count;
            size_t capacity;
            bool opened;
        ),
        OPERATION(Open, (const void *data, size_t size)),
        PROCEDURE(Close, ()),
        FUNCTION(MODULE_TYPE(VFS, MountBackend), Backend, ())
    ),

    ISTRUCT(PakEntry,
        FIELDS(
            char path[MODULE_CONST(VFS, Internal, MAX_PATH_BYTES)];
            uint64_t offset;
            uint64_t size;
        )
    ),

    OBJECT(PakMount,
        FIELDS(
            const uint8_t *blob;
            size_t blobSize;
            MODULE_ITYPE(VFS, PakEntry) *entries;
            size_t count;
            bool opened;
        ),
        OPERATION(Open, (const void *data, size_t size)),
        PROCEDURE(Close, ()),
        FUNCTION(MODULE_TYPE(VFS, MountBackend), Backend, ())
    ),

    PACKAGE(PakBuilder,
        OPERATION(Build,
                  (const char *const *paths, const void *const *datas,
                   const size_t *sizes, size_t count, uint8_t *dst,
                   size_t capacity, size_t *outWritten))
    )
));

#include "Impl/Archive.impl"

/* EOF */
