#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Object Declaration: IPC_NamedSemaphore                                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), IPC,
    OBJECT(NamedSemaphore,
        FIELDS(
            void *handle;
            char osName[MODULE_CONST(IPC, Internal, MAX_OS_NAME_BYTES)];
            bool open;
        ),
        OPERATION(Create, (const char *name, uint32_t initialValue)),
        OPERATION(Open, (const char *name)),
        OPERATION(Wait, ()),
        OPERATION(TryWait, ()),
        OPERATION(WaitFor, (MODULE_TYPE(Chrono, Span) timeout)),
        OPERATION(Post, ()),
        PROCEDURE(Close, ()),
        OPERATION(Unlink, (const char *name))
    )
));

#include "Impl/Semaphore.impl"

/* EOF */
