#pragma once

#include "../../../Core/Algorithm/Comparison.h"
#include "../../../Core/Condition/Status.h"
#include "../../../Core/Module/Module.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(SECURITY_DISABLE_FUNCTION_TABLE) &&                                \
    !defined(COSMERON_DISABLE_FT_Security)
#define COSMERON_DISABLE_FT_Security 1
#endif
#if defined(SECURITY_DIGEST_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Security_Digest)
#define COSMERON_DISABLE_FT_Security_Digest 1
#endif
#if defined(SECURITY_CRC32_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Security_CRC32)
#define COSMERON_DISABLE_FT_Security_CRC32 1
#endif
#if defined(SECURITY_ADLER32_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Security_Adler32)
#define COSMERON_DISABLE_FT_Security_Adler32 1
#endif
#if defined(SECURITY_FNV_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Security_FNV)
#define COSMERON_DISABLE_FT_Security_FNV 1
#endif
#if defined(SECURITY_MD5_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Security_MD5)
#define COSMERON_DISABLE_FT_Security_MD5 1
#endif
#if defined(SECURITY_SHA256_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Security_SHA256)
#define COSMERON_DISABLE_FT_Security_SHA256 1
#endif
#if defined(SECURITY_SHA1_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Security_SHA1)
#define COSMERON_DISABLE_FT_Security_SHA1 1
#endif
#if defined(SECURITY_CONSTANT_TIME_DISABLE_FUNCTION_TABLE) &&                  \
    !defined(COSMERON_DISABLE_FT_Security_ConstantTime)
#define COSMERON_DISABLE_FT_Security_ConstantTime 1
#endif
#if defined(SECURITY_CRC32C_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Security_CRC32C)
#define COSMERON_DISABLE_FT_Security_CRC32C 1
#endif
#if defined(SECURITY_SIPHASH_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Security_SipHash)
#define COSMERON_DISABLE_FT_Security_SipHash 1
#endif
#if defined(SECURITY_SHA512_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Security_SHA512)
#define COSMERON_DISABLE_FT_Security_SHA512 1
#endif
#if defined(SECURITY_HMAC_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Security_HMAC)
#define COSMERON_DISABLE_FT_Security_HMAC 1
#endif
#if defined(SECURITY_HKDF_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Security_HKDF)
#define COSMERON_DISABLE_FT_Security_HKDF 1
#endif
#if defined(SECURITY_CHACHA20_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Security_ChaCha20)
#define COSMERON_DISABLE_FT_Security_ChaCha20 1
#endif
#if defined(SECURITY_POLY1305_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Security_Poly1305)
#define COSMERON_DISABLE_FT_Security_Poly1305 1
#endif
#if defined(SECURITY_CHACHA20_POLY1305_DISABLE_FUNCTION_TABLE) &&              \
    !defined(COSMERON_DISABLE_FT_Security_ChaCha20Poly1305)
#define COSMERON_DISABLE_FT_Security_ChaCha20Poly1305 1
#endif
#if defined(SECURITY_PBKDF2_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Security_PBKDF2)
#define COSMERON_DISABLE_FT_Security_PBKDF2 1
#endif
#if defined(SECURITY_ARGON2_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Security_Argon2)
#define COSMERON_DISABLE_FT_Security_Argon2 1
#endif

/* ========================================================================== */
/* Internal Constants Table                                                   */
/* ========================================================================== */

#define SECURITY_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define SECURITY_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define SECURITY_INTERNAL_CONST_GET(FIELD, ROW)                                \
  PP_OP_CAT2(SECURITY_INTERNAL_CONST_COL_, FIELD) ROW

#define SECURITY_INTERNAL_CONST_TABLE(X)                                       \
  X((ADLER32_BASE, 65521))                                                     \
  X((ADLER32_NMAX, 5552))                                                      \
  X((MD5_PAD_THRESHOLD, 56))                                                   \
  X((MD5_PAD_WRAP, 120))                                                       \
  X((SHA1_PAD_THRESHOLD, 56))                                                  \
  X((SHA1_PAD_WRAP, 120))                                                      \
  X((SHA256_PAD_THRESHOLD, 56))                                                \
  X((SHA256_PAD_WRAP, 120))                                                    \
  X((SHA512_PAD_THRESHOLD, 112))                                               \
  X((SHA512_PAD_WRAP, 240))                                                    \
  X((HKDF_MAX_BLOCKS, 255))

/* ========================================================================== */
/* Shared Internal Infrastructure                                             */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    INTERNAL(
        ENUM(Const, SECURITY_INTERNAL_CONST_TABLE),

        PROCEDURE_INLINE(SecureZero, (void *ptr, size_t size), {
          if (ptr == NULL || size == 0U) {
            return;
          }
          volatile uint8_t *p = (volatile uint8_t *)ptr;
          for (size_t i = 0U; i < size; ++i) {
            p[i] = 0U;
          }
        }),

        PROCEDURE_INLINE(StoreBE32, (uint8_t out[4], uint32_t value), {
          out[0] = (uint8_t)((value >> 24U) & 0xFFU);
          out[1] = (uint8_t)((value >> 16U) & 0xFFU);
          out[2] = (uint8_t)((value >> 8U) & 0xFFU);
          out[3] = (uint8_t)(value & 0xFFU);
        }),

        PROCEDURE_INLINE(StoreBE64, (uint8_t out[8], uint64_t value), {
          out[0] = (uint8_t)((value >> 56U) & 0xFFU);
          out[1] = (uint8_t)((value >> 48U) & 0xFFU);
          out[2] = (uint8_t)((value >> 40U) & 0xFFU);
          out[3] = (uint8_t)((value >> 32U) & 0xFFU);
          out[4] = (uint8_t)((value >> 24U) & 0xFFU);
          out[5] = (uint8_t)((value >> 16U) & 0xFFU);
          out[6] = (uint8_t)((value >> 8U) & 0xFFU);
          out[7] = (uint8_t)(value & 0xFFU);
        }),

        PROCEDURE_INLINE(StoreLE32, (uint8_t out[4], uint32_t value), {
          out[0] = (uint8_t)(value & 0xFFU);
          out[1] = (uint8_t)((value >> 8U) & 0xFFU);
          out[2] = (uint8_t)((value >> 16U) & 0xFFU);
          out[3] = (uint8_t)((value >> 24U) & 0xFFU);
        }),

        PROCEDURE_INLINE(StoreLE64, (uint8_t out[8], uint64_t value), {
          out[0] = (uint8_t)(value & 0xFFU);
          out[1] = (uint8_t)((value >> 8U) & 0xFFU);
          out[2] = (uint8_t)((value >> 16U) & 0xFFU);
          out[3] = (uint8_t)((value >> 24U) & 0xFFU);
          out[4] = (uint8_t)((value >> 32U) & 0xFFU);
          out[5] = (uint8_t)((value >> 40U) & 0xFFU);
          out[6] = (uint8_t)((value >> 48U) & 0xFFU);
          out[7] = (uint8_t)((value >> 56U) & 0xFFU);
        }),

        FUNCTION_INLINE(uint32_t, LoadBE32, (const uint8_t in[4]), {
          return ((uint32_t)in[0] << 24U) | ((uint32_t)in[1] << 16U) |
                 ((uint32_t)in[2] << 8U) | (uint32_t)in[3];
        }),

        FUNCTION_INLINE(uint64_t, LoadBE64, (const uint8_t in[8]), {
          return ((uint64_t)in[0] << 56U) | ((uint64_t)in[1] << 48U) |
                 ((uint64_t)in[2] << 40U) | ((uint64_t)in[3] << 32U) |
                 ((uint64_t)in[4] << 24U) | ((uint64_t)in[5] << 16U) |
                 ((uint64_t)in[6] << 8U) | (uint64_t)in[7];
        }),

        FUNCTION_INLINE(uint32_t, LoadLE32, (const uint8_t in[4]), {
          return (uint32_t)in[0] | ((uint32_t)in[1] << 8U) |
                 ((uint32_t)in[2] << 16U) | ((uint32_t)in[3] << 24U);
        }),

        FUNCTION_INLINE(uint64_t, LoadLE64, (const uint8_t in[8]), {
          return (uint64_t)in[0] | ((uint64_t)in[1] << 8U) |
                 ((uint64_t)in[2] << 16U) | ((uint64_t)in[3] << 24U) |
                 ((uint64_t)in[4] << 32U) | ((uint64_t)in[5] << 40U) |
                 ((uint64_t)in[6] << 48U) | ((uint64_t)in[7] << 56U);
        }),

        FUNCTION_INLINE(uint32_t, RotL32, (uint32_t value, unsigned int shift), {
          return (value << shift) | (value >> (32U - shift));
        }),

        FUNCTION_INLINE(uint32_t, RotR32, (uint32_t value, unsigned int shift), {
          return (value >> shift) | (value << (32U - shift));
        }),

        FUNCTION_INLINE(uint64_t, RotL64, (uint64_t value, unsigned int shift), {
          return (value << shift) | (value >> (64U - shift));
        }),

        FUNCTION_INLINE(uint64_t, RotR64, (uint64_t value, unsigned int shift), {
          return (value >> shift) | (value << (64U - shift));
        }),

        FUNCTION_INLINE(int, HexDigitValue, (char c), {
          if (c >= '0' && c <= '9') {
            return (int)(c - '0');
          }
          if (c >= 'a' && c <= 'f') {
            return (int)(c - 'a' + 10);
          }
          if (c >= 'A' && c <= 'F') {
            return (int)(c - 'A' + 10);
          }
          return -1;
        })
    )
));

#define COSMERON_MACRO_INTERNAL_SECURITY_HASH_COMPUTE(PKG_NAME, STATE_NAME)    \
        OPERATION(Compute,                                                     \
                  (const void *data, size_t size,                              \
                   MODULE_TYPE(Security, Digest) *outDigest), {                \
          if (outDigest == NULL || (data == NULL && size > 0U)) {              \
            return STATUS_CONST(INVALID_ARGUMENT);                             \
          }                                                                    \
          MODULE_TYPE(Security, STATE_NAME) ctx;                               \
          MODULE_FUNC(Security, PKG_NAME, Init)(&ctx);                         \
          MODULE_FUNC(Security, PKG_NAME, Update)(&ctx, data, size);           \
          OPSTATUS status =                                                    \
              MODULE_FUNC(Security, PKG_NAME, Final)(&ctx, outDigest);         \
          MODULE_IFUNC(Security, SecureZero)(&ctx, sizeof(ctx));               \
          return status;                                                       \
        })

#define COSMERON_MACRO_INTERNAL_SECURITY_CRC32_TAIL(PKG_NAME, STATE_NAME)      \
        FUNCTION(uint32_t, FinalUInt32,                                        \
                 (const MODULE_TYPE(Security, STATE_NAME) *ctx), {             \
          return ctx != NULL ? ~ctx->state : 0U;                               \
        }),                                                                    \
                                                                               \
        OPERATION(Final,                                                       \
                  (const MODULE_TYPE(Security, STATE_NAME) *ctx,               \
                   MODULE_TYPE(Security, Digest) *outDigest), {                \
          if (ctx == NULL || outDigest == NULL) {                              \
            return STATUS_CONST(INVALID_ARGUMENT);                             \
          }                                                                    \
          uint8_t raw[4];                                                      \
          MODULE_IFUNC(Security, StoreBE32)(raw, ~ctx->state);                 \
          return MODULE_FUNC(Security, Digest, Set)(outDigest, raw,            \
                                                    sizeof(raw));              \
        }),                                                                    \
                                                                               \
        OPERATION(Compute,                                                     \
                  (const void *data, size_t size,                              \
                   MODULE_TYPE(Security, Digest) *outDigest), {                \
          if (outDigest == NULL || (data == NULL && size > 0U)) {              \
            return STATUS_CONST(INVALID_ARGUMENT);                             \
          }                                                                    \
          MODULE_TYPE(Security, STATE_NAME) ctx;                               \
          MODULE_FUNC(Security, PKG_NAME, Init)(&ctx);                         \
          MODULE_FUNC(Security, PKG_NAME, Update)(&ctx, data, size);           \
          return MODULE_FUNC(Security, PKG_NAME, Final)(&ctx, outDigest);      \
        }),                                                                    \
                                                                               \
        FUNCTION(uint32_t, ComputeUInt32,                                      \
                 (uint32_t previous, const void *data, size_t size), {         \
          if (data == NULL || size == 0U) {                                    \
            return previous;                                                   \
          }                                                                    \
          MODULE_TYPE(Security, STATE_NAME) ctx = {.state = ~previous};        \
          MODULE_FUNC(Security, PKG_NAME, Update)(&ctx, data, size);           \
          return ~ctx.state;                                                   \
        })

/* EOF */
