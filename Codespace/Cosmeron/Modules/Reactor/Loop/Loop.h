#pragma once

#include "../Timer/Timer.h"

/* ========================================================================== */
/* Internal Loop Structures Required by Backends                              */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Reactor,
    ISTRUCT(IOSlot,
        FIELDS(
            uint64_t token;
            intptr_t handle;
            uint32_t interests;
            TDELEGATE(ReactorIOFn) callback;
            bool active;
            bool pendingRemove;
        )
    ),

    ISTRUCT(BackendReady,
        FIELDS(
            intptr_t handle;
            uint64_t token;
            uint32_t events;
            bool isWakeup;
        )
    )
));

/* ========================================================================== */
/* Platform Backend Selection                                                 */
/* ========================================================================== */

#if defined(COSMERON_MACRO_INTERNAL_REACTOR_BACKEND_EPOLL)
#include "../Impl/BackendEpoll.inc"
#elif defined(COSMERON_MACRO_INTERNAL_REACTOR_BACKEND_KQUEUE)
#include "../Impl/BackendKqueue.inc"
#elif defined(COSMERON_MACRO_INTERNAL_REACTOR_BACKEND_POSIX)
#include "../Impl/BackendPosix.inc"
#elif defined(COSMERON_MACRO_INTERNAL_REACTOR_BACKEND_WINDOWS)
#include "../Impl/BackendWindows.inc"
#else
#include "../Impl/BackendStub.inc"
#endif

/* ========================================================================== */
/* Platform-Specific Task Lock Wrapper (No Directives Inside Macro Args)      */
/* ========================================================================== */

#if OS_POSIX || OS_WINDOWS
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Reactor,
    ISTRUCT(TaskLock,
        FIELDS(
            MODULE_TYPE(Concurrency, Mutex) mutex;
        )
    )
));
#else
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Reactor,
    ISTRUCT(TaskLock,
        FIELDS(
            int unused;
        )
    )
));
#endif

/* ========================================================================== */
/* Waker Package & Loop Object Declaration                                    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Reactor,
    PACKAGE(Waker,
        OPERATION(Wake, (const MODULE_TYPE(Reactor, Waker) *waker))
    ),

    OBJECT(Loop,
        FIELDS(
            MODULE_ITYPE(Reactor, BackendState) backend;
            MODULE_TYPE(Reactor, TimerQueue) timers;
            MODULE_ITYPE(Reactor, IOSlot) *slots;
            size_t slotCount;
            size_t slotCapacity;
            size_t activeIoCount;
            uint64_t nextToken;
            TDELEGATE(ReactorTaskFn) *tasks;
            size_t taskCount;
            size_t taskCapacity;
            MODULE_ITYPE(Reactor, TaskLock) taskLock;
            MODULE_TYPE(Reactor, LoopStats) stats;
            bool created;
            bool running;
            bool stopRequested;
            bool inDispatch;
        ),

        OPERATION(Create, ()),
        PROCEDURE(Destroy, ()),
        CONST_FUNCTION(MODULE_ENUM(Reactor, BackendKind), Backend, ()),
        CONST_PREDICATE_INLINE(IsRunning, (), {
          return self != NULL && self->running;
        }),
        CONST_OPERATION(Stats, (MODULE_TYPE(Reactor, LoopStats) *outStats)),
        OPERATION(AddHandle,
                  (intptr_t handle, uint32_t interests,
                   TDELEGATE(ReactorIOFn) callback, uint64_t *outToken)),
        OPERATION(ModifyHandle, (uint64_t token, uint32_t interests)),
        OPERATION(RemoveHandle, (uint64_t token)),
        OPERATION(AddTimer,
                  (MODULE_TYPE(Chrono, Span) delay,
                   TDELEGATE(ReactorTimerFn) callback, uint64_t *outTimerId)),
        OPERATION(AddInterval,
                  (MODULE_TYPE(Chrono, Span) interval,
                   TDELEGATE(ReactorTimerFn) callback, uint64_t *outTimerId)),
        OPERATION(CancelTimer, (uint64_t timerId)),
        CONST_OPERATION(GetWaker, (MODULE_TYPE(Reactor, Waker) *outWaker)),
        OPERATION(Wake, ()),
        OPERATION(Post, (TDELEGATE(ReactorTaskFn) task)),
        OPERATION(Run, (MODULE_ENUM(Reactor, RunMode) mode)),
        OPERATION(RunWithTimeout,
                  (MODULE_TYPE(Chrono, Span) timeout, size_t *outEvents)),
        PROCEDURE(Stop, ())
    )
));

#include "Impl/Loop.impl"

/* EOF */
