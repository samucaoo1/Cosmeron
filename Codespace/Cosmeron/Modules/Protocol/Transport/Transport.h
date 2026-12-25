#pragma once

#include "../Impl/Common.inc"
#include "../../../Core/Memory/Stream.h"
#include "../../Network/Connection/Connection.h"

/* ========================================================================== */
/* Transport Delegates                                                        */
/* ========================================================================== */

COSMERON_PROTECTED(DELEGATE_OPERATION(
    ProtocolTransportReadFn,
    (void *buffer, size_t capacity, size_t *outRead)));

COSMERON_PROTECTED(DELEGATE_OPERATION(
    ProtocolTransportWriteFn,
    (const void *data, size_t size, size_t *outWritten)));

/* ========================================================================== */
/* Struct & Package Declaration: Protocol_TTransport & Protocol_Transport     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    STRUCT(Transport,
        FIELDS(
            TDELEGATE(ProtocolTransportReadFn) read;
            TDELEGATE(ProtocolTransportWriteFn) write;
        )
    ),

    PACKAGE(Transport,
        FUNCTION(MODULE_TYPE(Protocol, Transport), FromConnection,
                 (MODULE_TYPE(Network, Connection) *connection)),
        FUNCTION(MODULE_TYPE(Protocol, Transport), FromStream,
                 (MODULE_TYPE(Memory, Stream) *readStream,
                  MODULE_TYPE(Memory, Stream) *writeStream)),
        OPERATION(Read,
                  (const MODULE_TYPE(Protocol, Transport) *transport,
                   void *buffer, size_t capacity, size_t *outRead)),
        OPERATION(Write,
                  (const MODULE_TYPE(Protocol, Transport) *transport,
                   const void *data, size_t size, size_t *outWritten)),
        OPERATION(ReadExact,
                  (const MODULE_TYPE(Protocol, Transport) *transport,
                   void *buffer, size_t size)),
        OPERATION(WriteAll,
                  (const MODULE_TYPE(Protocol, Transport) *transport,
                   const void *data, size_t size))
    )
));

#include "Impl/Transport.impl"

/* EOF */
