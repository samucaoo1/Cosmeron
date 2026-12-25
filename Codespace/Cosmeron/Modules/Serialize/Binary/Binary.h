#pragma once

#include "../Schema/Schema.h"

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Serialize,
    PACKAGE(BinaryCodec,
        OPERATION(EncodeCbor,
                  (const MODULE_TYPE(Serialize, StructSchema) *schema,
                   const void *instance, uint8_t *dst, size_t capacity,
                   size_t *outWritten)),
        OPERATION(DecodeCbor,
                  (const MODULE_TYPE(Serialize, StructSchema) *schema,
                   const uint8_t *src, size_t size, void *outInstance,
                   MODULE_TYPE(Serialize, ValidationError) *outError)),
        OPERATION(Encode,
                  (const MODULE_TYPE(Serialize, StructSchema) *schema,
                   const void *instance, uint8_t *dst, size_t capacity,
                   size_t *outWritten)),
        OPERATION(Decode,
                  (const MODULE_TYPE(Serialize, StructSchema) *schema,
                   const uint8_t *src, size_t size, void *outInstance,
                   MODULE_TYPE(Serialize, ValidationError) *outError))
    )
));

#include "Impl/Binary.impl"

/* EOF */
