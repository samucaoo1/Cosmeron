#pragma once

#include "../Impl/Common.inc"
#include "../../../Core/Memory/Stream.h"
#include "../Wire/Wire.h"

/* ========================================================================== */
/* CBOR X-Macro Tables (RFC 8949)                                             */
/* ========================================================================== */

#define ENCODING_CBOR_MAJOR_COL_NAME(NAME, VALUE) NAME
#define ENCODING_CBOR_MAJOR_COL_VALUE(NAME, VALUE) VALUE
#define ENCODING_CBOR_MAJOR_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(ENCODING_CBOR_MAJOR_COL_, FIELD) ROW

#define ENCODING_CBOR_MAJOR_TABLE(X)                                           \
  X((UNSIGNED, 0))                                                             \
  X((NEGATIVE, 1))                                                             \
  X((BYTES, 2))                                                                \
  X((TEXT, 3))                                                                 \
  X((ARRAY, 4))                                                                \
  X((MAP, 5))                                                                  \
  X((TAG, 6))                                                                  \
  X((SIMPLE, 7))

#define ENCODING_CBOR_SIMPLE_COL_NAME(NAME, VALUE) NAME
#define ENCODING_CBOR_SIMPLE_COL_VALUE(NAME, VALUE) VALUE
#define ENCODING_CBOR_SIMPLE_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(ENCODING_CBOR_SIMPLE_COL_, FIELD) ROW

#define ENCODING_CBOR_SIMPLE_TABLE(X)                                          \
  X((FALSE, 20))                                                               \
  X((TRUE, 21))                                                                \
  X((NULL_VALUE, 22))                                                          \
  X((UNDEFINED, 23))

/* ========================================================================== */
/* Struct & Package Declaration: Encoding_TCBORHeader & Encoding_CBOR         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Encoding,
    ENUM_EX(CBORMajorType, ENCODING_CBOR_MAJOR_TABLE, QUALIFIED),
    ENUM_EX(CBORSimple, ENCODING_CBOR_SIMPLE_TABLE, QUALIFIED),

    STRUCT(CBORHeader,
        FIELDS(
            MODULE_ENUM(Encoding, CBORMajorType) majorType;
            uint64_t argument;
            double floatValue;
            bool isFloat;
            bool isIndefinite;
            bool isBreak;
        )
    ),

    PACKAGE(CBOR,
        OPERATION(WriteUnsigned,
                  (MODULE_TYPE(Memory, Stream) *stream, uint64_t value)),
        OPERATION(WriteNegative,
                  (MODULE_TYPE(Memory, Stream) *stream, int64_t value)),
        OPERATION(WriteInt64,
                  (MODULE_TYPE(Memory, Stream) *stream, int64_t value)),
        OPERATION(WriteBytes,
                  (MODULE_TYPE(Memory, Stream) *stream,
                   const void *data, size_t size)),
        OPERATION(WriteText,
                  (MODULE_TYPE(Memory, Stream) *stream,
                   const char *text, size_t size)),
        OPERATION(WriteArrayHeader,
                  (MODULE_TYPE(Memory, Stream) *stream, uint64_t count)),
        OPERATION(WriteMapHeader,
                  (MODULE_TYPE(Memory, Stream) *stream, uint64_t pairCount)),
        OPERATION(WriteTag,
                  (MODULE_TYPE(Memory, Stream) *stream, uint64_t tag)),
        OPERATION(WriteBool,
                  (MODULE_TYPE(Memory, Stream) *stream, bool value)),
        OPERATION(WriteNull, (MODULE_TYPE(Memory, Stream) *stream)),
        OPERATION(WriteUndefined, (MODULE_TYPE(Memory, Stream) *stream)),
        OPERATION(WriteFloat32,
                  (MODULE_TYPE(Memory, Stream) *stream, float value)),
        OPERATION(WriteFloat64,
                  (MODULE_TYPE(Memory, Stream) *stream, double value)),
        OPERATION(ReadHeader,
                  (MODULE_TYPE(Memory, Stream) *stream,
                   MODULE_TYPE(Encoding, CBORHeader) *outHeader)),
        OPERATION(ReadInt64,
                  (MODULE_TYPE(Memory, Stream) *stream, int64_t *outValue)),
        OPERATION(ReadBool,
                  (MODULE_TYPE(Memory, Stream) *stream, bool *outValue)),
        OPERATION(ReadBytes,
                  (MODULE_TYPE(Memory, Stream) *stream,
                   void *destination, size_t destinationCapacity,
                   size_t *outSize)),
        OPERATION(ReadText,
                  (MODULE_TYPE(Memory, Stream) *stream,
                   char *destination, size_t destinationCapacity,
                   size_t *outSize)),
        OPERATION(SkipValue, (MODULE_TYPE(Memory, Stream) *stream))
    )
));

#include "Impl/CBOR.impl"

/* EOF */
