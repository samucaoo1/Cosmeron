#pragma once

#include "../Address/Address.h"
#include "../Error/Error.h"
#include "../Impl/Runtime.inc"
#include "Impl/OS.inc"

/* ========================================================================== */
/* Socket Enums (Row-Tuple Pattern)                                           */
/* ========================================================================== */

#define NETWORK_SOCKET_FAMILY_COL_NAME(NAME, VALUE) NAME
#define NETWORK_SOCKET_FAMILY_COL_VALUE(NAME, VALUE) VALUE
#define NETWORK_SOCKET_FAMILY_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(NETWORK_SOCKET_FAMILY_COL_, FIELD) ROW

#define NETWORK_SOCKET_FAMILY_TABLE(X)                                         \
  X((IPV4, 0))                                                                 \
  X((IPV6, 1))

#define NETWORK_SOCKET_KIND_COL_NAME(NAME, VALUE) NAME
#define NETWORK_SOCKET_KIND_COL_VALUE(NAME, VALUE) VALUE
#define NETWORK_SOCKET_KIND_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(NETWORK_SOCKET_KIND_COL_, FIELD) ROW

#define NETWORK_SOCKET_KIND_TABLE(X)                                           \
  X((STREAM, 0))                                                               \
  X((DATAGRAM, 1))

#define NETWORK_SOCKET_PROTOCOL_COL_NAME(NAME, VALUE) NAME
#define NETWORK_SOCKET_PROTOCOL_COL_VALUE(NAME, VALUE) VALUE
#define NETWORK_SOCKET_PROTOCOL_GET(FIELD, ROW)                                \
  PP_OP_CAT2(NETWORK_SOCKET_PROTOCOL_COL_, FIELD) ROW

#define NETWORK_SOCKET_PROTOCOL_TABLE(X)                                       \
  X((DEFAULT, 0))                                                              \
  X((TCP, 1))                                                                  \
  X((UDP, 2))

#define NETWORK_SOCKET_SHUTDOWN_COL_NAME(NAME, VALUE) NAME
#define NETWORK_SOCKET_SHUTDOWN_COL_VALUE(NAME, VALUE) VALUE
#define NETWORK_SOCKET_SHUTDOWN_GET(FIELD, ROW)                                \
  PP_OP_CAT2(NETWORK_SOCKET_SHUTDOWN_COL_, FIELD) ROW

#define NETWORK_SOCKET_SHUTDOWN_TABLE(X)                                       \
  X((READ, 0))                                                                 \
  X((WRITE, 1))                                                                \
  X((BOTH, 2))

/* ========================================================================== */
/* Object Declaration: Network_TSocket                                        */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    ENUM_EX(SocketFamily, NETWORK_SOCKET_FAMILY_TABLE, QUALIFIED),
    ENUM_EX(SocketKind, NETWORK_SOCKET_KIND_TABLE, QUALIFIED),
    ENUM_EX(SocketProtocol, NETWORK_SOCKET_PROTOCOL_TABLE, QUALIFIED),
    ENUM_EX(SocketShutdown, NETWORK_SOCKET_SHUTDOWN_TABLE, QUALIFIED),

    OBJECT(Socket,
        FIELDS(
            MODULE_ITYPE(Network, SocketHandle) handle;
            MODULE_ENUM(Network, SocketFamily) family;
            MODULE_ENUM(Network, SocketKind) kind;
            MODULE_ENUM(Network, SocketProtocol) protocol;
            bool blocking;
        ),

        PROCEDURE(Reset, ()),
        OPERATION(Create,
                  (MODULE_ENUM(Network, SocketFamily) family,
                   MODULE_ENUM(Network, SocketKind) kind,
                   MODULE_ENUM(Network, SocketProtocol) protocol,
                   MODULE_ENUM(Network, Error) *outError)),
        PROCEDURE(Close, ()),
        OPERATION(Bind,
                  (const MODULE_TYPE(Network, Endpoint) *endpoint,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Listen,
                  (int backlog, MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Accept,
                  (MODULE_TYPE(Network, Socket) *outClient,
                   MODULE_TYPE(Network, Endpoint) *outPeer,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Connect,
                  (const MODULE_TYPE(Network, Endpoint) *endpoint,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Send,
                  (const void *data, size_t size, size_t *outSent,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Receive,
                  (void *data, size_t capacity, size_t *outReceived,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(SendTo,
                  (const void *data, size_t size,
                   const MODULE_TYPE(Network, Endpoint) *endpoint,
                   size_t *outSent, MODULE_ENUM(Network, Error) *outError)),
        OPERATION(ReceiveFrom,
                  (void *data, size_t capacity,
                   MODULE_TYPE(Network, Endpoint) *outSender,
                   size_t *outReceived,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Shutdown,
                  (MODULE_ENUM(Network, SocketShutdown) direction,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(SetBlocking,
                  (bool blocking, MODULE_ENUM(Network, Error) *outError)),
        OPERATION(SetReuseAddress,
                  (bool enabled, MODULE_ENUM(Network, Error) *outError)),
        OPERATION(SetKeepAlive,
                  (bool enabled, MODULE_ENUM(Network, Error) *outError)),
        OPERATION(SetNoDelay,
                  (bool enabled, MODULE_ENUM(Network, Error) *outError))
    )
));

#include "Impl/Lifecycle.impl"
#include "Impl/Connection.impl"
#include "Impl/IO.impl"
#include "Impl/Settings.impl"

/* EOF */
