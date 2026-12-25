#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* HexCase X-Macro Table                                                      */
/* ========================================================================== */

#define ENCODING_HEX_CASE_COL_NAME(NAME, VALUE) NAME
#define ENCODING_HEX_CASE_COL_VALUE(NAME, VALUE) VALUE
#define ENCODING_HEX_CASE_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(ENCODING_HEX_CASE_COL_, FIELD) ROW

#define ENCODING_HEX_CASE_TABLE(X)                                             \
  X((LOWER, 0))                                                                \
  X((UPPER, 1))

/* ========================================================================== */
/* Package Declaration: Encoding_Hex                                          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Encoding,
    ENUM_EX(HexCase, ENCODING_HEX_CASE_TABLE, QUALIFIED),

    PACKAGE(Hex,
        OPERATION(EncodedSize, (size_t inputSize, size_t *outSize)),
        OPERATION(DecodedSize, (size_t inputSize, size_t *outSize)),
        OPERATION(Encode,
                  (const void *source, size_t sourceSize,
                   MODULE_ENUM(Encoding, HexCase) letterCase,
                   char *destination, size_t destinationCapacity,
                   size_t *outSize)),
        OPERATION(Decode,
                  (const char *source, size_t sourceSize,
                   void *destination, size_t destinationCapacity,
                   size_t *outSize)),
        PREDICATE(IsValid, (const char *source, size_t sourceSize))
    )
));

#include "Impl/Hex.impl"

/* EOF */
