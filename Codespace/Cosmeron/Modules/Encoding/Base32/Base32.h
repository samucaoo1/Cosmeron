#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Base32Variant X-Macro Table (RFC 4648 & Crockford)                         */
/* ========================================================================== */

#define ENCODING_BASE32_VARIANT_COL_NAME(NAME, VALUE) NAME
#define ENCODING_BASE32_VARIANT_COL_VALUE(NAME, VALUE) VALUE
#define ENCODING_BASE32_VARIANT_GET(FIELD, ROW)                                \
  PP_OP_CAT2(ENCODING_BASE32_VARIANT_COL_, FIELD) ROW

#define ENCODING_BASE32_VARIANT_TABLE(X)                                       \
  X((STANDARD, 0))                                                             \
  X((STANDARD_NO_PAD, 1))                                                      \
  X((HEX, 2))                                                                  \
  X((HEX_NO_PAD, 3))                                                           \
  X((CROCKFORD, 4))

/* ========================================================================== */
/* Package Declaration: Encoding_Base32                                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Encoding,
    ENUM_EX(Base32Variant, ENCODING_BASE32_VARIANT_TABLE, QUALIFIED),

    PACKAGE(Base32,
        OPERATION(EncodedSize,
                  (MODULE_ENUM(Encoding, Base32Variant) variant,
                   size_t inputSize, size_t *outSize)),
        OPERATION(DecodedBound, (size_t inputSize, size_t *outBound)),
        OPERATION(Encode,
                  (MODULE_ENUM(Encoding, Base32Variant) variant,
                   const void *source, size_t sourceSize,
                   char *destination, size_t destinationCapacity,
                   size_t *outSize)),
        OPERATION(Decode,
                  (MODULE_ENUM(Encoding, Base32Variant) variant,
                   const char *source, size_t sourceSize,
                   void *destination, size_t destinationCapacity,
                   size_t *outSize)),
        PREDICATE(IsValid,
                  (MODULE_ENUM(Encoding, Base32Variant) variant,
                   const char *source, size_t sourceSize))
    )
));

#include "Impl/Base32.impl"

/* EOF */
