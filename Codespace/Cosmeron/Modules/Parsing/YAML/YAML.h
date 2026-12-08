#pragma once

#include "../JSON/JSON.h"

/* ========================================================================== */
/* X-Macro Tables (Decoupled Row-Tuple Pattern)                               */
/* ========================================================================== */

#define PARSING_YAML_KIND_COL_NAME(NAME, VALUE) NAME
#define PARSING_YAML_KIND_COL_VALUE(NAME, VALUE) VALUE
#define PARSING_YAML_KIND_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(PARSING_YAML_KIND_COL_, FIELD) ROW

#define PARSING_YAML_KIND_TABLE(X)                                             \
  X((SCALAR, 0))                                                               \
  X((MAPPING, 1))                                                              \
  X((SEQUENCE, 2))

/* ========================================================================== */
/* Enum, Structs & Package Declaration: Parsing_YAML                          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Parsing,
    ENUM_EX(YAMLKind, PARSING_YAML_KIND_TABLE, QUALIFIED),

    STRUCT(YAMLValue,
        FIELDS(
            MODULE_ENUM(Parsing, YAMLKind) kind;
            char *key;
            char *text;
            size_t keySize;
            size_t textSize;
            size_t count;
            bool quoted;
            struct MODULE_TYPE(Parsing, YAMLValue) *first;
            struct MODULE_TYPE(Parsing, YAMLValue) *last;
            struct MODULE_TYPE(Parsing, YAMLValue) *next;
        )
    ),

    STRUCT(YAMLDocument,
        FIELDS(
            MODULE_TYPE(Parsing, YAMLValue) *root;
        )
    ),

    PACKAGE(YAML,
        PROCEDURE(Free, (MODULE_TYPE(Parsing, YAMLDocument) *document)),
        OPERATION(Parse,
                  (const char *source, size_t size,
                   MODULE_TYPE(Parsing, YAMLDocument) *outDocument,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Get,
                  (const MODULE_TYPE(Parsing, YAMLValue) *mapping,
                   const char *key,
                   const MODULE_TYPE(Parsing, YAMLValue) **outValue)),
        OPERATION(GetMutable,
                  (MODULE_TYPE(Parsing, YAMLValue) *object, const char *key,
                   MODULE_TYPE(Parsing, YAMLValue) **outValue)),
        OPERATION(At,
                  (const MODULE_TYPE(Parsing, YAMLValue) *sequence,
                   size_t index,
                   const MODULE_TYPE(Parsing, YAMLValue) **outValue)),
        OPERATION(AtMutable,
                  (MODULE_TYPE(Parsing, YAMLValue) *array, size_t index,
                   MODULE_TYPE(Parsing, YAMLValue) **outValue)),
        OPERATION(Scalar,
                  (const MODULE_TYPE(Parsing, YAMLValue) *value,
                   MODULE_TYPE(Text, View8) *outValue)),
        OPERATION(Write,
                  (const MODULE_TYPE(Parsing, YAMLDocument) *document,
                   char *buffer, size_t capacity, size_t *outSize)),
        OPERATION(SetScalar,
                  (MODULE_TYPE(Parsing, YAMLValue) *value,
                   MODULE_TYPE(Text, View8) text))
    )
));

#include "Impl/YAML.impl"

/* EOF */
