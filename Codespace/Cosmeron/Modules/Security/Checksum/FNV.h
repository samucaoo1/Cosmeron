#pragma once

#include "../Digest/Digest.h"

/* ========================================================================== */
/* Structs & Package Declaration: Security_FNV                                */
/* ========================================================================== */

#define COSMERON_MACRO_INTERNAL_SECURITY_FNV_SPACE_DECL(                       \
    SPACE_NAME, STATE_NAME, INT_TYPE, WIDTH_SUFFIX)                            \
        SPACE(SPACE_NAME,                                                      \
            PROCEDURE(Init, (MODULE_TYPE(Security, STATE_NAME) *ctx)),         \
            PROCEDURE(Update,                                                  \
                      (MODULE_TYPE(Security, STATE_NAME) *ctx,                 \
                       const void *data, size_t size)),                        \
            FUNCTION(INT_TYPE, PP_OP_CAT2(FinalUInt, WIDTH_SUFFIX),            \
                     (const MODULE_TYPE(Security, STATE_NAME) *ctx)),          \
            OPERATION(Final,                                                   \
                      (const MODULE_TYPE(Security, STATE_NAME) *ctx,           \
                       MODULE_TYPE(Security, Digest) *outDigest)),             \
            OPERATION(Compute,                                                 \
                      (const void *data, size_t size,                          \
                       MODULE_TYPE(Security, Digest) *outDigest)),             \
            FUNCTION(INT_TYPE, PP_OP_CAT2(ComputeUInt, WIDTH_SUFFIX),          \
                     (INT_TYPE previous, const void *data, size_t size))       \
        )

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
        COSMERON_MACRO_INTERNAL_SECURITY_FNV_SPACE_DECL(
            V1_32, FNV32State, uint32_t, 32),
        COSMERON_MACRO_INTERNAL_SECURITY_FNV_SPACE_DECL(
            V1a_32, FNV32State, uint32_t, 32),
        COSMERON_MACRO_INTERNAL_SECURITY_FNV_SPACE_DECL(
            V1_64, FNV64State, uint64_t, 64),
        COSMERON_MACRO_INTERNAL_SECURITY_FNV_SPACE_DECL(
            V1a_64, FNV64State, uint64_t, 64)
    )
));

#undef COSMERON_MACRO_INTERNAL_SECURITY_FNV_SPACE_DECL

#include "Impl/FNV.impl"

/* EOF */
