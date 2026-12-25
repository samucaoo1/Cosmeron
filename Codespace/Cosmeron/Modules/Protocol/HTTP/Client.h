#pragma once

#include "Message.h"
#include "Parser.h"
#include "Writer.h"
#include "../Transport/Transport.h"
#include "../../Encoding/URI/URI.h"
#include "../../Chrono/Clock/Clock.h"

/* ========================================================================== */
/* Struct & Object Declarations: HttpClientConfig, HttpResponse, HttpClient   */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    STRUCT(HttpClientConfig,
        FIELDS(
            MODULE_TYPE(Protocol, HttpParserLimits) limits;
            size_t maxBodyBytes;
            MODULE_TYPE(Chrono, Span) timeout;
        )
    ),

    STRUCT(HttpResponse,
        FIELDS(
            MODULE_TYPE(Protocol, HttpResponseHead) head;
            MODULE_TYPE(Protocol, HttpHeaders) headers;
            uint8_t *headerStorage;
            size_t headerStorageSize;
            uint8_t *body;
            size_t bodySize;
            size_t bodyCapacity;
        )
    ),

    OBJECT(HttpClient,
        FIELDS(
            MODULE_TYPE(Protocol, HttpClientConfig) config;
            MODULE_TYPE(Protocol, HttpParser) parser;
        ),
        OPERATION(Create, (const MODULE_TYPE(Protocol, HttpClientConfig) *config)),
        PROCEDURE(Destroy, ()),
        OPERATION(Send,
                  (const MODULE_TYPE(Protocol, Transport) *transport,
                   const MODULE_TYPE(Protocol, HttpRequestHead) *reqHead,
                   const MODULE_TYPE(Protocol, HttpHeaders) *reqHeaders,
                   const void *body, size_t bodySize,
                   MODULE_TYPE(Protocol, HttpResponse) *outResponse)),
        OPERATION(RequestUrl,
                  (MODULE_ENUM(Protocol, HttpMethod) method,
                   MODULE_TYPE(Text, View8) url,
                   const MODULE_TYPE(Protocol, HttpHeaders) *reqHeaders,
                   const void *body, size_t bodySize,
                   MODULE_TYPE(Protocol, HttpResponse) *outResponse)),
        PROCEDURE(FreeResponse,
                  (MODULE_TYPE(Protocol, HttpResponse) *response))
    )
));

#include "Impl/Client.impl"

/* EOF */
