#pragma once

#include "../Record/Record.h"

/* ========================================================================== */
/* Package Declaration: Logging_Format                                        */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Logging,
    PACKAGE(Format,
        OPERATION(Text,
                  (const MODULE_TYPE(Logging, Record) *record, uint32_t flags,
                   char *buffer, size_t capacity, size_t *outSize)),
        OPERATION(JSON,
                  (const MODULE_TYPE(Logging, Record) *record, char *buffer,
                   size_t capacity, size_t *outSize))
    )
));

#include "Impl/Format.impl"

/* EOF */
