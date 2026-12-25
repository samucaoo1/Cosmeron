#pragma once

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Memory/Stream.h"
#include "../../../Core/Module/Module.h"
#include "../../Encoding/CBOR/CBOR.h"
#include "../../Parsing/JSON/JSON.h"
#include "../../Parsing/TOML/TOML.h"
#include "../../Parsing/YAML/YAML.h"
#include "../../Text/View/View.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(SERIALIZE_DISABLE_FUNCTION_TABLE) &&                               \
    !defined(COSMERON_DISABLE_FT_Serialize)
#define COSMERON_DISABLE_FT_Serialize 1
#endif
#if defined(SERIALIZE_SCHEMA_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Serialize_Schema)
#define COSMERON_DISABLE_FT_Serialize_Schema 1
#endif
#if defined(SERIALIZE_CODEC_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Serialize_Codec)
#define COSMERON_DISABLE_FT_Serialize_Codec 1
#endif
#if defined(SERIALIZE_JSON_CODEC_DISABLE_FUNCTION_TABLE) &&                    \
    !defined(COSMERON_DISABLE_FT_Serialize_JsonCodec)
#define COSMERON_DISABLE_FT_Serialize_JsonCodec 1
#endif
#if defined(SERIALIZE_TOML_CODEC_DISABLE_FUNCTION_TABLE) &&                    \
    !defined(COSMERON_DISABLE_FT_Serialize_TomlCodec)
#define COSMERON_DISABLE_FT_Serialize_TomlCodec 1
#endif
#if defined(SERIALIZE_YAML_CODEC_DISABLE_FUNCTION_TABLE) &&                    \
    !defined(COSMERON_DISABLE_FT_Serialize_YamlCodec)
#define COSMERON_DISABLE_FT_Serialize_YamlCodec 1
#endif
#if defined(SERIALIZE_BINARY_CODEC_DISABLE_FUNCTION_TABLE) &&                  \
    !defined(COSMERON_DISABLE_FT_Serialize_BinaryCodec)
#define COSMERON_DISABLE_FT_Serialize_BinaryCodec 1
#endif

/* ========================================================================== */
/* Internal Constants Table (Row-Tuple Pattern)                               */
/* ========================================================================== */

#define SERIALIZE_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define SERIALIZE_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define SERIALIZE_INTERNAL_CONST_GET(FIELD, ROW)                               \
  PP_OP_CAT2(SERIALIZE_INTERNAL_CONST_COL_, FIELD) ROW

#define SERIALIZE_INTERNAL_CONST_TABLE(X)                                      \
  X((MAX_DEPTH, 32))                                                           \
  X((BINARY_MAGIC, 0x43534552U))                                               \
  X((BINARY_VERSION, 1U))

/* ========================================================================== */
/* Shared Internal Helpers                                                    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Serialize,
    INTERNAL(
        ENUM(Const, SERIALIZE_INTERNAL_CONST_TABLE),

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
          return MODULE_IFUNC(Serialize, AppendBytes)(dst, cap, pos, s,
                                                      strlen(s));
        }),

        FUNCTION_INLINE(OPSTATUS, AppendQuotedStr,
                        (char *dst, size_t cap, size_t *pos, const char *s,
                         size_t len), {
          OPSTATUS st =
              MODULE_IFUNC(Serialize, AppendBytes)(dst, cap, pos, "\"", 1U);
          if (st != STATUS_CONST(SUCCESS)) return st;
          for (size_t i = 0U; i < len; ++i) {
            char c = s[i];
            if (c == '"' || c == '\\') {
              char esc[2] = {'\\', c};
              st = MODULE_IFUNC(Serialize, AppendBytes)(dst, cap, pos, esc, 2U);
            } else if (c == '\n') {
              st = MODULE_IFUNC(Serialize, AppendBytes)(dst, cap, pos, "\\n",
                                                        2U);
            } else if (c == '\r') {
              st = MODULE_IFUNC(Serialize, AppendBytes)(dst, cap, pos, "\\r",
                                                        2U);
            } else if (c == '\t') {
              st = MODULE_IFUNC(Serialize, AppendBytes)(dst, cap, pos, "\\t",
                                                        2U);
            } else {
              st = MODULE_IFUNC(Serialize, AppendBytes)(dst, cap, pos, &c, 1U);
            }
            if (st != STATUS_CONST(SUCCESS)) return st;
          }
          return MODULE_IFUNC(Serialize, AppendBytes)(dst, cap, pos, "\"", 1U);
        }),

        FUNCTION_INLINE(OPSTATUS, AppendI64,
                        (char *dst, size_t cap, size_t *pos, int64_t val), {
          char tmp[32];
          int n = snprintf(tmp, sizeof(tmp), "%lld", (long long)val);
          if (n < 0) return STATUS_CONST(GENERIC_ERROR);
          return MODULE_IFUNC(Serialize, AppendBytes)(dst, cap, pos, tmp,
                                                      (size_t)n);
        }),

        FUNCTION_INLINE(OPSTATUS, AppendU64,
                        (char *dst, size_t cap, size_t *pos, uint64_t val), {
          char tmp[32];
          int n = snprintf(tmp, sizeof(tmp), "%llu", (unsigned long long)val);
          if (n < 0) return STATUS_CONST(GENERIC_ERROR);
          return MODULE_IFUNC(Serialize, AppendBytes)(dst, cap, pos, tmp,
                                                      (size_t)n);
        }),

        FUNCTION_INLINE(OPSTATUS, AppendF64,
                        (char *dst, size_t cap, size_t *pos, double val), {
          char tmp[48];
          int n = snprintf(tmp, sizeof(tmp), "%.15g", val);
          if (n < 0) return STATUS_CONST(GENERIC_ERROR);
          return MODULE_IFUNC(Serialize, AppendBytes)(dst, cap, pos, tmp,
                                                      (size_t)n);
        }),

        FUNCTION_INLINE(OPSTATUS, ParseBoolView,
                        (MODULE_TYPE(Text, View8) v, bool *outVal), {
          if (v.size == 4U && memcmp(v.data, "true", 4U) == 0) {
            *outVal = true;
            return STATUS_CONST(SUCCESS);
          }
          if (v.size == 5U && memcmp(v.data, "false", 5U) == 0) {
            *outVal = false;
            return STATUS_CONST(SUCCESS);
          }
          return STATUS_CONST(INVALID_SEQUENCE);
        }),

        FUNCTION_INLINE(OPSTATUS, ParseI64View,
                        (MODULE_TYPE(Text, View8) v, int64_t *outVal), {
          if (v.data == NULL || v.size == 0U || v.size >= 40U) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          char buf[40];
          memcpy(buf, v.data, v.size);
          buf[v.size] = '\0';
          char *end = NULL;
          long long parsed = strtoll(buf, &end, 10);
          if (end != buf + v.size) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          *outVal = (int64_t)parsed;
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(OPSTATUS, ParseU64View,
                        (MODULE_TYPE(Text, View8) v, uint64_t *outVal), {
          if (v.data == NULL || v.size == 0U || v.size >= 40U) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          char buf[40];
          memcpy(buf, v.data, v.size);
          buf[v.size] = '\0';
          char *end = NULL;
          unsigned long long parsed = strtoull(buf, &end, 10);
          if (end != buf + v.size) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          *outVal = (uint64_t)parsed;
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(OPSTATUS, ParseF64View,
                        (MODULE_TYPE(Text, View8) v, double *outVal), {
          if (v.data == NULL || v.size == 0U || v.size >= 64U) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          char buf[64];
          memcpy(buf, v.data, v.size);
          buf[v.size] = '\0';
          char *end = NULL;
          double parsed = strtod(buf, &end);
          if (end != buf + v.size) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          *outVal = parsed;
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(OPSTATUS, AppendIndent,
                        (char *dst, size_t cap, size_t *pos, size_t depth), {
          for (size_t i = 0U; i < depth; ++i) {
            OPSTATUS st =
                MODULE_IFUNC(Serialize, AppendBytes)(dst, cap, pos, "  ", 2U);
            if (st != STATUS_CONST(SUCCESS)) return st;
          }
          return STATUS_CONST(SUCCESS);
        })
    )
));

/* EOF */
