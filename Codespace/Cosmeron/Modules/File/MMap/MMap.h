#pragma once

#include "../Impl/Common.inc"
#include "../Stream/Stream.h"

#ifdef MMAP
#undef MMAP
#endif

/* ========================================================================== */
/* MMapProtection & MMapSync X-Macro Tables                                   */
/* ========================================================================== */

#define FILE_MMAP_PROTECTION_COL_NAME(NAME, VALUE) NAME
#define FILE_MMAP_PROTECTION_COL_VALUE(NAME, VALUE) VALUE
#define FILE_MMAP_PROTECTION_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(FILE_MMAP_PROTECTION_COL_, FIELD) ROW

#define FILE_MMAP_PROTECTION_TABLE(X)                                          \
  X((READ, (1U << 0)))                                                         \
  X((WRITE, (1U << 1)))                                                        \
  X((READ_WRITE, ((1U << 0) | (1U << 1))))

#define FILE_MMAP_SYNC_COL_NAME(NAME, VALUE) NAME
#define FILE_MMAP_SYNC_COL_VALUE(NAME, VALUE) VALUE
#define FILE_MMAP_SYNC_GET(FIELD, ROW)                                         \
  PP_OP_CAT2(FILE_MMAP_SYNC_COL_, FIELD) ROW

#define FILE_MMAP_SYNC_TABLE(X)                                                \
  X((ASYNC, (1U << 0)))                                                        \
  X((SYNC, (1U << 1)))

/* ========================================================================== */
/* Object Declaration: File_TMMap                                             */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    ENUM_EX(MMapProtection, FILE_MMAP_PROTECTION_TABLE, QUALIFIED),
    ENUM_EX(MMapSync, FILE_MMAP_SYNC_TABLE, QUALIFIED),

    OBJECT(MMap,
        FIELDS(
            void *data;
            void *mapBase;
            size_t size;
            size_t mappedLength;
            uint64_t offset;
            uint32_t flags;
            intptr_t fileDescriptor;
            intptr_t mapHandle;
            bool isMapped;
        ),
        OPERATION(Open,
                  (const char *path, uint32_t protection, uint64_t offset,
                   size_t length)),
        OPERATION(OpenStream,
                  (MODULE_TYPE(File, Stream) *stream, uint32_t protection,
                   uint64_t offset, size_t length)),
        OPERATION(Close, ()),
        OPERATION(Sync, (uint32_t syncMode)),
        OPERATION(SyncRange,
                  (size_t offset, size_t length, uint32_t syncMode)),
        OPERATION(Lock, ()),
        OPERATION(LockRange, (size_t offset, size_t length)),
        OPERATION(Unlock, ()),
        OPERATION(UnlockRange, (size_t offset, size_t length)),
        CONST_FUNCTION_INLINE(void *, Data, (), {
          return (self != NULL && self->isMapped) ? self->data : NULL;
        }),
        CONST_FUNCTION_INLINE(size_t, Size, (), {
          return (self != NULL && self->isMapped) ? self->size : 0U;
        }),
        CONST_FUNCTION_INLINE(uint64_t, Offset, (), {
          return (self != NULL && self->isMapped) ? self->offset : 0U;
        }),
        CONST_PREDICATE_INLINE(IsMapped, (), {
          return self != NULL && self->isMapped;
        }),
        CONST_PREDICATE_INLINE(IsWritable, (), {
          return (self != NULL && self->isMapped)
                     ? ((self->flags &
                         (uint32_t)MODULE_CONST(File, MMapProtection, WRITE)) !=
                        0U)
                     : false;
        })
    )
));

#include "Impl/MMap.impl"

/* EOF */
