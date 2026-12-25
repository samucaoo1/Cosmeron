#pragma once

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"
#include "../../Chrono/Clock/Clock.h"

#if OS_POSIX || OS_WINDOWS
#include "../../Concurrency/Synchronization/Mutex.h"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(REACTOR_DISABLE_FUNCTION_TABLE) &&                                 \
    !defined(COSMERON_DISABLE_FT_Reactor)
#define COSMERON_DISABLE_FT_Reactor 1
#endif
#if defined(REACTOR_TIMERQUEUE_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Reactor_TimerQueue)
#define COSMERON_DISABLE_FT_Reactor_TimerQueue 1
#endif
#if defined(REACTOR_LOOP_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Reactor_Loop)
#define COSMERON_DISABLE_FT_Reactor_Loop 1
#endif
#if defined(REACTOR_WAKER_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Reactor_Waker)
#define COSMERON_DISABLE_FT_Reactor_Waker 1
#endif
#if defined(REACTOR_INTEGRATION_DISABLE_FUNCTION_TABLE) &&                     \
    !defined(COSMERON_DISABLE_FT_Reactor_Integration)
#define COSMERON_DISABLE_FT_Reactor_Integration 1
#endif

/* ========================================================================== */
/* Backend Selection                                                          */
/* ========================================================================== */

#if OS_LINUX && !defined(COSMERON_REACTOR_FORCE_POSIX_POLL) &&                 \
    !defined(COSMERON_REACTOR_FORCE_STUB)
#define COSMERON_MACRO_INTERNAL_REACTOR_BACKEND_EPOLL 1
#elif (OS_MAC || OS_BSD) && !defined(COSMERON_REACTOR_FORCE_POSIX_POLL) &&     \
    !defined(COSMERON_REACTOR_FORCE_STUB)
#define COSMERON_MACRO_INTERNAL_REACTOR_BACKEND_KQUEUE 1
#elif OS_POSIX && !defined(COSMERON_REACTOR_FORCE_STUB)
#define COSMERON_MACRO_INTERNAL_REACTOR_BACKEND_POSIX 1
#elif OS_WINDOWS && !defined(COSMERON_REACTOR_FORCE_STUB)
#define COSMERON_MACRO_INTERNAL_REACTOR_BACKEND_WINDOWS 1
#else
#define COSMERON_MACRO_INTERNAL_REACTOR_BACKEND_STUB 1
#endif

/* ========================================================================== */
/* X-Macro Tables                                                             */
/* ========================================================================== */

#define REACTOR_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define REACTOR_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define REACTOR_INTERNAL_CONST_GET(FIELD, ROW)                                 \
  PP_OP_CAT2(REACTOR_INTERNAL_CONST_COL_, FIELD) ROW

#define REACTOR_INTERNAL_CONST_TABLE(X)                                        \
  X((INITIAL_CAPACITY, 16))                                                    \
  X((MAX_EVENTS_BATCH, 64))                                                    \
  X((NS_PER_MS, 1000000))                                                      \
  X((MAX_POLL_TIMEOUT_MS, 2147483647))                                         \
  X((WAKEUP_DRAIN_BUF, 64))                                                    \
  X((FILE_WATCH_BATCH, 32))

#define REACTOR_INTEREST_COL_NAME(NAME, VALUE) NAME
#define REACTOR_INTEREST_COL_VALUE(NAME, VALUE) VALUE
#define REACTOR_INTEREST_GET(FIELD, ROW)                                       \
  PP_OP_CAT2(REACTOR_INTEREST_COL_, FIELD) ROW

#define REACTOR_INTEREST_TABLE(X)                                              \
  X((NONE, 0U))                                                                \
  X((READ, (1U << 0)))                                                         \
  X((WRITE, (1U << 1)))                                                        \
  X((ERROR, (1U << 2)))                                                        \
  X((HANGUP, (1U << 3)))                                                       \
  X((ONESHOT, (1U << 4)))

#define REACTOR_BACKEND_KIND_COL_NAME(NAME, VALUE) NAME
#define REACTOR_BACKEND_KIND_COL_VALUE(NAME, VALUE) VALUE
#define REACTOR_BACKEND_KIND_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(REACTOR_BACKEND_KIND_COL_, FIELD) ROW

#define REACTOR_BACKEND_KIND_TABLE(X)                                          \
  X((EPOLL, 0))                                                                \
  X((KQUEUE, 1))                                                               \
  X((POLL, 2))                                                                 \
  X((WSAPOLL, 3))                                                              \
  X((STUB, 4))

#define REACTOR_RUN_MODE_COL_NAME(NAME, VALUE) NAME
#define REACTOR_RUN_MODE_COL_VALUE(NAME, VALUE) VALUE
#define REACTOR_RUN_MODE_GET(FIELD, ROW)                                       \
  PP_OP_CAT2(REACTOR_RUN_MODE_COL_, FIELD) ROW

#define REACTOR_RUN_MODE_TABLE(X)                                              \
  X((DEFAULT, 0))                                                              \
  X((ONCE, 1))                                                                 \
  X((NOWAIT, 2))

/* ========================================================================== */
/* Shared Enums, POD Structs & Internal Constants                             */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Reactor,
    ENUM_EX(Interest, REACTOR_INTEREST_TABLE, QUALIFIED),
    ENUM_EX(BackendKind, REACTOR_BACKEND_KIND_TABLE, QUALIFIED),
    ENUM_EX(RunMode, REACTOR_RUN_MODE_TABLE, QUALIFIED),

    STRUCT(Token,
        FIELDS(
            uint64_t id;
        )
    ),

    STRUCT(IOEvent,
        FIELDS(
            uint64_t token;
            intptr_t handle;
            uint32_t events;
        )
    ),

    STRUCT(LoopStats,
        FIELDS(
            uint64_t iterations;
            uint64_t ioDispatched;
            uint64_t timersFired;
            uint64_t tasksExecuted;
            uint64_t wakeups;
        )
    ),

    STRUCT(Waker,
        FIELDS(
            intptr_t wakeHandle;
            uint32_t backendKind;
            bool valid;
        )
    ),

    INTERNAL(
        ENUM(Const, REACTOR_INTERNAL_CONST_TABLE),

        FUNCTION_INLINE(uint64_t, SpanToNs, (MODULE_TYPE(Chrono, Span) span), {
          if (span.nanoseconds <= 0) {
            return 0U;
          }
          return (uint64_t)span.nanoseconds;
        }),

        FUNCTION_INLINE(int32_t, NsDiffToTimeoutMs, (uint64_t diffNs), {
          if (diffNs == 0U) {
            return 0;
          }
          uint64_t nsPerMs = (uint64_t)CNS(Reactor, Internal, NS_PER_MS);
          uint64_t ms = (diffNs + nsPerMs - 1U) / nsPerMs;
          uint64_t maxMs = (uint64_t)CNS(Reactor, Internal, MAX_POLL_TIMEOUT_MS);
          if (ms > maxMs) {
            return (int32_t)maxMs;
          }
          return (int32_t)ms;
        })
    )
));

/* ========================================================================== */
/* Public Delegates                                                           */
/* ========================================================================== */

COSMERON_PROTECTED(DELEGATE_PROCEDURE(
    ReactorIOFn, (const MODULE_TYPE(Reactor, IOEvent) *event)));

COSMERON_PROTECTED(DELEGATE_PROCEDURE(
    ReactorTimerFn, (uint64_t timerId)));

COSMERON_PROTECTED(DELEGATE_PROCEDURE(ReactorTaskFn, ()));

/* EOF */
