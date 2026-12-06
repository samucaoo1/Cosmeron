#pragma once

#include "../Digest/Digest.h"

/* ========================================================================== */
/* Struct & Package Declaration: Security_TAdler32State & Security_Adler32    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    STRUCT(Adler32State,
        FIELDS(
            uint32_t a;
            uint32_t b;
        )
    ),

    PACKAGE(Adler32,
        PROCEDURE(Init, (MODULE_TYPE(Security, Adler32State) *ctx)),
        PROCEDURE(Update,
                  (MODULE_TYPE(Security, Adler32State) *ctx, const void *data,
                   size_t size)),
        FUNCTION(uint32_t, FinalUInt32,
                 (const MODULE_TYPE(Security, Adler32State) *ctx)),
        OPERATION(Final,
                  (const MODULE_TYPE(Security, Adler32State) *ctx,
                   MODULE_TYPE(Security, Digest) *outDigest)),
        OPERATION(Compute,
                  (const void *data, size_t size,
                   MODULE_TYPE(Security, Digest) *outDigest)),
        FUNCTION(uint32_t, ComputeUInt32,
                 (uint32_t previous, const void *data, size_t size))
    )
));

#include "Impl/Adler32.impl"

/* EOF */
