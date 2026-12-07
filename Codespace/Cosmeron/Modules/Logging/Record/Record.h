#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Structs & Packages: Logging_TField, Logging_TRecord, Logging_Level         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Logging,
    STRUCT(Field,
        FIELDS(
            const char *key;
            MODULE_ENUM(Logging, FieldKind) kind;
            union {
              const char *stringVal;
              int64_t intVal;
              uint64_t uintVal;
              double doubleVal;
              bool boolVal;
            } value;
        )
    ),

    STRUCT(Record,
        FIELDS(
            MODULE_ENUM(Logging, Level) level;
            MODULE_TYPE(Chrono, Instant) timestamp;
            const char *tag;
            const char *message;
            const char *file;
            uint32_t line;
            const char *function;
            MODULE_TYPE(Logging, Field)
                fields[MODULE_CONST(Logging, Limit, MAX_FIELDS)];
            size_t fieldCount;
        )
    ),

    PACKAGE(Field,
        FUNCTION_INLINE(MODULE_TYPE(Logging, Field), String,
                        (const char *key, const char *value), {
          MODULE_TYPE(Logging, Field) field = {
              .key = key,
              .kind = MODULE_CONST(Logging, FieldKind, STRING),
              .value = {.stringVal = value != NULL ? value : ""}};
          return field;
        }),

        FUNCTION_INLINE(MODULE_TYPE(Logging, Field), Int64,
                        (const char *key, int64_t value), {
          MODULE_TYPE(Logging, Field) field = {
              .key = key,
              .kind = MODULE_CONST(Logging, FieldKind, INT64),
              .value = {.intVal = value}};
          return field;
        }),

        FUNCTION_INLINE(MODULE_TYPE(Logging, Field), UInt64,
                        (const char *key, uint64_t value), {
          MODULE_TYPE(Logging, Field) field = {
              .key = key,
              .kind = MODULE_CONST(Logging, FieldKind, UINT64),
              .value = {.uintVal = value}};
          return field;
        }),

        FUNCTION_INLINE(MODULE_TYPE(Logging, Field), Double,
                        (const char *key, double value), {
          MODULE_TYPE(Logging, Field) field = {
              .key = key,
              .kind = MODULE_CONST(Logging, FieldKind, DOUBLE),
              .value = {.doubleVal = value}};
          return field;
        }),

        FUNCTION_INLINE(MODULE_TYPE(Logging, Field), Bool,
                        (const char *key, bool value), {
          MODULE_TYPE(Logging, Field) field = {
              .key = key,
              .kind = MODULE_CONST(Logging, FieldKind, BOOL),
              .value = {.boolVal = value}};
          return field;
        })
    ),

    PACKAGE(Level,
        FUNCTION(const char *, Name, (MODULE_ENUM(Logging, Level) level)),
        FUNCTION(const char *, Color, (MODULE_ENUM(Logging, Level) level)),
        FUNCTION_INLINE(const char *, ResetColor, (), {
          return "\x1b[0m";
        }),
        OPERATION(FromName,
                  (const char *name, MODULE_ENUM(Logging, Level) *outLevel))
    ),

    PACKAGE(Record,
        OPERATION(Create,
                  (MODULE_TYPE(Logging, Record) *outRecord,
                   MODULE_ENUM(Logging, Level) level, const char *tag,
                   const char *message, const char *file, uint32_t line,
                   const char *function)),
        OPERATION(FromContext,
                  (MODULE_TYPE(Logging, Record) *outRecord,
                   MODULE_ENUM(Logging, Level) level, const char *tag,
                   const char *message,
                   const MODULE_TYPE(Diagnostic, Context) *context)),
        OPERATION(AddField,
                  (MODULE_TYPE(Logging, Record) *record,
                   MODULE_TYPE(Logging, Field) field))
    )
));

#include "Impl/Record.impl"

/* EOF */
