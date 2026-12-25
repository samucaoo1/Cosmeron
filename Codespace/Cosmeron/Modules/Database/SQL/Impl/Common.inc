#pragma once

#include "../../Magnetar/Magnetar.h"
#include "../../../../Core/Algorithm/Comparison.h"
#include "../../../../Core/Condition/Status.h"
#include "../../../../Core/Memory/Allocator.h"
#include "../../../../Core/Module/Module.h"
#include "../../../../Core/Module/Delegate/Delegate.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(DATABASE_SQL_VALUE_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Database_SqlValue)
#define COSMERON_DISABLE_FT_Database_SqlValue 1
#endif
#if defined(DATABASE_SQL_LEXER_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Database_SqlLexer)
#define COSMERON_DISABLE_FT_Database_SqlLexer 1
#endif
#if defined(DATABASE_SQL_PARSER_DISABLE_FUNCTION_TABLE) &&                     \
    !defined(COSMERON_DISABLE_FT_Database_SqlParser)
#define COSMERON_DISABLE_FT_Database_SqlParser 1
#endif
#if defined(DATABASE_SQL_CATALOG_DISABLE_FUNCTION_TABLE) &&                    \
    !defined(COSMERON_DISABLE_FT_Database_SqlCatalog)
#define COSMERON_DISABLE_FT_Database_SqlCatalog 1
#endif
#if defined(DATABASE_SQL_ENGINE_DISABLE_FUNCTION_TABLE) &&                     \
    !defined(COSMERON_DISABLE_FT_Database_SqlEngine)
#define COSMERON_DISABLE_FT_Database_SqlEngine 1
#endif
#if defined(DATABASE_SQL_CONNECTION_DISABLE_FUNCTION_TABLE) &&                 \
    !defined(COSMERON_DISABLE_FT_Database_SqlDatabase)
#define COSMERON_DISABLE_FT_Database_SqlDatabase 1
#endif
#if defined(DATABASE_SQL_STATEMENT_DISABLE_FUNCTION_TABLE) &&                  \
    !defined(COSMERON_DISABLE_FT_Database_SqlStatement)
#define COSMERON_DISABLE_FT_Database_SqlStatement 1
#endif

/* ========================================================================== */
/* Decoupled X-Macro Tables                                                   */
/* ========================================================================== */

#define DATABASE_SQL_VALUE_TYPE_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_VALUE_TYPE_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_VALUE_TYPE_GET(FIELD, ROW)                                \
  PP_OP_CAT2(DATABASE_SQL_VALUE_TYPE_COL_, FIELD) ROW

#define DATABASE_SQL_VALUE_TYPE_TABLE(X)                                       \
  X((NULL_VAL, 0))                                                             \
  X((INTEGER, 1))                                                              \
  X((REAL, 2))                                                                 \
  X((TEXT, 3))                                                                 \
  X((BLOB, 4))

#define DATABASE_SQL_AFFINITY_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_AFFINITY_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_AFFINITY_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(DATABASE_SQL_AFFINITY_COL_, FIELD) ROW

#define DATABASE_SQL_AFFINITY_TABLE(X)                                         \
  X((NONE, 0))                                                                 \
  X((INTEGER, 1))                                                              \
  X((REAL, 2))                                                                 \
  X((TEXT, 3))                                                                 \
  X((BLOB, 4))                                                                 \
  X((NUMERIC, 5))

#define DATABASE_SQL_COL_FLAG_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_COL_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_COL_FLAG_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(DATABASE_SQL_COL_FLAG_COL_, FIELD) ROW

#define DATABASE_SQL_COL_FLAG_TABLE(X)                                         \
  X((NONE, 0))                                                                 \
  X((PRIMARY_KEY, (1U << 0)))                                                  \
  X((AUTOINCREMENT, (1U << 1)))                                                \
  X((NOT_NULL, (1U << 2)))                                                     \
  X((UNIQUE, (1U << 3)))                                                       \
  X((HAS_DEFAULT, (1U << 4)))                                                  \
  X((HAS_CHECK, (1U << 5)))                                                    \
  X((HAS_FK, (1U << 6)))

#define DATABASE_SQL_FK_ACTION_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_FK_ACTION_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_FK_ACTION_GET(FIELD, ROW)                                 \
  PP_OP_CAT2(DATABASE_SQL_FK_ACTION_COL_, FIELD) ROW

#define DATABASE_SQL_FK_ACTION_TABLE(X)                                        \
  X((NO_ACTION, 0))                                                            \
  X((RESTRICT, 1))                                                             \
  X((SET_NULL, 2))                                                             \
  X((SET_DEFAULT, 3))                                                          \
  X((CASCADE, 4))

#define DATABASE_SQL_CONFLICT_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_CONFLICT_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_CONFLICT_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(DATABASE_SQL_CONFLICT_COL_, FIELD) ROW

#define DATABASE_SQL_CONFLICT_TABLE(X)                                         \
  X((ABORT, 0))                                                                \
  X((ROLLBACK, 1))                                                             \
  X((FAIL, 2))                                                                 \
  X((IGNORE, 3))                                                               \
  X((REPLACE, 4))

#define DATABASE_SQL_JOIN_KIND_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_JOIN_KIND_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_JOIN_KIND_GET(FIELD, ROW)                                 \
  PP_OP_CAT2(DATABASE_SQL_JOIN_KIND_COL_, FIELD) ROW

#define DATABASE_SQL_JOIN_KIND_TABLE(X)                                        \
  X((INNER, 0))                                                                \
  X((LEFT, 1))                                                                 \
  X((CROSS, 2))

#define DATABASE_SQL_COMPOUND_OP_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_COMPOUND_OP_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_COMPOUND_OP_GET(FIELD, ROW)                               \
  PP_OP_CAT2(DATABASE_SQL_COMPOUND_OP_COL_, FIELD) ROW

#define DATABASE_SQL_COMPOUND_OP_TABLE(X)                                      \
  X((NONE, 0))                                                                 \
  X((UNION, 1))                                                                \
  X((UNION_ALL, 2))                                                            \
  X((INTERSECT, 3))                                                            \
  X((EXCEPT, 4))

#define DATABASE_SQL_TRIGGER_TIMING_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_TRIGGER_TIMING_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_TRIGGER_TIMING_GET(FIELD, ROW)                            \
  PP_OP_CAT2(DATABASE_SQL_TRIGGER_TIMING_COL_, FIELD) ROW

#define DATABASE_SQL_TRIGGER_TIMING_TABLE(X)                                   \
  X((BEFORE, 0))                                                               \
  X((AFTER, 1))

#define DATABASE_SQL_TRIGGER_EVENT_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_TRIGGER_EVENT_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_TRIGGER_EVENT_GET(FIELD, ROW)                             \
  PP_OP_CAT2(DATABASE_SQL_TRIGGER_EVENT_COL_, FIELD) ROW

#define DATABASE_SQL_TRIGGER_EVENT_TABLE(X)                                    \
  X((INSERT, 0))                                                               \
  X((UPDATE, 1))                                                               \
  X((DELETE, 2))

#define DATABASE_SQL_TOKEN_KIND_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_TOKEN_KIND_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_TOKEN_KIND_GET(FIELD, ROW)                                \
  PP_OP_CAT2(DATABASE_SQL_TOKEN_KIND_COL_, FIELD) ROW

#define DATABASE_SQL_TOKEN_KIND_TABLE(X)                                       \
  X((EOF_TOK, 0))                                                              \
  X((ERROR_TOK, 1))                                                            \
  X((IDENT, 2))                                                                \
  X((INT_LIT, 3))                                                              \
  X((REAL_LIT, 4))                                                             \
  X((STRING_LIT, 5))                                                           \
  X((BLOB_LIT, 6))                                                             \
  X((QMARK, 7))                                                                \
  X((PARAM_NUM, 8))                                                            \
  X((PARAM_NAME, 9))                                                           \
  X((PLUS, 10))                                                                \
  X((MINUS, 11))                                                               \
  X((STAR, 12))                                                                \
  X((SLASH, 13))                                                               \
  X((PERCENT, 14))                                                             \
  X((CONCAT, 15))                                                              \
  X((AMP, 16))                                                                 \
  X((PIPE, 17))                                                                \
  X((TILDE, 18))                                                               \
  X((SHL, 19))                                                                 \
  X((SHR, 20))                                                                 \
  X((EQ, 21))                                                                  \
  X((NEQ, 22))                                                                 \
  X((LT, 23))                                                                  \
  X((LTE, 24))                                                                 \
  X((GT, 25))                                                                  \
  X((GTE, 26))                                                                 \
  X((LPAREN, 27))                                                              \
  X((RPAREN, 28))                                                              \
  X((COMMA, 29))                                                               \
  X((SEMI, 30))                                                                \
  X((DOT, 31))                                                                 \
  X((KW_SELECT, 100))                                                          \
  X((KW_DISTINCT, 101))                                                        \
  X((KW_ALL, 102))                                                             \
  X((KW_FROM, 103))                                                            \
  X((KW_WHERE, 104))                                                           \
  X((KW_AS, 105))                                                              \
  X((KW_JOIN, 106))                                                            \
  X((KW_INNER, 107))                                                           \
  X((KW_LEFT, 108))                                                            \
  X((KW_OUTER, 109))                                                           \
  X((KW_CROSS, 110))                                                           \
  X((KW_NATURAL, 111))                                                         \
  X((KW_ON, 112))                                                              \
  X((KW_USING, 113))                                                           \
  X((KW_GROUP, 114))                                                           \
  X((KW_BY, 115))                                                              \
  X((KW_HAVING, 116))                                                          \
  X((KW_ORDER, 117))                                                           \
  X((KW_ASC, 118))                                                             \
  X((KW_DESC, 119))                                                            \
  X((KW_NULLS, 120))                                                           \
  X((KW_FIRST, 121))                                                           \
  X((KW_LAST, 122))                                                            \
  X((KW_LIMIT, 123))                                                           \
  X((KW_OFFSET, 124))                                                          \
  X((KW_UNION, 125))                                                           \
  X((KW_INTERSECT, 126))                                                       \
  X((KW_EXCEPT, 127))                                                          \
  X((KW_WITH, 128))                                                            \
  X((KW_RECURSIVE, 129))                                                       \
  X((KW_INSERT, 130))                                                          \
  X((KW_INTO, 131))                                                            \
  X((KW_VALUES, 132))                                                          \
  X((KW_DEFAULT, 133))                                                         \
  X((KW_OR, 134))                                                              \
  X((KW_AND, 135))                                                             \
  X((KW_NOT, 136))                                                             \
  X((KW_REPLACE, 137))                                                         \
  X((KW_IGNORE, 138))                                                          \
  X((KW_ABORT, 139))                                                           \
  X((KW_FAIL, 140))                                                            \
  X((KW_CONFLICT, 141))                                                        \
  X((KW_DO, 142))                                                              \
  X((KW_NOTHING, 143))                                                         \
  X((KW_UPDATE, 144))                                                          \
  X((KW_SET, 145))                                                             \
  X((KW_DELETE, 146))                                                          \
  X((KW_RETURNING, 147))                                                       \
  X((KW_CREATE, 148))                                                          \
  X((KW_TABLE, 149))                                                           \
  X((KW_TEMP, 150))                                                            \
  X((KW_IF, 151))                                                              \
  X((KW_EXISTS, 152))                                                          \
  X((KW_DROP, 153))                                                            \
  X((KW_ALTER, 154))                                                           \
  X((KW_RENAME, 155))                                                          \
  X((KW_TO, 156))                                                              \
  X((KW_ADD, 157))                                                             \
  X((KW_COLUMN, 158))                                                          \
  X((KW_INDEX, 159))                                                           \
  X((KW_UNIQUE, 160))                                                          \
  X((KW_VIEW, 161))                                                            \
  X((KW_TRIGGER, 162))                                                         \
  X((KW_BEFORE, 163))                                                          \
  X((KW_AFTER, 164))                                                           \
  X((KW_FOR, 165))                                                             \
  X((KW_EACH, 166))                                                            \
  X((KW_ROW, 167))                                                             \
  X((KW_WHEN, 168))                                                            \
  X((KW_BEGIN, 169))                                                           \
  X((KW_END, 170))                                                             \
  X((KW_TRANSACTION, 171))                                                     \
  X((KW_COMMIT, 172))                                                          \
  X((KW_ROLLBACK, 173))                                                        \
  X((KW_SAVEPOINT, 174))                                                       \
  X((KW_RELEASE, 175))                                                         \
  X((KW_PRIMARY, 176))                                                         \
  X((KW_KEY, 177))                                                             \
  X((KW_AUTOINCREMENT, 178))                                                   \
  X((KW_NULL, 179))                                                            \
  X((KW_IS, 180))                                                              \
  X((KW_IN, 181))                                                              \
  X((KW_BETWEEN, 182))                                                         \
  X((KW_LIKE, 183))                                                            \
  X((KW_ESCAPE, 184))                                                          \
  X((KW_GLOB, 185))                                                            \
  X((KW_CASE, 186))                                                            \
  X((KW_THEN, 187))                                                            \
  X((KW_ELSE, 188))                                                            \
  X((KW_CAST, 189))                                                            \
  X((KW_CHECK, 190))                                                           \
  X((KW_REFERENCES, 191))                                                      \
  X((KW_FOREIGN, 192))                                                         \
  X((KW_CASCADE, 193))                                                         \
  X((KW_RESTRICT, 194))                                                        \
  X((KW_ACTION, 195))                                                          \
  X((KW_NO, 196))                                                              \
  X((KW_TRUE, 197))                                                            \
  X((KW_FALSE, 198))                                                           \
  X((KW_PRAGMA, 199))                                                          \
  X((KW_VACUUM, 200))                                                          \
  X((KW_EXPLAIN, 201))                                                         \
  X((KW_QUERY, 202))                                                           \
  X((KW_PLAN, 203))                                                            \
  X((KW_COLLATE, 204))                                                         \
  X((KW_CONSTRAINT, 205))                                                      \
  X((KW_WITHOUT, 206))                                                         \
  X((KW_ROWID, 207))

#define DATABASE_SQL_EXPR_KIND_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_EXPR_KIND_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_EXPR_KIND_GET(FIELD, ROW)                                 \
  PP_OP_CAT2(DATABASE_SQL_EXPR_KIND_COL_, FIELD) ROW

#define DATABASE_SQL_EXPR_KIND_TABLE(X)                                        \
  X((LITERAL, 0))                                                              \
  X((PARAM, 1))                                                                \
  X((COLUMN, 2))                                                               \
  X((UNARY, 3))                                                                \
  X((BINARY, 4))                                                               \
  X((IS_NULL, 5))                                                              \
  X((IN_LIST, 6))                                                              \
  X((IN_SELECT, 7))                                                            \
  X((BETWEEN, 8))                                                              \
  X((LIKE, 9))                                                                 \
  X((GLOB, 10))                                                                \
  X((CASE, 11))                                                                \
  X((CAST, 12))                                                                \
  X((FUNC, 13))                                                                \
  X((SUBQUERY, 14))                                                            \
  X((EXISTS, 15))

#define DATABASE_SQL_STMT_KIND_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_STMT_KIND_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_STMT_KIND_GET(FIELD, ROW)                                 \
  PP_OP_CAT2(DATABASE_SQL_STMT_KIND_COL_, FIELD) ROW

#define DATABASE_SQL_STMT_KIND_TABLE(X)                                        \
  X((SELECT, 0))                                                               \
  X((INSERT, 1))                                                               \
  X((UPDATE, 2))                                                               \
  X((DELETE, 3))                                                               \
  X((CREATE_TABLE, 4))                                                         \
  X((DROP_TABLE, 5))                                                           \
  X((ALTER_TABLE, 6))                                                          \
  X((CREATE_INDEX, 7))                                                         \
  X((DROP_INDEX, 8))                                                           \
  X((CREATE_VIEW, 9))                                                          \
  X((DROP_VIEW, 10))                                                           \
  X((CREATE_TRIGGER, 11))                                                      \
  X((DROP_TRIGGER, 12))                                                        \
  X((BEGIN, 13))                                                               \
  X((COMMIT, 14))                                                              \
  X((ROLLBACK, 15))                                                            \
  X((SAVEPOINT, 16))                                                           \
  X((RELEASE, 17))                                                             \
  X((PRAGMA, 18))                                                              \
  X((VACUUM, 19))                                                              \
  X((EXPLAIN, 20))

#define DATABASE_SQL_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define DATABASE_SQL_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_SQL_INTERNAL_CONST_GET(FIELD, ROW)                            \
  PP_OP_CAT2(DATABASE_SQL_INTERNAL_CONST_COL_, FIELD) ROW

#define DATABASE_SQL_INTERNAL_CONST_TABLE(X)                                   \
  X((MAX_IDENT_LEN, 128))                                                      \
  X((MAX_COLUMNS, 64))                                                         \
  X((MAX_INDEXES_PER_TABLE, 16))                                               \
  X((MAX_INDEX_COLS, 8))                                                       \
  X((MAX_BIND_PARAMS, 128))                                                    \
  X((MAX_ERROR_MSG, 256))                                                      \
  X((MAX_EXPR_SQL, 256))                                                       \
  X((MAX_CREATE_SQL, 1024))                                                    \
  X((MAX_SAVEPOINT_DEPTH, 16))                                                 \
  X((MAX_RECURSION_DEPTH, 16))                                                 \
  X((MAX_CTE_RECURSION, 1000))                                                 \
  X((INLINE_BLOB_THRESHOLD, 256))                                              \
  X((ROW_MAX_INLINE_BUDGET, 1750))                                             \
  X((DEFAULT_ARENA_BYTES, 65536))                                              \
  X((KEY_MAX_BYTES, 512))                                                      \
  X((ROW_TAG_NULL, 0))                                                         \
  X((ROW_TAG_INT, 1))                                                          \
  X((ROW_TAG_REAL, 2))                                                         \
  X((ROW_TAG_TEXT_INLINE, 3))                                                  \
  X((ROW_TAG_BLOB_INLINE, 4))                                                  \
  X((ROW_TAG_TEXT_REF, 5))                                                     \
  X((ROW_TAG_BLOB_REF, 6))                                                     \
  X((CATALOG_VERSION, 1))

/* ========================================================================== */
/* Shared Enums, POD Structs, Delegate, and Internal Helpers                  */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    ENUM_EX(SqlValueType, DATABASE_SQL_VALUE_TYPE_TABLE, QUALIFIED),
    ENUM_EX(SqlAffinity, DATABASE_SQL_AFFINITY_TABLE, QUALIFIED),
    ENUM_EX(SqlColumnFlag, DATABASE_SQL_COL_FLAG_TABLE, QUALIFIED),
    ENUM_EX(SqlFkAction, DATABASE_SQL_FK_ACTION_TABLE, QUALIFIED),
    ENUM_EX(SqlConflictAction, DATABASE_SQL_CONFLICT_TABLE, QUALIFIED),
    ENUM_EX(SqlJoinKind, DATABASE_SQL_JOIN_KIND_TABLE, QUALIFIED),
    ENUM_EX(SqlCompoundOp, DATABASE_SQL_COMPOUND_OP_TABLE, QUALIFIED),
    ENUM_EX(SqlTriggerTiming, DATABASE_SQL_TRIGGER_TIMING_TABLE, QUALIFIED),
    ENUM_EX(SqlTriggerEvent, DATABASE_SQL_TRIGGER_EVENT_TABLE, QUALIFIED),
    ENUM_EX(SqlTokenKind, DATABASE_SQL_TOKEN_KIND_TABLE, QUALIFIED),
    ENUM_EX(SqlExprKind, DATABASE_SQL_EXPR_KIND_TABLE, QUALIFIED),
    ENUM_EX(SqlStmtKind, DATABASE_SQL_STMT_KIND_TABLE, QUALIFIED),
    ENUM_EX(SqlInternalConst, DATABASE_SQL_INTERNAL_CONST_TABLE, QUALIFIED),

    STRUCT(SqlValue,
        FIELDS(
            MODULE_ENUM(Database, SqlValueType) type;
            int64_t intVal;
            double realVal;
            unsigned char *bytes;
            size_t length;
            bool owned;
        )
    ),

    STRUCT(SqlErrorInfo,
        FIELDS(
            OPSTATUS status;
            uint32_t line;
            uint32_t column;
            char message[256];
        )
    ),

    STRUCT(SqlOptions,
        FIELDS(
            MODULE_TYPE(Database, MagnetarPagerOptions) pagerOptions;
            bool foreignKeysEnabled;
            size_t statementArenaBytes;
        )
    ),

    STRUCT(SqlColumnMeta,
        FIELDS(
            char name[128];
            MODULE_ENUM(Database, SqlAffinity) affinity;
            uint32_t flags;
            char defaultExprSql[256];
            char checkExprSql[256];
            char fkTable[128];
            char fkColumn[128];
            MODULE_ENUM(Database, SqlFkAction) fkOnDelete;
            MODULE_ENUM(Database, SqlFkAction) fkOnUpdate;
        )
    ),

    STRUCT(SqlTableSchema,
        FIELDS(
            char name[128];
            uint64_t dataRootPage;
            int64_t nextRowId;
            uint64_t rowCount;
            uint16_t columnCount;
            int32_t pkColumnIndex;
            MODULE_TYPE(Database, SqlColumnMeta) columns[64];
            char checkSql[256];
            char createSql[1024];
        )
    ),

    STRUCT(SqlIndexSchema,
        FIELDS(
            char name[128];
            char tableName[128];
            uint64_t rootPage;
            bool unique;
            uint16_t columnCount;
            uint16_t columnIndices[8];
            bool descFlags[8];
            char createSql[512];
        )
    ),

    STRUCT(SqlViewSchema,
        FIELDS(
            char name[128];
            char selectSql[1024];
            char createSql[1024];
        )
    ),

    STRUCT(SqlTriggerSchema,
        FIELDS(
            char name[128];
            char tableName[128];
            MODULE_ENUM(Database, SqlTriggerTiming) timing;
            MODULE_ENUM(Database, SqlTriggerEvent) event;
            char whenSql[256];
            char bodySql[1024];
            char createSql[1024];
        )
    ),

    STRUCT(SqlRowView,
        FIELDS(
            size_t columnCount;
            const char *const *columnNames;
            const MODULE_TYPE(Database, SqlValue) *values;
        )
    ),

    DELEGATE(OPERATION(SqlRowVisitor,
        (const MODULE_TYPE(Database, SqlRowView) *row, bool *outContinue))),

    ISTRUCT(SqlArenaBlock,
        FIELDS(
            MODULE_ITYPE(Database, SqlArenaBlock) *next;
            size_t size;
            size_t used;
            unsigned char data[1];
        )
    ),

    ISTRUCT(SqlArena,
        FIELDS(
            MODULE_TYPE(Memory, Allocator) allocator;
            MODULE_ITYPE(Database, SqlArenaBlock) *head;
            size_t defaultBlockSize;
        )
    ),

    ISTRUCT(SqlByteBuf,
        FIELDS(
            MODULE_TYPE(Memory, Allocator) allocator;
            unsigned char *data;
            size_t length;
            size_t capacity;
        )
    ),

    INTERNAL_EX(SqlCommon,
        FUNCTION_INLINE(bool, IsNaN, (double v), {
          return v != v;
        }),

        FUNCTION_INLINE(double, Fabs, (double v), {
          return v < 0.0 ? -v : v;
        }),

        FUNCTION_INLINE(double, Floor, (double v), {
          if (v != v || v >= 4503599627370496.0 || v <= -4503599627370496.0) {
            return v;
          }
          {
            int64_t i = (int64_t)v;
            if ((double)i > v) {
              --i;
            }
            return (double)i;
          }
        }),

        FUNCTION_INLINE(double, Fmod, (double a, double b), {
          double q;
          if (b == 0.0 || a != a || b != b) {
            return 0.0;
          }
          q = a / b;
          if (q >= 4503599627370496.0 || q <= -4503599627370496.0) {
            return 0.0;
          }
          return a - ((double)(int64_t)q) * b;
        }),

        FUNCTION_INLINE(double, Pow10, (int64_t exp), {
          double result = 1.0;
          double base = 10.0;
          int64_t e = exp < 0 ? -exp : exp;
          if (e > 308) {
            return exp < 0 ? 0.0 : 1e308;
          }
          while (e > 0) {
            if ((e & 1) != 0) {
              result *= base;
            }
            base *= base;
            e >>= 1;
          }
          return exp < 0 ? (1.0 / result) : result;
        }),

        PROCEDURE_INLINE(SetError,
                         (MODULE_TYPE(Database, SqlErrorInfo) *err,
                          OPSTATUS status, uint32_t line, uint32_t column,
                          const char *msg), {
          if (err == NULL) {
            return;
          }
          err->status = status;
          err->line = line;
          err->column = column;
          if (msg != NULL) {
            size_t len = strlen(msg);
            if (len >= sizeof(err->message)) {
              len = sizeof(err->message) - 1U;
            }
            memcpy(err->message, msg, len);
            err->message[len] = '\0';
          } else {
            err->message[0] = '\0';
          }
        }),

        PROCEDURE_INLINE(ClearError,
                         (MODULE_TYPE(Database, SqlErrorInfo) *err), {
          if (err == NULL) {
            return;
          }
          err->status = STATUS_CONST(SUCCESS);
          err->line = 0U;
          err->column = 0U;
          err->message[0] = '\0';
        }),

        PROCEDURE_INLINE(CopyStr, (char *dst, size_t dstCap, const char *src), {
          size_t len;
          if (dst == NULL || dstCap == 0U) {
            return;
          }
          if (src == NULL) {
            dst[0] = '\0';
            return;
          }
          len = strlen(src);
          if (len >= dstCap) {
            len = dstCap - 1U;
          }
          memcpy(dst, src, len);
          dst[len] = '\0';
        }),

        PROCEDURE_INLINE(CopySlice,
                         (char *dst, size_t dstCap, const char *src,
                          size_t srcLen), {
          if (dst == NULL || dstCap == 0U) {
            return;
          }
          if (src == NULL || srcLen == 0U) {
            dst[0] = '\0';
            return;
          }
          if (srcLen >= dstCap) {
            srcLen = dstCap - 1U;
          }
          memcpy(dst, src, srcLen);
          dst[srcLen] = '\0';
        }),

        FUNCTION_INLINE(int, StrCmpCI, (const char *a, const char *b), {
          unsigned char ca;
          unsigned char cb;
          if (a == b) {
            return 0;
          }
          if (a == NULL) {
            return -1;
          }
          if (b == NULL) {
            return 1;
          }
          while (*a != '\0' && *b != '\0') {
            ca = (unsigned char)tolower((unsigned char)*a);
            cb = (unsigned char)tolower((unsigned char)*b);
            if (ca != cb) {
              return (int)ca - (int)cb;
            }
            ++a;
            ++b;
          }
          ca = (unsigned char)tolower((unsigned char)*a);
          cb = (unsigned char)tolower((unsigned char)*b);
          return (int)ca - (int)cb;
        }),

        FUNCTION_INLINE(int, StrNCmpCI,
                        (const char *a, const char *b, size_t n), {
          size_t i;
          for (i = 0U; i < n; ++i) {
            unsigned char ca = (unsigned char)tolower((unsigned char)a[i]);
            unsigned char cb = (unsigned char)tolower((unsigned char)b[i]);
            if (ca != cb) {
              return (int)ca - (int)cb;
            }
            if (ca == 0U) {
              return 0;
            }
          }
          return 0;
        }),

        PROCEDURE_INLINE(ToLowerCopy,
                         (char *dst, size_t dstCap, const char *src), {
          size_t i = 0U;
          if (dst == NULL || dstCap == 0U) {
            return;
          }
          if (src == NULL) {
            dst[0] = '\0';
            return;
          }
          while (src[i] != '\0' && i + 1U < dstCap) {
            dst[i] = (char)tolower((unsigned char)src[i]);
            ++i;
          }
          dst[i] = '\0';
        }),

        FUNCTION_INLINE(char *, DupSlice,
                        (const MODULE_TYPE(Memory, Allocator) *allocator,
                         const char *src, size_t len), {
          void *raw = NULL;
          char *out;
          if (MODULE_IFUNC(Database, AllocBytes)(allocator, len + 1U, &raw) !=
              STATUS_CONST(SUCCESS)) {
            return NULL;
          }
          out = (char *)raw;
          if (len > 0U && src != NULL) {
            memcpy(out, src, len);
          }
          out[len] = '\0';
          return out;
        }),

        PROCEDURE_INLINE(ArenaInit,
                         (MODULE_ITYPE(Database, SqlArena) *arena,
                          const MODULE_TYPE(Memory, Allocator) *allocator,
                          size_t defaultBlockSize), {
          if (arena == NULL) {
            return;
          }
          arena->allocator = *allocator;
          arena->head = NULL;
          arena->defaultBlockSize =
              defaultBlockSize > 0U
                  ? defaultBlockSize
                  : (size_t)MODULE_CONST(Database, SqlInternalConst,
                                         DEFAULT_ARENA_BYTES);
        }),

        PROCEDURE_INLINE(ArenaDestroy,
                         (MODULE_ITYPE(Database, SqlArena) *arena), {
          MODULE_ITYPE(Database, SqlArenaBlock) *blk;
          if (arena == NULL) {
            return;
          }
          blk = arena->head;
          while (blk != NULL) {
            MODULE_ITYPE(Database, SqlArenaBlock) *next = blk->next;
            size_t total =
                offsetof(MODULE_ITYPE(Database, SqlArenaBlock), data) +
                blk->size;
            MODULE_IFUNC(Database, FreeBytes)(&arena->allocator, blk, total);
            blk = next;
          }
          arena->head = NULL;
        }),

        FUNCTION_INLINE(void *, ArenaAlloc,
                        (MODULE_ITYPE(Database, SqlArena) *arena,
                         size_t size), {
          size_t aligned;
          MODULE_ITYPE(Database, SqlArenaBlock) *blk;
          void *ptr;
          if (arena == NULL) {
            return NULL;
          }
          if (size == 0U) {
            size = 1U;
          }
          aligned = (size + 7U) & ~(size_t)7U;
          blk = arena->head;
          if (blk == NULL || aligned > blk->size - blk->used) {
            size_t blkSize = arena->defaultBlockSize;
            size_t total;
            void *raw = NULL;
            if (aligned > blkSize) {
              blkSize = aligned;
            }
            total =
                offsetof(MODULE_ITYPE(Database, SqlArenaBlock), data) + blkSize;
            if (MODULE_IFUNC(Database, AllocBytes)(&arena->allocator, total,
                                                   &raw) !=
                STATUS_CONST(SUCCESS)) {
              return NULL;
            }
            blk = (MODULE_ITYPE(Database, SqlArenaBlock) *)raw;
            blk->next = arena->head;
            blk->size = blkSize;
            blk->used = 0U;
            arena->head = blk;
          }
          ptr = blk->data + blk->used;
          blk->used += aligned;
          memset(ptr, 0, size);
          return ptr;
        }),

        FUNCTION_INLINE(char *, ArenaDupSlice,
                        (MODULE_ITYPE(Database, SqlArena) *arena,
                         const char *src, size_t len), {
          char *out = (char *)MODULE_IFUNC(Database, SqlCommon, ArenaAlloc)(
              arena, len + 1U);
          if (out == NULL) {
            return NULL;
          }
          if (len > 0U && src != NULL) {
            memcpy(out, src, len);
          }
          out[len] = '\0';
          return out;
        }),

        PROCEDURE_INLINE(BufInit,
                         (MODULE_ITYPE(Database, SqlByteBuf) *buf,
                          const MODULE_TYPE(Memory, Allocator) *allocator), {
          buf->allocator = *allocator;
          buf->data = NULL;
          buf->length = 0U;
          buf->capacity = 0U;
        }),

        PROCEDURE_INLINE(BufFree, (MODULE_ITYPE(Database, SqlByteBuf) *buf), {
          if (buf == NULL) {
            return;
          }
          if (buf->data != NULL) {
            MODULE_IFUNC(Database, FreeBytes)(&buf->allocator, buf->data,
                                              buf->capacity);
          }
          buf->data = NULL;
          buf->length = 0U;
          buf->capacity = 0U;
        }),

        OPERATION_INLINE(BufReserve,
                         (MODULE_ITYPE(Database, SqlByteBuf) *buf,
                          size_t needed), {
          size_t nextCap;
          void *raw = NULL;
          OPSTATUS status;
          if (needed <= buf->capacity) {
            return STATUS_CONST(SUCCESS);
          }
          nextCap = buf->capacity > 0U ? buf->capacity : 64U;
          while (nextCap < needed) {
            if (nextCap > SIZE_MAX / 2U) {
              nextCap = needed;
              break;
            }
            nextCap *= 2U;
          }
          status =
              MODULE_IFUNC(Database, AllocBytes)(&buf->allocator, nextCap, &raw);
          if (status != STATUS_CONST(SUCCESS)) {
            return status;
          }
          if (buf->data != NULL) {
            if (buf->length > 0U) {
              memcpy(raw, buf->data, buf->length);
            }
            MODULE_IFUNC(Database, FreeBytes)(&buf->allocator, buf->data,
                                              buf->capacity);
          }
          buf->data = (unsigned char *)raw;
          buf->capacity = nextCap;
          return STATUS_CONST(SUCCESS);
        }),

        OPERATION_INLINE(BufAppend,
                         (MODULE_ITYPE(Database, SqlByteBuf) *buf,
                          const void *src, size_t len), {
          OPSTATUS status;
          if (len == 0U) {
            return STATUS_CONST(SUCCESS);
          }
          status = MODULE_IFUNC(Database, SqlCommon, BufReserve)(
              buf, buf->length + len);
          if (status != STATUS_CONST(SUCCESS)) {
            return status;
          }
          memcpy(buf->data + buf->length, src, len);
          buf->length += len;
          return STATUS_CONST(SUCCESS);
        }),

        OPERATION_INLINE(BufAppendU8,
                         (MODULE_ITYPE(Database, SqlByteBuf) *buf,
                          uint8_t val), {
          return MODULE_IFUNC(Database, SqlCommon, BufAppend)(buf, &val, 1U);
        }),

        OPERATION_INLINE(BufAppendU16,
                         (MODULE_ITYPE(Database, SqlByteBuf) *buf,
                          uint16_t val), {
          unsigned char b[2];
          b[0] = (unsigned char)((val >> 8) & 0xFFU);
          b[1] = (unsigned char)(val & 0xFFU);
          return MODULE_IFUNC(Database, SqlCommon, BufAppend)(buf, b, 2U);
        }),

        OPERATION_INLINE(BufAppendU32,
                         (MODULE_ITYPE(Database, SqlByteBuf) *buf,
                          uint32_t val), {
          unsigned char b[4];
          b[0] = (unsigned char)((val >> 24) & 0xFFU);
          b[1] = (unsigned char)((val >> 16) & 0xFFU);
          b[2] = (unsigned char)((val >> 8) & 0xFFU);
          b[3] = (unsigned char)(val & 0xFFU);
          return MODULE_IFUNC(Database, SqlCommon, BufAppend)(buf, b, 4U);
        }),

        OPERATION_INLINE(BufAppendU64,
                         (MODULE_ITYPE(Database, SqlByteBuf) *buf,
                          uint64_t val), {
          unsigned char b[8];
          b[0] = (unsigned char)((val >> 56) & 0xFFU);
          b[1] = (unsigned char)((val >> 48) & 0xFFU);
          b[2] = (unsigned char)((val >> 40) & 0xFFU);
          b[3] = (unsigned char)((val >> 32) & 0xFFU);
          b[4] = (unsigned char)((val >> 24) & 0xFFU);
          b[5] = (unsigned char)((val >> 16) & 0xFFU);
          b[6] = (unsigned char)((val >> 8) & 0xFFU);
          b[7] = (unsigned char)(val & 0xFFU);
          return MODULE_IFUNC(Database, SqlCommon, BufAppend)(buf, b, 8U);
        }),

        FUNCTION_INLINE(uint16_t, ReadU16BE, (const unsigned char *p), {
          return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
        }),

        FUNCTION_INLINE(uint32_t, ReadU32BE, (const unsigned char *p), {
          return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
                 ((uint32_t)p[2] << 8) | (uint32_t)p[3];
        }),

        FUNCTION_INLINE(uint64_t, ReadU64BE, (const unsigned char *p), {
          return ((uint64_t)p[0] << 56) | ((uint64_t)p[1] << 48) |
                 ((uint64_t)p[2] << 40) | ((uint64_t)p[3] << 32) |
                 ((uint64_t)p[4] << 24) | ((uint64_t)p[5] << 16) |
                 ((uint64_t)p[6] << 8) | (uint64_t)p[7];
        }),

        PROCEDURE_INLINE(WriteU64BE, (unsigned char *p, uint64_t v), {
          p[0] = (unsigned char)((v >> 56) & 0xFFU);
          p[1] = (unsigned char)((v >> 48) & 0xFFU);
          p[2] = (unsigned char)((v >> 40) & 0xFFU);
          p[3] = (unsigned char)((v >> 32) & 0xFFU);
          p[4] = (unsigned char)((v >> 24) & 0xFFU);
          p[5] = (unsigned char)((v >> 16) & 0xFFU);
          p[6] = (unsigned char)((v >> 8) & 0xFFU);
          p[7] = (unsigned char)(v & 0xFFU);
        })
    )
));

/* EOF */
