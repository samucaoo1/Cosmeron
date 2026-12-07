#pragma once

#include "../Digest/Digest.h"

/* ========================================================================== */
/* Structs & Package Declaration: Security_FNV                                */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    STRUCT(FNV32State,
        FIELDS(
            uint32_t state;
        )
    ),

    STRUCT(FNV64State,
        FIELDS(
            uint64_t state;
        )
    ),

    PACKAGE(FNV,
        SPACE(V1_32,
            PROCEDURE(Init, (MODULE_TYPE(Security, FNV32State) *ctx)),
            PROCEDURE(Update,
                      (MODULE_TYPE(Security, FNV32State) *ctx, const void *data,
                       size_t size)),
            FUNCTION(uint32_t, FinalUInt32,
                     (const MODULE_TYPE(Security, FNV32State) *ctx)),
            OPERATION(Final,
                      (const MODULE_TYPE(Security, FNV32State) *ctx,
                       MODULE_TYPE(Security, Digest) *outDigest)),
            OPERATION(Compute,
                      (const void *data, size_t size,
                       MODULE_TYPE(Security, Digest) *outDigest)),
            FUNCTION(uint32_t, ComputeUInt32,
                     (uint32_t previous, const void *data, size_t size))
        ),

        SPACE(V1a_32,
            PROCEDURE(Init, (MODULE_TYPE(Security, FNV32State) *ctx)),
            PROCEDURE(Update,
                      (MODULE_TYPE(Security, FNV32State) *ctx, const void *data,
                       size_t size)),
            FUNCTION(uint32_t, FinalUInt32,
                     (const MODULE_TYPE(Security, FNV32State) *ctx)),
            OPERATION(Final,
                      (const MODULE_TYPE(Security, FNV32State) *ctx,
                       MODULE_TYPE(Security, Digest) *outDigest)),
            OPERATION(Compute,
                      (const void *data, size_t size,
                       MODULE_TYPE(Security, Digest) *outDigest)),
            FUNCTION(uint32_t, ComputeUInt32,
                     (uint32_t previous, const void *data, size_t size))
        ),

        SPACE(V1_64,
            PROCEDURE(Init, (MODULE_TYPE(Security, FNV64State) *ctx)),
            PROCEDURE(Update,
                      (MODULE_TYPE(Security, FNV64State) *ctx, const void *data,
                       size_t size)),
            FUNCTION(uint64_t, FinalUInt64,
                     (const MODULE_TYPE(Security, FNV64State) *ctx)),
            OPERATION(Final,
                      (const MODULE_TYPE(Security, FNV64State) *ctx,
                       MODULE_TYPE(Security, Digest) *outDigest)),
            OPERATION(Compute,
                      (const void *data, size_t size,
                       MODULE_TYPE(Security, Digest) *outDigest)),
            FUNCTION(uint64_t, ComputeUInt64,
                     (uint64_t previous, const void *data, size_t size))
        ),

        SPACE(V1a_64,
            PROCEDURE(Init, (MODULE_TYPE(Security, FNV64State) *ctx)),
            PROCEDURE(Update,
                      (MODULE_TYPE(Security, FNV64State) *ctx, const void *data,
                       size_t size)),
            FUNCTION(uint64_t, FinalUInt64,
                     (const MODULE_TYPE(Security, FNV64State) *ctx)),
            OPERATION(Final,
                      (const MODULE_TYPE(Security, FNV64State) *ctx,
                       MODULE_TYPE(Security, Digest) *outDigest)),
            OPERATION(Compute,
                      (const void *data, size_t size,
                       MODULE_TYPE(Security, Digest) *outDigest)),
            FUNCTION(uint64_t, ComputeUInt64,
                     (uint64_t previous, const void *data, size_t size))
        )
    )
));

#include "Impl/FNV.impl"

/* EOF */
