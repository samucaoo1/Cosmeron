#pragma once

#include "../Arguments/Arguments.h"

/* ========================================================================== */
/* Internal Struct & Package Declaration: CLI_Command                         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), CLI,
    ISTRUCT(Scanner,
        FIELDS(
            MODULE_TYPE(CLI, Arguments) arguments;
            const MODULE_TYPE(CLI, Command) *command;
            size_t index;
            size_t shortOffset;
            size_t positionalIndex;
            size_t depth;
            bool stopped;
        )
    ),

    PACKAGE(Command,
        OPERATION(Parse,
                  (const MODULE_TYPE(CLI, Command) *command, int argc,
                   char **argv, MODULE_TYPE(CLI, Match) *matches,
                   size_t matchCapacity, size_t *outMatchCount,
                   MODULE_TYPE(CLI, Diagnostic) *diagnostic))
    )
));

#include "Impl/Command.impl"

/* EOF */
