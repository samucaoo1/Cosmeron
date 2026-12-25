#pragma once

#include "Frame.h"
#include "Handshake.h"
#include "../HTTP/Parser.h"
#include "../Transport/Transport.h"

/* ========================================================================== */
/* Declarative Types & Object: WebSocket Connection                           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    STRUCT(WsConfig,
        FIELDS(
            size_t maxMessageSize;
            bool autoPong;
            bool isClient;
        )
    ),

    STRUCT(WsMessage,
        FIELDS(
            MODULE_ENUM(Protocol, WsOpcode) opcode;
            uint8_t *data;
            size_t size;
            size_t capacity;
            uint16_t closeCode;
        )
    ),

    OBJECT(WsConnection,
        FIELDS(
            MODULE_TYPE(Protocol, Transport) transport;
            MODULE_TYPE(Protocol, WsConfig) config;
            MODULE_TYPE(Protocol, WsFrameParser) parser;
            MODULE_TYPE(Random, Source) *rng;
            bool closed;
            bool handshakeDone;
        ),
        OPERATION(InitClient,
                  (MODULE_TYPE(Protocol, Transport) transport,
                   MODULE_TYPE(Random, Source) *rng,
                   const MODULE_TYPE(Protocol, WsConfig) *config)),
        OPERATION(InitServer,
                  (MODULE_TYPE(Protocol, Transport) transport,
                   const MODULE_TYPE(Protocol, WsConfig) *config)),
        PROCEDURE(Destroy, ()),
        OPERATION(HandshakeClient,
                  (MODULE_TYPE(Text, View8) host,
                   MODULE_TYPE(Text, View8) target)),
        OPERATION(HandshakeServer, ()),
        OPERATION(SendFrame,
                  (MODULE_ENUM(Protocol, WsOpcode) opcode, bool fin,
                   const void *data, size_t size)),
        OPERATION(SendText, (MODULE_TYPE(Text, View8) text)),
        OPERATION(SendBinary, (const void *data, size_t size)),
        OPERATION(SendPing, (const void *data, size_t size)),
        OPERATION(SendPong, (const void *data, size_t size)),
        OPERATION(SendClose,
                  (uint16_t closeCode, MODULE_TYPE(Text, View8) reason)),
        OPERATION(RecvMessage,
                  (MODULE_TYPE(Protocol, WsMessage) *outMessage)),
        PROCEDURE(FreeMessage, (MODULE_TYPE(Protocol, WsMessage) *message))
    )
));

#include "Impl/Connection.impl"

/* EOF */
