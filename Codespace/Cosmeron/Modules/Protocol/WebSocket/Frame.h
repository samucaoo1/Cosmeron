#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* WebSocket X-Macro Tables (RFC 6455)                                        */
/* ========================================================================== */

#define PROTOCOL_WS_OPCODE_COL_NAME(NAME, VALUE) NAME
#define PROTOCOL_WS_OPCODE_COL_VALUE(NAME, VALUE) VALUE
#define PROTOCOL_WS_OPCODE_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(PROTOCOL_WS_OPCODE_COL_, FIELD) ROW

#define PROTOCOL_WS_OPCODE_TABLE(X)                                            \
  X((CONTINUATION, 0x0))                                                       \
  X((TEXT, 0x1))                                                               \
  X((BINARY, 0x2))                                                             \
  X((CLOSE, 0x8))                                                              \
  X((PING, 0x9))                                                               \
  X((PONG, 0xA))

#define PROTOCOL_WS_CLOSE_CODE_COL_NAME(NAME, VALUE) NAME
#define PROTOCOL_WS_CLOSE_CODE_COL_VALUE(NAME, VALUE) VALUE
#define PROTOCOL_WS_CLOSE_CODE_GET(FIELD, ROW)                                 \
  PP_OP_CAT2(PROTOCOL_WS_CLOSE_CODE_COL_, FIELD) ROW

#define PROTOCOL_WS_CLOSE_CODE_TABLE(X)                                        \
  X((NORMAL, 1000))                                                            \
  X((GOING_AWAY, 1001))                                                        \
  X((PROTOCOL_ERROR, 1002))                                                    \
  X((UNSUPPORTED_DATA, 1003))                                                  \
  X((NO_STATUS, 1005))                                                         \
  X((ABNORMAL, 1006))                                                          \
  X((INVALID_PAYLOAD, 1007))                                                   \
  X((POLICY_VIOLATION, 1008))                                                  \
  X((MESSAGE_TOO_BIG, 1009))                                                   \
  X((MANDATORY_EXT, 1010))                                                     \
  X((INTERNAL_ERROR, 1011))

/* ========================================================================== */
/* Declarative Types, Parser & Writer: WebSocket Frames                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    ENUM_EX(WsOpcode, PROTOCOL_WS_OPCODE_TABLE, QUALIFIED),
    ENUM_EX(WsCloseCode, PROTOCOL_WS_CLOSE_CODE_TABLE, QUALIFIED),

    STRUCT(WsFrameHeader,
        FIELDS(
            bool fin;
            uint8_t rsv;
            bool masked;
            MODULE_ENUM(Protocol, WsOpcode) opcode;
            uint8_t maskKey[4];
            uint64_t payloadLength;
            size_t headerSize;
        )
    ),

    OBJECT(WsFrameParser,
        FIELDS(
            bool requireMasked;
            uint64_t maxPayloadLength;
        ),
        OPERATION(Create, (bool requireMasked, uint64_t maxPayloadLength)),
        PROCEDURE(Reset, ()),
        CONST_OPERATION(ParseHeader,
                        (const uint8_t *data, size_t size,
                         MODULE_TYPE(Protocol, WsFrameHeader) *outHeader,
                         size_t *outConsumed))
    ),

    PACKAGE(WsFrameWriter,
        FUNCTION(size_t, HeaderSize, (uint64_t payloadLength, bool masked)),
        OPERATION(EncodeHeader,
                  (const MODULE_TYPE(Protocol, WsFrameHeader) *header,
                   uint8_t *dst, size_t capacity, size_t *outWritten)),
        OPERATION(EncodeFrame,
                  (const MODULE_TYPE(Protocol, WsFrameHeader) *header,
                   const void *payload, uint8_t *dst, size_t capacity,
                   size_t *outWritten)),
        PROCEDURE(ApplyMask,
                  (uint8_t *data, size_t size, const uint8_t maskKey[4],
                   size_t offset))
    )
));

#include "Impl/Frame.impl"

/* EOF */
