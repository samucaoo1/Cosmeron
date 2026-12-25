#pragma once

#include "Message.h"

/* ========================================================================== */
/* HttpChunkState X-Macro Table                                               */
/* ========================================================================== */

#define PROTOCOL_HTTP_CHUNK_STATE_COL_NAME(NAME, VALUE) NAME
#define PROTOCOL_HTTP_CHUNK_STATE_COL_VALUE(NAME, VALUE) VALUE
#define PROTOCOL_HTTP_CHUNK_STATE_GET(FIELD, ROW)                              \
  PP_OP_CAT2(PROTOCOL_HTTP_CHUNK_STATE_COL_, FIELD) ROW

#define PROTOCOL_HTTP_CHUNK_STATE_TABLE(X)                                     \
  X((SIZE_LINE, 0))                                                            \
  X((DATA, 1))                                                                 \
  X((DATA_CRLF, 2))                                                            \
  X((TRAILERS, 3))                                                             \
  X((DONE, 4))

/* ========================================================================== */
/* Struct & Object Declarations: HttpParser & HttpChunkDecoder                */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    ENUM_EX(HttpChunkState, PROTOCOL_HTTP_CHUNK_STATE_TABLE, QUALIFIED),

    STRUCT(HttpParserLimits,
        FIELDS(
            size_t maxStartLineBytes;
            size_t maxHeaderBytes;
            size_t maxHeaderCount;
            uint64_t maxChunkSize;
        )
    ),

    OBJECT(HttpParser,
        FIELDS(
            MODULE_TYPE(Protocol, HttpParserLimits) limits;
        ),
        OPERATION(Create, (const MODULE_TYPE(Protocol, HttpParserLimits) *limits)),
        PROCEDURE(Reset, ()),
        CONST_OPERATION(ParseRequestHead,
                        (const char *data, size_t size,
                         MODULE_TYPE(Protocol, HttpRequestHead) *outHead,
                         MODULE_TYPE(Protocol, HttpHeaders) *headers,
                         size_t *outConsumed)),
        CONST_OPERATION(ParseResponseHead,
                        (const char *data, size_t size,
                         MODULE_TYPE(Protocol, HttpResponseHead) *outHead,
                         MODULE_TYPE(Protocol, HttpHeaders) *headers,
                         size_t *outConsumed))
    ),

    OBJECT(HttpChunkDecoder,
        FIELDS(
            MODULE_ENUM(Protocol, HttpChunkState) state;
            uint64_t remaining;
            uint64_t maxChunkSize;
            size_t lineBytes;
            uint8_t trailerCarry;
        ),
        OPERATION(Create, (uint64_t maxChunkSize)),
        PROCEDURE(Reset, ()),
        OPERATION(Decode,
                  (const uint8_t *data, size_t size,
                   MODULE_TYPE(Text, View8) *outChunk, size_t *outConsumed,
                   bool *outFinished))
    )
));

#include "Impl/Parser.impl"

/* EOF */
