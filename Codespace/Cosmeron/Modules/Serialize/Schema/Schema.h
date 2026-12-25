#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* X-Macro Tables (Row-Tuple Pattern)                                         */
/* ========================================================================== */

#define SERIALIZE_FIELD_TYPE_COL_NAME(NAME, VALUE) NAME
#define SERIALIZE_FIELD_TYPE_COL_VALUE(NAME, VALUE) VALUE
#define SERIALIZE_FIELD_TYPE_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(SERIALIZE_FIELD_TYPE_COL_, FIELD) ROW

#define SERIALIZE_FIELD_TYPE_TABLE(X)                                          \
  X((BOOL, 0))                                                                 \
  X((I8, 1))                                                                   \
  X((I16, 2))                                                                  \
  X((I32, 3))                                                                  \
  X((I64, 4))                                                                  \
  X((U8, 5))                                                                   \
  X((U16, 6))                                                                  \
  X((U32, 7))                                                                  \
  X((U64, 8))                                                                  \
  X((F32, 9))                                                                  \
  X((F64, 10))                                                                 \
  X((STRING, 11))                                                              \
  X((STRUCT, 12))                                                              \
  X((ARRAY, 13))

#define SERIALIZE_FIELD_FLAG_COL_NAME(NAME, VALUE) NAME
#define SERIALIZE_FIELD_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define SERIALIZE_FIELD_FLAG_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(SERIALIZE_FIELD_FLAG_COL_, FIELD) ROW

#define SERIALIZE_FIELD_FLAG_TABLE(X)                                          \
  X((NONE, 0U))                                                                \
  X((REQUIRED, (1U << 0)))                                                     \
  X((OPTIONAL, (1U << 1)))                                                     \
  X((SKIP, (1U << 2)))                                                         \
  X((HAS_MIN_INT, (1U << 3)))                                                  \
  X((HAS_MAX_INT, (1U << 4)))                                                  \
  X((HAS_MIN_FLOAT, (1U << 5)))                                                \
  X((HAS_MAX_FLOAT, (1U << 6)))                                                \
  X((HAS_MIN_LEN, (1U << 7)))                                                  \
  X((HAS_MAX_LEN, (1U << 8)))

/* ========================================================================== */
/* Declarative Types & Schema Package                                         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Serialize,
    ENUM_EX(FieldType, SERIALIZE_FIELD_TYPE_TABLE, QUALIFIED),
    ENUM_EX(FieldFlag, SERIALIZE_FIELD_FLAG_TABLE, QUALIFIED),

    STRUCT(FieldConstraint,
        FIELDS(
            int64_t minInt;
            int64_t maxInt;
            double minFloat;
            double maxFloat;
            size_t minLength;
            size_t maxLength;
        )
    ),

    STRUCT(FieldDescriptor,
        FIELDS(
            const char *name;
            MODULE_ENUM(Serialize, FieldType) type;
            size_t offset;
            size_t size;
            uint32_t flags;
            MODULE_TYPE(Serialize, FieldConstraint) constraints;
            const struct MODULE_TYPE(Serialize, StructSchema) *nestedSchema;
            MODULE_ENUM(Serialize, FieldType) elementType;
            size_t elementSize;
            size_t maxElements;
            size_t countOffset;
            bool hasCountField;
        )
    ),

    STRUCT(StructSchema,
        FIELDS(
            const char *name;
            size_t structSize;
            const MODULE_TYPE(Serialize, FieldDescriptor) *fields;
            size_t fieldCount;
        )
    ),

    STRUCT(ValidationError,
        FIELDS(
            const char *fieldName;
            OPSTATUS code;
            const char *message;
        )
    ),

    PACKAGE(Schema,
        OPERATION(Validate,
                  (const MODULE_TYPE(Serialize, StructSchema) *schema,
                   const void *instance,
                   MODULE_TYPE(Serialize, ValidationError) *outError)),
        OPERATION(FindField,
                  (const MODULE_TYPE(Serialize, StructSchema) *schema,
                   const char *name,
                   const MODULE_TYPE(Serialize, FieldDescriptor) **outField))
    )
));

/* Helper macros for X-Macro struct field descriptors */
#define SERIALIZE_FIELD(STRUCT_TYPE, FIELD_NAME, FIELD_TYPE, FLAGS)            \
  {.name = #FIELD_NAME,                                                        \
   .type = MODULE_CONST(Serialize, FieldType, FIELD_TYPE),                     \
   .offset = offsetof(STRUCT_TYPE, FIELD_NAME),                                \
   .size = sizeof(((STRUCT_TYPE *)0)->FIELD_NAME),                             \
   .flags = (FLAGS),                                                           \
   .constraints = {0},                                                         \
   .nestedSchema = NULL,                                                       \
   .elementType = MODULE_CONST(Serialize, FieldType, BOOL),                    \
   .elementSize = 0U,                                                          \
   .maxElements = 0U,                                                          \
   .countOffset = 0U,                                                          \
   .hasCountField = false}

#define SERIALIZE_FIELD_NESTED(STRUCT_TYPE, FIELD_NAME, SCHEMA_PTR, FLAGS)     \
  {.name = #FIELD_NAME,                                                        \
   .type = MODULE_CONST(Serialize, FieldType, STRUCT),                         \
   .offset = offsetof(STRUCT_TYPE, FIELD_NAME),                                \
   .size = sizeof(((STRUCT_TYPE *)0)->FIELD_NAME),                             \
   .flags = (FLAGS),                                                           \
   .constraints = {0},                                                         \
   .nestedSchema = (SCHEMA_PTR),                                               \
   .elementType = MODULE_CONST(Serialize, FieldType, BOOL),                    \
   .elementSize = 0U,                                                          \
   .maxElements = 0U,                                                          \
   .countOffset = 0U,                                                          \
   .hasCountField = false}

#define SERIALIZE_FIELD_ARRAY(STRUCT_TYPE, FIELD_NAME, ELEM_TYPE, MAX_ELEMS,   \
                              COUNT_FIELD, FLAGS)                              \
  {.name = #FIELD_NAME,                                                        \
   .type = MODULE_CONST(Serialize, FieldType, ARRAY),                          \
   .offset = offsetof(STRUCT_TYPE, FIELD_NAME),                                \
   .size = sizeof(((STRUCT_TYPE *)0)->FIELD_NAME),                             \
   .flags = (FLAGS),                                                           \
   .constraints = {0},                                                         \
   .nestedSchema = NULL,                                                       \
   .elementType = MODULE_CONST(Serialize, FieldType, ELEM_TYPE),               \
   .elementSize = sizeof(((STRUCT_TYPE *)0)->FIELD_NAME[0]),                   \
   .maxElements = (MAX_ELEMS),                                                 \
   .countOffset = offsetof(STRUCT_TYPE, COUNT_FIELD),                          \
   .hasCountField = true}

#include "Impl/Schema.impl"

/* EOF */
