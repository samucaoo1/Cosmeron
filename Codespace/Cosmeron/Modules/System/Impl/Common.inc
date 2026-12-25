#pragma once

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"

#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if OS_WINDOWS
#include <windows.h>
#elif OS_POSIX
#include <dlfcn.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#if !defined(__STDC_NO_ATOMICS__)
#include <stdatomic.h>
#endif
#if OS_MAC
#include <mach-o/dyld.h>
#include <sys/sysctl.h>
#elif OS_BSD
#include <sys/sysctl.h>
#endif
#endif

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(SYSTEM_DISABLE_FUNCTION_TABLE) &&                                  \
    !defined(COSMERON_DISABLE_FT_System)
#define COSMERON_DISABLE_FT_System 1
#endif
#if defined(SYSTEM_ENV_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_System_Env)
#define COSMERON_DISABLE_FT_System_Env 1
#endif
#if defined(SYSTEM_PATHS_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_System_Paths)
#define COSMERON_DISABLE_FT_System_Paths 1
#endif
#if defined(SYSTEM_INFO_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_System_Info)
#define COSMERON_DISABLE_FT_System_Info 1
#endif
#if defined(SYSTEM_SIGNAL_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_System_Signal)
#define COSMERON_DISABLE_FT_System_Signal 1
#endif
#if defined(SYSTEM_DYNLIB_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_System_DynLib)
#define COSMERON_DISABLE_FT_System_DynLib 1
#endif
#if defined(SYSTEM_DYNLIB_PATH_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_System_DynLibPath)
#define COSMERON_DISABLE_FT_System_DynLibPath 1
#endif
#if defined(SYSTEM_PIPE_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_System_Pipe)
#define COSMERON_DISABLE_FT_System_Pipe 1
#endif
#if defined(SYSTEM_PROCESS_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_System_Process)
#define COSMERON_DISABLE_FT_System_Process 1
#endif
#if defined(SYSTEM_COMMAND_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_System_Command)
#define COSMERON_DISABLE_FT_System_Command 1
#endif

/* ========================================================================== */
/* Internal Constants Table                                                   */
/* ========================================================================== */

#define SYSTEM_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define SYSTEM_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define SYSTEM_INTERNAL_CONST_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(SYSTEM_INTERNAL_CONST_COL_, FIELD) ROW

#define SYSTEM_INTERNAL_CONST_TABLE(X)                                         \
  X((INVALID_HANDLE_INT, -1))                                                  \
  X((STACK_BUF_SIZE, 256))                                                     \
  X((PATH_BUF_SIZE, 4096))                                                     \
  X((WASM_PAGE_SIZE, 65536))                                                   \
  X((WAIT_POLL_STEP_MS, 5))                                                    \
  X((NS_PER_MS, 1000000L))                                                     \
  X((NS_PER_SEC, 1000000000L))                                                 \
  X((MS_PER_SEC, 1000))                                                        \
  X((BYTES_PER_KIB, 1024))                                                     \
  X((MAX_SIGNAL_KIND, 10))                                                     \
  X((EXEC_FAIL_EXIT_CODE, 127))

#if OS_WINDOWS
#define COSMERON_MACRO_INTERNAL_SYSTEM_PATH_SEP '\\'
#else
#define COSMERON_MACRO_INTERNAL_SYSTEM_PATH_SEP '/'
#endif

#if defined(EWOULDBLOCK) && (EWOULDBLOCK != EAGAIN)
#define COSMERON_MACRO_INTERNAL_SYSTEM_HAS_DISTINCT_EWOULDBLOCK 1
#else
#define COSMERON_MACRO_INTERNAL_SYSTEM_HAS_DISTINCT_EWOULDBLOCK 0
#endif

#if defined(ENOTSUP) && (ENOTSUP != ENOSYS)
#define COSMERON_MACRO_INTERNAL_SYSTEM_HAS_DISTINCT_ENOTSUP 1
#else
#define COSMERON_MACRO_INTERNAL_SYSTEM_HAS_DISTINCT_ENOTSUP 0
#endif

/* ========================================================================== */
/* Shared Internal Infrastructure                                             */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), System,
    INTERNAL(
        ENUM(Const, SYSTEM_INTERNAL_CONST_TABLE),

        FUNCTION_INLINE(OPSTATUS, ErrorFromErrno, (int err), {
          if (err == 0) {
            return STATUS_CONST(SUCCESS);
          }
          if (err == ENOENT) {
            return STATUS_CONST(NOT_FOUND);
          }
          if (err == EEXIST) {
            return STATUS_CONST(ALREADY_EXISTS);
          }
          if (err == ENOMEM) {
            return STATUS_CONST(OUT_OF_MEMORY);
          }
          if (err == EINVAL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          if (err == ERANGE || err == ENAMETOOLONG) {
            return STATUS_CONST(INSUFFICIENT_SPACE);
          }
          if (err == ETIMEDOUT) {
            return STATUS_CONST(TIMEOUT);
          }
          if (err == EAGAIN || err == EWOULDBLOCK) {
            return STATUS_CONST(WOULD_BLOCK);
          }
          if (err == EBUSY) {
            return STATUS_CONST(BUSY);
          }
          if (err == ENOSYS || err == ENOTSUP) {
            return STATUS_CONST(NOT_SUPPORTED);
          }
          return STATUS_CONST(GENERIC_ERROR);
        }),

        OPERATION_INLINE(CopyString,
                         (const char *src, char *output, size_t capacity,
                          size_t *outRequired), {
          if (src == NULL || (output == NULL && outRequired == NULL)) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          size_t required = strlen(src) + 1U;
          if (outRequired != NULL) {
            *outRequired = required;
          }
          if (output == NULL || capacity < required) {
            return STATUS_CONST(INSUFFICIENT_SPACE);
          }
          memcpy(output, src, required);
          return STATUS_CONST(SUCCESS);
        }),

        OPERATION_INLINE(JoinPath2,
                         (const char *base, const char *suffix, char *output,
                          size_t capacity, size_t *outRequired), {
          if (base == NULL || suffix == NULL ||
              (output == NULL && outRequired == NULL)) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          size_t baseLen = strlen(base);
          size_t suffixLen = strlen(suffix);
          bool hasTrailingSep =
              baseLen > 0U && (base[baseLen - 1U] == '/' ||
                               base[baseLen - 1U] == '\\');
          bool hasLeadingSep =
              suffixLen > 0U && (suffix[0] == '/' || suffix[0] == '\\');
          size_t needSep = (!hasTrailingSep && !hasLeadingSep && baseLen > 0U &&
                            suffixLen > 0U)
                               ? 1U
                               : 0U;
          size_t skipLeading = (hasTrailingSep && hasLeadingSep) ? 1U : 0U;
          size_t required = baseLen + needSep + (suffixLen - skipLeading) + 1U;
          if (outRequired != NULL) {
            *outRequired = required;
          }
          if (output == NULL || capacity < required) {
            return STATUS_CONST(INSUFFICIENT_SPACE);
          }
          size_t pos = 0U;
          if (baseLen > 0U) {
            memcpy(output, base, baseLen);
            pos = baseLen;
          }
          if (needSep != 0U) {
            output[pos++] = COSMERON_MACRO_INTERNAL_SYSTEM_PATH_SEP;
          }
          if (suffixLen > skipLeading) {
            memcpy(output + pos, suffix + skipLeading,
                   suffixLen - skipLeading);
            pos += suffixLen - skipLeading;
          }
          output[pos] = '\0';
          return STATUS_CONST(SUCCESS);
        })
    )
));

#if OS_WINDOWS
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), System,
    INTERNAL(
        FUNCTION_INLINE(OPSTATUS, ErrorFromWin32, (DWORD err), {
          switch (err) {
          case ERROR_SUCCESS:
            return STATUS_CONST(SUCCESS);
          case ERROR_FILE_NOT_FOUND:
          case ERROR_PATH_NOT_FOUND:
          case ERROR_ENVVAR_NOT_FOUND:
          case ERROR_MOD_NOT_FOUND:
          case ERROR_PROC_NOT_FOUND:
            return STATUS_CONST(NOT_FOUND);
          case ERROR_ALREADY_EXISTS:
          case ERROR_FILE_EXISTS:
            return STATUS_CONST(ALREADY_EXISTS);
          case ERROR_NOT_ENOUGH_MEMORY:
          case ERROR_OUTOFMEMORY:
            return STATUS_CONST(OUT_OF_MEMORY);
          case ERROR_INVALID_PARAMETER:
          case ERROR_INVALID_NAME:
            return STATUS_CONST(INVALID_ARGUMENT);
          case ERROR_INSUFFICIENT_BUFFER:
          case ERROR_MORE_DATA:
          case ERROR_BUFFER_OVERFLOW:
            return STATUS_CONST(INSUFFICIENT_SPACE);
          case WAIT_TIMEOUT:
          case ERROR_TIMEOUT:
            return STATUS_CONST(TIMEOUT);
          case ERROR_NO_DATA:
          case ERROR_PIPE_NOT_CONNECTED:
            return STATUS_CONST(WOULD_BLOCK);
          case ERROR_BUSY:
            return STATUS_CONST(BUSY);
          case ERROR_NOT_SUPPORTED:
          case ERROR_CALL_NOT_IMPLEMENTED:
            return STATUS_CONST(NOT_SUPPORTED);
          default:
            return STATUS_CONST(GENERIC_ERROR);
          }
        }),

        OPERATION_INLINE(Utf8ToWideAlloc,
                         (const char *src, wchar_t **outWide), {
          if (src == NULL || outWide == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          int needed = MultiByteToWideChar(CP_UTF8, 0, src, -1, NULL, 0);
          if (needed <= 0) {
            return MODULE_IFUNC(System, ErrorFromWin32)(GetLastError());
          }
          wchar_t *wide = NULL;
          OPSTATUS status = MODULE_FUNC(Memory, Alloc, ZeroBytes)(
              &wide, (size_t)needed * sizeof(wchar_t));
          if (status != STATUS_CONST(SUCCESS)) {
            return status;
          }
          int written =
              MultiByteToWideChar(CP_UTF8, 0, src, -1, wide, needed);
          if (written <= 0) {
            DWORD err = GetLastError();
            (void)MODULE_FUNC(Memory, Alloc, Free)(&wide);
            return MODULE_IFUNC(System, ErrorFromWin32)(err);
          }
          *outWide = wide;
          return STATUS_CONST(SUCCESS);
        }),

        OPERATION_INLINE(WideToUtf8Buffer,
                         (const wchar_t *src, char *output, size_t capacity,
                          size_t *outRequired), {
          if (src == NULL || (output == NULL && outRequired == NULL)) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          int needed =
              WideCharToMultiByte(CP_UTF8, 0, src, -1, NULL, 0, NULL, NULL);
          if (needed <= 0) {
            return MODULE_IFUNC(System, ErrorFromWin32)(GetLastError());
          }
          size_t required = (size_t)needed;
          if (outRequired != NULL) {
            *outRequired = required;
          }
          if (output == NULL || capacity < required) {
            return STATUS_CONST(INSUFFICIENT_SPACE);
          }
          int written = WideCharToMultiByte(CP_UTF8, 0, src, -1, output,
                                            (int)capacity, NULL, NULL);
          if (written <= 0) {
            return MODULE_IFUNC(System, ErrorFromWin32)(GetLastError());
          }
          return STATUS_CONST(SUCCESS);
        })
    )
));
#endif

/* EOF */
