#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* DigestLimit X-Macro Table                                                  */
/* ========================================================================== */

#define SECURITY_DIGEST_LIMIT_COL_NAME(NAME, VALUE) NAME
#define SECURITY_DIGEST_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define SECURITY_DIGEST_LIMIT_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(SECURITY_DIGEST_LIMIT_COL_, FIELD) ROW

#define SECURITY_DIGEST_LIMIT_TABLE(X)                                         \
  X((MAX_BYTES, 64))                                                           \
  X((MAX_HEX_LENGTH, 129))

/* ========================================================================== */
/* Object Declaration: Security_TDigest                                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    ENUM_EX(DigestLimit, SECURITY_DIGEST_LIMIT_TABLE, QUALIFIED),

    OBJECT(Digest,
        FIELDS(
            uint8_t bytes[MODULE_CONST(Security, DigestLimit, MAX_BYTES)];
            size_t length;
        ),
        OPERATION(Set, (const void *bytes, size_t length)),
        PROCEDURE(Clear, ()),
        CONST_OPERATION(ToHex, (char *dest, size_t capacity, bool uppercase)),
        OPERATION(FromHex, (const char *hex)),
        CONST_OPERATION(ToUInt32, (uint32_t *outValue)),
        CONST_OPERATION(ToUInt64, (uint64_t *outValue)),
        CONST_FUNCTION_INLINE(const uint8_t *, Bytes, (), {
          return self != NULL ? self->bytes : NULL;
        }),
        CONST_FUNCTION_INLINE(size_t, Length, (), {
          return self != NULL ? self->length : 0U;
        }),
        CONST_PREDICATE(Equal, (const MODULE_TYPE(Security, Digest) *other)),
        CONST_COMPARISON(Compare, (const MODULE_TYPE(Security, Digest) *other))
    )
));

#include "Impl/Digest.impl"

/* EOF */
