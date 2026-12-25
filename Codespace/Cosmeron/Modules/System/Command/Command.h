#pragma once

#include "../Process/Process.h"

/* ========================================================================== */
/* Pure POD Struct & Package Declaration: System_TCommandCapture & Command    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), System,
    STRUCT(CommandCapture,
        FIELDS(
            char *stdoutBuffer;
            size_t stdoutCapacity;
            size_t stdoutLength;
            char *stderrBuffer;
            size_t stderrCapacity;
            size_t stderrLength;
            bool stdoutTruncated;
            bool stderrTruncated;
        )
    ),

    PACKAGE(Command,
        OPERATION(Run,
                  (const MODULE_TYPE(System, ProcessOptions) *options,
                   uint64_t timeoutMs,
                   MODULE_TYPE(System, ProcessExit) *outExit)),
        OPERATION(Capture,
                  (const MODULE_TYPE(System, ProcessOptions) *options,
                   uint64_t timeoutMs,
                   MODULE_TYPE(System, CommandCapture) *ioCapture,
                   MODULE_TYPE(System, ProcessExit) *outExit))
    )
));

#include "Impl/Command.impl"

/* EOF */
