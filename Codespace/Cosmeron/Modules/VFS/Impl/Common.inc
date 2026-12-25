#pragma once

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Memory/Stream.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"
#include "../../Text/View/View.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(VFS_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_VFS)
#define COSMERON_DISABLE_FT_VFS 1
#endif
#if defined(VFS_FILE_HANDLE_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_VFS_FileHandle)
#define COSMERON_DISABLE_FT_VFS_FileHandle 1
#endif
#if defined(VFS_DIR_ITERATOR_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_VFS_DirIterator)
#define COSMERON_DISABLE_FT_VFS_DirIterator 1
#endif
#if defined(VFS_FILE_SYSTEM_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_VFS_FileSystem)
#define COSMERON_DISABLE_FT_VFS_FileSystem 1
#endif
#if defined(VFS_MEMORY_MOUNT_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_VFS_MemoryMount)
#define COSMERON_DISABLE_FT_VFS_MemoryMount 1
#endif
#if defined(VFS_DISK_MOUNT_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_VFS_DiskMount)
#define COSMERON_DISABLE_FT_VFS_DiskMount 1
#endif
#if defined(VFS_ZIP_MOUNT_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_VFS_ZipMount)
#define COSMERON_DISABLE_FT_VFS_ZipMount 1
#endif
#if defined(VFS_TAR_MOUNT_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_VFS_TarMount)
#define COSMERON_DISABLE_FT_VFS_TarMount 1
#endif
#if defined(VFS_PAK_MOUNT_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_VFS_PakMount)
#define COSMERON_DISABLE_FT_VFS_PakMount 1
#endif

/* ========================================================================== */
/* Internal Constants Table (Row-Tuple Pattern)                               */
/* ========================================================================== */

#define VFS_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define VFS_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define VFS_INTERNAL_CONST_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(VFS_INTERNAL_CONST_COL_, FIELD) ROW

#define VFS_INTERNAL_CONST_TABLE(X)                                            \
  X((MAX_PATH_BYTES, 512))                                                     \
  X((MAX_NAME_BYTES, 256))                                                     \
  X((MAX_MOUNTS, 32))                                                          \
  X((TAR_BLOCK_BYTES, 512))                                                    \
  X((PAK_MAGIC, 0x4B415043U))                                                  \
  X((PAK_VERSION, 1U))

/* ========================================================================== */
/* Shared Internal Helpers                                                    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), VFS,
    INTERNAL(
        ENUM(Const, VFS_INTERNAL_CONST_TABLE),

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

        FUNCTION_INLINE(char *, DupCStr, (const char *s), {
          if (s == NULL) return NULL;
          size_t len = strlen(s);
          void *mem = NULL;
          if (MODULE_IFUNC(VFS, AllocBytes)(&mem, len + 1U) !=
                  STATUS_CONST(SUCCESS) ||
              mem == NULL) {
            return NULL;
          }
          memcpy(mem, s, len + 1U);
          return (char *)mem;
        }),

        /* Normalizes virtual path to leading '/', no trailing '/' (except root),
         * collapses '//' and '.', rejects escaping root via '..'. */
        FUNCTION_INLINE(OPSTATUS, NormalizePath,
                        (const char *raw, char *outBuf, size_t cap), {
          if (raw == NULL || outBuf == NULL || cap < 2U) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          const char *segments[64];
          size_t segLens[64];
          size_t depth = 0U;

          const char *p = raw;
          while (*p != '\0') {
            while (*p == '/' || *p == '\\') ++p;
            if (*p == '\0') break;
            const char *start = p;
            while (*p != '\0' && *p != '/' && *p != '\\') ++p;
            size_t len = (size_t)(p - start);
            if (len == 1U && start[0] == '.') {
              continue;
            }
            if (len == 2U && start[0] == '.' && start[1] == '.') {
              if (depth == 0U) {
                return STATUS_CONST(INVALID_SEQUENCE);
              }
              depth--;
              continue;
            }
            if (depth >= 64U) {
              return STATUS_CONST(OUT_OF_RANGE);
            }
            segments[depth] = start;
            segLens[depth] = len;
            depth++;
          }

          if (depth == 0U) {
            outBuf[0] = '/';
            outBuf[1] = '\0';
            return STATUS_CONST(SUCCESS);
          }
          size_t pos = 0U;
          for (size_t i = 0U; i < depth; ++i) {
            if (pos + 1U + segLens[i] >= cap) {
              return STATUS_CONST(INSUFFICIENT_SPACE);
            }
            outBuf[pos++] = '/';
            memcpy(outBuf + pos, segments[i], segLens[i]);
            pos += segLens[i];
          }
          outBuf[pos] = '\0';
          return STATUS_CONST(SUCCESS);
        }),

        /* Returns true if normalized `path` is under normalized `prefix`.
         * Sets *outRel to the relative path starting with '/'. */
        FUNCTION_INLINE(bool, MatchPrefix,
                        (const char *prefix, const char *path,
                         const char **outRel, size_t *outPrefixLen), {
          size_t plen = strlen(prefix);
          if (plen == 1U && prefix[0] == '/') {
            *outRel = path;
            *outPrefixLen = 1U;
            return true;
          }
          if (strncmp(path, prefix, plen) != 0) {
            return false;
          }
          if (path[plen] == '\0') {
            *outRel = "/";
            *outPrefixLen = plen;
            return true;
          }
          if (path[plen] == '/') {
            *outRel = path + plen;
            *outPrefixLen = plen;
            return true;
          }
          return false;
        })
    )
));

/* EOF */
