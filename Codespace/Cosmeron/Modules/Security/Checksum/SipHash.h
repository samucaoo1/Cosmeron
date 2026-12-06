#pragma once

#include "../Digest/Digest.h"

/* ========================================================================== */
/* SipHashSpec X-Macro Table                                                  */
/* ========================================================================== */

#define SECURITY_SIPHASH_SPEC_COL_NAME(NAME, VALUE) NAME
#define SECURITY_SIPHASH_SPEC_COL_VALUE(NAME, VALUE) VALUE
#define SECURITY_SIPHASH_SPEC_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(SECURITY_SIPHASH_SPEC_COL_, FIELD) ROW

#define SECURITY_SIPHASH_SPEC_TABLE(X)                                         \
  X((KEY_BYTES, 16))                                                           \
  X((DIGEST_BYTES, 8))

/* ========================================================================== */
/* Struct & Package Declaration: Security_TSipHashState & Security_SipHash    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    ENUM_EX(SipHashSpec, SECURITY_SIPHASH_SPEC_TABLE, QUALIFIED),

    STRUCT(SipHashState,
        FIELDS(
            uint64_t v0;
            uint64_t v1;
            uint64_t v2;
            uint64_t v3;
            uint8_t buffer[8];
            size_t filled;
            uint64_t totalBytes;
        )
    ),

    PACKAGE(SipHash,
        OPERATION(Init,
                  (MODULE_TYPE(Security, SipHashState) *ctx,
                   const uint8_t key[MODULE_CONST(Security, SipHashSpec,
                                                  KEY_BYTES)])),
        PROCEDURE(Update,
                  (MODULE_TYPE(Security, SipHashState) *ctx, const void *data,
                   size_t size)),
        FUNCTION(uint64_t, FinalUInt64,
                 (MODULE_TYPE(Security, SipHashState) *ctx)),
        OPERATION(Final,
                  (MODULE_TYPE(Security, SipHashState) *ctx,
                   MODULE_TYPE(Security, Digest) *outDigest)),
        OPERATION(Compute,
                  (const uint8_t key[MODULE_CONST(Security, SipHashSpec,
                                                 KEY_BYTES)],
                   const void *data, size_t size,
                   MODULE_TYPE(Security, Digest) *outDigest)),
        OPERATION(ComputeUInt64,
                  (const uint8_t key[MODULE_CONST(Security, SipHashSpec,
                                                 KEY_BYTES)],
                   const void *data, size_t size, uint64_t *outValue))
    )
));

#include "Impl/SipHash.impl"

/* EOF */
