#pragma once

#include "../Catalog/Catalog.h"

/* ========================================================================== */
/* Engine State, Result Set & Package Declaration: Database_SqlEngine         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    ISTRUCT(SqlResultRow,
        FIELDS(
            MODULE_TYPE(Database, SqlValue) *values;
            size_t count;
        )
    ),

    ISTRUCT(SqlResultSet,
        FIELDS(
            MODULE_TYPE(Memory, Allocator) allocator;
            char **columnNames;
            size_t columnCount;
            MODULE_ITYPE(Database, SqlResultRow) *rows;
            size_t rowCount;
            size_t rowCapacity;
            size_t cursor;
        )
    ),

    ISTRUCT(SqlUndoEntry,
        FIELDS(
            char tableName[128];
            int64_t rowId;
            bool hadOldRow;
            unsigned char *oldEncoded;
            size_t oldEncodedLen;
            int64_t oldNextRowId;
            uint64_t oldRowCount;
        )
    ),

    ISTRUCT(SqlSavepoint,
        FIELDS(
            char name[128];
            size_t undoMark;
            int64_t lastInsertRowId;
            int64_t changes;
            int64_t totalChanges;
            bool startedTx;
        )
    ),

    ISTRUCT(SqlCteBinding,
        FIELDS(
            char name[128];
            MODULE_ITYPE(Database, SqlResultSet) data;
        )
    ),

    ISTRUCT(SqlDbState,
        FIELDS(
            MODULE_TYPE(Database, MagnetarEngine) engine;
            MODULE_TYPE(Database, MagnetarTransaction) tx;
            MODULE_TYPE(Database, MagnetarPagerOptions) pagerOptions;
            char path[512];
            MODULE_TYPE(Memory, Allocator) allocator;
            MODULE_TYPE(Database, SqlErrorInfo) lastError;
            size_t statementArenaBytes;
            bool foreignKeysEnabled;
            bool inExplicitTx;
            bool open;
            int64_t lastInsertRowId;
            int64_t changes;
            int64_t totalChanges;
            uint32_t recursionDepth;
            MODULE_ITYPE(Database, SqlUndoEntry) *undoLog;
            size_t undoCount;
            size_t undoCapacity;
            MODULE_ITYPE(Database, SqlSavepoint) savepoints[16];
            size_t savepointCount;
        )
    ),

    PACKAGE(SqlEngine,
        PROCEDURE(ResultInit,
                  (MODULE_ITYPE(Database, SqlResultSet) *rs,
                   const MODULE_TYPE(Memory, Allocator) *allocator)),
        PROCEDURE(ResultFree, (MODULE_ITYPE(Database, SqlResultSet) *rs)),
        OPERATION(ExecuteStmt,
                  (MODULE_ITYPE(Database, SqlDbState) *db,
                   const MODULE_ITYPE(Database, SqlStmt) *stmt,
                   const MODULE_TYPE(Database, SqlValue) *params,
                   size_t paramCount,
                   MODULE_ITYPE(Database, SqlResultSet) *outResult)),
        OPERATION(VerifyAll,
                  (MODULE_ITYPE(Database, SqlDbState) *db,
                   uint64_t *outCheckedPages)),
        PROCEDURE(ClearSavepoints, (MODULE_ITYPE(Database, SqlDbState) *db))
    )
));

#include "Impl/Engine.impl"

/* EOF */
