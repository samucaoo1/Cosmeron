#pragma once

#include "HMAC.h"

/* ========================================================================== */
/* Package Declaration: Security_HKDF                                         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    PACKAGE(HKDF,
        SPACE(SHA256,
            OPERATION(Extract,
                      (const void *salt, size_t saltSize, const void *ikm,
                       size_t ikmSize,
                       MODULE_TYPE(Security, Digest) *outPrk)),
            OPERATION(Expand,
                      (const void *prk, size_t prkSize, const void *info,
                       size_t infoSize, void *outOkm, size_t okmSize)),
            OPERATION(Derive,
                      (const void *salt, size_t saltSize, const void *ikm,
                       size_t ikmSize, const void *info, size_t infoSize,
                       void *outOkm, size_t okmSize))
        )
    )
));

#include "Impl/HKDF.impl"

/* EOF */
