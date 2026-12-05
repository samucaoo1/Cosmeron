#pragma once

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Memory/Allocator.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#if OS_WINDOWS
#include <direct.h>
#include <io.h>
#include <wchar.h>
#include <windows.h>
#else
#include <dirent.h>
#include <unistd.h>
#if !OS_WASI
extern int ftruncate(int, off_t);
extern int fsync(int);
extern int lstat(const char *, struct stat *);
extern ssize_t pread(int, void *, size_t, off_t);
extern ssize_t pwrite(int, const void *, size_t, off_t);
extern int symlink(const char *, const char *);
extern ssize_t readlink(const char * restrict, char * restrict, size_t);
#endif
#endif

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(FILE_DISABLE_FUNCTION_TABLE) &&                                    \
    !defined(COSMERON_DISABLE_FT_File)
#define COSMERON_DISABLE_FT_File 1
#endif
#if defined(FILE_PATH_DISABLE_FUNCTION_TABLE) &&                               \
    !defined(COSMERON_DISABLE_FT_File_Path)
#define COSMERON_DISABLE_FT_File_Path 1
#endif
#if defined(FILE_STREAM_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_File_Stream)
#define COSMERON_DISABLE_FT_File_Stream 1
#endif
#if defined(FILE_ENTRY_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_File_Entry)
#define COSMERON_DISABLE_FT_File_Entry 1
#endif
#if defined(FILE_DIRECTORY_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_File_Directory)
#define COSMERON_DISABLE_FT_File_Directory 1
#endif
#if defined(FILE_DIRECTORY_ITERATOR_DISABLE_FUNCTION_TABLE) &&                 \
    !defined(COSMERON_DISABLE_FT_File_DirectoryIterator)
#define COSMERON_DISABLE_FT_File_DirectoryIterator 1
#endif
#if defined(FILE_CONTENT_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_File_Content)
#define COSMERON_DISABLE_FT_File_Content 1
#endif
#if defined(FILE_MMAP_DISABLE_FUNCTION_TABLE) &&                               \
    !defined(COSMERON_DISABLE_FT_File_MMap)
#define COSMERON_DISABLE_FT_File_MMap 1
#endif
#if defined(FILE_WATCH_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_File_Watcher)
#define COSMERON_DISABLE_FT_File_Watcher 1
#endif
#if defined(FILE_CODEX_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_File_Codex)
#define COSMERON_DISABLE_FT_File_Codex 1
#endif

/* ========================================================================== */
/* Internal Constants Table                                                   */
/* ========================================================================== */

#define FILE_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define FILE_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define FILE_INTERNAL_CONST_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(FILE_INTERNAL_CONST_COL_, FIELD) ROW

#define FILE_INTERNAL_CONST_TABLE(X)                                           \
  X((COPY_BLOCK_SIZE, 16384))                                                  \
  X((DEFAULT_FILE_MODE, 0666))                                                 \
  X((DEFAULT_DIR_MODE, 0777))                                                  \
  X((TEMP_ATTEMPTS, 128))                                                      \
  X((DEFAULT_PAGE_SIZE, 4096))                                                 \
  X((TEMP_SUFFIX_CAPACITY, 64))                                                \
  X((WATCH_MAX_NAME_LEN, 256))                                                 \
  X((WATCH_MAX_SLOTS, 64))                                                     \
  X((WATCH_BUFFER_SIZE, 4096))                                                 \
  X((CODEX_DEFAULT_BUFFER_SIZE, 8192))

/* ========================================================================== */
/* Shared Internal Infrastructure                                             */
/* ========================================================================== */

#ifndef EOVERFLOW
#define COSMERON_MACRO_INTERNAL_FILE_EOVERFLOW -1
#else
#define COSMERON_MACRO_INTERNAL_FILE_EOVERFLOW EOVERFLOW
#endif
#ifndef ENOSYS
#define COSMERON_MACRO_INTERNAL_FILE_ENOSYS -2
#else
#define COSMERON_MACRO_INTERNAL_FILE_ENOSYS ENOSYS
#endif
#ifndef ENOTSUP
#define COSMERON_MACRO_INTERNAL_FILE_ENOTSUP -3
#else
#define COSMERON_MACRO_INTERNAL_FILE_ENOTSUP ENOTSUP
#endif
#ifndef EAGAIN
#define COSMERON_MACRO_INTERNAL_FILE_EAGAIN -4
#else
#define COSMERON_MACRO_INTERNAL_FILE_EAGAIN EAGAIN
#endif
#ifndef ETIMEDOUT
#define COSMERON_MACRO_INTERNAL_FILE_ETIMEDOUT -5
#else
#define COSMERON_MACRO_INTERNAL_FILE_ETIMEDOUT ETIMEDOUT
#endif

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    INTERNAL(
        ENUM(Const, FILE_INTERNAL_CONST_TABLE),

        FUNCTION_INLINE(OPSTATUS, ErrorFromErrno, (int code), {
          if (code == ENOENT) {
            return STATUS_CONST(NOT_FOUND);
          }
          if (code == EEXIST) {
            return STATUS_CONST(ALREADY_EXISTS);
          }
          if (code == ENOMEM) {
            return STATUS_CONST(OUT_OF_MEMORY);
          }
          if (code == EINVAL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          if (code == EBUSY) {
            return STATUS_CONST(BUSY);
          }
          if (code == EINTR) {
            return STATUS_CONST(CANCELLED);
          }
          if (code == COSMERON_MACRO_INTERNAL_FILE_EOVERFLOW) {
            return STATUS_CONST(OUT_OF_RANGE);
          }
          if (code == COSMERON_MACRO_INTERNAL_FILE_ENOSYS ||
              code == COSMERON_MACRO_INTERNAL_FILE_ENOTSUP) {
            return STATUS_CONST(NOT_SUPPORTED);
          }
          if (code == COSMERON_MACRO_INTERNAL_FILE_EAGAIN) {
            return STATUS_CONST(WOULD_BLOCK);
          }
          if (code == COSMERON_MACRO_INTERNAL_FILE_ETIMEDOUT) {
            return STATUS_CONST(TIMEOUT);
          }
          return STATUS_CONST(GENERIC_ERROR);
        }),

        PREDICATE_INLINE(IsPathValid, (const char *path), {
          return path != NULL && path[0] != '\0';
        }),

        OPERATION_INLINE(WriteOutputBuffer,
                         (const char *text, size_t length, char *output,
                          size_t capacity, size_t *outRequired), {
          if (outRequired == NULL || (output == NULL && capacity > 0U)) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          if (length == SIZE_MAX) {
            return STATUS_CONST(OUT_OF_RANGE);
          }
          *outRequired = length + 1U;
          if (output == NULL || capacity <= length) {
            return STATUS_CONST(OUT_OF_RANGE);
          }
          if (length > 0U) {
            memmove(output, text, length);
          }
          output[length] = '\0';
          return STATUS_CONST(SUCCESS);
        })
    )
));

#if OS_WINDOWS
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    INTERNAL(
        PREDICATE_INLINE(IsSeparator, (char c), {
          return c == '/' || c == '\\';
        }),

        FUNCTION_INLINE(size_t, RootLength, (const char *path), {
          if (!MODULE_IFUNC(File, IsPathValid)(path)) {
            return 0U;
          }
          if (((path[0] >= 'A' && path[0] <= 'Z') ||
               (path[0] >= 'a' && path[0] <= 'z')) &&
              path[1] == ':') {
            return MODULE_IFUNC(File, IsSeparator)(path[2]) ? 3U : 2U;
          }
          if (MODULE_IFUNC(File, IsSeparator)(path[0]) &&
              MODULE_IFUNC(File, IsSeparator)(path[1])) {
            size_t pos = 2U;
            while (path[pos] != '\0' &&
                   !MODULE_IFUNC(File, IsSeparator)(path[pos])) {
              ++pos;
            }
            if (path[pos] != '\0') {
              ++pos;
            }
            while (path[pos] != '\0' &&
                   !MODULE_IFUNC(File, IsSeparator)(path[pos])) {
              ++pos;
            }
            return pos;
          }
          if (MODULE_IFUNC(File, IsSeparator)(path[0])) {
            return (MODULE_IFUNC(File, IsSeparator)(path[1]) &&
                    !MODULE_IFUNC(File, IsSeparator)(path[2]))
                       ? 2U
                       : 1U;
          }
          return 0U;
        }),

        FUNCTION_INLINE(OPSTATUS, ErrorFromWin32, (DWORD code), {
          switch (code) {
          case ERROR_FILE_NOT_FOUND:
          case ERROR_PATH_NOT_FOUND:
            return STATUS_CONST(NOT_FOUND);
          case ERROR_ALREADY_EXISTS:
          case ERROR_FILE_EXISTS:
            return STATUS_CONST(ALREADY_EXISTS);
          case ERROR_NOT_ENOUGH_MEMORY:
          case ERROR_OUTOFMEMORY:
            return STATUS_CONST(OUT_OF_MEMORY);
          case ERROR_INVALID_NAME:
          case ERROR_INVALID_PARAMETER:
          case ERROR_NO_UNICODE_TRANSLATION:
            return STATUS_CONST(INVALID_ARGUMENT);
          case ERROR_SHARING_VIOLATION:
          case ERROR_LOCK_VIOLATION:
            return STATUS_CONST(BUSY);
          case ERROR_NOT_SUPPORTED:
          case ERROR_CALL_NOT_IMPLEMENTED:
            return STATUS_CONST(NOT_SUPPORTED);
          case WAIT_TIMEOUT:
            return STATUS_CONST(TIMEOUT);
          default:
            return STATUS_CONST(GENERIC_ERROR);
          }
        }),

        OPERATION_INLINE(Utf8ToWide, (const char *utf8, wchar_t **outWide), {
          if (!MODULE_IFUNC(File, IsPathValid)(utf8) || outWide == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          int count =
              MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1,
                                  NULL, 0);
          if (count <= 0) {
            return MODULE_IFUNC(File, ErrorFromWin32)(GetLastError());
          }
          wchar_t *wide = NULL;
          OPSTATUS status = MODULE_FUNC(Memory, Alloc, Array)(
              &wide, (size_t)count, sizeof(wchar_t));
          if (status != STATUS_CONST(SUCCESS)) {
            return status;
          }
          if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1,
                                  wide, count) <= 0) {
            OPSTATUS err = MODULE_IFUNC(File, ErrorFromWin32)(GetLastError());
            (void)MODULE_FUNC(Memory, Alloc, Free)(&wide);
            return err;
          }
          *outWide = wide;
          return STATUS_CONST(SUCCESS);
        }),

        OPERATION_INLINE(WideToUtf8, (const wchar_t *wide, char **outUtf8), {
          if (wide == NULL || outUtf8 == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          int count = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide,
                                          -1, NULL, 0, NULL, NULL);
          if (count <= 0) {
            return MODULE_IFUNC(File, ErrorFromWin32)(GetLastError());
          }
          char *utf8 = NULL;
          OPSTATUS status =
              MODULE_FUNC(Memory, Alloc, Bytes)(&utf8, (size_t)count);
          if (status != STATUS_CONST(SUCCESS)) {
            return status;
          }
          if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide, -1,
                                  utf8, count, NULL, NULL) <= 0) {
            OPSTATUS err = MODULE_IFUNC(File, ErrorFromWin32)(GetLastError());
            (void)MODULE_FUNC(Memory, Alloc, Free)(&utf8);
            return err;
          }
          *outUtf8 = utf8;
          return STATUS_CONST(SUCCESS);
        })
    )
));
#else
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    INTERNAL(
        PREDICATE_INLINE(IsSeparator, (char c), {
          return c == '/';
        }),

        FUNCTION_INLINE(size_t, RootLength, (const char *path), {
          if (!MODULE_IFUNC(File, IsPathValid)(path)) {
            return 0U;
          }
          if (MODULE_IFUNC(File, IsSeparator)(path[0])) {
            return (MODULE_IFUNC(File, IsSeparator)(path[1]) &&
                    !MODULE_IFUNC(File, IsSeparator)(path[2]))
                       ? 2U
                       : 1U;
          }
          return 0U;
        })
    )
));
#endif

/* EOF */
