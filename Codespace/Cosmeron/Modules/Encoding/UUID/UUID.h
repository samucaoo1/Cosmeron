#pragma once

#include "../Impl/Common.inc"
#include "../Hex/Hex.h"
#include "../../Text/View/View.h"
#include "../../Random/Entropy/Entropy.h"
#include "../Impl/Time.inc"
#include "../../Security/Crypto/MD5.h"
#include "../../Security/Crypto/SHA1.h"

/* ========================================================================== */
/* UUID X-Macro Tables (RFC 9562)                                             */
/* ========================================================================== */

#define ENCODING_UUID_SPEC_COL_NAME(NAME, VALUE) NAME
#define ENCODING_UUID_SPEC_COL_VALUE(NAME, VALUE) VALUE
#define ENCODING_UUID_SPEC_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(ENCODING_UUID_SPEC_COL_, FIELD) ROW

#define ENCODING_UUID_SPEC_TABLE(X)                                            \
  X((BYTE_LENGTH, 16))                                                         \
  X((CANONICAL_LENGTH, 36))                                                    \
  X((COMPACT_LENGTH, 32))                                                      \
  X((URN_LENGTH, 45))

#define ENCODING_UUID_FORMAT_COL_NAME(NAME, VALUE) NAME
#define ENCODING_UUID_FORMAT_COL_VALUE(NAME, VALUE) VALUE
#define ENCODING_UUID_FORMAT_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(ENCODING_UUID_FORMAT_COL_, FIELD) ROW

#define ENCODING_UUID_FORMAT_TABLE(X)                                          \
  X((CANONICAL, 0))                                                            \
  X((COMPACT, 1))                                                              \
  X((URN, 2))

#define ENCODING_UUID_VERSION_COL_NAME(NAME, VALUE) NAME
#define ENCODING_UUID_VERSION_COL_VALUE(NAME, VALUE) VALUE
#define ENCODING_UUID_VERSION_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(ENCODING_UUID_VERSION_COL_, FIELD) ROW

#define ENCODING_UUID_VERSION_TABLE(X)                                         \
  X((NIL, 0))                                                                  \
  X((V1, 1))                                                                   \
  X((V2, 2))                                                                   \
  X((V3, 3))                                                                   \
  X((V4, 4))                                                                   \
  X((V5, 5))                                                                   \
  X((V6, 6))                                                                   \
  X((V7, 7))                                                                   \
  X((V8, 8))                                                                   \
  X((MAX, 15))                                                                 \
  X((UNKNOWN, 16))

/* ========================================================================== */
/* Struct & Package Declaration: Encoding_TUUID & Encoding_UUID               */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Encoding,
    ENUM_EX(UUIDSpec, ENCODING_UUID_SPEC_TABLE, QUALIFIED),
    ENUM_EX(UUIDFormat, ENCODING_UUID_FORMAT_TABLE, QUALIFIED),
    ENUM_EX(UUIDVersion, ENCODING_UUID_VERSION_TABLE, QUALIFIED),

    STRUCT(UUID,
        FIELDS(
            uint8_t bytes[MODULE_CONST(Encoding, UUIDSpec, BYTE_LENGTH)];
        )
    ),

    PACKAGE(UUID,
        FUNCTION(MODULE_TYPE(Encoding, UUID), Nil, (void)),
        FUNCTION(MODULE_TYPE(Encoding, UUID), Max, (void)),
        FUNCTION(MODULE_TYPE(Encoding, UUID), NamespaceDNS, (void)),
        FUNCTION(MODULE_TYPE(Encoding, UUID), NamespaceURL, (void)),
        FUNCTION(MODULE_TYPE(Encoding, UUID), NamespaceOID, (void)),
        FUNCTION(MODULE_TYPE(Encoding, UUID), NamespaceX500, (void)),
        OPERATION(GenerateV3,
                  (MODULE_TYPE(Encoding, UUID) namespaceUuid,
                   const void *name, size_t nameSize,
                   MODULE_TYPE(Encoding, UUID) *outUuid)),
        OPERATION(GenerateV4, (MODULE_TYPE(Encoding, UUID) *outUuid)),
        OPERATION(GenerateV4FromBytes,
                  (const uint8_t randomBytes[16],
                   MODULE_TYPE(Encoding, UUID) *outUuid)),
        OPERATION(GenerateV5,
                  (MODULE_TYPE(Encoding, UUID) namespaceUuid,
                   const void *name, size_t nameSize,
                   MODULE_TYPE(Encoding, UUID) *outUuid)),
        OPERATION(GenerateV7, (MODULE_TYPE(Encoding, UUID) *outUuid)),
        OPERATION(GenerateV7WithTimestamp,
                  (uint64_t unixMs, const uint8_t randomBytes[10],
                   MODULE_TYPE(Encoding, UUID) *outUuid)),
        OPERATION(Parse,
                  (MODULE_TYPE(Text, View8) text,
                   MODULE_TYPE(Encoding, UUID) *outUuid)),
        OPERATION(Format,
                  (MODULE_TYPE(Encoding, UUID) uuid,
                   MODULE_ENUM(Encoding, UUIDFormat) format,
                   char *destination, size_t destinationCapacity,
                   size_t *outSize)),
        FUNCTION(MODULE_ENUM(Encoding, UUIDVersion), GetVersion,
                 (MODULE_TYPE(Encoding, UUID) uuid)),
        OPERATION(TimestampMs,
                  (MODULE_TYPE(Encoding, UUID) uuid, uint64_t *outUnixMs)),
        PREDICATE(IsNil, (MODULE_TYPE(Encoding, UUID) uuid)),
        PREDICATE(IsMax, (MODULE_TYPE(Encoding, UUID) uuid)),
        COMPARISON(Compare,
                   (MODULE_TYPE(Encoding, UUID) left,
                    MODULE_TYPE(Encoding, UUID) right))
    )
));

#include "Impl/UUID.impl"

/* EOF */
