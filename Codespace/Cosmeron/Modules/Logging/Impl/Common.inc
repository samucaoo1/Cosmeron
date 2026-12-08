#pragma once

#include "../../../Core/Condition/Error.h"
#include "../../../Core/Condition/Status.h"
#include "../../../Core/Diagnostic/Context.h"
#include "../../../Core/Diagnostic/Format.h"
#include "../../../Core/Diagnostic/Stacktrace.h"
#include "../../../Core/Module/Module.h"
#include "../../Chrono/Format/Format.h"
#include "../../File/Entry/Entry.h"
#include "../../File/Stream/Stream.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(LOGGING_DISABLE_FUNCTION_TABLE) &&                                 \
    !defined(COSMERON_DISABLE_FT_Logging)
#define COSMERON_DISABLE_FT_Logging 1
#endif
#if defined(LOGGING_LEVEL_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Logging_Level)
#define COSMERON_DISABLE_FT_Logging_Level 1
#endif
#if defined(LOGGING_FIELD_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Logging_Field)
#define COSMERON_DISABLE_FT_Logging_Field 1
#endif
#if defined(LOGGING_RECORD_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Logging_Record)
#define COSMERON_DISABLE_FT_Logging_Record 1
#endif
#if defined(LOGGING_FORMAT_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Logging_Format)
#define COSMERON_DISABLE_FT_Logging_Format 1
#endif
#if defined(LOGGING_SINK_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Logging_Sink)
#define COSMERON_DISABLE_FT_Logging_Sink 1
#endif
#if defined(LOGGING_LOGGER_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Logging_Logger)
#define COSMERON_DISABLE_FT_Logging_Logger 1
#endif
#if defined(LOGGING_REGISTRY_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Logging_Registry)
#define COSMERON_DISABLE_FT_Logging_Registry 1
#endif

/* ========================================================================== */
/* X-Macro Tables (Decoupled Row-Tuple Pattern)                               */
/* ========================================================================== */

#define LOGGING_LIMIT_COL_NAME(NAME, VALUE) NAME
#define LOGGING_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define LOGGING_LIMIT_GET(FIELD, ROW) PP_OP_CAT2(LOGGING_LIMIT_COL_, FIELD) ROW

#define LOGGING_LIMIT_TABLE(X)                                                 \
  X((MAX_SINKS, 16))                                                           \
  X((MAX_MESSAGE_BUFFER, 2048))                                                \
  X((MAX_FIELDS, 8))                                                           \
  X((MAX_PATH_BUFFER, 512))

#define LOGGING_LEVEL_COL_NAME(NAME, VALUE, LABEL, COLOR) NAME
#define LOGGING_LEVEL_COL_VALUE(NAME, VALUE, LABEL, COLOR) VALUE
#define LOGGING_LEVEL_COL_LABEL(NAME, VALUE, LABEL, COLOR) LABEL
#define LOGGING_LEVEL_COL_COLOR(NAME, VALUE, LABEL, COLOR) COLOR
#define LOGGING_LEVEL_GET(FIELD, ROW) PP_OP_CAT2(LOGGING_LEVEL_COL_, FIELD) ROW

#define LOGGING_LEVEL_TABLE(X)                                                 \
  X((TRACE, 0, "TRACE", "\x1b[90m"))                                           \
  X((DEBUG, 1, "DEBUG", "\x1b[36m"))                                           \
  X((INFO, 2, "INFO", "\x1b[32m"))                                             \
  X((WARN, 3, "WARN", "\x1b[33m"))                                             \
  X((ERROR, 4, "ERROR", "\x1b[31m"))                                           \
  X((FATAL, 5, "FATAL", "\x1b[35m"))                                           \
  X((OFF, 6, "OFF", "\x1b[0m"))

#define LOGGING_FIELD_KIND_COL_NAME(NAME, VALUE) NAME
#define LOGGING_FIELD_KIND_COL_VALUE(NAME, VALUE) VALUE
#define LOGGING_FIELD_KIND_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(LOGGING_FIELD_KIND_COL_, FIELD) ROW

#define LOGGING_FIELD_KIND_TABLE(X)                                            \
  X((STRING, 0))                                                               \
  X((INT64, 1))                                                                \
  X((UINT64, 2))                                                               \
  X((DOUBLE, 3))                                                               \
  X((BOOL, 4))

#define LOGGING_FORMAT_KIND_COL_NAME(NAME, VALUE) NAME
#define LOGGING_FORMAT_KIND_COL_VALUE(NAME, VALUE) VALUE
#define LOGGING_FORMAT_KIND_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(LOGGING_FORMAT_KIND_COL_, FIELD) ROW

#define LOGGING_FORMAT_KIND_TABLE(X)                                           \
  X((TEXT, 0))                                                                 \
  X((JSON, 1))

#define LOGGING_FORMAT_FLAG_COL_NAME(NAME, VALUE) NAME
#define LOGGING_FORMAT_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define LOGGING_FORMAT_FLAG_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(LOGGING_FORMAT_FLAG_COL_, FIELD) ROW

#define LOGGING_FORMAT_FLAG_TABLE(X)                                           \
  X((NONE, 0))                                                                 \
  X((COLORS, 1))                                                               \
  X((TIMESTAMP, 2))                                                            \
  X((SOURCE, 4))                                                               \
  X((FUNCTION, 8))                                                             \
  X((FIELDS, 16))                                                              \
  X((DEFAULT, 20))

#define LOGGING_SINK_KIND_COL_NAME(NAME, VALUE) NAME
#define LOGGING_SINK_KIND_COL_VALUE(NAME, VALUE) VALUE
#define LOGGING_SINK_KIND_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(LOGGING_SINK_KIND_COL_, FIELD) ROW

#define LOGGING_SINK_KIND_TABLE(X)                                             \
  X((CONSOLE, 0))                                                              \
  X((CFILE, 1))                                                                \
  X((STREAM, 2))                                                               \
  X((ROTATING_FILE, 3))                                                        \
  X((BUFFER, 4))                                                               \
  X((CUSTOM, 5))

/* ========================================================================== */
/* Shared Enums & Internal Infrastructure                                     */
/* ========================================================================== */

#define COSMERON_MACRO_INTERNAL_LOGGING_LEVEL_DISP(TARGET, ENUM_NAME, ROW)     \
  MODULE_CONST(Logging, Level, LOGGING_LEVEL_GET(NAME, ROW)) =                 \
      LOGGING_LEVEL_GET(VALUE, ROW),

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Logging,
    ENUM_EX(Limit, LOGGING_LIMIT_TABLE, QUALIFIED),
    ENUM_EX(Level, LOGGING_LEVEL_TABLE,
            COSMERON_MACRO_INTERNAL_LOGGING_LEVEL_DISP),
    ENUM_EX(FieldKind, LOGGING_FIELD_KIND_TABLE, QUALIFIED),
    ENUM_EX(FormatKind, LOGGING_FORMAT_KIND_TABLE, QUALIFIED),
    ENUM_EX(FormatFlag, LOGGING_FORMAT_FLAG_TABLE, QUALIFIED),
    ENUM_EX(SinkKind, LOGGING_SINK_KIND_TABLE, QUALIFIED),

    INTERNAL(
        PREDICATE_INLINE(EqualsIgnoreCaseAscii,
                         (const char *a, const char *b), {
          if (a == NULL || b == NULL) {
            return a == b;
          }
          while (*a != '\0' && *b != '\0') {
            char ca = (*a >= 'a' && *a <= 'z') ? (char)(*a - ('a' - 'A')) : *a;
            char cb = (*b >= 'a' && *b <= 'z') ? (char)(*b - ('a' - 'A')) : *b;
            if (ca != cb) {
              return false;
            }
            ++a;
            ++b;
          }
          return *a == '\0' && *b == '\0';
        }),

        PREDICATE_INLINE(IsValidLevel, (MODULE_ENUM(Logging, Level) level), {
          return level >= MODULE_CONST(Logging, Level, TRACE) &&
                 level <= MODULE_CONST(Logging, Level, OFF);
        })
    )
));

#undef COSMERON_MACRO_INTERNAL_LOGGING_LEVEL_DISP

/* EOF */
