#pragma once

#include "Task.h"

/* ========================================================================== */
/* Delegate, Struct & Package Declaration: Concurrency_TExecutor              */
/* ========================================================================== */

COSMERON_PROTECTED(DELEGATE_OPERATION(
    ConcurrencyExecutorSubmit, (MODULE_TYPE(Concurrency, Task) task)));

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    STRUCT(Executor,
        FIELDS(
            TDELEGATE(ConcurrencyExecutorSubmit) submit;
        )
    ),

    PACKAGE(Executor,
        OPERATION(Submit,
                  (const MODULE_TYPE(Concurrency, Executor) *executor,
                   MODULE_TYPE(Concurrency, Task) task)),
        OPERATION(RunInline, (MODULE_TYPE(Concurrency, Task) task))
    )
));

#include "Impl/Executor.impl"

/* EOF */
