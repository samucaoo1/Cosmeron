#pragma once

#include "../Digest/Digest.h"
#include "../ConstantTime/ConstantTime.h"

/* ========================================================================== */
/* ChaCha20Spec X-Macro Table (RFC 8439)                                      */
/* ========================================================================== */

#define SECURITY_CHACHA20_SPEC_COL_NAME(NAME, VALUE) NAME
#define SECURITY_CHACHA20_SPEC_COL_VALUE(NAME, VALUE) VALUE
#define SECURITY_CHACHA20_SPEC_GET(FIELD, ROW)                                 \
  PP_OP_CAT2(SECURITY_CHACHA20_SPEC_COL_, FIELD) ROW

#define SECURITY_CHACHA20_SPEC_TABLE(X)                                        \
  X((KEY_BYTES, 32))                                                           \
  X((NONCE_BYTES, 12))                                                         \
  X((BLOCK_BYTES, 64))                                                         \
  X((TAG_BYTES, 16))

/* ========================================================================== */
/* Structs & Packages: ChaCha20, Poly1305, ChaCha20Poly1305                   */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    ENUM_EX(ChaCha20Spec, SECURITY_CHACHA20_SPEC_TABLE, QUALIFIED),

    STRUCT(Poly1305State,
        FIELDS(
            uint32_t r[5];
            uint32_t h[5];
            uint32_t pad[4];
            uint8_t buffer[16];
            size_t filled;
        )
    ),

    PACKAGE(ChaCha20,
        OPERATION(XOR,
                  (const uint8_t key[32], const uint8_t nonce[12],
                   uint32_t counter, const void *input, size_t size,
                   void *output))
    ),

    PACKAGE(Poly1305,
        PROCEDURE(Init,
                  (MODULE_TYPE(Security, Poly1305State) *ctx,
                   const uint8_t key[32])),
        PROCEDURE(Update,
                  (MODULE_TYPE(Security, Poly1305State) *ctx, const void *data,
                   size_t size)),
        OPERATION(Final,
                  (MODULE_TYPE(Security, Poly1305State) *ctx,
                   uint8_t outTag[16])),
        OPERATION(Compute,
                  (const uint8_t key[32], const void *data, size_t size,
                   uint8_t outTag[16]))
    ),

    PACKAGE(ChaCha20Poly1305,
        OPERATION(Seal,
                  (const uint8_t key[32], const uint8_t nonce[12],
                   const void *aad, size_t aadSize, const void *plaintext,
                   size_t size, void *outCiphertext, uint8_t outTag[16])),
        OPERATION(Open,
                  (const uint8_t key[32], const uint8_t nonce[12],
                   const void *aad, size_t aadSize, const void *ciphertext,
                   size_t size, const uint8_t tag[16], void *outPlaintext))
    )
));

#include "Impl/ChaCha20Poly1305.impl"

/* EOF */
