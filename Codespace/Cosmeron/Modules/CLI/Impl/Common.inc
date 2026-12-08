#pragma once

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Module/Module.h"
#include "../../Parsing/Slice/Slice.h"
#include "../../Text/View/View.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(CLI_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_CLI)
#define COSMERON_DISABLE_FT_CLI 1
#endif
#if defined(CLI_DIAGNOSTIC_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_CLI_Diagnostic)
#define COSMERON_DISABLE_FT_CLI_Diagnostic 1
#endif
#if defined(CLI_ARGUMENTS_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_CLI_Arguments)
#define COSMERON_DISABLE_FT_CLI_Arguments 1
#endif
#if defined(CLI_COMMAND_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_CLI_Command)
#define COSMERON_DISABLE_FT_CLI_Command 1
#endif
#if defined(CLI_HELP_DISABLE_FUNCTION_TABLE) &&                                \
    !defined(COSMERON_DISABLE_FT_CLI_Help)
#define COSMERON_DISABLE_FT_CLI_Help 1
#endif

/* ========================================================================== */
/* X-Macro Tables (Decoupled Row-Tuple Pattern)                               */
/* ========================================================================== */

#define CLI_LIMIT_COL_NAME(NAME, VALUE) NAME
#define CLI_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define CLI_LIMIT_GET(FIELD, ROW) PP_OP_CAT2(CLI_LIMIT_COL_, FIELD) ROW

#define CLI_LIMIT_TABLE(X) X((MAX_COMMAND_DEPTH, 64))

#define CLI_OPTION_KIND_COL_NAME(NAME, VALUE) NAME
#define CLI_OPTION_KIND_COL_VALUE(NAME, VALUE) VALUE
#define CLI_OPTION_KIND_GET(FIELD, ROW)                                        \
  PP_OP_CAT2(CLI_OPTION_KIND_COL_, FIELD) ROW

#define CLI_OPTION_KIND_TABLE(X)                                               \
  X((FLAG, 0))                                                                 \
  X((VALUE, 1))

#define CLI_DIAGNOSTIC_CODE_COL_NAME(NAME, VALUE, LABEL) NAME
#define CLI_DIAGNOSTIC_CODE_COL_VALUE(NAME, VALUE, LABEL) VALUE
#define CLI_DIAGNOSTIC_CODE_COL_LABEL(NAME, VALUE, LABEL) LABEL
#define CLI_DIAGNOSTIC_CODE_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(CLI_DIAGNOSTIC_CODE_COL_, FIELD) ROW

#define CLI_DIAGNOSTIC_CODE_TABLE(X)                                           \
  X((NONE, 0, "NONE"))                                                         \
  X((SCHEMA, 1, "SCHEMA"))                                                     \
  X((UNKNOWN, 2, "UNKNOWN"))                                                   \
  X((MISSING_VALUE, 3, "MISSING_VALUE"))                                       \
  X((REQUIRED, 4, "REQUIRED"))                                                 \
  X((REPEATED, 5, "REPEATED"))                                                 \
  X((EXCLUSIVE, 6, "EXCLUSIVE"))                                               \
  X((POSITIONAL, 7, "POSITIONAL"))                                             \
  X((CAPACITY, 8, "CAPACITY"))                                                 \
  X((UNEXPECTED_VALUE, 9, "UNEXPECTED_VALUE"))

/* ========================================================================== */
/* Shared Enums, Structs & Internal Infrastructure                            */
/* ========================================================================== */

#define COSMERON_MACRO_INTERNAL_CLI_DIAG_DISP(TARGET, ENUM_NAME, ROW)          \
  MODULE_CONST(CLI, DiagnosticCode, CLI_DIAGNOSTIC_CODE_GET(NAME, ROW)) =      \
      CLI_DIAGNOSTIC_CODE_GET(VALUE, ROW),

#define COSMERON_MACRO_INTERNAL_CLI_DIAG_CASE(ROW)                             \
  case MODULE_CONST(CLI, DiagnosticCode, CLI_DIAGNOSTIC_CODE_GET(NAME, ROW)):  \
    return CLI_DIAGNOSTIC_CODE_GET(LABEL, ROW);

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), CLI,
    ENUM_EX(Limit, CLI_LIMIT_TABLE, QUALIFIED),
    ENUM_EX(OptionKind, CLI_OPTION_KIND_TABLE, QUALIFIED),
    ENUM_EX(DiagnosticCode, CLI_DIAGNOSTIC_CODE_TABLE,
            COSMERON_MACRO_INTERNAL_CLI_DIAG_DISP),

    STRUCT(Arguments,
        FIELDS(
            int argc;
            char **argv;
        )
    ),

    STRUCT(Option,
        FIELDS(
            char shortName;
            const char *longName;
            MODULE_ENUM(CLI, OptionKind) kind;
            const char *valueName;
            const char *help;
            bool required;
            bool repeatable;
            unsigned int exclusiveGroup;
        )
    ),

    STRUCT(Positional,
        FIELDS(
            const char *name;
            const char *help;
            bool required;
            bool variadic;
        )
    ),

    STRUCT(Command,
        FIELDS(
            const char *name;
            const char *description;
            const MODULE_TYPE(CLI, Option) *options;
            size_t optionCount;
            const MODULE_TYPE(CLI, Positional) *positionals;
            size_t positionalCount;
            const struct MODULE_TYPE(CLI, Command) *commands;
            size_t commandCount;
            bool requireCommand;
        )
    ),

    STRUCT(Match,
        FIELDS(
            const MODULE_TYPE(CLI, Command) *command;
            const MODULE_TYPE(CLI, Option) *option;
            const MODULE_TYPE(CLI, Positional) *positional;
            const char *value;
            size_t argumentIndex;
        )
    ),

    STRUCT(Diagnostic,
        FIELDS(
            MODULE_ENUM(CLI, DiagnosticCode) code;
            size_t argumentIndex;
            const char *name;
            char shortName;
        )
    ),

    ISTRUCT(Buffer,
        FIELDS(
            char *data;
            size_t size;
            size_t capacity;
        )
    ),

    INTERNAL(
        OPERATION_INLINE(Fail,
                         (MODULE_TYPE(CLI, Diagnostic) *diagnostic,
                          MODULE_ENUM(CLI, DiagnosticCode) code, size_t index,
                          const char *name, char shortName, OPSTATUS status), {
          if (diagnostic != NULL) {
            diagnostic->code = code;
            diagnostic->argumentIndex = index;
            diagnostic->name = name;
            diagnostic->shortName = shortName;
          }
          return status;
        }),

        PREDICATE_INLINE(ArgumentsValid,
                         (const MODULE_TYPE(CLI, Arguments) *arguments), {
          int i;
          if (arguments == NULL || arguments->argc < 0 ||
              (arguments->argc != 0 && arguments->argv == NULL)) {
            return false;
          }
          for (i = 0; i < arguments->argc; ++i) {
            if (arguments->argv[i] == NULL) {
              return false;
            }
          }
          return true;
        }),

        PREDICATE_INLINE(IsSpace, (char c), {
          return c == ' ' || c == '\t' || c == '\r' || c == '\n';
        }),

        OPERATION_INLINE(Append,
                         (MODULE_ITYPE(CLI, Buffer) *buffer, const char *data,
                          size_t size), {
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

        OPERATION_INLINE(Output,
                         (MODULE_ITYPE(CLI, Buffer) *buffer, char *output,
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
        })
    ),

    PACKAGE(Diagnostic,
        FUNCTION_INLINE(const char *, CodeName,
                        (MODULE_ENUM(CLI, DiagnosticCode) code), {
          switch (code) {
            CLI_DIAGNOSTIC_CODE_TABLE(COSMERON_MACRO_INTERNAL_CLI_DIAG_CASE)
          default:
            return "UNKNOWN";
          }
        })
    )
));

#undef COSMERON_MACRO_INTERNAL_CLI_DIAG_DISP
#undef COSMERON_MACRO_INTERNAL_CLI_DIAG_CASE

/* EOF */
