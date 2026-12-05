#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* OpenFlag & SeekOrigin X-Macro Tables                                       */
/* ========================================================================== */

#define FILE_OPEN_FLAG_COL_NAME(NAME, VALUE) NAME
#define FILE_OPEN_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define FILE_OPEN_FLAG_GET(FIELD, ROW)                                         \
  PP_OP_CAT2(FILE_OPEN_FLAG_COL_, FIELD) ROW

#define FILE_OPEN_FLAG_TABLE(X)                                                \
  X((READ, (1U << 0)))                                                         \
  X((WRITE, (1U << 1)))                                                        \
  X((CREATE, (1U << 2)))                                                       \
  X((TRUNCATE, (1U << 3)))                                                     \
  X((APPEND, (1U << 4)))                                                       \
  X((EXCLUSIVE, (1U << 5)))

#define FILE_SEEK_ORIGIN_COL_NAME(NAME, VALUE) NAME
#define FILE_SEEK_ORIGIN_COL_VALUE(NAME, VALUE) VALUE
#define FILE_SEEK_ORIGIN_GET(FIELD, ROW)                                       \
  PP_OP_CAT2(FILE_SEEK_ORIGIN_COL_, FIELD) ROW

#define FILE_SEEK_ORIGIN_TABLE(X)                                              \
  X((BEGIN, 0))                                                                \
  X((CURRENT, 1))                                                              \
  X((END, 2))

#define FILE_LOCK_MODE_COL_NAME(NAME, VALUE) NAME
#define FILE_LOCK_MODE_COL_VALUE(NAME, VALUE) VALUE
#define FILE_LOCK_MODE_GET(FIELD, ROW)                                         \
  PP_OP_CAT2(FILE_LOCK_MODE_COL_, FIELD) ROW

#define FILE_LOCK_MODE_TABLE(X)                                                \
  X((SHARED, (1U << 0)))                                                       \
  X((EXCLUSIVE, (1U << 1)))                                                    \
  X((NON_BLOCKING, (1U << 2)))

/* ========================================================================== */
/* Object Declaration: File_TStream                                           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    ENUM_EX(OpenFlag, FILE_OPEN_FLAG_TABLE, QUALIFIED),
    ENUM_EX(SeekOrigin, FILE_SEEK_ORIGIN_TABLE, QUALIFIED),
    ENUM_EX(LockMode, FILE_LOCK_MODE_TABLE, QUALIFIED),

    /* Zero initialization is the closed state. Native descriptor is stored + 1. */
    OBJECT(Stream,
        FIELDS(
            intptr_t native;
            uint32_t flags;
        ),
        OPERATION(Open, (const char *path, uint32_t flags)),
        OPERATION(Close, ()),
        OPERATION(Read, (void *buffer, size_t capacity, size_t *outRead)),
        OPERATION(ReadAll, (void *buffer, size_t size, size_t *outRead)),
        OPERATION(ReadAt,
                  (uint64_t offset, void *buffer, size_t capacity,
                   size_t *outRead)),
        OPERATION(Write, (const void *buffer, size_t size, size_t *outWritten)),
        OPERATION(WriteAll, (const void *buffer, size_t size)),
        OPERATION(WriteAt,
                  (uint64_t offset, const void *buffer, size_t size,
                   size_t *outWritten)),
        OPERATION(Seek, (int64_t offset, MODULE_ENUM(File, SeekOrigin) origin)),
        CONST_OPERATION(Tell, (uint64_t *outPosition)),
        CONST_OPERATION(Size, (uint64_t *outSize)),
        OPERATION(Truncate, (uint64_t size)),
        OPERATION(Flush, ()),
        OPERATION(Sync, ()),
        OPERATION(Lock, (uint32_t mode)),
        OPERATION(Unlock, ()),
        CONST_PREDICATE_INLINE(IsOpen, (), {
          return self != NULL && self->native != 0;
        }),
        CONST_FUNCTION_INLINE(uint32_t, Flags, (), {
          return (self != NULL && self->native != 0) ? self->flags : 0U;
        })
    )
));

#include "Impl/Stream.impl"

/* EOF */
