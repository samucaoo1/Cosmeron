#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Internal Timer Heap Entry                                                  */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Reactor,
    ISTRUCT(TimerEntry,
        FIELDS(
            uint64_t id;
            uint64_t deadlineNs;
            uint64_t intervalNs;
            TDELEGATE(ReactorTimerFn) callback;
            bool repeating;
            bool cancelled;
        )
    ),

    OBJECT(TimerQueue,
        FIELDS(
            MODULE_ITYPE(Reactor, TimerEntry) *heap;
            size_t count;
            size_t capacity;
            uint64_t nextId;
            size_t activeCount;
        ),
        OPERATION(Create, ()),
        PROCEDURE(Destroy, ()),
        OPERATION(AddAfter,
                  (MODULE_TYPE(Chrono, Span) delay,
                   TDELEGATE(ReactorTimerFn) callback, uint64_t *outId)),
        OPERATION(AddInterval,
                  (MODULE_TYPE(Chrono, Span) interval,
                   TDELEGATE(ReactorTimerFn) callback, uint64_t *outId)),
        OPERATION(Cancel, (uint64_t timerId)),
        CONST_OPERATION(NextTimeoutMs,
                        (MODULE_TYPE(Chrono, ClockPoint) now,
                         int32_t *outTimeoutMs)),
        OPERATION(FireDue,
                  (MODULE_TYPE(Chrono, ClockPoint) now, size_t *outFired)),
        CONST_FUNCTION_INLINE(size_t, ActiveCount, (), {
          return self != NULL ? self->activeCount : 0U;
        })
    )
));

#include "Impl/Timer.impl"

/* EOF */
