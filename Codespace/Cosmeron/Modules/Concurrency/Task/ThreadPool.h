#pragma once

#include "Executor.h"
#include "Task.h"
#include "../Atomic/Atomic.h"
#include "../Synchronization/Condition.h"
#include "../Thread/Thread.h"

/* ========================================================================== */
/* Object Declaration: Concurrency_TThreadPool                                */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(ThreadPool,
        FIELDS(
            MODULE_TYPE(Concurrency, Thread) *threads;
            MODULE_TYPE(Concurrency, Task) *queue;
            size_t threadCount;
            size_t queueCapacity;
            size_t queueHead;
            size_t queueSize;
            MODULE_TYPE(Concurrency, AtomicBool) stopping;
            bool initialized;
            MODULE_TYPE(Concurrency, Mutex) mutex;
            MODULE_TYPE(Concurrency, Condition) hasWork;
            MODULE_TYPE(Concurrency, Condition) hasSpace;
        ),
        OPERATION(Create,
                  (MODULE_TYPE(Concurrency, Thread) *threads,
                   size_t threadCount,
                   MODULE_TYPE(Concurrency, Task) *queue,
                   size_t queueCapacity)),
        OPERATION(Submit, (MODULE_TYPE(Concurrency, Task) task)),
        OPERATION(TrySubmit,
                  (MODULE_TYPE(Concurrency, Task) task, bool *outSubmitted)),
        FUNCTION(MODULE_TYPE(Concurrency, Executor), AsExecutor, ()),
        OPERATION(Shutdown, ()),
        OPERATION(Destroy, ())
    )
));

#include "Impl/ThreadPool.impl"

/* EOF */
