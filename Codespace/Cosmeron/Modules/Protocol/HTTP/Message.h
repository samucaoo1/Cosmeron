#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* HTTP X-Macro Tables (Row-Tuple Pattern)                                    */
/* ========================================================================== */

#define PROTOCOL_HTTP_METHOD_COL_NAME(NAME, VALUE, STR) NAME
#define PROTOCOL_HTTP_METHOD_COL_VALUE(NAME, VALUE, STR) VALUE
#define PROTOCOL_HTTP_METHOD_COL_STR(NAME, VALUE, STR) STR
#define PROTOCOL_HTTP_METHOD_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(PROTOCOL_HTTP_METHOD_COL_, FIELD) ROW

#define PROTOCOL_HTTP_METHOD_TABLE(X)                                          \
  X((GET, 0, "GET"))                                                           \
  X((HEAD, 1, "HEAD"))                                                         \
  X((POST, 2, "POST"))                                                         \
  X((PUT, 3, "PUT"))                                                           \
  X((DELETE, 4, "DELETE"))                                                     \
  X((CONNECT, 5, "CONNECT"))                                                   \
  X((OPTIONS, 6, "OPTIONS"))                                                   \
  X((TRACE, 7, "TRACE"))                                                       \
  X((PATCH, 8, "PATCH"))                                                       \
  X((CUSTOM, 9, ""))

#define PROTOCOL_HTTP_VERSION_COL_NAME(NAME, VALUE, STR) NAME
#define PROTOCOL_HTTP_VERSION_COL_VALUE(NAME, VALUE, STR) VALUE
#define PROTOCOL_HTTP_VERSION_COL_STR(NAME, VALUE, STR) STR
#define PROTOCOL_HTTP_VERSION_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(PROTOCOL_HTTP_VERSION_COL_, FIELD) ROW

#define PROTOCOL_HTTP_VERSION_TABLE(X)                                         \
  X((HTTP_1_0, 0, "HTTP/1.0"))                                                 \
  X((HTTP_1_1, 1, "HTTP/1.1"))

#define PROTOCOL_HTTP_STATUS_COL_NAME(NAME, VALUE, PHRASE) NAME
#define PROTOCOL_HTTP_STATUS_COL_VALUE(NAME, VALUE, PHRASE) VALUE
#define PROTOCOL_HTTP_STATUS_COL_PHRASE(NAME, VALUE, PHRASE) PHRASE
#define PROTOCOL_HTTP_STATUS_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(PROTOCOL_HTTP_STATUS_COL_, FIELD) ROW

#define PROTOCOL_HTTP_STATUS_TABLE(X)                                          \
  X((CONTINUE, 100, "Continue"))                                               \
  X((SWITCHING_PROTOCOLS, 101, "Switching Protocols"))                         \
  X((OK, 200, "OK"))                                                           \
  X((CREATED, 201, "Created"))                                                 \
  X((ACCEPTED, 202, "Accepted"))                                               \
  X((NO_CONTENT, 204, "No Content"))                                           \
  X((PARTIAL_CONTENT, 206, "Partial Content"))                                 \
  X((MOVED_PERMANENTLY, 301, "Moved Permanently"))                             \
  X((FOUND, 302, "Found"))                                                     \
  X((SEE_OTHER, 303, "See Other"))                                             \
  X((NOT_MODIFIED, 304, "Not Modified"))                                       \
  X((TEMPORARY_REDIRECT, 307, "Temporary Redirect"))                           \
  X((PERMANENT_REDIRECT, 308, "Permanent Redirect"))                           \
  X((BAD_REQUEST, 400, "Bad Request"))                                         \
  X((UNAUTHORIZED, 401, "Unauthorized"))                                       \
  X((FORBIDDEN, 403, "Forbidden"))                                             \
  X((NOT_FOUND, 404, "Not Found"))                                             \
  X((METHOD_NOT_ALLOWED, 405, "Method Not Allowed"))                           \
  X((REQUEST_TIMEOUT, 408, "Request Timeout"))                                 \
  X((CONFLICT, 409, "Conflict"))                                               \
  X((PAYLOAD_TOO_LARGE, 413, "Payload Too Large"))                             \
  X((URI_TOO_LONG, 414, "URI Too Long"))                                       \
  X((UPGRADE_REQUIRED, 426, "Upgrade Required"))                               \
  X((TOO_MANY_REQUESTS, 429, "Too Many Requests"))                             \
  X((INTERNAL_SERVER_ERROR, 500, "Internal Server Error"))                     \
  X((NOT_IMPLEMENTED, 501, "Not Implemented"))                                 \
  X((BAD_GATEWAY, 502, "Bad Gateway"))                                         \
  X((SERVICE_UNAVAILABLE, 503, "Service Unavailable"))                         \
  X((GATEWAY_TIMEOUT, 504, "Gateway Timeout"))

/* ========================================================================== */
/* Declarative Types & Objects: HTTP Message                                  */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    ENUM_EX(HttpMethod, PROTOCOL_HTTP_METHOD_TABLE, QUALIFIED),
    ENUM_EX(HttpVersion, PROTOCOL_HTTP_VERSION_TABLE, QUALIFIED),
    ENUM_EX(HttpStatusCode, PROTOCOL_HTTP_STATUS_TABLE, QUALIFIED),

    STRUCT(HttpHeader,
        FIELDS(
            MODULE_TYPE(Text, View8) name;
            MODULE_TYPE(Text, View8) value;
        )
    ),

    STRUCT(HttpRequestHead,
        FIELDS(
            MODULE_ENUM(Protocol, HttpMethod) method;
            MODULE_TYPE(Text, View8) methodRaw;
            MODULE_TYPE(Text, View8) target;
            MODULE_ENUM(Protocol, HttpVersion) version;
            uint64_t contentLength;
            bool hasContentLength;
            bool isChunked;
            bool keepAlive;
        )
    ),

    STRUCT(HttpResponseHead,
        FIELDS(
            MODULE_ENUM(Protocol, HttpVersion) version;
            uint16_t statusCode;
            MODULE_TYPE(Text, View8) reason;
            uint64_t contentLength;
            bool hasContentLength;
            bool isChunked;
            bool keepAlive;
        )
    ),

    OBJECT(HttpHeaders,
        FIELDS(
            MODULE_TYPE(Protocol, HttpHeader) *items;
            size_t count;
            size_t capacity;
            bool owned;
        ),
        OPERATION(Create, (size_t initialCapacity)),
        OPERATION(InitStatic,
                  (MODULE_TYPE(Protocol, HttpHeader) *storage,
                   size_t capacity)),
        PROCEDURE(Destroy, ()),
        PROCEDURE(Clear, ()),
        OPERATION(Add,
                  (MODULE_TYPE(Text, View8) name,
                   MODULE_TYPE(Text, View8) value)),
        OPERATION(Set,
                  (MODULE_TYPE(Text, View8) name,
                   MODULE_TYPE(Text, View8) value)),
        OPERATION(Remove, (MODULE_TYPE(Text, View8) name)),
        CONST_OPERATION(Get,
                        (MODULE_TYPE(Text, View8) name,
                         MODULE_TYPE(Text, View8) *outValue)),
        CONST_PREDICATE(Contains, (MODULE_TYPE(Text, View8) name)),
        CONST_PREDICATE(HasToken,
                        (MODULE_TYPE(Text, View8) name,
                         MODULE_TYPE(Text, View8) token)),
        CONST_OPERATION(At,
                        (size_t index,
                         MODULE_TYPE(Protocol, HttpHeader) *outHeader)),
        CONST_FUNCTION(size_t, Count, ())
    ),

    PACKAGE(HttpMessage,
        FUNCTION(const char *, MethodName,
                 (MODULE_ENUM(Protocol, HttpMethod) method)),
        FUNCTION(MODULE_ENUM(Protocol, HttpMethod), ParseMethod,
                 (MODULE_TYPE(Text, View8) methodView)),
        FUNCTION(const char *, VersionName,
                 (MODULE_ENUM(Protocol, HttpVersion) version)),
        FUNCTION(const char *, ReasonPhrase, (uint16_t statusCode))
    )
));

#include "Impl/Message.impl"

/* EOF */
