#pragma once

#include "../Engine/Engine.h"

/* ========================================================================== */
/* Public High-Level API: Database_SqlDatabase & Database_SqlStatement        */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    STRUCT(SqlDatabase,
        FIELDS(
            void *native;
        )
    ),

    STRUCT(SqlStatement,
        FIELDS(
            void *native;
        )
    ),

    PACKAGE(SqlDatabase,
        FUNCTION_INLINE(MODULE_TYPE(Database, SqlOptions), DefaultOptions,
                        (void), {
          MODULE_TYPE(Database, SqlOptions) opts;
          memset(&opts, 0, sizeof(opts));
          opts.pagerOptions =
              MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
          opts.foreignKeysEnabled = false;
          opts.statementArenaBytes = (size_t)MODULE_CONST(
              Database, SqlInternalConst, DEFAULT_ARENA_BYTES);
          return opts;
        }),

        PREDICATE_INLINE(IsOpen,
                         (const MODULE_TYPE(Database, SqlDatabase) *db), {
          return db != NULL && db->native != NULL;
        }),

        OPERATION(Open,
                  (MODULE_TYPE(Database, SqlDatabase) *db, const char *path,
                   const MODULE_TYPE(Database, SqlOptions) *options)),
        OPERATION(Close, (MODULE_TYPE(Database, SqlDatabase) *db)),
        OPERATION(Exec,
                  (MODULE_TYPE(Database, SqlDatabase) *db, const char *sql)),
        OPERATION(Prepare,
                  (MODULE_TYPE(Database, SqlDatabase) *db, const char *sql,
                   MODULE_TYPE(Database, SqlStatement) *outStmt)),
        OPERATION(QueryEach,
                  (MODULE_TYPE(Database, SqlDatabase) *db, const char *sql,
                   MODULE_DELEGATE(Database, SqlRowVisitor) visitor)),
        FUNCTION(int64_t, LastInsertRowId,
                 (const MODULE_TYPE(Database, SqlDatabase) *db)),
        FUNCTION(int64_t, Changes,
                 (const MODULE_TYPE(Database, SqlDatabase) *db)),
        FUNCTION(int64_t, TotalChanges,
                 (const MODULE_TYPE(Database, SqlDatabase) *db)),
        PREDICATE(InTransaction,
                  (const MODULE_TYPE(Database, SqlDatabase) *db)),
        FUNCTION(const MODULE_TYPE(Database, SqlErrorInfo) *, LastError,
                 (const MODULE_TYPE(Database, SqlDatabase) *db)),
        OPERATION(BackupTo,
                  (MODULE_TYPE(Database, SqlDatabase) *db,
                   const char *destPath)),
        OPERATION(Verify,
                  (MODULE_TYPE(Database, SqlDatabase) *db,
                   uint64_t *outCheckedPages)),
        OPERATION(Stats,
                  (const MODULE_TYPE(Database, SqlDatabase) *db,
                   MODULE_TYPE(Database, MagnetarPagerStats) *outStats))
    ),

    PACKAGE(SqlStatement,
        PREDICATE_INLINE(IsValid,
                         (const MODULE_TYPE(Database, SqlStatement) *stmt), {
          return stmt != NULL && stmt->native != NULL;
        }),

        FUNCTION(uint32_t, BindParameterCount,
                 (const MODULE_TYPE(Database, SqlStatement) *stmt)),
        FUNCTION(uint32_t, BindParameterIndex,
                 (const MODULE_TYPE(Database, SqlStatement) *stmt,
                  const char *name)),
        OPERATION(BindNull,
                  (MODULE_TYPE(Database, SqlStatement) *stmt, uint32_t index)),
        OPERATION(BindInt,
                  (MODULE_TYPE(Database, SqlStatement) *stmt, uint32_t index,
                   int64_t val)),
        OPERATION(BindReal,
                  (MODULE_TYPE(Database, SqlStatement) *stmt, uint32_t index,
                   double val)),
        OPERATION(BindText,
                  (MODULE_TYPE(Database, SqlStatement) *stmt, uint32_t index,
                   const char *text, size_t length)),
        OPERATION(BindBlob,
                  (MODULE_TYPE(Database, SqlStatement) *stmt, uint32_t index,
                   const void *data, size_t length)),
        OPERATION(BindByNameNull,
                  (MODULE_TYPE(Database, SqlStatement) *stmt,
                   const char *name)),
        OPERATION(BindByNameInt,
                  (MODULE_TYPE(Database, SqlStatement) *stmt, const char *name,
                   int64_t val)),
        OPERATION(BindByNameReal,
                  (MODULE_TYPE(Database, SqlStatement) *stmt, const char *name,
                   double val)),
        OPERATION(BindByNameText,
                  (MODULE_TYPE(Database, SqlStatement) *stmt, const char *name,
                   const char *text, size_t length)),
        OPERATION(BindByNameBlob,
                  (MODULE_TYPE(Database, SqlStatement) *stmt, const char *name,
                   const void *data, size_t length)),
        OPERATION(ClearBindings, (MODULE_TYPE(Database, SqlStatement) *stmt)),

        OPERATION(Step,
                  (MODULE_TYPE(Database, SqlStatement) *stmt,
                   bool *outHasRow)),
        OPERATION(Reset, (MODULE_TYPE(Database, SqlStatement) *stmt)),
        OPERATION(Finalize, (MODULE_TYPE(Database, SqlStatement) *stmt)),

        FUNCTION(size_t, ColumnCount,
                 (const MODULE_TYPE(Database, SqlStatement) *stmt)),
        FUNCTION(const char *, ColumnName,
                 (const MODULE_TYPE(Database, SqlStatement) *stmt,
                  size_t col)),
        FUNCTION(MODULE_ENUM(Database, SqlValueType), ColumnType,
                 (const MODULE_TYPE(Database, SqlStatement) *stmt,
                  size_t col)),
        PREDICATE(ColumnIsNull,
                  (const MODULE_TYPE(Database, SqlStatement) *stmt,
                   size_t col)),
        FUNCTION(int64_t, ColumnInt,
                 (const MODULE_TYPE(Database, SqlStatement) *stmt,
                  size_t col)),
        FUNCTION(double, ColumnReal,
                 (const MODULE_TYPE(Database, SqlStatement) *stmt,
                  size_t col)),
        FUNCTION(const char *, ColumnText,
                 (const MODULE_TYPE(Database, SqlStatement) *stmt,
                  size_t col)),
        FUNCTION(const void *, ColumnBlob,
                 (const MODULE_TYPE(Database, SqlStatement) *stmt,
                  size_t col)),
        FUNCTION(size_t, ColumnBytes,
                 (const MODULE_TYPE(Database, SqlStatement) *stmt,
                  size_t col)),
        FUNCTION(const MODULE_TYPE(Database, SqlValue) *, ColumnValue,
                 (const MODULE_TYPE(Database, SqlStatement) *stmt,
                  size_t col))
    )
));

#include "Impl/Connection.impl"

/* EOF */
