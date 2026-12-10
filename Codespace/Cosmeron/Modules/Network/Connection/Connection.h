#pragma once

#include "../Address/Address.h"
#include "../Error/Error.h"
#include "../Resolve/Resolve.h"
#include "../Socket/Socket.h"
#include "../../Chrono/Math/Math.h"
#include "../../Chrono/Clock/Clock.h"
#include "../../../Core/Memory/Alloc.h"

/* ========================================================================== */
/* ConnectionState X-Macro Table (Row-Tuple Pattern)                          */
/* ========================================================================== */

#define NETWORK_CONNECTION_STATE_COL_NAME(NAME, VALUE) NAME
#define NETWORK_CONNECTION_STATE_COL_VALUE(NAME, VALUE) VALUE
#define NETWORK_CONNECTION_STATE_GET(FIELD, ROW)                               \
  PP_OP_CAT2(NETWORK_CONNECTION_STATE_COL_, FIELD) ROW

#define NETWORK_CONNECTION_STATE_TABLE(X)                                      \
  X((IDLE, 0))                                                                 \
  X((CONNECTING, 1))                                                           \
  X((CONNECTED, 2))                                                            \
  X((CLOSING, 3))                                                              \
  X((CLOSED, 4))                                                               \
  X((FAILED, 5))

/* ========================================================================== */
/* Object Declaration: Network_TConnection                                    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    ENUM_EX(ConnectionState, NETWORK_CONNECTION_STATE_TABLE, QUALIFIED),

    OBJECT(Connection,
        FIELDS(
            MODULE_ENUM(Network, ConnectionState) state;
            MODULE_TYPE(Network, Endpoint) localEndpoint;
            MODULE_TYPE(Network, Endpoint) remoteEndpoint;
            char *host;
            uint16_t port;
            bool blocking;
            MODULE_TYPE(Chrono, Span) connectTimeout;
            MODULE_TYPE(Network, Socket) socket;
        ),

        OPERATION(Create, ()),
        OPERATION(Connect,
                  (const char *host, uint16_t port,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(ConnectFor,
                  (const char *host, uint16_t port,
                   MODULE_TYPE(Chrono, Span) timeout,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Reconnect, (MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Read,
                  (void *buffer, size_t capacity, size_t *outBytesRead,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(ReadFor,
                  (void *buffer, size_t capacity,
                   MODULE_TYPE(Chrono, Span) timeout, size_t *outBytesRead,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(ReadExact,
                  (void *buffer, size_t size,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Write,
                  (const void *data, size_t size, size_t *outBytesWritten,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(WriteFor,
                  (const void *data, size_t size,
                   MODULE_TYPE(Chrono, Span) timeout, size_t *outBytesWritten,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(WriteAll,
                  (const void *data, size_t size,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Shutdown,
                  (MODULE_ENUM(Network, SocketShutdown) direction,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(SetBlocking,
                  (bool blocking, MODULE_ENUM(Network, Error) *outError)),
        OPERATION(SetNoDelay,
                  (bool enabled, MODULE_ENUM(Network, Error) *outError)),
        OPERATION(SetKeepAlive,
                  (bool enabled, MODULE_ENUM(Network, Error) *outError)),
        PROCEDURE(Close, ()),
        PROCEDURE(Destroy, ()),

        CONST_OPERATION_INLINE(
            State, (MODULE_ENUM(Network, ConnectionState) *outState), {
              if (self == NULL || outState == NULL) {
                return STATUS_CONST(INVALID_ARGUMENT);
              }
              *outState = self->state;
              return STATUS_CONST(SUCCESS);
            }),

        CONST_OPERATION_INLINE(
            LocalEndpoint,
            (MODULE_TYPE(Network, Endpoint) *outEndpoint), {
              if (self == NULL || outEndpoint == NULL) {
                return STATUS_CONST(INVALID_ARGUMENT);
              }
              if (self->state !=
                  MODULE_CONST(Network, ConnectionState, CONNECTED)) {
                return STATUS_CONST(NOT_AVAILABLE);
              }
              *outEndpoint = self->localEndpoint;
              return STATUS_CONST(SUCCESS);
            }),

        CONST_OPERATION_INLINE(
            RemoteEndpoint,
            (MODULE_TYPE(Network, Endpoint) *outEndpoint), {
              if (self == NULL || outEndpoint == NULL) {
                return STATUS_CONST(INVALID_ARGUMENT);
              }
              if (self->state !=
                  MODULE_CONST(Network, ConnectionState, CONNECTED)) {
                return STATUS_CONST(NOT_AVAILABLE);
              }
              *outEndpoint = self->remoteEndpoint;
              return STATUS_CONST(SUCCESS);
            })
    )
));

#include "Impl/Connection.impl"

/* EOF */
