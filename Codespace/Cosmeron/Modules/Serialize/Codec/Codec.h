#pragma once

#include "../Schema/Schema.h"
#include "../Json/Json.h"
#include "../Toml/Toml.h"
#include "../Yaml/Yaml.h"
#include "../Binary/Binary.h"

/* ========================================================================== */
/* Format X-Macro Table (Row-Tuple Pattern)                                   */
/* ========================================================================== */

#define SERIALIZE_FORMAT_COL_NAME(NAME, VALUE) NAME
#define SERIALIZE_FORMAT_COL_VALUE(NAME, VALUE) VALUE
#define SERIALIZE_FORMAT_GET(FIELD, ROW)                                       \
  PP_OP_CAT2(SERIALIZE_FORMAT_COL_, FIELD) ROW

#define SERIALIZE_FORMAT_TABLE(X)                                              \
  X((JSON, 0))                                                                 \
  X((TOML, 1))                                                                 \
  X((YAML, 2))                                                                 \
  X((CBOR, 3))                                                                 \
  X((BINARY, 4))

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Serialize,
    ENUM_EX(Format, SERIALIZE_FORMAT_TABLE, QUALIFIED),

    STRUCT(CodecOptions,
        FIELDS(
            bool validateOnDecode;
            bool pretty;
        )
    ),

    PACKAGE(Codec,
        OPERATION(Encode,
                  (MODULE_ENUM(Serialize, Format) format,
                   const MODULE_TYPE(Serialize, StructSchema) *schema,
                   const void *instance, uint8_t *dst, size_t capacity,
                   size_t *outWritten)),
        OPERATION(Decode,
                  (MODULE_ENUM(Serialize, Format) format,
                   const MODULE_TYPE(Serialize, StructSchema) *schema,
                   const uint8_t *src, size_t size, void *outInstance,
                   const MODULE_TYPE(Serialize, CodecOptions) *options,
                   MODULE_TYPE(Serialize, ValidationError) *outError))
    )
));

#include "Impl/Codec.impl"

/* EOF */
