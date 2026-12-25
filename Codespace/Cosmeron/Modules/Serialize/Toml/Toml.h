#pragma once

#include "../Schema/Schema.h"

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Serialize,
    PACKAGE(TomlCodec,
        OPERATION(Encode,
                  (const MODULE_TYPE(Serialize, StructSchema) *schema,
                   const void *instance, char *dst, size_t capacity,
                   size_t *outWritten)),
        OPERATION(Decode,
                  (const MODULE_TYPE(Serialize, StructSchema) *schema,
                   const char *src, size_t size, void *outInstance,
                   MODULE_TYPE(Serialize, ValidationError) *outError))
    )
));

#include "Impl/Toml.impl"

/* EOF */
