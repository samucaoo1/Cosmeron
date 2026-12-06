#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Security_ConstantTime                                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Security,
    PACKAGE(ConstantTime,
        PROCEDURE(Zero, (void *ptr, size_t size)),
        PREDICATE(Equal, (const void *left, const void *right, size_t size))
    )
));

#include "Impl/ConstantTime.impl"

/* EOF */
