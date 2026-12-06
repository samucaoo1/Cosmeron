#pragma once

#include "../Digest/Digest.h"

/* ========================================================================== */
/* SHA256Spec X-Macro Table                                                   */
/* ========================================================================== */

#define SECURITY_SHA256_SPEC_COL_NAME(NAME, VALUE) NAME
#define SECURITY_SHA256_SPEC_COL_VALUE(NAME, VALUE) VALUE
#define SECURITY_SHA256_SPEC_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(SECURITY_SHA256_SPEC_COL_, FIELD) ROW

#define SECURITY_SHA256_SPEC_TABLE(X)                                          \
  X((DIGEST_BYTES, 32))                                                        \
  X((BLOCK_BYTES, 64))

/* ========================================================================== */
/* Struct & Package Declaration: Security_TSHA256State & Security_SHA256      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    ENUM_EX(SHA256Spec, SECURITY_SHA256_SPEC_TABLE, QUALIFIED),

    STRUCT(SHA256State,
        FIELDS(
            uint32_t state[8];
            uint64_t bytes;
            uint8_t buffer[MODULE_CONST(Security, SHA256Spec, BLOCK_BYTES)];
            size_t filled;
        )
    ),

    PACKAGE(SHA256,
        PROCEDURE(Init, (MODULE_TYPE(Security, SHA256State) *ctx)),
        PROCEDURE(Update,
                  (MODULE_TYPE(Security, SHA256State) *ctx, const void *data,
                   size_t size)),
        OPERATION(Final,
                  (MODULE_TYPE(Security, SHA256State) *ctx,
                   MODULE_TYPE(Security, Digest) *outDigest)),
        OPERATION(Compute,
                  (const void *data, size_t size,
                   MODULE_TYPE(Security, Digest) *outDigest))
    )
));

#include "Impl/SHA256.impl"

/* EOF */
