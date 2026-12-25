#pragma once

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"
#include "../../Text/Unicode/Codepoint.h"
#include "../../Text/Unicode/UTF8.h"
#include "../../Text/View/View.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(PATTERN_DISABLE_FUNCTION_TABLE) &&                                 \
    !defined(COSMERON_DISABLE_FT_Pattern)
#define COSMERON_DISABLE_FT_Pattern 1
#endif
#if defined(PATTERN_GLOB_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Pattern_Glob)
#define COSMERON_DISABLE_FT_Pattern_Glob 1
#endif
#if defined(PATTERN_REGEX_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Pattern_Regex)
#define COSMERON_DISABLE_FT_Pattern_Regex 1
#endif
#if defined(PATTERN_REGEXUTIL_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Pattern_RegexUtil)
#define COSMERON_DISABLE_FT_Pattern_RegexUtil 1
#endif
#if defined(PATTERN_WALK_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Pattern_Walk)
#define COSMERON_DISABLE_FT_Pattern_Walk 1
#endif

/* ========================================================================== */
/* Internal Constants Table                                                   */
/* ========================================================================== */

#define PATTERN_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define PATTERN_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define PATTERN_INTERNAL_CONST_GET(FIELD, ROW)                                 \
  PP_OP_CAT2(PATTERN_INTERNAL_CONST_COL_, FIELD) ROW

#define PATTERN_INTERNAL_CONST_TABLE(X)                                        \
  X((MAX_CAPTURE_GROUPS, 16))                                                  \
  X((MAX_CAPTURE_SLOTS, 32))                                                   \
  X((MAX_PATTERN_STATES, 4096))                                                \
  X((MAX_REPEAT_BOUND, 1000))                                                  \
  X((MAX_NESTING_DEPTH, 64))                                                   \
  X((MAX_BRACE_DEPTH, 16))                                                     \
  X((MAX_WALK_DEPTH, 64))                                                      \
  X((DFA_CACHE_LIMIT, 256))                                                    \
  X((ASCII_LOWER_A, 97))                                                       \
  X((ASCII_LOWER_Z, 122))                                                      \
  X((ASCII_UPPER_A, 65))                                                       \
  X((ASCII_UPPER_Z, 90))                                                       \
  X((ASCII_CASE_DIFF, 32))                                                     \
  X((ASCII_DIGIT_0, 48))                                                       \
  X((ASCII_DIGIT_9, 57))                                                       \
  X((ASCII_HEX_UPPER_F, 70))                                                   \
  X((ASCII_HEX_LOWER_F, 102))                                                  \
  X((ASCII_UNDERSCORE, 95))                                                    \
  X((ASCII_PRINT_MIN, 32))                                                     \
  X((ASCII_PRINT_MAX, 126))                                                    \
  X((ASCII_DEL, 127))                                                          \
  X((UTF8_MAX_BYTES, 4))                                                       \
  X((UTF8_INVALID_REPLACEMENT, 0xFFFD))                                        \
  X((UNICODE_MAX_CODEPOINT, 0x10FFFF))                                         \
  X((GLOB_MAX_STACK_BUF, 512))                                                 \
  X((WALK_PATH_MAX_BUF, 4096))

/* ========================================================================== */
/* Shared Types & Internal Infrastructure                                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Pattern,
    STRUCT(Span,
        FIELDS(
            size_t start;
            size_t end;
            bool matched;
        )
    ),

    INTERNAL(
        ENUM(Const, PATTERN_INTERNAL_CONST_TABLE),

        FUNCTION_INLINE(MODULE_TYPE(Text, Char32), FoldAscii,
                        (MODULE_TYPE(Text, Char32) cp), {
          if (cp >= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_UPPER_A) &&
              cp <= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_UPPER_Z)) {
            return cp + (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_CASE_DIFF);
          }
          return cp;
        }),

        FUNCTION_INLINE(bool, IsAsciiDigit, (MODULE_TYPE(Text, Char32) cp), {
          return cp >= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_DIGIT_0) &&
                 cp <= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_DIGIT_9);
        }),

        FUNCTION_INLINE(bool, IsAsciiUpper, (MODULE_TYPE(Text, Char32) cp), {
          return cp >= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_UPPER_A) &&
                 cp <= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_UPPER_Z);
        }),

        FUNCTION_INLINE(bool, IsAsciiLower, (MODULE_TYPE(Text, Char32) cp), {
          return cp >= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_LOWER_A) &&
                 cp <= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_LOWER_Z);
        }),

        FUNCTION_INLINE(bool, IsAsciiAlpha, (MODULE_TYPE(Text, Char32) cp), {
          return MODULE_IFUNC(Pattern, IsAsciiUpper)(cp) ||
                 MODULE_IFUNC(Pattern, IsAsciiLower)(cp);
        }),

        FUNCTION_INLINE(bool, IsAsciiAlnum, (MODULE_TYPE(Text, Char32) cp), {
          return MODULE_IFUNC(Pattern, IsAsciiAlpha)(cp) ||
                 MODULE_IFUNC(Pattern, IsAsciiDigit)(cp);
        }),

        FUNCTION_INLINE(bool, IsAsciiWord, (MODULE_TYPE(Text, Char32) cp), {
          return MODULE_IFUNC(Pattern, IsAsciiAlnum)(cp) ||
                 cp == (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_UNDERSCORE);
        }),

        FUNCTION_INLINE(bool, IsAsciiSpace, (MODULE_TYPE(Text, Char32) cp), {
          return cp == (MODULE_TYPE(Text, Char32))' ' ||
                 cp == (MODULE_TYPE(Text, Char32))'\t' ||
                 cp == (MODULE_TYPE(Text, Char32))'\n' ||
                 cp == (MODULE_TYPE(Text, Char32))'\r' ||
                 cp == (MODULE_TYPE(Text, Char32))'\v' ||
                 cp == (MODULE_TYPE(Text, Char32))'\f';
        }),

        FUNCTION_INLINE(bool, IsAsciiHex, (MODULE_TYPE(Text, Char32) cp), {
          return MODULE_IFUNC(Pattern, IsAsciiDigit)(cp) ||
                 (cp >= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_UPPER_A) &&
                  cp <= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_HEX_UPPER_F)) ||
                 (cp >= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_LOWER_A) &&
                  cp <= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_HEX_LOWER_F));
        }),

        FUNCTION_INLINE(bool, IsAsciiPunct, (MODULE_TYPE(Text, Char32) cp), {
          return cp >= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_PRINT_MIN) &&
                 cp <= (MODULE_TYPE(Text, Char32))CNS(Pattern, Internal, ASCII_PRINT_MAX) &&
                 !MODULE_IFUNC(Pattern, IsAsciiAlnum)(cp) &&
                 cp != (MODULE_TYPE(Text, Char32))' ';
        }),

        FUNCTION_INLINE(bool, IsPathSep, (MODULE_TYPE(Text, Char32) cp), {
          return cp == (MODULE_TYPE(Text, Char32))'/' ||
                 cp == (MODULE_TYPE(Text, Char32))'\\';
        }),

        FUNCTION_INLINE(bool, CodepointsEqual,
                        (MODULE_TYPE(Text, Char32) a,
                         MODULE_TYPE(Text, Char32) b,
                         bool caseInsensitive), {
          if (caseInsensitive) {
            return MODULE_IFUNC(Pattern, FoldAscii)(a) ==
                   MODULE_IFUNC(Pattern, FoldAscii)(b);
          }
          return a == b;
        }),

        FUNCTION_INLINE(size_t, DecodeNextUtf8,
                        (const char *data, size_t size, size_t offset,
                         MODULE_TYPE(Text, Char32) *outCp), {
          if (data == NULL || offset >= size) {
            if (outCp != NULL) {
              *outCp = 0U;
            }
            return 0U;
          }
          MODULE_TYPE(Text, Char32) cp = 0U;
          size_t units = 0U;
          OPSTATUS status = MODULE_FUNC(Text, UTF8, Decode)(
              (const unsigned char *)(data + offset), size - offset, &cp, &units);
          if (status == STATUS_CONST(SUCCESS) && units > 0U &&
              units <= size - offset) {
            if (outCp != NULL) {
              *outCp = cp;
            }
            return units;
          }
          /* Fallback: treat invalid byte as raw single-unit codepoint */
          if (outCp != NULL) {
            *outCp = (MODULE_TYPE(Text, Char32))(unsigned char)data[offset];
          }
          return 1U;
        }),

        FUNCTION_INLINE(size_t, DecodePrevUtf8,
                        (const char *data, size_t offset,
                         MODULE_TYPE(Text, Char32) *outCp), {
          if (data == NULL || offset == 0U) {
            if (outCp != NULL) {
              *outCp = 0U;
            }
            return 0U;
          }
          size_t start = offset - 1U;
          size_t steps = 0U;
          while (start > 0U &&
                 steps < (size_t)CNS(Pattern, Internal, UTF8_MAX_BYTES) - 1U &&
                 (((unsigned char)data[start] & 0xC0U) == 0x80U)) {
            start--;
            steps++;
          }
          MODULE_TYPE(Text, Char32) cp = 0U;
          size_t units = MODULE_IFUNC(Pattern, DecodeNextUtf8)(data, offset, start, &cp);
          if (start + units == offset) {
            if (outCp != NULL) {
              *outCp = cp;
            }
            return units;
          }
          if (outCp != NULL) {
            *outCp = (MODULE_TYPE(Text, Char32))(unsigned char)data[offset - 1U];
          }
          return 1U;
        }),

        FUNCTION_INLINE(MODULE_TYPE(Text, View8), SliceSpan,
                        (MODULE_TYPE(Text, View8) text,
                         MODULE_TYPE(Pattern, Span) span), {
          if (!span.matched || text.data == NULL || span.start > span.end ||
              span.end > text.size) {
            return MODULE_FUNC(Text, View8, Empty)();
          }
          return MODULE_FUNC(Text, View8, Create)(
              text.data + span.start, span.end - span.start);
        }),

        FUNCTION_INLINE(bool, IsViewValid, (MODULE_TYPE(Text, View8) view), {
          return view.size == 0U || view.data != NULL;
        })
    )
));

/* EOF */
