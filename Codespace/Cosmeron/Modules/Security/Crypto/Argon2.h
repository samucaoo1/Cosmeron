#pragma once

#include "../Digest/Digest.h"
#include "../../../Core/Memory/Alloc.h"

/* ========================================================================== */
/* Argon2Variant X-Macro Table (RFC 9106)                                     */
/* ========================================================================== */

#define SECURITY_ARGON2_VARIANT_COL_NAME(NAME, VALUE) NAME
#define SECURITY_ARGON2_VARIANT_COL_VALUE(NAME, VALUE) VALUE
#define SECURITY_ARGON2_VARIANT_GET(FIELD, ROW)                                \
  PP_OP_CAT2(SECURITY_ARGON2_VARIANT_COL_, FIELD) ROW

#define SECURITY_ARGON2_VARIANT_TABLE(X)                                       \
  X((D, 0))                                                                    \
  X((I, 1))                                                                    \
  X((ID, 2))

/* ========================================================================== */
/* Struct & Package Declaration: Security_Argon2                              */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    ENUM_EX(Argon2Variant, SECURITY_ARGON2_VARIANT_TABLE, QUALIFIED),

    STRUCT(Argon2Params,
        FIELDS(
            MODULE_ENUM(Security, Argon2Variant) variant;
            uint32_t memoryKiB;
            uint32_t iterations;
            uint32_t parallelism;
        )
    ),

    PACKAGE(Argon2,
        OPERATION(Derive,
                  (const MODULE_TYPE(Security, Argon2Params) *params,
                   const void *password, size_t passwordSize, const void *salt,
                   size_t saltSize, void *outKey, size_t outKeySize)),
        OPERATION(DeriveEx,
                  (const MODULE_TYPE(Security, Argon2Params) *params,
                   const void *password, size_t passwordSize, const void *salt,
                   size_t saltSize, const void *secret, size_t secretSize,
                   const void *associatedData, size_t associatedDataSize,
                   void *outKey, size_t outKeySize))
    )
));

#include "Impl/Argon2.impl"

/* EOF */
