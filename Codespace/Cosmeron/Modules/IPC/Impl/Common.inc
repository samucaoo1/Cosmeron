#pragma once

#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"
#include "../../Chrono/Clock/Clock.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(IPC_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_IPC)
#define COSMERON_DISABLE_FT_IPC 1
#endif
#if defined(IPC_SHARED_MEMORY_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_IPC_SharedMemory)
#define COSMERON_DISABLE_FT_IPC_SharedMemory 1
#endif
#if defined(IPC_CHANNEL_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_IPC_Channel)
#define COSMERON_DISABLE_FT_IPC_Channel 1
#endif
#if defined(IPC_CHANNEL_LISTENER_DISABLE_FUNCTION_TABLE) &&                    \
    !defined(COSMERON_DISABLE_FT_IPC_ChannelListener)
#define COSMERON_DISABLE_FT_IPC_ChannelListener 1
#endif
#if defined(IPC_NAMED_SEMAPHORE_DISABLE_FUNCTION_TABLE) &&                     \
    !defined(COSMERON_DISABLE_FT_IPC_NamedSemaphore)
#define COSMERON_DISABLE_FT_IPC_NamedSemaphore 1
#endif

/* ========================================================================== */
/* Internal Constants Table (Row-Tuple Pattern)                               */
/* ========================================================================== */

#define IPC_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define IPC_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define IPC_INTERNAL_CONST_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(IPC_INTERNAL_CONST_COL_, FIELD) ROW

#define IPC_INTERNAL_CONST_TABLE(X)                                            \
  X((MAX_NAME_LENGTH, 64))                                                     \
  X((MAX_OS_NAME_BYTES, 128))                                                  \
  X((LISTEN_BACKLOG, 16))                                                      \
  X((NS_PER_SEC, 1000000000))                                                  \
  X((NS_PER_MS, 1000000))

/* ========================================================================== */
/* Shared Internal Helpers                                                    */
/* ========================================================================== */

#if OS_POSIX
#define COSMERON_MACRO_INTERNAL_IPC_SHM_FMT "/cosmeron_%s"
#define COSMERON_MACRO_INTERNAL_IPC_SEM_FMT "/csm_sem_%s"
#define COSMERON_MACRO_INTERNAL_IPC_CHAN_FMT "/tmp/cosmeron_ipc_%s.sock"
#elif OS_WINDOWS
#define COSMERON_MACRO_INTERNAL_IPC_SHM_FMT "Local\\cosmeron_shm_%s"
#define COSMERON_MACRO_INTERNAL_IPC_SEM_FMT "Local\\cosmeron_sem_%s"
#define COSMERON_MACRO_INTERNAL_IPC_CHAN_FMT "\\\\.\\pipe\\cosmeron_ipc_%s"
#else
#define COSMERON_MACRO_INTERNAL_IPC_SHM_FMT "%s"
#define COSMERON_MACRO_INTERNAL_IPC_SEM_FMT "%s"
#define COSMERON_MACRO_INTERNAL_IPC_CHAN_FMT "%s"
#endif

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), IPC,
    INTERNAL(
        ENUM(Const, IPC_INTERNAL_CONST_TABLE),

        FUNCTION_INLINE(OPSTATUS, ValidateName, (const char *name), {
          if (name == NULL || name[0] == '\0') {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          size_t len = 0U;
          const size_t maxLen =
              (size_t)MODULE_CONST(IPC, Internal, MAX_NAME_LENGTH);
          for (; name[len] != '\0'; ++len) {
            if (len >= maxLen) {
              return STATUS_CONST(OUT_OF_RANGE);
            }
            char c = name[len];
            bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_' || c == '-';
            if (!ok) {
              return STATUS_CONST(INVALID_SEQUENCE);
            }
          }
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(OPSTATUS, FormatOsName,
                        (const char *fmt, const char *name, char *dst,
                         size_t cap), {
          OPSTATUS st = MODULE_IFUNC(IPC, ValidateName)(name);
          if (st != STATUS_CONST(SUCCESS)) return st;
          int n = snprintf(dst, cap, fmt, name);
          if (n < 0 || (size_t)n >= cap) {
            return STATUS_CONST(INSUFFICIENT_SPACE);
          }
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(OPSTATUS, FormatShmName,
                        (const char *name, char *dst, size_t cap), {
          return MODULE_IFUNC(IPC, FormatOsName)(
              COSMERON_MACRO_INTERNAL_IPC_SHM_FMT, name, dst, cap);
        }),

        FUNCTION_INLINE(OPSTATUS, FormatSemName,
                        (const char *name, char *dst, size_t cap), {
          return MODULE_IFUNC(IPC, FormatOsName)(
              COSMERON_MACRO_INTERNAL_IPC_SEM_FMT, name, dst, cap);
        }),

        FUNCTION_INLINE(OPSTATUS, FormatChannelPath,
                        (const char *name, char *dst, size_t cap), {
          return MODULE_IFUNC(IPC, FormatOsName)(
              COSMERON_MACRO_INTERNAL_IPC_CHAN_FMT, name, dst, cap);
        }),

        PROCEDURE_INLINE(StoreLE32, (uint8_t out[4], uint32_t v), {
          out[0] = (uint8_t)(v & 0xFFU);
          out[1] = (uint8_t)((v >> 8U) & 0xFFU);
          out[2] = (uint8_t)((v >> 16U) & 0xFFU);
          out[3] = (uint8_t)((v >> 24U) & 0xFFU);
        }),

        FUNCTION_INLINE(uint32_t, LoadLE32, (const uint8_t in[4]), {
          return (uint32_t)in[0] | ((uint32_t)in[1] << 8U) |
                 ((uint32_t)in[2] << 16U) | ((uint32_t)in[3] << 24U);
        })
    )
));

/* EOF */
