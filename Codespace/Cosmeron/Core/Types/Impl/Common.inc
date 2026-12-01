#pragma once

#if defined(TYPE_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_Type)
#define COSMERON_DISABLE_FT_Type 1
#endif

#include "../../Algorithm/Comparison.h"
#include "../../Bit/Bit.h"
#include "../../Module/Module.h"
#include "../../Condition/Status.h"
#include "../../Preprocessor/Compiling.inc"
#include "../../Preprocessor/Operations.h"
#include "../Primitive.h"

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ==========================================================================
 * Tag Width Table (Row-Tuple Pattern)
 * ========================================================================== */

#define TYPE_BYTETAG_WIDTH_COL_SUFFIX(SUFFIX, TYPE, BYTES) SUFFIX
#define TYPE_BYTETAG_WIDTH_COL_TYPE(SUFFIX, TYPE, BYTES)   TYPE
#define TYPE_BYTETAG_WIDTH_COL_BYTES(SUFFIX, TYPE, BYTES)  BYTES
#define TYPE_BYTETAG_WIDTH_GET(FIELD, ROW)                                         \
  PP_OP_CAT2(TYPE_BYTETAG_WIDTH_COL_, FIELD) ROW

#define TYPE_BYTETAG_WIDTH_TABLE(X)                                                \
  X((16, uint16_t, 2))                                                         \
  X((32, uint32_t, 4))                                                         \
  X((64, uint64_t, 8))

#define TYPE_BYTETAG_TYPE_TABLE(X)                                             \
  X((16, uint16_t))                                                            \
  X((32, uint32_t))                                                            \
  X((64, uint64_t))

/* ==========================================================================
 * Type Width Table (Row-Tuple Pattern: Block, Bigint, Decimal, Bitset)
 * ========================================================================== */

#define TYPE_WIDTH_COL_SUFFIX(SUFFIX, TYPE, WORDS, BYTES) SUFFIX
#define TYPE_WIDTH_COL_TYPE(SUFFIX, TYPE, WORDS, BYTES)   TYPE
#define TYPE_WIDTH_COL_WORDS(SUFFIX, TYPE, WORDS, BYTES)  WORDS
#define TYPE_WIDTH_COL_BYTES(SUFFIX, TYPE, WORDS, BYTES)  BYTES
#define TYPE_WIDTH_GET(FIELD, ROW) PP_OP_CAT2(TYPE_WIDTH_COL_, FIELD) ROW

#define TYPE_WIDTH_TABLE(X)                                                    \
  X((128, uint64_t, 2, 16))                                                    \
  X((256, uint64_t, 4, 32))                                                    \
  X((512, uint64_t, 8, 64))                                                    \
  X((1024, uint64_t, 16, 128))

#define TYPE_WIDTH_TYPE_TABLE(X)                                               \
  X((128, uint64_t))                                                           \
  X((256, uint64_t))                                                           \
  X((512, uint64_t))                                                           \
  X((1024, uint64_t))

/* ==========================================================================
 * Module Template Forwarding Helper
 * ========================================================================== */

#ifndef TEMPLATE_Type
#define TEMPLATE_Type(TARGET, ...) NS(TEMPLATE_Type, TARGET)(__VA_ARGS__)
#endif

/* ========================================================================== */
/* ByteTag Internal Constants & Shared Helpers (Zero FunctionTable Overhead)  */
/* ========================================================================== */

#define TYPE_BYTETAG_CONST_COL_NAME(NAME, VALUE) NAME
#define TYPE_BYTETAG_CONST_COL_VALUE(NAME, VALUE) VALUE
#define TYPE_BYTETAG_CONST_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(TYPE_BYTETAG_CONST_COL_, FIELD) ROW

#define TYPE_BYTETAG_CONST_TABLE(X)                                            \
  X((ASCII_PRINTABLE_MIN, 0x20U))                                              \
  X((ASCII_PRINTABLE_MAX, 0x7EU))

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Type,
  INTERNAL_EX(ByteTag,
    ENUM_EX(Const, TYPE_BYTETAG_CONST_TABLE, PLAIN),

    PROCEDURE(UnpackText, (uint64_t value, size_t byteCount, char *outText), {
      const size_t bitsPerByte = CNS(Bit, Internal, BITS_PER_BYTE);
      for (size_t i = 0U; i < byteCount; ++i) {
        const size_t shift = (byteCount - 1U - i) * bitsPerByte;
        outText[i] =
            (char)((value >> shift) & CNS(Bit, Internal, BYTE_ALL_ONES));
      }
      outText[byteCount] = '\0';
    }),

    FUNCTION(uint64_t, PackBE,
             (const uint8_t *src, size_t available, size_t byteCount,
              char padChar, char *outText), {
      const size_t bitsPerByte = CNS(Bit, Internal, BITS_PER_BYTE);
      uint64_t val = 0U;
      for (size_t i = 0U; i < byteCount; ++i) {
        const char c = (src && i < available) ? (char)src[i] : padChar;
        outText[i] = c;
        const size_t shift = (byteCount - 1U - i) * bitsPerByte;
        val |= ((uint64_t)(uint8_t)c) << shift;
      }
      outText[byteCount] = '\0';
      return val;
    }),

    FUNCTION(uint64_t, PackLE, (const uint8_t *src, size_t byteCount), {
      const size_t bitsPerByte = CNS(Bit, Internal, BITS_PER_BYTE);
      uint64_t val = 0U;
      for (size_t i = 0U; i < byteCount; ++i) {
        const size_t shift = i * bitsPerByte;
        val |= ((uint64_t)src[i]) << shift;
      }
      return val;
    }),

    PROCEDURE(WriteBytes,
              (uint64_t value, size_t byteCount, void *dest, bool bigEndian), {
      const size_t bitsPerByte = CNS(Bit, Internal, BITS_PER_BYTE);
      uint8_t *outBytes = (uint8_t *)dest;
      for (size_t i = 0U; i < byteCount; ++i) {
        const size_t shift =
            (bigEndian ? (byteCount - 1U - i) : i) * bitsPerByte;
        outBytes[i] =
            (uint8_t)((value >> shift) & CNS(Bit, Internal, BYTE_ALL_ONES));
      }
    }),

    PROCEDURE(FormatPrintable,
              (const char *text, size_t byteCount, char *dest), {
      for (size_t i = 0U; i < byteCount; ++i) {
        const uint8_t c = (uint8_t)text[i];
        dest[i] = (c >= CNS(Type, ByteTag, Internal, ASCII_PRINTABLE_MIN) &&
                   c <= CNS(Type, ByteTag, Internal, ASCII_PRINTABLE_MAX))
                      ? (char)c
                      : '.';
      }
      dest[byteCount] = '\0';
    }),

    PREDICATE(IsPrintableText, (const char *text, size_t byteCount), {
      for (size_t i = 0U; i < byteCount; ++i) {
        const uint8_t c = (uint8_t)text[i];
        if (c < CNS(Type, ByteTag, Internal, ASCII_PRINTABLE_MIN) ||
            c > CNS(Type, ByteTag, Internal, ASCII_PRINTABLE_MAX)) {
          return false;
        }
      }
      return true;
    })
  )
));

/* EOF */
