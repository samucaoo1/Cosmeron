#pragma once

#include "../Address/Address.h"
#include "../Error/Error.h"
#include "../Socket/Socket.h"

/* ========================================================================== */
/* Object Declaration: Network_TDatagram                                      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    OBJECT(Datagram,
        FIELDS(
            MODULE_TYPE(Network, Endpoint) localEndpoint;
            MODULE_TYPE(Network, Endpoint) peerEndpoint;
            bool blocking;
            bool hasPeer;
            MODULE_TYPE(Network, Socket) socket;
        ),

        OPERATION(Create, ()),
        OPERATION(Open,
                  (MODULE_ENUM(Network, SocketFamily) family,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Bind,
                  (const MODULE_TYPE(Network, Endpoint) *endpoint,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(SetPeer,
                  (const MODULE_TYPE(Network, Endpoint) *endpoint,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(SendTo,
                  (const MODULE_TYPE(Network, Endpoint) *endpoint,
                   const void *data, size_t size, size_t *outSent,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(ReceiveFrom,
                  (void *buffer, size_t capacity,
                   MODULE_TYPE(Network, Endpoint) *outSender,
                   size_t *outReceived,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Send,
                  (const void *data, size_t size, size_t *outSent,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Receive,
                  (void *buffer, size_t capacity, size_t *outReceived,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(SetBlocking,
                  (bool blocking, MODULE_ENUM(Network, Error) *outError)),
        OPERATION(ClearPeer, (MODULE_ENUM(Network, Error) *outError)),
        PROCEDURE(Close, ()),

        CONST_PREDICATE_INLINE(HasPeer, (), {
          return self != NULL && self->hasPeer;
        }),

        CONST_OPERATION_INLINE(
            LocalEndpoint,
            (MODULE_TYPE(Network, Endpoint) *outEndpoint), {
              if (self == NULL || outEndpoint == NULL) {
                return STATUS_CONST(INVALID_ARGUMENT);
              }
              if (self->socket.handle ==
                  COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_INVALID) {
                return STATUS_CONST(NOT_AVAILABLE);
              }
              *outEndpoint = self->localEndpoint;
              return STATUS_CONST(SUCCESS);
            }),

        CONST_OPERATION_INLINE(
            PeerEndpoint,
            (MODULE_TYPE(Network, Endpoint) *outEndpoint), {
              if (self == NULL || outEndpoint == NULL) {
                return STATUS_CONST(INVALID_ARGUMENT);
              }
              if (!self->hasPeer) {
                return STATUS_CONST(NOT_FOUND);
              }
              *outEndpoint = self->peerEndpoint;
              return STATUS_CONST(SUCCESS);
            })
    )
));

#include "Impl/Datagram.impl"

/* EOF */
