#pragma once

#include "Message.h"
#include "Parser.h"
#include "Writer.h"
#include "../Transport/Transport.h"
#include "../../Network/Listener/Listener.h"

/* ========================================================================== */
/* Server Objects & Handler Delegate                                          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    OBJECT(HttpResponseWriter,
        FIELDS(
            MODULE_TYPE(Protocol, Transport) transport;
            MODULE_ENUM(Protocol, HttpVersion) version;
            bool headSent;
            bool chunked;
            bool finished;
        ),
        OPERATION(Create,
                  (MODULE_TYPE(Protocol, Transport) transport,
                   MODULE_ENUM(Protocol, HttpVersion) version)),
        OPERATION(SendSimple,
                  (uint16_t statusCode, MODULE_TYPE(Text, View8) contentType,
                   const void *body, size_t bodySize)),
        OPERATION(BeginResponse,
                  (uint16_t statusCode,
                   const MODULE_TYPE(Protocol, HttpHeaders) *headers,
                   bool chunked)),
        OPERATION(WriteChunk, (const void *data, size_t size)),
        OPERATION(Finish, (const MODULE_TYPE(Protocol, HttpHeaders) *trailers))
    )
));

COSMERON_PROTECTED(DELEGATE_OPERATION(
    ProtocolHttpHandlerFn,
    (const MODULE_TYPE(Protocol, HttpRequestHead) *request,
     const MODULE_TYPE(Protocol, HttpHeaders) *headers,
     MODULE_TYPE(Text, View8) body,
     MODULE_TYPE(Protocol, HttpResponseWriter) *response)));

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    STRUCT(HttpServerConfig,
        FIELDS(
            MODULE_TYPE(Protocol, HttpParserLimits) limits;
            size_t maxBodyBytes;
            bool enableKeepAlive;
        )
    ),

    OBJECT(HttpServer,
        FIELDS(
            MODULE_TYPE(Protocol, HttpServerConfig) config;
            MODULE_TYPE(Protocol, HttpParser) parser;
            MODULE_TYPE(Network, Listener) listener;
            bool listening;
            bool stopRequested;
        ),
        OPERATION(Create, (const MODULE_TYPE(Protocol, HttpServerConfig) *config)),
        OPERATION(Listen, (uint16_t port)),
        OPERATION(ServeConnection,
                  (const MODULE_TYPE(Protocol, Transport) *transport,
                   TDELEGATE(ProtocolHttpHandlerFn) handler)),
        OPERATION(ServeOne, (TDELEGATE(ProtocolHttpHandlerFn) handler)),
        OPERATION(ServeLoop, (TDELEGATE(ProtocolHttpHandlerFn) handler)),
        PROCEDURE(Stop, ()),
        PROCEDURE(Destroy, ()),
        CONST_FUNCTION_INLINE(MODULE_TYPE(Network, Listener) *, Listener, (), {
          return self != NULL ? (MODULE_TYPE(Network, Listener) *)&self->listener
                              : NULL;
        })
    )
));

#include "Impl/Server.impl"

/* EOF */
