#pragma once

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Allocator.h"
#include "../../../Core/Module/Module.h"
#include "../../Security/Checksum/Adler32.h"
#include "../../Security/Checksum/CRC32.h"

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(COMPRESSION_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_Compression)
#define COSMERON_DISABLE_FT_Compression 1
#endif
#if defined(COMPRESSION_BUFFER_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Compression_Buffer)
#define COSMERON_DISABLE_FT_Compression_Buffer 1
#endif
#if defined(COMPRESSION_CODEC_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Compression_Codec)
#define COSMERON_DISABLE_FT_Compression_Codec 1
#endif
#if defined(COMPRESSION_ZIP_READER_DISABLE_FUNCTION_TABLE) &&                  \
    !defined(COSMERON_DISABLE_FT_Compression_ZipReader)
#define COSMERON_DISABLE_FT_Compression_ZipReader 1
#endif
#if defined(COMPRESSION_ZIP_WRITER_DISABLE_FUNCTION_TABLE) &&                  \
    !defined(COSMERON_DISABLE_FT_Compression_ZipWriter)
#define COSMERON_DISABLE_FT_Compression_ZipWriter 1
#endif
#if defined(COMPRESSION_FILE_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Compression_File)
#define COSMERON_DISABLE_FT_Compression_File 1
#endif

/* ========================================================================== */
/* Decoupled X-Macro Tables                                                   */
/* ========================================================================== */

#define COMPRESSION_FORMAT_COL_NAME(NAME, VALUE) NAME
#define COMPRESSION_FORMAT_COL_VALUE(NAME, VALUE) VALUE
#define COMPRESSION_FORMAT_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(COMPRESSION_FORMAT_COL_, FIELD) ROW

#define COMPRESSION_FORMAT_TABLE(X)                                            \
  X((DEFLATE, 0))                                                              \
  X((ZLIB, 1))                                                                 \
  X((GZIP, 2))

#define COMPRESSION_LEVEL_COL_NAME(NAME, VALUE) NAME
#define COMPRESSION_LEVEL_COL_VALUE(NAME, VALUE) VALUE
#define COMPRESSION_LEVEL_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(COMPRESSION_LEVEL_COL_, FIELD) ROW

#define COMPRESSION_LEVEL_TABLE(X)                                             \
  X((DEFAULT, -1))                                                             \
  X((STORE, 0))                                                                \
  X((FAST, 1))                                                                 \
  X((BEST, 9))

#define COMPRESSION_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define COMPRESSION_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define COMPRESSION_INTERNAL_CONST_GET(FIELD, ROW)                             \
  PP_OP_CAT2(COMPRESSION_INTERNAL_CONST_COL_, FIELD) ROW

#define COMPRESSION_INTERNAL_CONST_TABLE(X)                                    \
  X((BYTE_BITS, 8))                                                            \
  X((INITIAL_OUTPUT_CAPACITY, 4096))                                           \
  X((GZIP_HEADER_SIZE, 10))                                                    \
  X((GZIP_TRAILER_SIZE, 8))                                                    \
  X((GZIP_MAGIC_1, 0x1F))                                                      \
  X((GZIP_MAGIC_2, 0x8B))                                                      \
  X((GZIP_METHOD_DEFLATE, 8))                                                  \
  X((GZIP_FLAG_FHCRC, 2))                                                      \
  X((GZIP_FLAG_FEXTRA, 4))                                                     \
  X((GZIP_FLAG_FNAME, 8))                                                      \
  X((GZIP_FLAG_FCOMMENT, 16))                                                  \
  X((GZIP_FLAG_RESERVED, 0xE0))                                                \
  X((GZIP_OS_UNKNOWN, 255))                                                    \
  X((ZLIB_HEADER_SIZE, 2))                                                     \
  X((ZLIB_TRAILER_SIZE, 4))                                                    \
  X((ZLIB_MIN_SIZE, 6))                                                        \
  X((ZLIB_CMF_DEFLATE_32K, 0x78))                                              \
  X((ZLIB_FLG_FAST, 0x01))                                                     \
  X((ZLIB_CM_MASK, 0x0F))                                                      \
  X((ZLIB_CM_DEFLATE, 8))                                                      \
  X((ZLIB_CINFO_MAX, 7))                                                       \
  X((ZLIB_FCHECK_MOD, 31))                                                     \
  X((ZLIB_FDICT_FLAG, 0x20))                                                   \
  X((DEFLATE_STORED_MAX_BLOCK, 65535))                                         \
  X((DEFLATE_STORED_OVERHEAD, 5))                                              \
  X((DEFLATE_WINDOW_SIZE, 32768))                                              \
  X((DEFLATE_MIN_MATCH, 3))                                                    \
  X((DEFLATE_MAX_MATCH, 258))                                                  \
  X((DEFLATE_FAST_MAX_MATCH, 32))                                              \
  X((DEFLATE_MEDIUM_MAX_MATCH, 96))                                            \
  X((DEFLATE_DEFAULT_LEVEL, 6))                                                \
  X((DEFLATE_LAZY_LEVEL, 4))                                                   \
  X((DEFLATE_HASH_SIZE, 4096))                                                 \
  X((DEFLATE_HUFFMAN_MAX_BITS, 15))                                            \
  X((DEFLATE_HUFFMAN_MAX_NODES, 640))                                          \
  X((DEFLATE_MAX_LITLEN_SYMBOLS, 288))                                         \
  X((DEFLATE_USED_LITLEN_SYMBOLS, 286))                                        \
  X((DEFLATE_EOB_SYMBOL, 256))                                                 \
  X((DEFLATE_LENGTH_BASE_SYMBOL, 257))                                         \
  X((DEFLATE_MAX_DIST_SYMBOLS, 32))                                            \
  X((DEFLATE_USED_DIST_SYMBOLS, 30))                                           \
  X((DEFLATE_CODELEN_SYMBOLS, 19))                                             \
  X((DEFLATE_CODELEN_MAX_BITS, 7))                                             \
  X((DEFLATE_BOUND_BASE_OVERHEAD, 256))                                        \
  X((DEFLATE_BOUND_DIVISOR, 10))                                               \
  X((ZIP_LOCAL_HEADER_SIZE, 30))                                               \
  X((ZIP_CENTRAL_HEADER_SIZE, 46))                                             \
  X((ZIP_EOCD_SIZE, 22))                                                       \
  X((ZIP_EOCD_MAX_SEARCH, 65557))                                              \
  X((ZIP_ZIP64_EOCD_SIZE, 56))                                                 \
  X((ZIP_ZIP64_EOCD_MIN_RECORD, 44))                                           \
  X((ZIP_ZIP64_LOCATOR_SIZE, 20))                                              \
  X((ZIP_ZIP64_TRAILER_TOTAL, 98))                                             \
  X((ZIP_ZIP64_EXTRA_ID, 1))                                                   \
  X((ZIP_METHOD_STORE, 0))                                                     \
  X((ZIP_METHOD_DEFLATE, 8))                                                   \
  X((ZIP_VERSION_20, 20))                                                      \
  X((ZIP_VERSION_45, 45))                                                      \
  X((ZIP_FLAG_ENCRYPTED, 0x0001))                                              \
  X((ZIP_FLAG_UTF8, 0x0800))                                                   \
  X((ZIP_DOS_DATE_DEFAULT, 0x0021))                                            \
  X((ZIP_INITIAL_BUFFER_CAPACITY, 128))                                        \
  X((ZIP_INITIAL_ENTRY_CAPACITY, 8))                                           \
  X((ZIP_SIG_LOCAL, 0x04034B50))                                               \
  X((ZIP_SIG_CENTRAL, 0x02014B50))                                             \
  X((ZIP_SIG_EOCD, 0x06054B50))                                                \
  X((ZIP_SIG_ZIP64_EOCD, 0x06064B50))                                          \
  X((ZIP_SIG_ZIP64_LOCATOR, 0x07064B50))

/* ========================================================================== */
/* Shared Enums, Buffer Type, and Internal Infrastructure                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Compression,
    ENUM_EX(Format, COMPRESSION_FORMAT_TABLE, QUALIFIED),
    ENUM_EX(Level, COMPRESSION_LEVEL_TABLE, QUALIFIED),

    /* Owned output buffer: zero-initialize, do not copy; Buffer_Free clears ownership. */
    STRUCT(Buffer,
        FIELDS(
            unsigned char *data;
            size_t size;
            size_t capacity;
            MODULE_TYPE(Memory, Allocator) allocator;
        )
    ),

    PACKAGE(Buffer,
        PROCEDURE_INLINE(Free, (MODULE_TYPE(Compression, Buffer) *buffer), {
          if (buffer != NULL) {
            if (buffer->data != NULL) {
              if (MODULE_FUNC(Memory, Allocator, IsValid)(&buffer->allocator)) {
                MODULE_FUNC(Memory, Allocator, Free)(
                    &buffer->allocator, buffer->data, buffer->capacity);
              } else {
                free(buffer->data);
              }
            }
            buffer->data = NULL;
            buffer->size = 0U;
            buffer->capacity = 0U;
            buffer->allocator.context = NULL;
            buffer->allocator.ops = NULL;
          }
        })
    ),

    INTERNAL(
        ENUM(Const, COMPRESSION_INTERNAL_CONST_TABLE),

        FUNCTION_INLINE(bool, FormatValid,
                        (MODULE_ENUM(Compression, Format) format), {
          return format == MODULE_CONST(Compression, Format, DEFLATE) ||
                 format == MODULE_CONST(Compression, Format, ZLIB) ||
                 format == MODULE_CONST(Compression, Format, GZIP);
        }),

        FUNCTION_INLINE(bool, LevelValid, (int level), {
          return level >= (int)MODULE_CONST(Compression, Level, DEFAULT) &&
                 level <= (int)MODULE_CONST(Compression, Level, BEST);
        }),

        FUNCTION_INLINE(bool, Overlap,
                        (const void *a, size_t aSize, const void *b,
                         size_t bSize), {
          uintptr_t x = (uintptr_t)a;
          uintptr_t y = (uintptr_t)b;
          return aSize > 0U && bSize > 0U &&
                 (x <= y ? (y - x) < aSize : (x - y) < bSize);
        }),

        FUNCTION_INLINE(uint16_t, ReadLE16, (const unsigned char *p), {
          return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8U));
        }),

        FUNCTION_INLINE(uint32_t, ReadLE32, (const unsigned char *p), {
          return (uint32_t)p[0] | ((uint32_t)p[1] << 8U) |
                 ((uint32_t)p[2] << 16U) | ((uint32_t)p[3] << 24U);
        }),

        FUNCTION_INLINE(uint64_t, ReadLE64, (const unsigned char *p), {
          return (uint64_t)MODULE_IFUNC(Compression, ReadLE32)(p) |
                 ((uint64_t)MODULE_IFUNC(Compression, ReadLE32)(p + 4) << 32U);
        }),

        PROCEDURE_INLINE(WriteLE16, (unsigned char *p, unsigned int value), {
          p[0] = (unsigned char)(value & 0xFFU);
          p[1] = (unsigned char)((value >> 8U) & 0xFFU);
        }),

        PROCEDURE_INLINE(WriteLE32, (unsigned char *p, uint32_t value), {
          p[0] = (unsigned char)(value & 0xFFU);
          p[1] = (unsigned char)((value >> 8U) & 0xFFU);
          p[2] = (unsigned char)((value >> 16U) & 0xFFU);
          p[3] = (unsigned char)((value >> 24U) & 0xFFU);
        }),

        PROCEDURE_INLINE(WriteLE64, (unsigned char *p, uint64_t value), {
          MODULE_IFUNC(Compression, WriteLE32)(p, (uint32_t)value);
          MODULE_IFUNC(Compression, WriteLE32)(p + 4, (uint32_t)(value >> 32U));
        }),

        FUNCTION_INLINE(uint32_t, ReadBE32, (const unsigned char *p), {
          return ((uint32_t)p[0] << 24U) | ((uint32_t)p[1] << 16U) |
                 ((uint32_t)p[2] << 8U) | (uint32_t)p[3];
        }),

        PROCEDURE_INLINE(WriteBE32, (unsigned char *p, uint32_t value), {
          p[0] = (unsigned char)((value >> 24U) & 0xFFU);
          p[1] = (unsigned char)((value >> 16U) & 0xFFU);
          p[2] = (unsigned char)((value >> 8U) & 0xFFU);
          p[3] = (unsigned char)(value & 0xFFU);
        })
    )
));

/* EOF */
