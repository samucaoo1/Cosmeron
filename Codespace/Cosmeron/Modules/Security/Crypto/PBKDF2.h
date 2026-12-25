#pragma once

#include "HMAC.h"

/* ========================================================================== */
/* Package Declaration: Security_PBKDF2 (RFC 2898 / RFC 8018)                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    PACKAGE(PBKDF2,
        OPERATION(SHA256,
                  (const void *password, size_t passwordSize, const void *salt,
                   size_t saltSize, uint32_t iterations, void *outKey,
                   size_t outKeySize)),
        OPERATION(SHA512,
                  (const void *password, size_t passwordSize, const void *salt,
                   size_t saltSize, uint32_t iterations, void *outKey,
                   size_t outKeySize))
    )
));

#include "Impl/PBKDF2.impl"

/* EOF */
