#pragma once

#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Condition/Defer.h"
#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Memory/Stream.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"
#include "../../Chrono/Clock/Clock.h"

#if OS_POSIX || OS_WINDOWS
#include "../../Concurrency/Atomic/Atomic.h"
#include "../../Concurrency/Synchronization/Mutex.h"
#endif

#if OS_POSIX
#include <pthread.h>
#elif OS_WINDOWS
#include <windows.h>
#endif

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(PROFILE_DISABLE_FUNCTION_TABLE) &&                                 \
    !defined(COSMERON_DISABLE_FT_Profile)
#define COSMERON_DISABLE_FT_Profile 1
#endif
#if defined(PROFILE_TRACER_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Profile_Tracer)
#define COSMERON_DISABLE_FT_Profile_Tracer 1
#endif
#if defined(PROFILE_ZONE_SCOPE_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Profile_ZoneScope)
#define COSMERON_DISABLE_FT_Profile_ZoneScope 1
#endif
#if defined(PROFILE_COUNTER_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Profile_Counter)
#define COSMERON_DISABLE_FT_Profile_Counter 1
#endif
#if defined(PROFILE_GAUGE_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Profile_Gauge)
#define COSMERON_DISABLE_FT_Profile_Gauge 1
#endif
#if defined(PROFILE_HISTOGRAM_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Profile_Histogram)
#define COSMERON_DISABLE_FT_Profile_Histogram 1
#endif
#if defined(PROFILE_REGISTRY_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Profile_Registry)
#define COSMERON_DISABLE_FT_Profile_Registry 1
#endif

/* ========================================================================== */
/* Internal Constants Table (Row-Tuple Pattern)                               */
/* ========================================================================== */

#define PROFILE_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define PROFILE_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define PROFILE_INTERNAL_CONST_GET(FIELD, ROW)                                 \
  PP_OP_CAT2(PROFILE_INTERNAL_CONST_COL_, FIELD) ROW

#define PROFILE_INTERNAL_CONST_TABLE(X)                                        \
  X((DEFAULT_EVENT_CAPACITY, 4096))                                            \
  X((MAX_BUCKETS, 32))                                                         \
  X((DEFAULT_MAX_METRICS, 64))                                                 \
  X((NS_PER_US, 1000))

/* ========================================================================== */
/* Platform Lock Wrapper (Outside Macro Args for -Wpedantic)                  */
/* ========================================================================== */

#if OS_POSIX || OS_WINDOWS
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Profile,
    ISTRUCT(Lock,
        FIELDS(
            MODULE_TYPE(Concurrency, Mutex) mutex;
            bool initialized;
        )
    ),
    INTERNAL(
        PROCEDURE_INLINE(LockInit, (MODULE_ITYPE(Profile, Lock) *lock), {
          if (lock != NULL && !lock->initialized) {
            if (MODULE_FUNC(Concurrency, Mutex, Create)(&lock->mutex) ==
                STATUS_CONST(SUCCESS)) {
              lock->initialized = true;
            }
          }
        }),
        PROCEDURE_INLINE(LockAcquire, (MODULE_ITYPE(Profile, Lock) *lock), {
          if (lock != NULL && lock->initialized) {
            (void)MODULE_FUNC(Concurrency, Mutex, Lock)(&lock->mutex);
          }
        }),
        PROCEDURE_INLINE(LockRelease, (MODULE_ITYPE(Profile, Lock) *lock), {
          if (lock != NULL && lock->initialized) {
            (void)MODULE_FUNC(Concurrency, Mutex, Unlock)(&lock->mutex);
          }
        }),
        PROCEDURE_INLINE(LockDestroy, (MODULE_ITYPE(Profile, Lock) *lock), {
          if (lock != NULL && lock->initialized) {
            MODULE_FUNC(Concurrency, Mutex, Destroy)(&lock->mutex);
            lock->initialized = false;
          }
        })
    )
));
#else
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Profile,
    ISTRUCT(Lock,
        FIELDS(
            bool initialized;
        )
    ),
    INTERNAL(
        PROCEDURE_INLINE(LockInit, (MODULE_ITYPE(Profile, Lock) *lock), {
          if (lock != NULL) lock->initialized = true;
        }),
        PROCEDURE_INLINE(LockAcquire, (MODULE_ITYPE(Profile, Lock) *lock), {
          (void)lock;
        }),
        PROCEDURE_INLINE(LockRelease, (MODULE_ITYPE(Profile, Lock) *lock), {
          (void)lock;
        }),
        PROCEDURE_INLINE(LockDestroy, (MODULE_ITYPE(Profile, Lock) *lock), {
          if (lock != NULL) lock->initialized = false;
        })
    )
));
#endif

#if OS_POSIX
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Profile,
    INTERNAL(
        FUNCTION_INLINE(uint64_t, CurrentThreadId, (), {
          return (uint64_t)(uintptr_t)pthread_self();
        })
    )
));
#elif OS_WINDOWS
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Profile,
    INTERNAL(
        FUNCTION_INLINE(uint64_t, CurrentThreadId, (), {
          return (uint64_t)GetCurrentThreadId();
        })
    )
));
#else
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Profile,
    INTERNAL(
        FUNCTION_INLINE(uint64_t, CurrentThreadId, (), {
          return 1ULL;
        })
    )
));
#endif

/* ========================================================================== */
/* Shared Internal Helpers                                                    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Profile,
    INTERNAL(
        ENUM(Const, PROFILE_INTERNAL_CONST_TABLE),

        FUNCTION_INLINE(OPSTATUS, AllocBytes, (void **outPtr, size_t size), {
          *outPtr = NULL;
          return MODULE_FUNC(Memory, Alloc, Bytes)(outPtr, size);
        }),

        PROCEDURE_INLINE(FreeBytes, (void *ptr), {
          if (ptr != NULL) {
            void *p = ptr;
            (void)MODULE_FUNC(Memory, Alloc, Free)(&p);
          }
        }),

        FUNCTION_INLINE(uint64_t, NowNs, (), {
          MODULE_TYPE(Chrono, ClockPoint) pt;
          pt.nanoseconds = 0;
          (void)MODULE_FUNC(Chrono, Clock, Now)(&pt);
          return pt.nanoseconds > 0 ? (uint64_t)pt.nanoseconds : 0ULL;
        }),

        FUNCTION_INLINE(OPSTATUS, AppendBytes,
                        (char *dst, size_t cap, size_t *pos, const char *src,
                         size_t len), {
          if (len > cap - *pos) {
            return STATUS_CONST(INSUFFICIENT_SPACE);
          }
          if (len > 0U) {
            memcpy(dst + *pos, src, len);
            *pos += len;
          }
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(OPSTATUS, AppendStr,
                        (char *dst, size_t cap, size_t *pos, const char *s), {
          if (s == NULL) {
            return STATUS_CONST(SUCCESS);
          }
          return MODULE_IFUNC(Profile, AppendBytes)(dst, cap, pos, s,
                                                    strlen(s));
        }),

        FUNCTION_INLINE(OPSTATUS, AppendJsonStr,
                        (char *dst, size_t cap, size_t *pos, const char *s), {
          OPSTATUS st =
              MODULE_IFUNC(Profile, AppendBytes)(dst, cap, pos, "\"", 1U);
          if (st != STATUS_CONST(SUCCESS)) return st;
          if (s != NULL) {
            for (const char *p = s; *p != '\0'; ++p) {
              char c = *p;
              if (c == '"' || c == '\\') {
                char esc[2] = {'\\', c};
                st = MODULE_IFUNC(Profile, AppendBytes)(dst, cap, pos, esc, 2U);
              } else if (c == '\n') {
                st = MODULE_IFUNC(Profile, AppendBytes)(dst, cap, pos, "\\n",
                                                        2U);
              } else if (c == '\r') {
                st = MODULE_IFUNC(Profile, AppendBytes)(dst, cap, pos, "\\r",
                                                        2U);
              } else if (c == '\t') {
                st = MODULE_IFUNC(Profile, AppendBytes)(dst, cap, pos, "\\t",
                                                        2U);
              } else {
                st = MODULE_IFUNC(Profile, AppendBytes)(dst, cap, pos, &c, 1U);
              }
              if (st != STATUS_CONST(SUCCESS)) return st;
            }
          }
          return MODULE_IFUNC(Profile, AppendBytes)(dst, cap, pos, "\"", 1U);
        }),

        FUNCTION_INLINE(OPSTATUS, AppendU64,
                        (char *dst, size_t cap, size_t *pos, uint64_t val), {
          char tmp[32];
          int n = snprintf(tmp, sizeof(tmp), "%llu", (unsigned long long)val);
          if (n < 0) return STATUS_CONST(GENERIC_ERROR);
          return MODULE_IFUNC(Profile, AppendBytes)(dst, cap, pos, tmp,
                                                    (size_t)n);
        }),

        FUNCTION_INLINE(OPSTATUS, AppendI64,
                        (char *dst, size_t cap, size_t *pos, int64_t val), {
          char tmp[32];
          int n = snprintf(tmp, sizeof(tmp), "%lld", (long long)val);
          if (n < 0) return STATUS_CONST(GENERIC_ERROR);
          return MODULE_IFUNC(Profile, AppendBytes)(dst, cap, pos, tmp,
                                                    (size_t)n);
        }),

        FUNCTION_INLINE(OPSTATUS, AppendF64,
                        (char *dst, size_t cap, size_t *pos, double val), {
          char tmp[48];
          int n = snprintf(tmp, sizeof(tmp), "%.6g", val);
          if (n < 0) return STATUS_CONST(GENERIC_ERROR);
          return MODULE_IFUNC(Profile, AppendBytes)(dst, cap, pos, tmp,
                                                    (size_t)n);
        })
    )
));

/* EOF */
