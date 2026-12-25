#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Base64Variant X-Macro Table (RFC 4648)                                     */
/* ========================================================================== */

#define ENCODING_BASE64_VARIANT_COL_NAME(NAME, VALUE) NAME
#define ENCODING_BASE64_VARIANT_COL_VALUE(NAME, VALUE) VALUE
#define ENCODING_BASE64_VARIANT_GET(FIELD, ROW)                                \
  PP_OP_CAT2(ENCODING_BASE64_VARIANT_COL_, FIELD) ROW

#define ENCODING_BASE64_VARIANT_TABLE(X)                                       \
  X((STANDARD, 0))                                                             \
  X((STANDARD_NO_PAD, 1))                                                      \
  X((URL, 2))                                                                  \
  X((URL_NO_PAD, 3))

/* ========================================================================== */
/* Package Declaration: Encoding_Base64                                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Encoding,
    ENUM_EX(Base64Variant, ENCODING_BASE64_VARIANT_TABLE, QUALIFIED),

    PACKAGE(Base64,
        OPERATION(EncodedSize,
                  (MODULE_ENUM(Encoding, Base64Variant) variant,
                   size_t inputSize, size_t *outSize)),
        OPERATION(DecodedBound, (size_t inputSize, size_t *outBound)),
        OPERATION(Encode,
                  (MODULE_ENUM(Encoding, Base64Variant) variant,
                   const void *source, size_t sourceSize,
                   char *destination, size_t destinationCapacity,
                   size_t *outSize)),
        OPERATION(Decode,
                  (MODULE_ENUM(Encoding, Base64Variant) variant,
                   const char *source, size_t sourceSize,
                   void *destination, size_t destinationCapacity,
                   size_t *outSize)),
        PREDICATE(IsValid,
                  (MODULE_ENUM(Encoding, Base64Variant) variant,
                   const char *source, size_t sourceSize))
    )
));

#include "Impl/Base64.impl"

/* EOF */
