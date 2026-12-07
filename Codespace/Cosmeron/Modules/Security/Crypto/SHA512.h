#pragma once

#include "../Digest/Digest.h"

/* ========================================================================== */
/* SHA512Spec X-Macro Table                                                   */
/* ========================================================================== */

#define SECURITY_SHA512_SPEC_COL_NAME(NAME, VALUE) NAME
#define SECURITY_SHA512_SPEC_COL_VALUE(NAME, VALUE) VALUE
#define SECURITY_SHA512_SPEC_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(SECURITY_SHA512_SPEC_COL_, FIELD) ROW

#define SECURITY_SHA512_SPEC_TABLE(X)                                          \
  X((DIGEST_BYTES, 64))                                                        \
  X((BLOCK_BYTES, 128))

/* ========================================================================== */
/* Struct & Package Declaration: Security_TSHA512State & Security_SHA512      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    ENUM_EX(SHA512Spec, SECURITY_SHA512_SPEC_TABLE, QUALIFIED),

    STRUCT(SHA512State,
        FIELDS(
            uint64_t state[8];
            uint64_t bytesLow;
            uint64_t bytesHigh;
            uint8_t buffer[MODULE_CONST(Security, SHA512Spec, BLOCK_BYTES)];
            size_t filled;
        )
    ),

    PACKAGE(SHA512,
        PROCEDURE(Init, (MODULE_TYPE(Security, SHA512State) *ctx)),
        PROCEDURE(Update,
                  (MODULE_TYPE(Security, SHA512State) *ctx, const void *data,
                   size_t size)),
        OPERATION(Final,
                  (MODULE_TYPE(Security, SHA512State) *ctx,
                   MODULE_TYPE(Security, Digest) *outDigest)),
        OPERATION(Compute,
                  (const void *data, size_t size,
                   MODULE_TYPE(Security, Digest) *outDigest))
    )
));

#include "Impl/SHA512.impl"

/* EOF */
