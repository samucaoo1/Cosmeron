#pragma once

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Module/Module.h"
#include "../../Text/Unicode/UTF8.h"
#include "../../Text/View/View.h"

#include <errno.h>
#include <float.h>
#include <locale.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(PARSING_DISABLE_FUNCTION_TABLE) &&                                 \
    !defined(COSMERON_DISABLE_FT_Parsing)
#define COSMERON_DISABLE_FT_Parsing 1
#endif
#if defined(PARSING_DIAGNOSTIC_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Parsing_Diagnostic)
#define COSMERON_DISABLE_FT_Parsing_Diagnostic 1
#endif
#if defined(PARSING_SLICE_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Parsing_Slice)
#define COSMERON_DISABLE_FT_Parsing_Slice 1
#endif
#if defined(PARSING_CSV_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_Parsing_CSV)
#define COSMERON_DISABLE_FT_Parsing_CSV 1
#endif
#if defined(PARSING_INI_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_Parsing_INI)
#define COSMERON_DISABLE_FT_Parsing_INI 1
#endif
#if defined(PARSING_JSON_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Parsing_JSON)
#define COSMERON_DISABLE_FT_Parsing_JSON 1
#endif
#if defined(PARSING_TOML_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Parsing_TOML)
#define COSMERON_DISABLE_FT_Parsing_TOML 1
#endif
#if defined(PARSING_XML_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_Parsing_XML)
#define COSMERON_DISABLE_FT_Parsing_XML 1
#endif
#if defined(PARSING_YAML_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Parsing_YAML)
#define COSMERON_DISABLE_FT_Parsing_YAML 1
#endif

/* ========================================================================== */
/* X-Macro Tables (Decoupled Row-Tuple Pattern)                               */
/* ========================================================================== */

#define PARSING_LIMIT_COL_NAME(NAME, VALUE) NAME
#define PARSING_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define PARSING_LIMIT_GET(FIELD, ROW) PP_OP_CAT2(PARSING_LIMIT_COL_, FIELD) ROW

#define PARSING_LIMIT_TABLE(X)                                                 \
  X((DEFAULT_DEPTH, 64))                                                       \
  X((DEFAULT_NODES, 100000))                                                   \
  X((DEFAULT_BYTES, 16777216))

#define PARSING_DIAGNOSTIC_CODE_COL_NAME(NAME, VALUE, LABEL) NAME
#define PARSING_DIAGNOSTIC_CODE_COL_VALUE(NAME, VALUE, LABEL) VALUE
#define PARSING_DIAGNOSTIC_CODE_COL_LABEL(NAME, VALUE, LABEL) LABEL
#define PARSING_DIAGNOSTIC_CODE_GET(FIELD, ROW)                                \
  PP_OP_CAT2(PARSING_DIAGNOSTIC_CODE_COL_, FIELD) ROW

#define PARSING_DIAGNOSTIC_CODE_TABLE(X)                                       \
  X((NONE, 0, "NONE"))                                                         \
  X((SYNTAX, 1, "SYNTAX"))                                                     \
  X((ENCODING, 2, "ENCODING"))                                                 \
  X((DUPLICATE, 3, "DUPLICATE"))                                               \
  X((DEPTH, 4, "DEPTH"))                                                       \
  X((LIMIT, 5, "LIMIT"))                                                       \
  X((UNSUPPORTED, 6, "UNSUPPORTED"))

/* ========================================================================== */
/* Shared Enums, Structs & Internal Infrastructure                            */
/* ========================================================================== */

#define COSMERON_MACRO_INTERNAL_PARSING_DIAG_DISP(TARGET, ENUM_NAME, ROW)      \
  MODULE_CONST(Parsing, DiagnosticCode, PARSING_DIAGNOSTIC_CODE_GET(NAME, ROW)) = \
      PARSING_DIAGNOSTIC_CODE_GET(VALUE, ROW),

#define COSMERON_MACRO_INTERNAL_PARSING_DIAG_CASE(ROW)                         \
  case MODULE_CONST(Parsing, DiagnosticCode,                                   \
                    PARSING_DIAGNOSTIC_CODE_GET(NAME, ROW)):                   \
    return PARSING_DIAGNOSTIC_CODE_GET(LABEL, ROW);

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Parsing,
    ENUM_EX(Limit, PARSING_LIMIT_TABLE, QUALIFIED),
    ENUM_EX(DiagnosticCode, PARSING_DIAGNOSTIC_CODE_TABLE,
            COSMERON_MACRO_INTERNAL_PARSING_DIAG_DISP),

    STRUCT(Diagnostic,
        FIELDS(
            MODULE_ENUM(Parsing, DiagnosticCode) code;
            size_t offset;
            size_t line;
            size_t column;
        )
    ),

    STRUCT(Limits,
        FIELDS(
            size_t maxDepth;
            size_t maxNodes;
            size_t maxBytes;
        )
    ),

    ISTRUCT(Buffer,
        FIELDS(
            char *data;
            size_t size;
            size_t capacity;
        )
    ),

    ISTRUCT(Cursor,
        FIELDS(
            const char *source;
            size_t size;
            size_t position;
            size_t nodes;
            MODULE_TYPE(Parsing, Limits) limits;
            MODULE_TYPE(Parsing, Diagnostic) *diagnostic;
        )
    ),

    INTERNAL(
        FUNCTION_INLINE(MODULE_TYPE(Text, View8), Slice,
                        (const char *data, size_t size), {
          return MODULE_FUNC(Text, View8, Create)(data, size);
        }),

        OPERATION_INLINE(Append,
                         (MODULE_ITYPE(Parsing, Buffer) *buffer,
                          const char *data, size_t size), {
          size_t required;
          size_t capacity;
          void *memory;
          OPSTATUS status;
          if (buffer == NULL) {
            return STATUS_CONST(SUCCESS);
          }
          if (size > SIZE_MAX - buffer->size - 1U) {
            return STATUS_CONST(OUT_OF_RANGE);
          }
          required = buffer->size + size + 1U;
          if (required > buffer->capacity) {
            capacity = buffer->capacity != 0U ? buffer->capacity : 64U;
            while (capacity < required) {
              if (capacity > SIZE_MAX / 2U) {
                capacity = required;
                break;
              }
              capacity *= 2U;
            }
            memory = buffer->data;
            status = MODULE_FUNC(Memory, Alloc, ReallocBytes)(&memory, capacity);
            if (status != STATUS_CONST(SUCCESS)) {
              return status;
            }
            buffer->data = (char *)memory;
            buffer->capacity = capacity;
          }
          if (size != 0U) {
            memcpy(buffer->data + buffer->size, data, size);
          }
          buffer->size += size;
          buffer->data[buffer->size] = '\0';
          return STATUS_CONST(SUCCESS);
        }),

        OPERATION_INLINE(Copy,
                         (MODULE_TYPE(Text, View8) input, char **out), {
          MODULE_ITYPE(Parsing, Buffer) buffer = {0};
          OPSTATUS status =
              MODULE_IFUNC(Parsing, Append)(&buffer, input.data, input.size);
          if (status == STATUS_CONST(SUCCESS)) {
            *out = buffer.data;
          }
          return status;
        }),

        OPERATION_INLINE(Output,
                         (MODULE_ITYPE(Parsing, Buffer) *buffer, char *output,
                          size_t capacity, size_t *outSize), {
          OPSTATUS status = STATUS_CONST(SUCCESS);
          if (outSize == NULL || (output == NULL && capacity != 0U)) {
            status = STATUS_CONST(INVALID_ARGUMENT);
          } else {
            *outSize = buffer->size;
            if (output == NULL || capacity <= buffer->size) {
              status = STATUS_CONST(INSUFFICIENT_SPACE);
            } else {
              if (buffer->size != 0U) {
                memmove(output, buffer->data, buffer->size);
              }
              output[buffer->size] = '\0';
            }
          }
          (void)MODULE_FUNC(Memory, Alloc, Free)(&buffer->data);
          buffer->size = 0U;
          buffer->capacity = 0U;
          return status;
        }),

        PREDICATE_INLINE(IsSpace, (char c), {
          return c == ' ' || c == '\t' || c == '\r' || c == '\n';
        }),

        FUNCTION_INLINE(MODULE_TYPE(Text, View8), Trim,
                        (MODULE_TYPE(Text, View8) slice), {
          return MODULE_FUNC(Text, View8, Trim)(slice);
        }),

        PREDICATE_INLINE(Equal,
                         (MODULE_TYPE(Text, View8) a,
                          MODULE_TYPE(Text, View8) b), {
          return MODULE_FUNC(Text, View8, Equal)(a, b);
        }),

        OPERATION_INLINE(Fail,
                         (MODULE_ITYPE(Parsing, Cursor) *cursor,
                          MODULE_ENUM(Parsing, DiagnosticCode) code,
                          OPSTATUS status), {
          if (cursor->diagnostic != NULL) {
            size_t i;
            size_t line = 1U;
            size_t column = 1U;
            for (i = 0U; i < cursor->position && i < cursor->size; ++i) {
              if (cursor->source[i] == '\r') {
                ++line;
                column = 1U;
              } else if (cursor->source[i] == '\n') {
                if (i == 0U || cursor->source[i - 1U] != '\r') {
                  ++line;
                }
                column = 1U;
              } else {
                ++column;
              }
            }
            cursor->diagnostic->code = code;
            cursor->diagnostic->offset = cursor->position;
            cursor->diagnostic->line = line;
            cursor->diagnostic->column = column;
          }
          return status;
        }),

        OPERATION_INLINE(CursorCreate,
                         (const char *source, size_t size,
                          const MODULE_TYPE(Parsing, Limits) *limits,
                          MODULE_TYPE(Parsing, Diagnostic) *diagnostic,
                          MODULE_ITYPE(Parsing, Cursor) *out), {
          MODULE_ITYPE(Parsing, Cursor) cursor = {0};
          if ((source == NULL && size != 0U) || out == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          cursor.source = source != NULL ? source : "";
          cursor.size = size;
          cursor.diagnostic = diagnostic;
          cursor.limits.maxDepth =
              (size_t)MODULE_CONST(Parsing, Limit, DEFAULT_DEPTH);
          cursor.limits.maxNodes =
              (size_t)MODULE_CONST(Parsing, Limit, DEFAULT_NODES);
          cursor.limits.maxBytes =
              (size_t)MODULE_CONST(Parsing, Limit, DEFAULT_BYTES);
          if (limits != NULL) {
            cursor.limits = *limits;
          }
          if (cursor.limits.maxDepth == 0U ||
              cursor.limits.maxDepth >
                  (size_t)MODULE_CONST(Parsing, Limit, DEFAULT_DEPTH) ||
              cursor.limits.maxNodes == 0U || cursor.limits.maxBytes == 0U) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          if (size > cursor.limits.maxBytes) {
            return MODULE_IFUNC(Parsing, Fail)(
                &cursor, MODULE_CONST(Parsing, DiagnosticCode, LIMIT),
                STATUS_CONST(OUT_OF_RANGE));
          }
          if (!MODULE_FUNC(Text, View8, Validate)(
                  MODULE_FUNC(Text, View8, Create)(cursor.source, size))) {
            size_t units = 0U;
            MODULE_TYPE(Text, Char32) cp = 0U;
            while (cursor.position < size &&
                   MODULE_FUNC(Text, UTF8, Decode)(
                       (const unsigned char *)cursor.source + cursor.position,
                       size - cursor.position, &cp,
                       &units) == STATUS_CONST(SUCCESS)) {
              cursor.position += units;
            }
            return MODULE_IFUNC(Parsing, Fail)(
                &cursor, MODULE_CONST(Parsing, DiagnosticCode, ENCODING),
                STATUS_CONST(INVALID_SEQUENCE));
          }
          if (size >= 3U && memcmp(cursor.source, "\xef\xbb\xbf", 3U) == 0) {
            cursor.position = 3U;
          }
          *out = cursor;
          return STATUS_CONST(SUCCESS);
        }),

        PREDICATE_INLINE(ReadLine,
                         (MODULE_ITYPE(Parsing, Cursor) *cursor,
                          MODULE_TYPE(Text, View8) *out), {
          size_t start = cursor->position;
          if (start >= cursor->size) {
            return false;
          }
          while (cursor->position < cursor->size &&
                 cursor->source[cursor->position] != '\n' &&
                 cursor->source[cursor->position] != '\r') {
            ++cursor->position;
          }
          *out = MODULE_IFUNC(Parsing, Slice)(
              cursor->source + start, cursor->position - start);
          if (cursor->position < cursor->size &&
              cursor->source[cursor->position++] == '\r' &&
              cursor->position < cursor->size &&
              cursor->source[cursor->position] == '\n') {
            ++cursor->position;
          }
          return true;
        }),

        FUNCTION_INLINE(int, HexDigit, (char c), {
          if (c >= '0' && c <= '9') {
            return c - '0';
          }
          if (c >= 'a' && c <= 'f') {
            return c - 'a' + 10;
          }
          if (c >= 'A' && c <= 'F') {
            return c - 'A' + 10;
          }
          return -1;
        }),

        OPERATION_INLINE(UnicodeEscape,
                         (MODULE_ITYPE(Parsing, Cursor) *cursor,
                          size_t digits,
                          MODULE_ITYPE(Parsing, Buffer) *buffer), {
          uint32_t codepoint = 0U;
          size_t i;
          size_t units = 0U;
          unsigned char encoded[4];
          OPSTATUS status;
          if (cursor->size - cursor->position < digits) {
            return STATUS_CONST(INCOMPLETE_SEQUENCE);
          }
          for (i = 0U; i < digits; ++i) {
            int digit =
                MODULE_IFUNC(Parsing, HexDigit)(cursor->source[cursor->position]);
            if (digit < 0) {
              return STATUS_CONST(INVALID_SEQUENCE);
            }
            codepoint = codepoint * 16U + (unsigned int)digit;
            ++cursor->position;
          }
          if (codepoint > 0x10FFFFU ||
              (codepoint >= 0xD800U && codepoint <= 0xDFFFU)) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          status = MODULE_FUNC(Text, UTF8, Encode)(
              codepoint, encoded, sizeof(encoded), &units);
          return status == STATUS_CONST(SUCCESS)
                     ? MODULE_IFUNC(Parsing, Append)(
                           buffer, (const char *)encoded, units)
                     : status;
        }),

        OPERATION_INLINE(AllocNode,
                         (MODULE_ITYPE(Parsing, Cursor) *cursor,
                          size_t nodeSize, void **outMemory), {
          void *memory = NULL;
          OPSTATUS status;
          if (++cursor->nodes > cursor->limits.maxNodes) {
            return MODULE_IFUNC(Parsing, Fail)(
                cursor, MODULE_CONST(Parsing, DiagnosticCode, LIMIT),
                STATUS_CONST(OUT_OF_RANGE));
          }
          status = MODULE_FUNC(Memory, Alloc, Bytes)(&memory, nodeSize);
          if (status != STATUS_CONST(SUCCESS)) {
            return status;
          }
          memset(memory, 0, nodeSize);
          *outMemory = memory;
          return STATUS_CONST(SUCCESS);
        }),

        OPERATION_INLINE(RejectControlChars,
                         (MODULE_ITYPE(Parsing, Cursor) *cursor), {
          size_t index;
          for (index = 0U; index < cursor->size; ++index) {
            unsigned char byte = (unsigned char)cursor->source[index];
            if ((byte < 0x20U && byte != '\t' && byte != '\r' &&
                 byte != '\n') ||
                byte == 0x7FU) {
              cursor->position = index;
              return MODULE_IFUNC(Parsing, Fail)(
                  cursor, MODULE_CONST(Parsing, DiagnosticCode, SYNTAX),
                  STATUS_CONST(INVALID_SEQUENCE));
            }
          }
          return STATUS_CONST(SUCCESS);
        })
    ),

    PACKAGE(Diagnostic,
        FUNCTION_INLINE(const char *, CodeName,
                        (MODULE_ENUM(Parsing, DiagnosticCode) code), {
          switch (code) {
            PARSING_DIAGNOSTIC_CODE_TABLE(
                COSMERON_MACRO_INTERNAL_PARSING_DIAG_CASE)
          default:
            return "UNKNOWN";
          }
        })
    )
));

#undef COSMERON_MACRO_INTERNAL_PARSING_DIAG_DISP
#undef COSMERON_MACRO_INTERNAL_PARSING_DIAG_CASE

/* EOF */
