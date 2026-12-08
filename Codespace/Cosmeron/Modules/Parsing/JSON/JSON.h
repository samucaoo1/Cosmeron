#pragma once

#include "../Impl/Common.inc"
#include "../Slice/Slice.h"

/* ========================================================================== */
/* X-Macro Tables (Decoupled Row-Tuple Pattern)                               */
/* ========================================================================== */

#define PARSING_JSON_KIND_COL_NAME(NAME, VALUE) NAME
#define PARSING_JSON_KIND_COL_VALUE(NAME, VALUE) VALUE
#define PARSING_JSON_KIND_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(PARSING_JSON_KIND_COL_, FIELD) ROW

#define PARSING_JSON_KIND_TABLE(X)                                             \
  X((NULL_VALUE, 0))                                                           \
  X((BOOL, 1))                                                                 \
  X((NUMBER, 2))                                                               \
  X((STRING, 3))                                                               \
  X((ARRAY, 4))                                                                \
  X((OBJECT, 5))

#define PARSING_JSON_TOKEN_KIND_COL_NAME(NAME, VALUE) NAME
#define PARSING_JSON_TOKEN_KIND_COL_VALUE(NAME, VALUE) VALUE
#define PARSING_JSON_TOKEN_KIND_GET(FIELD, ROW)                                \
  PP_OP_CAT2(PARSING_JSON_TOKEN_KIND_COL_, FIELD) ROW

#define PARSING_JSON_TOKEN_KIND_TABLE(X)                                       \
  X((OBJECT_BEGIN, 0))                                                         \
  X((OBJECT_END, 1))                                                           \
  X((ARRAY_BEGIN, 2))                                                          \
  X((ARRAY_END, 3))                                                            \
  X((KEY, 4))                                                                  \
  X((STRING, 5))                                                               \
  X((NUMBER, 6))                                                               \
  X((BOOL, 7))                                                                 \
  X((NULL_VALUE, 8))

#define PARSING_JSON_READ_STATE_COL_NAME(NAME, VALUE) NAME
#define PARSING_JSON_READ_STATE_COL_VALUE(NAME, VALUE) VALUE
#define PARSING_JSON_READ_STATE_GET(FIELD, ROW)                                \
  PP_OP_CAT2(PARSING_JSON_READ_STATE_COL_, FIELD) ROW

#define PARSING_JSON_READ_STATE_TABLE(X)                                       \
  X((OBJECT_FIRST, 0))                                                         \
  X((OBJECT_KEY, 1))                                                           \
  X((OBJECT_VALUE, 2))                                                         \
  X((OBJECT_COMMA, 3))                                                         \
  X((ARRAY_FIRST, 4))                                                          \
  X((ARRAY_VALUE, 5))                                                          \
  X((ARRAY_COMMA, 6))

/* ========================================================================== */
/* Enums, Structs & Package Declaration: Parsing_JSON                         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Parsing,
    ENUM_EX(JSONKind, PARSING_JSON_KIND_TABLE, QUALIFIED),
    ENUM_EX(JSONTokenKind, PARSING_JSON_TOKEN_KIND_TABLE, QUALIFIED),
    ENUM_EX(JSONReadState, PARSING_JSON_READ_STATE_TABLE, QUALIFIED),

    STRUCT(JSONValue,
        FIELDS(
            MODULE_ENUM(Parsing, JSONKind) kind;
            char *text;
            char *key;
            size_t textSize;
            size_t keySize;
            size_t count;
            bool boolean;
            struct MODULE_TYPE(Parsing, JSONValue) *parent;
            struct MODULE_TYPE(Parsing, JSONValue) *first;
            struct MODULE_TYPE(Parsing, JSONValue) *last;
            struct MODULE_TYPE(Parsing, JSONValue) *next;
        )
    ),

    STRUCT(JSONDocument,
        FIELDS(
            MODULE_TYPE(Parsing, JSONValue) *root;
        )
    ),

    STRUCT(JSONToken,
        FIELDS(
            MODULE_ENUM(Parsing, JSONTokenKind) kind;
            MODULE_TYPE(Text, View8) text;
            size_t depth;
        )
    ),

    STRUCT(JSONReader,
        FIELDS(
            MODULE_ITYPE(Parsing, Cursor) cursor;
            MODULE_ENUM(Parsing, JSONReadState)
                stack[MODULE_CONST(Parsing, Limit, DEFAULT_DEPTH)];
            size_t depth;
            bool rootSeen;
        )
    ),

    PACKAGE(JSON,
        PROCEDURE(Free, (MODULE_TYPE(Parsing, JSONDocument) *document)),
        OPERATION(ParseWithLimits,
                  (const char *source, size_t sourceSize,
                   const MODULE_TYPE(Parsing, Limits) *limits,
                   MODULE_TYPE(Parsing, JSONDocument) *outDocument,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Parse,
                  (const char *source, size_t sourceSize,
                   MODULE_TYPE(Parsing, JSONDocument) *outDocument,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        FUNCTION(const MODULE_TYPE(Parsing, JSONValue) *, Root,
                 (const MODULE_TYPE(Parsing, JSONDocument) *document)),
        FUNCTION(size_t, Size, (const MODULE_TYPE(Parsing, JSONValue) *value)),
        OPERATION(GetSlice,
                  (const MODULE_TYPE(Parsing, JSONValue) *object,
                   MODULE_TYPE(Text, View8) key,
                   const MODULE_TYPE(Parsing, JSONValue) **outValue)),
        OPERATION(Get,
                  (const MODULE_TYPE(Parsing, JSONValue) *object,
                   const char *key,
                   const MODULE_TYPE(Parsing, JSONValue) **outValue)),
        OPERATION(GetMutable,
                  (MODULE_TYPE(Parsing, JSONValue) *object, const char *key,
                   MODULE_TYPE(Parsing, JSONValue) **outValue)),
        OPERATION(At,
                  (const MODULE_TYPE(Parsing, JSONValue) *array, size_t index,
                   const MODULE_TYPE(Parsing, JSONValue) **outValue)),
        OPERATION(AtMutable,
                  (MODULE_TYPE(Parsing, JSONValue) *array, size_t index,
                   MODULE_TYPE(Parsing, JSONValue) **outValue)),
        OPERATION(String,
                  (const MODULE_TYPE(Parsing, JSONValue) *value,
                   MODULE_TYPE(Text, View8) *outValue)),
        OPERATION(I64,
                  (const MODULE_TYPE(Parsing, JSONValue) *value,
                   int64_t *outValue)),
        OPERATION(U64,
                  (const MODULE_TYPE(Parsing, JSONValue) *value,
                   uint64_t *outValue)),
        OPERATION(F64,
                  (const MODULE_TYPE(Parsing, JSONValue) *value,
                   double *outValue)),
        OPERATION(Bool,
                  (const MODULE_TYPE(Parsing, JSONValue) *value,
                   bool *outValue)),
        OPERATION(Write,
                  (const MODULE_TYPE(Parsing, JSONDocument) *document,
                   char *buffer, size_t capacity, size_t *outSize)),
        OPERATION(Set,
                  (MODULE_TYPE(Parsing, JSONValue) *object, const char *key,
                   const char *json, size_t jsonSize,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Append,
                  (MODULE_TYPE(Parsing, JSONValue) *array, const char *json,
                   size_t jsonSize,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Remove,
                  (MODULE_TYPE(Parsing, JSONValue) *object, const char *key)),
        OPERATION(ReaderCreate,
                  (const char *source, size_t size,
                   MODULE_TYPE(Parsing, JSONReader) *outReader,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Next,
                  (MODULE_TYPE(Parsing, JSONReader) *reader,
                   MODULE_TYPE(Parsing, JSONToken) *outToken, bool *outEnd)),
        OPERATION(TokenWrite,
                  (const MODULE_TYPE(Parsing, JSONToken) *token, char *buffer,
                   size_t capacity, size_t *outSize))
    )
));

#include "Impl/JSON.impl"

/* EOF */
