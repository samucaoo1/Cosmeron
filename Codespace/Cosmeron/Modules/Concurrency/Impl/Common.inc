#pragma once

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(CONCURRENCY_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_Concurrency)
#define COSMERON_DISABLE_FT_Concurrency 1
#endif

#if defined(CONCURRENCY_ATOMIC_U32_DISABLE_FUNCTION_TABLE) &&                  \
    !defined(COSMERON_DISABLE_FT_Concurrency_AtomicU32)
#define COSMERON_DISABLE_FT_Concurrency_AtomicU32 1
#endif
#if defined(CONCURRENCY_ATOMIC_U64_DISABLE_FUNCTION_TABLE) &&                  \
    !defined(COSMERON_DISABLE_FT_Concurrency_AtomicU64)
#define COSMERON_DISABLE_FT_Concurrency_AtomicU64 1
#endif
#if defined(CONCURRENCY_ATOMIC_PTR_DISABLE_FUNCTION_TABLE) &&                  \
    !defined(COSMERON_DISABLE_FT_Concurrency_AtomicPtr)
#define COSMERON_DISABLE_FT_Concurrency_AtomicPtr 1
#endif
#if defined(CONCURRENCY_ATOMIC_BOOL_DISABLE_FUNCTION_TABLE) &&                 \
    !defined(COSMERON_DISABLE_FT_Concurrency_AtomicBool)
#define COSMERON_DISABLE_FT_Concurrency_AtomicBool 1
#endif
#if defined(CONCURRENCY_ATOMIC_FENCE_DISABLE_FUNCTION_TABLE) &&                \
    !defined(COSMERON_DISABLE_FT_Concurrency_AtomicFence)
#define COSMERON_DISABLE_FT_Concurrency_AtomicFence 1
#endif
#if defined(CONCURRENCY_SPIN_LOCK_DISABLE_FUNCTION_TABLE) &&                   \
    !defined(COSMERON_DISABLE_FT_Concurrency_SpinLock)
#define COSMERON_DISABLE_FT_Concurrency_SpinLock 1
#endif
#if defined(CONCURRENCY_LATCH_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Concurrency_Latch)
#define COSMERON_DISABLE_FT_Concurrency_Latch 1
#endif
#if defined(CONCURRENCY_COROUTINE_DISABLE_FUNCTION_TABLE) &&                   \
    !defined(COSMERON_DISABLE_FT_Concurrency_Coroutine)
#define COSMERON_DISABLE_FT_Concurrency_Coroutine 1
#endif
#if defined(CONCURRENCY_TASK_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Concurrency_Task)
#define COSMERON_DISABLE_FT_Concurrency_Task 1
#endif
#if defined(CONCURRENCY_EXECUTOR_DISABLE_FUNCTION_TABLE) &&                    \
    !defined(COSMERON_DISABLE_FT_Concurrency_Executor)
#define COSMERON_DISABLE_FT_Concurrency_Executor 1
#endif
#if defined(CONCURRENCY_THREAD_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Concurrency_Thread)
#define COSMERON_DISABLE_FT_Concurrency_Thread 1
#endif
#if defined(CONCURRENCY_CURRENT_THREAD_DISABLE_FUNCTION_TABLE) &&              \
    !defined(COSMERON_DISABLE_FT_Concurrency_CurrentThread)
#define COSMERON_DISABLE_FT_Concurrency_CurrentThread 1
#endif
#if defined(CONCURRENCY_SLEEP_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Concurrency_Sleep)
#define COSMERON_DISABLE_FT_Concurrency_Sleep 1
#endif
#if defined(CONCURRENCY_MUTEX_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Concurrency_Mutex)
#define COSMERON_DISABLE_FT_Concurrency_Mutex 1
#endif
#if defined(CONCURRENCY_RWLOCK_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Concurrency_RWLock)
#define COSMERON_DISABLE_FT_Concurrency_RWLock 1
#endif
#if defined(CONCURRENCY_CONDITION_DISABLE_FUNCTION_TABLE) &&                   \
    !defined(COSMERON_DISABLE_FT_Concurrency_Condition)
#define COSMERON_DISABLE_FT_Concurrency_Condition 1
#endif
#if defined(CONCURRENCY_SEMAPHORE_DISABLE_FUNCTION_TABLE) &&                   \
    !defined(COSMERON_DISABLE_FT_Concurrency_Semaphore)
#define COSMERON_DISABLE_FT_Concurrency_Semaphore 1
#endif
#if defined(CONCURRENCY_BARRIER_DISABLE_FUNCTION_TABLE) &&                     \
    !defined(COSMERON_DISABLE_FT_Concurrency_Barrier)
#define COSMERON_DISABLE_FT_Concurrency_Barrier 1
#endif
#if defined(CONCURRENCY_ONCE_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Concurrency_Once)
#define COSMERON_DISABLE_FT_Concurrency_Once 1
#endif
#if defined(CONCURRENCY_FUTURE_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Concurrency_Future)
#define COSMERON_DISABLE_FT_Concurrency_Future 1
#endif
#if defined(CONCURRENCY_FUTURE_TASK_DISABLE_FUNCTION_TABLE) &&                 \
    !defined(COSMERON_DISABLE_FT_Concurrency_FutureTask)
#define COSMERON_DISABLE_FT_Concurrency_FutureTask 1
#endif
#if defined(CONCURRENCY_THREAD_POOL_DISABLE_FUNCTION_TABLE) &&                 \
    !defined(COSMERON_DISABLE_FT_Concurrency_ThreadPool)
#define COSMERON_DISABLE_FT_Concurrency_ThreadPool 1
#endif

/* EOF */
