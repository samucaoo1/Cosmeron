#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* X-Macro Tables (Row-Tuple Pattern)                                         */
/* ========================================================================== */

#define VFS_OPEN_MODE_COL_NAME(NAME, VALUE) NAME
#define VFS_OPEN_MODE_COL_VALUE(NAME, VALUE) VALUE
#define VFS_OPEN_MODE_GET(FIELD, ROW)                                          \
  PP_OP_CAT2(VFS_OPEN_MODE_COL_, FIELD) ROW

#define VFS_OPEN_MODE_TABLE(X)                                                 \
  X((READ, (1U << 0)))                                                         \
  X((WRITE, (1U << 1)))                                                        \
  X((CREATE, (1U << 2)))                                                       \
  X((TRUNCATE, (1U << 3)))                                                     \
  X((APPEND, (1U << 4)))

#define VFS_ENTRY_KIND_COL_NAME(NAME, VALUE) NAME
#define VFS_ENTRY_KIND_COL_VALUE(NAME, VALUE) VALUE
#define VFS_ENTRY_KIND_GET(FIELD, ROW)                                         \
  PP_OP_CAT2(VFS_ENTRY_KIND_COL_, FIELD) ROW

#define VFS_ENTRY_KIND_TABLE(X)                                                \
  X((FILE, 0))                                                                 \
  X((DIRECTORY, 1))

#define VFS_MOUNT_FLAG_COL_NAME(NAME, VALUE) NAME
#define VFS_MOUNT_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define VFS_MOUNT_FLAG_GET(FIELD, ROW)                                         \
  PP_OP_CAT2(VFS_MOUNT_FLAG_COL_, FIELD) ROW

#define VFS_MOUNT_FLAG_TABLE(X)                                                \
  X((NONE, 0U))                                                                \
  X((READ_ONLY, (1U << 0)))

/* ========================================================================== */
/* Types & Handle Delegates                                                   */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), VFS,
    ENUM_EX(OpenMode, VFS_OPEN_MODE_TABLE, QUALIFIED),
    ENUM_EX(EntryKind, VFS_ENTRY_KIND_TABLE, QUALIFIED),
    ENUM_EX(MountFlags, VFS_MOUNT_FLAG_TABLE, QUALIFIED),

    STRUCT(FileStat,
        FIELDS(
            MODULE_ENUM(VFS, EntryKind) kind;
            uint64_t size;
            bool exists;
        )
    ),

    STRUCT(DirEntry,
        FIELDS(
            char name[MODULE_CONST(VFS, Internal, MAX_NAME_BYTES)];
            MODULE_ENUM(VFS, EntryKind) kind;
            uint64_t size;
        )
    )
));

COSMERON_PROTECTED(DELEGATE_OPERATION(
    VfsReadFn, (void *buffer, size_t capacity, size_t *outRead)));
COSMERON_PROTECTED(DELEGATE_OPERATION(
    VfsWriteFn, (const void *data, size_t size, size_t *outWritten)));
COSMERON_PROTECTED(DELEGATE_OPERATION(
    VfsSeekFn, (int64_t offset, int origin, uint64_t *outPos)));
COSMERON_PROTECTED(DELEGATE_OPERATION(VfsTellFn, (uint64_t *outPos)));
COSMERON_PROTECTED(DELEGATE_PROCEDURE(VfsCloseFn, ()));

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), VFS,
    OBJECT(FileHandle,
        FIELDS(
            TDELEGATE(VfsReadFn) read;
            TDELEGATE(VfsWriteFn) write;
            TDELEGATE(VfsSeekFn) seek;
            TDELEGATE(VfsTellFn) tell;
            TDELEGATE(VfsCloseFn) close;
            uint64_t size;
            bool open;
        ),
        OPERATION(Read, (void *buffer, size_t capacity, size_t *outRead)),
        OPERATION(Write, (const void *data, size_t size, size_t *outWritten)),
        OPERATION(Seek, (int64_t offset, int origin, uint64_t *outPos)),
        OPERATION(Tell, (uint64_t *outPos)),
        CONST_FUNCTION_INLINE(uint64_t, Size, (), {
          return self != NULL ? self->size : 0ULL;
        }),
        PROCEDURE(Close, ())
    ),

    OBJECT(DirIterator,
        FIELDS(
            MODULE_TYPE(VFS, DirEntry) *entries;
            size_t count;
            size_t cursor;
            bool owned;
        ),
        OPERATION(Create,
                  (MODULE_TYPE(VFS, DirEntry) *entries, size_t count,
                   bool owned)),
        OPERATION(Next,
                  (MODULE_TYPE(VFS, DirEntry) *outEntry, bool *outHasMore)),
        CONST_FUNCTION_INLINE(size_t, Count, (), {
          return self != NULL ? self->count : 0U;
        }),
        PROCEDURE(Destroy, ())
    )
));

COSMERON_PROTECTED(DELEGATE_OPERATION(
    VfsMountOpenFn,
    (const char *relPath, uint32_t mode,
     MODULE_TYPE(VFS, FileHandle) *outHandle)));
COSMERON_PROTECTED(DELEGATE_OPERATION(
    VfsMountStatFn,
    (const char *relPath, MODULE_TYPE(VFS, FileStat) *outStat)));
COSMERON_PROTECTED(DELEGATE_OPERATION(
    VfsMountListFn,
    (const char *relPath, MODULE_TYPE(VFS, DirIterator) *outIter)));
COSMERON_PROTECTED(DELEGATE_OPERATION(
    VfsMountRemoveFn, (const char *relPath)));
COSMERON_PROTECTED(DELEGATE_OPERATION(VfsMountMkdirFn, (const char *relPath)));

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), VFS,
    STRUCT(MountBackend,
        FIELDS(
            TDELEGATE(VfsMountOpenFn) open;
            TDELEGATE(VfsMountStatFn) stat;
            TDELEGATE(VfsMountListFn) list;
            TDELEGATE(VfsMountRemoveFn) remove;
            TDELEGATE(VfsMountMkdirFn) mkdir;
        )
    )
));

#include "Impl/Mount.impl"

/* EOF */
