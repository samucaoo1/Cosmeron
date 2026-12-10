#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Delegate, Struct & Package Declaration: Concurrency_TTask                  */
/* ========================================================================== */

COSMERON_PROTECTED(DELEGATE_PROCEDURE(ConcurrencyTask, ()));

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    STRUCT(Task,
        FIELDS(
            TDELEGATE(ConcurrencyTask) work;
        )
    ),

    PACKAGE(Task,
        PREDICATE(IsValid, (const MODULE_TYPE(Concurrency, Task) *task)),
        OPERATION(Run, (const MODULE_TYPE(Concurrency, Task) *task))
    )
));

#include "Impl/Task.impl"

/* EOF */
