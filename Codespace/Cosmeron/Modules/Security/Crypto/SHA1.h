#pragma once

#include "../Digest/Digest.h"

/* ========================================================================== */
/* NOTE: SHA-1 is provided strictly for legacy protocol and standards         */
/* compatibility (e.g., RFC 6455 WebSocket handshake, RFC 9562 UUIDv5).       */
/* Do NOT use SHA-1 for collision-resistant cryptographic security.           */
/* ========================================================================== */

/* ========================================================================== */
/* SHA1Spec X-Macro Table                                                     */
/* ========================================================================== */

#define SECURITY_SHA1_SPEC_COL_NAME(NAME, VALUE) NAME
#define SECURITY_SHA1_SPEC_COL_VALUE(NAME, VALUE) VALUE
#define SECURITY_SHA1_SPEC_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(SECURITY_SHA1_SPEC_COL_, FIELD) ROW

#define SECURITY_SHA1_SPEC_TABLE(X)                                            \
  X((DIGEST_BYTES, 20))                                                        \
  X((BLOCK_BYTES, 64))

/* ========================================================================== */
/* Struct & Package Declaration: Security_TSHA1State & Security_SHA1          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    ENUM_EX(SHA1Spec, SECURITY_SHA1_SPEC_TABLE, QUALIFIED),

    STRUCT(SHA1State,
        FIELDS(
            uint32_t state[5];
            uint64_t bytes;
            uint8_t buffer[MODULE_CONST(Security, SHA1Spec, BLOCK_BYTES)];
            size_t filled;
        )
    ),

    PACKAGE(SHA1,
        PROCEDURE(Init, (MODULE_TYPE(Security, SHA1State) *ctx)),
        PROCEDURE(Update,
                  (MODULE_TYPE(Security, SHA1State) *ctx, const void *data,
                   size_t size)),
        OPERATION(Final,
                  (MODULE_TYPE(Security, SHA1State) *ctx,
                   MODULE_TYPE(Security, Digest) *outDigest)),
        OPERATION(Compute,
                  (const void *data, size_t size,
                   MODULE_TYPE(Security, Digest) *outDigest))
    )
));

#include "Impl/SHA1.impl"

/* EOF */
