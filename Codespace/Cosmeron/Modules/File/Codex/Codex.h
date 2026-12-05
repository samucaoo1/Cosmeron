#pragma once

#include "../Impl/Common.inc"
#include "../Stream/Stream.h"

/* ========================================================================== */
/* BufferMode X-Macro Table                                                   */
/* ========================================================================== */

#define FILE_BUFFER_MODE_COL_NAME(NAME, VALUE) NAME
#define FILE_BUFFER_MODE_COL_VALUE(NAME, VALUE) VALUE
#define FILE_BUFFER_MODE_GET(FIELD, ROW)                                       \
  PP_OP_CAT2(FILE_BUFFER_MODE_COL_, FIELD) ROW

#define FILE_BUFFER_MODE_TABLE(X)                                              \
  X((FULL, 0))                                                                 \
  X((LINE, 1))                                                                 \
  X((NONE, 2))

/* ========================================================================== */
/* Object Declaration: File_TCodex                                            */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    ENUM_EX(BufferMode, FILE_BUFFER_MODE_TABLE, QUALIFIED),

    OBJECT(Codex,
        FIELDS(
            MODULE_TYPE(File, Stream) ownedStream;
            MODULE_TYPE(File, Stream) *stream;
            uint8_t *buffer;
            size_t capacity;
            size_t pos;
            size_t len;
            MODULE_ENUM(File, BufferMode) bufferMode;
            uint8_t direction;
            bool ownsStream;
            bool ownsBuffer;
            bool eof;
        ),
        VARIANT(Open,
            OPERATION((const char *path, uint32_t flags)),
            OPERATION(WithBuffer,
                      (const char *path, uint32_t flags, void *buffer,
                       size_t capacity))
        ),
        VARIANT(Attach,
            OPERATION((MODULE_TYPE(File, Stream) *stream)),
            OPERATION(WithBuffer,
                      (MODULE_TYPE(File, Stream) *stream, void *buffer,
                       size_t capacity))
        ),
        OPERATION(Close, ()),
        OPERATION(SetBufferMode, (MODULE_ENUM(File, BufferMode) mode)),
        OPERATION(Read, (void *buffer, size_t capacity, size_t *outRead)),
        OPERATION(ReadAll, (void *buffer, size_t size, size_t *outRead)),
        OPERATION(ReadByte, (uint8_t *outByte, bool *outFound)),
        OPERATION(PeekByte, (uint8_t *outByte, bool *outFound)),
        OPERATION(ReadLine,
                  (char *buffer, size_t capacity, size_t *outLength,
                   bool *outFound)),
        OPERATION(Write, (const void *buffer, size_t size, size_t *outWritten)),
        OPERATION(WriteAll, (const void *buffer, size_t size)),
        OPERATION(WriteByte, (uint8_t byte)),
        OPERATION(WriteString, (const char *cstr)),
        OPERATION(WriteLine, (const char *cstr)),
        OPERATION(Flush, ()),
        OPERATION(Sync, ()),
        OPERATION(Seek, (int64_t offset, MODULE_ENUM(File, SeekOrigin) origin)),
        CONST_OPERATION(Tell, (uint64_t *outPosition)),
        CONST_OPERATION(Size, (uint64_t *outSize)),
        CONST_PREDICATE_INLINE(IsOpen, (), {
          return self != NULL && self->stream != NULL &&
                 MODULE_FUNC(File, Stream, IsOpen)(self->stream);
        }),
        CONST_PREDICATE_INLINE(IsEOF, (), {
          return self != NULL && self->eof;
        }),
        CONST_FUNCTION_INLINE(MODULE_ENUM(File, BufferMode), BufferMode, (), {
          return self != NULL ? self->bufferMode
                              : MODULE_CONST(File, BufferMode, FULL);
        }),
        FUNCTION_INLINE(MODULE_TYPE(File, Stream) *, Stream, (), {
          return self != NULL ? self->stream : NULL;
        })
    )
));

#include "Impl/Codex.impl"

/* EOF */
