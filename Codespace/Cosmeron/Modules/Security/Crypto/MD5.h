#pragma once

#include "../Digest/Digest.h"

/* ========================================================================== */
/* MD5Spec X-Macro Table                                                      */
/* ========================================================================== */

#define SECURITY_MD5_SPEC_COL_NAME(NAME, VALUE) NAME
#define SECURITY_MD5_SPEC_COL_VALUE(NAME, VALUE) VALUE
#define SECURITY_MD5_SPEC_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(SECURITY_MD5_SPEC_COL_, FIELD) ROW

#define SECURITY_MD5_SPEC_TABLE(X)                                             \
  X((DIGEST_BYTES, 16))                                                        \
  X((BLOCK_BYTES, 64))

/* ========================================================================== */
/* Struct & Package Declaration: Security_TMD5State & Security_MD5            */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    ENUM_EX(MD5Spec, SECURITY_MD5_SPEC_TABLE, QUALIFIED),

    STRUCT(MD5State,
        FIELDS(
            uint32_t state[4];
            uint64_t bytes;
            uint8_t buffer[MODULE_CONST(Security, MD5Spec, BLOCK_BYTES)];
            size_t filled;
        )
    ),

    PACKAGE(MD5,
        PROCEDURE(Init, (MODULE_TYPE(Security, MD5State) *ctx)),
        PROCEDURE(Update,
                  (MODULE_TYPE(Security, MD5State) *ctx, const void *data,
                   size_t size)),
        OPERATION(Final,
                  (MODULE_TYPE(Security, MD5State) *ctx,
                   MODULE_TYPE(Security, Digest) *outDigest)),
        OPERATION(Compute,
                  (const void *data, size_t size,
                   MODULE_TYPE(Security, Digest) *outDigest))
    )
));

#include "Impl/MD5.impl"

/* EOF */
