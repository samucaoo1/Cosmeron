#pragma once

#include "../Command/Command.h"

/* ========================================================================== */
/* Package Declaration: CLI_Help                                              */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), CLI,
    PACKAGE(Help,
        OPERATION(Write,
                  (const MODULE_TYPE(CLI, Command) *command, char *buffer,
                   size_t capacity, size_t *outSize))
    )
));

#include "Impl/Help.impl"

/* EOF */
