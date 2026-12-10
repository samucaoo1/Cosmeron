#pragma once

#include "../Connection/Connection.h"

/* ========================================================================== */
/* Object Declaration: Network_TListener                                      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    OBJECT(Listener,
        FIELDS(
            MODULE_TYPE(Network, Endpoint) localEndpoint;
            bool blocking;
            bool dualStack;
            MODULE_TYPE(Network, Socket) primary;
            MODULE_TYPE(Network, Socket) secondary;
        ),

        OPERATION(Create, ()),
        OPERATION(Listen,
                  (uint16_t port, MODULE_ENUM(Network, Error) *outError)),
        OPERATION(ListenAt,
                  (const MODULE_TYPE(Network, Endpoint) *endpoint,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Accept,
                  (MODULE_TYPE(Network, Connection) *outConnection,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(SetBlocking,
                  (bool blocking, MODULE_ENUM(Network, Error) *outError)),
        PROCEDURE(Close, ()),

        CONST_OPERATION_INLINE(
            LocalEndpoint,
            (MODULE_TYPE(Network, Endpoint) *outEndpoint), {
              if (self == NULL || outEndpoint == NULL) {
                return STATUS_CONST(INVALID_ARGUMENT);
              }
              if (self->primary.handle ==
                  COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_INVALID) {
                return STATUS_CONST(NOT_AVAILABLE);
              }
              *outEndpoint = self->localEndpoint;
              return STATUS_CONST(SUCCESS);
            })
    )
));

#include "Impl/Listener.impl"

/* EOF */
