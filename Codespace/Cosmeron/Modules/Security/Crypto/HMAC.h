#pragma once

#include "SHA256.h"
#include "SHA512.h"

/* ========================================================================== */
/* Structs & Package Declaration: Security_HMAC                               */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    STRUCT(HMACSHA256State,
        FIELDS(
            MODULE_TYPE(Security, SHA256State) inner;
            uint8_t outerKeyPad[MODULE_CONST(Security, SHA256Spec, BLOCK_BYTES)];
        )
    ),

    STRUCT(HMACSHA512State,
        FIELDS(
            MODULE_TYPE(Security, SHA512State) inner;
            uint8_t outerKeyPad[MODULE_CONST(Security, SHA512Spec, BLOCK_BYTES)];
        )
    ),

    PACKAGE(HMAC,
        SPACE(SHA256,
            OPERATION(Init,
                      (MODULE_TYPE(Security, HMACSHA256State) *ctx,
                       const void *key, size_t keySize)),
            PROCEDURE(Update,
                      (MODULE_TYPE(Security, HMACSHA256State) *ctx,
                       const void *data, size_t size)),
            OPERATION(Final,
                      (MODULE_TYPE(Security, HMACSHA256State) *ctx,
                       MODULE_TYPE(Security, Digest) *outDigest)),
            OPERATION(Compute,
                      (const void *key, size_t keySize, const void *data,
                       size_t size, MODULE_TYPE(Security, Digest) *outDigest))
        ),

        SPACE(SHA512,
            OPERATION(Init,
                      (MODULE_TYPE(Security, HMACSHA512State) *ctx,
                       const void *key, size_t keySize)),
            PROCEDURE(Update,
                      (MODULE_TYPE(Security, HMACSHA512State) *ctx,
                       const void *data, size_t size)),
            OPERATION(Final,
                      (MODULE_TYPE(Security, HMACSHA512State) *ctx,
                       MODULE_TYPE(Security, Digest) *outDigest)),
            OPERATION(Compute,
                      (const void *key, size_t keySize, const void *data,
                       size_t size, MODULE_TYPE(Security, Digest) *outDigest))
        )
    )
));

#include "Impl/HMAC.impl"

/* EOF */
