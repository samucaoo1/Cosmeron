#pragma once

#include "Message.h"

/* ========================================================================== */
/* Package Declaration: Protocol_HttpWriter                                   */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    PACKAGE(HttpWriter,
        OPERATION(WriteRequestHead,
                  (MODULE_ENUM(Protocol, HttpMethod) method,
                   MODULE_TYPE(Text, View8) target,
                   MODULE_ENUM(Protocol, HttpVersion) version, char *dst,
                   size_t capacity, size_t *outWritten)),
        OPERATION(WriteResponseHead,
                  (MODULE_ENUM(Protocol, HttpVersion) version,
                   uint16_t statusCode, MODULE_TYPE(Text, View8) reason,
                   char *dst, size_t capacity, size_t *outWritten)),
        OPERATION(WriteHeader,
                  (MODULE_TYPE(Text, View8) name,
                   MODULE_TYPE(Text, View8) value, char *dst, size_t capacity,
                   size_t *outWritten)),
        OPERATION(WriteHeaders,
                  (const MODULE_TYPE(Protocol, HttpHeaders) *headers, char *dst,
                   size_t capacity, size_t *outWritten)),
        OPERATION(EndHeaders, (char *dst, size_t capacity, size_t *outWritten)),
        OPERATION(WriteChunk,
                  (const void *data, size_t size, char *dst, size_t capacity,
                   size_t *outWritten)),
        OPERATION(WriteFinalChunk,
                  (const MODULE_TYPE(Protocol, HttpHeaders) *trailers,
                   char *dst, size_t capacity, size_t *outWritten))
    )
));

#include "Impl/Writer.impl"

/* EOF */
