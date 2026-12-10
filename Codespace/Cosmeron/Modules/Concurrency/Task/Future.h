#pragma once

#include "Task.h"
#include "../Atomic/Atomic.h"
#include "../Synchronization/Condition.h"

/* ========================================================================== */
/* Delegate, Object, Struct & Package Declaration: Concurrency_TFuture        */
/* ========================================================================== */

COSMERON_PROTECTED(DELEGATE_OPERATION(
    ConcurrencyFutureWork, (void **outResult)));

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(Future,
        FIELDS(
            MODULE_TYPE(Concurrency, Mutex) mutex;
            MODULE_TYPE(Concurrency, Condition) condition;
            void *result;
            OPSTATUS status;
            MODULE_TYPE(Concurrency, AtomicBool) ready;
            bool initialized;
        ),
        OPERATION(Create, ()),
        OPERATION(Destroy, ()),
        CONST_PREDICATE(IsReady, ()),
        OPERATION(Complete, (void *result, OPSTATUS resultStatus)),
        OPERATION(Wait, ()),
        OPERATION(WaitFor, (MODULE_TYPE(Chrono, Span) timeout)),
        OPERATION(Get, (void **outResult, OPSTATUS *outStatus))
    ),

    STRUCT(FutureTask,
        FIELDS(
            MODULE_TYPE(Concurrency, Future) *future;
            TDELEGATE(ConcurrencyFutureWork) work;
        )
    ),

    PACKAGE(FutureTask,
        OPERATION(Bind,
                  (MODULE_TYPE(Concurrency, FutureTask) *futureTask,
                   MODULE_TYPE(Concurrency, Future) *future,
                   TDELEGATE(ConcurrencyFutureWork) work,
                   MODULE_TYPE(Concurrency, Task) *outTask))
    )
));

#include "Impl/Future.impl"

/* EOF */
