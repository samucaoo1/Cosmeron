#pragma once

#include "../Digest/Digest.h"

/* ========================================================================== */
/* Struct & Package Declaration: Security_TCRC32CState & Security_CRC32C      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    STRUCT(CRC32CState,
        FIELDS(
            uint32_t state;
        )
    ),

    PACKAGE(CRC32C,
        PROCEDURE(Init, (MODULE_TYPE(Security, CRC32CState) *ctx)),
        PROCEDURE(Update,
                  (MODULE_TYPE(Security, CRC32CState) *ctx, const void *data,
                   size_t size)),
        FUNCTION(uint32_t, FinalUInt32,
                 (const MODULE_TYPE(Security, CRC32CState) *ctx)),
        OPERATION(Final,
                  (const MODULE_TYPE(Security, CRC32CState) *ctx,
                   MODULE_TYPE(Security, Digest) *outDigest)),
        OPERATION(Compute,
                  (const void *data, size_t size,
                   MODULE_TYPE(Security, Digest) *outDigest)),
        FUNCTION(uint32_t, ComputeUInt32,
                 (uint32_t previous, const void *data, size_t size))
    )
));

#include "Impl/CRC32C.impl"

/* EOF */
