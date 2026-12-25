#pragma once

#include "../Impl/Common.inc"
#include "../../Text/View/View.h"
#include "../../Random/Entropy/Entropy.h"
#include "../../Chrono/Clock/Clock.h"

/* ========================================================================== */
/* ULIDSpec X-Macro Table                                                     */
/* ========================================================================== */

#define ENCODING_ULID_SPEC_COL_NAME(NAME, VALUE) NAME
#define ENCODING_ULID_SPEC_COL_VALUE(NAME, VALUE) VALUE
#define ENCODING_ULID_SPEC_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(ENCODING_ULID_SPEC_COL_, FIELD) ROW

#define ENCODING_ULID_SPEC_TABLE(X)                                            \
  X((BYTE_LENGTH, 16))                                                         \
  X((TEXT_LENGTH, 26))

/* ========================================================================== */
/* Struct & Package Declaration: Encoding_TULID & Encoding_ULID               */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Encoding,
    ENUM_EX(ULIDSpec, ENCODING_ULID_SPEC_TABLE, QUALIFIED),

    STRUCT(ULID,
        FIELDS(
            uint8_t bytes[MODULE_CONST(Encoding, ULIDSpec, BYTE_LENGTH)];
        )
    ),

    PACKAGE(ULID,
        OPERATION(Generate, (MODULE_TYPE(Encoding, ULID) *outUlid)),
        OPERATION(GenerateMonotonic,
                  (MODULE_TYPE(Encoding, ULID) *lastUlid,
                   MODULE_TYPE(Encoding, ULID) *outUlid)),
        OPERATION(GenerateWithTimestamp,
                  (uint64_t unixMs, const uint8_t randomBytes[10],
                   MODULE_TYPE(Encoding, ULID) *outUlid)),
        OPERATION(Parse,
                  (MODULE_TYPE(Text, View8) text,
                   MODULE_TYPE(Encoding, ULID) *outUlid)),
        OPERATION(Format,
                  (MODULE_TYPE(Encoding, ULID) ulid,
                   char *destination, size_t destinationCapacity,
                   size_t *outSize)),
        FUNCTION(uint64_t, TimestampMs, (MODULE_TYPE(Encoding, ULID) ulid)),
        COMPARISON(Compare,
                   (MODULE_TYPE(Encoding, ULID) left,
                    MODULE_TYPE(Encoding, ULID) right))
    )
));

#include "Impl/ULID.impl"

/* EOF */
