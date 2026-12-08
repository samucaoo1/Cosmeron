#pragma once

#include "../JSON/JSON.h"

/* ========================================================================== */
/* X-Macro Tables (Decoupled Row-Tuple Pattern)                               */
/* ========================================================================== */

#define PARSING_TOML_KIND_COL_NAME(NAME, VALUE) NAME
#define PARSING_TOML_KIND_COL_VALUE(NAME, VALUE) VALUE
#define PARSING_TOML_KIND_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(PARSING_TOML_KIND_COL_, FIELD) ROW

#define PARSING_TOML_KIND_TABLE(X)                                             \
  X((TABLE, 0))                                                                \
  X((ARRAY, 1))                                                                \
  X((STRING, 2))                                                               \
  X((INTEGER, 3))                                                              \
  X((FLOAT, 4))                                                                \
  X((BOOL, 5))

/* ========================================================================== */
/* Enum, Structs & Package Declaration: Parsing_TOML                          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Parsing,
    ENUM_EX(TOMLKind, PARSING_TOML_KIND_TABLE, QUALIFIED),

    STRUCT(TOMLValue,
        FIELDS(
            MODULE_ENUM(Parsing, TOMLKind) kind;
            char *key;
            char *text;
            size_t keySize;
            size_t textSize;
            size_t count;
            bool declared;
            bool sealed;
            bool tableArray;
            struct MODULE_TYPE(Parsing, TOMLValue) *first;
            struct MODULE_TYPE(Parsing, TOMLValue) *last;
            struct MODULE_TYPE(Parsing, TOMLValue) *next;
        )
    ),

    STRUCT(TOMLDocument,
        FIELDS(
            MODULE_TYPE(Parsing, TOMLValue) *root;
        )
    ),

    PACKAGE(TOML,
        PROCEDURE(Free, (MODULE_TYPE(Parsing, TOMLDocument) *document)),
        OPERATION(Parse,
                  (const char *source, size_t size,
                   MODULE_TYPE(Parsing, TOMLDocument) *outDocument,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Get,
                  (const MODULE_TYPE(Parsing, TOMLValue) *table,
                   const char *key,
                   const MODULE_TYPE(Parsing, TOMLValue) **outValue)),
        OPERATION(GetMutable,
                  (MODULE_TYPE(Parsing, TOMLValue) *table, const char *key,
                   MODULE_TYPE(Parsing, TOMLValue) **outValue)),
        OPERATION(At,
                  (const MODULE_TYPE(Parsing, TOMLValue) *array, size_t index,
                   const MODULE_TYPE(Parsing, TOMLValue) **outValue)),
        OPERATION(AtMutable,
                  (MODULE_TYPE(Parsing, TOMLValue) *array, size_t index,
                   MODULE_TYPE(Parsing, TOMLValue) **outValue)),
        OPERATION(String,
                  (const MODULE_TYPE(Parsing, TOMLValue) *value,
                   MODULE_TYPE(Text, View8) *outValue)),
        OPERATION(I64,
                  (const MODULE_TYPE(Parsing, TOMLValue) *value,
                   int64_t *outValue)),
        OPERATION(F64,
                  (const MODULE_TYPE(Parsing, TOMLValue) *value,
                   double *outValue)),
        OPERATION(Bool,
                  (const MODULE_TYPE(Parsing, TOMLValue) *value,
                   bool *outValue)),
        OPERATION(Write,
                  (const MODULE_TYPE(Parsing, TOMLDocument) *document,
                   char *buffer, size_t capacity, size_t *outSize)),
        OPERATION(SetInTable,
                  (MODULE_TYPE(Parsing, TOMLValue) *table, const char *key,
                   const char *literal, size_t literalSize,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(RemoveFromTable,
                  (MODULE_TYPE(Parsing, TOMLValue) *table, const char *key)),
        OPERATION(Set,
                  (MODULE_TYPE(Parsing, TOMLDocument) *document,
                   const char *key, const char *literal, size_t literalSize,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Remove,
                  (MODULE_TYPE(Parsing, TOMLDocument) *document,
                   const char *key))
    )
));

#include "Impl/TOML.impl"

/* EOF */
