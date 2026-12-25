#pragma once

#include "../Lexer/Lexer.h"

/* ========================================================================== */
/* Arena-Allocated AST Types & Package Declaration: Database_SqlParser        */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    ISTRUCT(SqlExpr,
        FIELDS(
            MODULE_ENUM(Database, SqlExprKind) kind;
            MODULE_ENUM(Database, SqlTokenKind) op;
            bool negated;
            bool distinct;
            bool starArg;
            uint32_t line;
            uint32_t column;
            MODULE_TYPE(Database, SqlValue) literal;
            uint32_t paramIndex;
            char *paramName;
            char *tableName;
            char *columnName;
            char *funcName;
            MODULE_ENUM(Database, SqlAffinity) castType;
            MODULE_ITYPE(Database, SqlExpr) *left;
            MODULE_ITYPE(Database, SqlExpr) *right;
            MODULE_ITYPE(Database, SqlExpr) *extra;
            MODULE_ITYPE(Database, SqlExpr) *escapeExpr;
            MODULE_ITYPE(Database, SqlExpr) **args;
            size_t argCount;
            MODULE_ITYPE(Database, SqlExpr) **whenConds;
            MODULE_ITYPE(Database, SqlExpr) **whenThens;
            size_t whenCount;
            MODULE_ITYPE(Database, SqlExpr) *elseExpr;
            struct Database_Internal_SqlSelect *subquery;
        )
    ),

    ISTRUCT(SqlSelectItem,
        FIELDS(
            bool isStar;
            char *tableName;
            MODULE_ITYPE(Database, SqlExpr) *expr;
            char *alias;
        )
    ),

    ISTRUCT(SqlTableRef,
        FIELDS(
            char *name;
            char *alias;
            struct Database_Internal_SqlSelect *subquery;
            MODULE_ENUM(Database, SqlJoinKind) joinKind;
            bool isNatural;
            MODULE_ITYPE(Database, SqlExpr) *onExpr;
            char **usingCols;
            size_t usingCount;
        )
    ),

    ISTRUCT(SqlOrderItem,
        FIELDS(
            MODULE_ITYPE(Database, SqlExpr) *expr;
            bool desc;
            bool hasNullsSpec;
            bool nullsFirst;
        )
    ),

    ISTRUCT(SqlCte,
        FIELDS(
            char *name;
            char **colNames;
            size_t colCount;
            struct Database_Internal_SqlSelect *query;
        )
    ),

    ISTRUCT(SqlSelectCore,
        FIELDS(
            bool distinct;
            MODULE_ITYPE(Database, SqlSelectItem) *items;
            size_t itemCount;
            MODULE_ITYPE(Database, SqlTableRef) *tables;
            size_t tableCount;
            MODULE_ITYPE(Database, SqlExpr) *whereExpr;
            MODULE_ITYPE(Database, SqlExpr) **groupBy;
            size_t groupByCount;
            MODULE_ITYPE(Database, SqlExpr) *havingExpr;
            MODULE_ENUM(Database, SqlCompoundOp) compoundOp;
            struct Database_Internal_SqlSelectCore *next;
        )
    ),

    ISTRUCT(SqlSelect,
        FIELDS(
            bool recursive;
            MODULE_ITYPE(Database, SqlCte) *ctes;
            size_t cteCount;
            MODULE_ITYPE(Database, SqlSelectCore) *head;
            MODULE_ITYPE(Database, SqlOrderItem) *orderBy;
            size_t orderByCount;
            MODULE_ITYPE(Database, SqlExpr) *limitExpr;
            MODULE_ITYPE(Database, SqlExpr) *offsetExpr;
        )
    ),

    ISTRUCT(SqlAssign,
        FIELDS(
            char *columnName;
            MODULE_ITYPE(Database, SqlExpr) *valueExpr;
        )
    ),

    ISTRUCT(SqlExprRow,
        FIELDS(
            MODULE_ITYPE(Database, SqlExpr) **values;
            size_t valueCount;
        )
    ),

    ISTRUCT(SqlColumnDef,
        FIELDS(
            char *name;
            char *typeName;
            MODULE_ENUM(Database, SqlAffinity) affinity;
            uint32_t flags;
            char *defaultExprSql;
            char *checkExprSql;
            char *fkTable;
            char *fkColumn;
            MODULE_ENUM(Database, SqlFkAction) fkOnDelete;
            MODULE_ENUM(Database, SqlFkAction) fkOnUpdate;
        )
    ),

    ISTRUCT(SqlIndexCol,
        FIELDS(
            char *name;
            bool desc;
        )
    ),

    ISTRUCT(SqlTableUniqueSpec,
        FIELDS(
            bool isPrimaryKey;
            char *colNames[8];
            size_t colCount;
        )
    ),

    ISTRUCT(SqlStmt,
        FIELDS(
            MODULE_ENUM(Database, SqlStmtKind) kind;
            bool ifExists;
            bool ifNotExists;
            bool unique;
            bool explainQueryPlan;
            MODULE_ENUM(Database, SqlConflictAction) conflictAction;
            char *name;
            char *tableName;
            char *newName;
            char *alias;
            char **colNames;
            size_t colCount;
            MODULE_ITYPE(Database, SqlSelect) *select;
            MODULE_ITYPE(Database, SqlExprRow) *valueRows;
            size_t valueRowCount;
            bool defaultValues;
            bool hasOnConflict;
            bool onConflictDoUpdate;
            char **conflictCols;
            size_t conflictColCount;
            MODULE_ITYPE(Database, SqlAssign) *onConflictUpdates;
            size_t onConflictUpdateCount;
            MODULE_ITYPE(Database, SqlExpr) *onConflictWhere;
            MODULE_ITYPE(Database, SqlAssign) *assignments;
            size_t assignmentCount;
            MODULE_ITYPE(Database, SqlExpr) *whereExpr;
            MODULE_ITYPE(Database, SqlSelectItem) *returning;
            size_t returningCount;
            MODULE_ITYPE(Database, SqlColumnDef) *columns;
            size_t columnCount;
            MODULE_ITYPE(Database, SqlTableUniqueSpec) *uniqueConstraints;
            size_t uniqueConstraintCount;
            char *tableCheckSql;
            char *alterOp;
            MODULE_ITYPE(Database, SqlIndexCol) *indexCols;
            size_t indexColCount;
            MODULE_ENUM(Database, SqlTriggerTiming) triggerTiming;
            MODULE_ENUM(Database, SqlTriggerEvent) triggerEvent;
            char *triggerWhenSql;
            char *triggerBodySql;
            char *rawSql;
            bool pragmaHasValue;
            MODULE_ITYPE(Database, SqlExpr) *pragmaValue;
            char *pragmaArg;
            MODULE_ITYPE(Database, SqlStmt) *innerStmt;
        )
    ),

    ISTRUCT(SqlParseResult,
        FIELDS(
            MODULE_ITYPE(Database, SqlArena) arena;
            MODULE_ITYPE(Database, SqlStmt) *stmt;
            uint32_t paramCount;
            char *paramNames[128];
        )
    ),

    PACKAGE(SqlParser,
        FUNCTION(MODULE_ENUM(Database, SqlAffinity), ResolveAffinity,
                 (const char *typeName)),
        OPERATION(ParseStatement,
                  (const MODULE_TYPE(Memory, Allocator) *allocator,
                   size_t arenaBlockSize, const char *sql, size_t length,
                   MODULE_ITYPE(Database, SqlParseResult) *outResult,
                   size_t *outConsumed,
                   MODULE_TYPE(Database, SqlErrorInfo) *outError)),
        OPERATION(ParseExpression,
                  (const MODULE_TYPE(Memory, Allocator) *allocator,
                   size_t arenaBlockSize, const char *sql, size_t length,
                   MODULE_ITYPE(Database, SqlArena) *outArena,
                   MODULE_ITYPE(Database, SqlExpr) **outExpr,
                   MODULE_TYPE(Database, SqlErrorInfo) *outError)),
        PROCEDURE(DestroyResult,
                  (MODULE_ITYPE(Database, SqlParseResult) *result))
    )
));

#include "Impl/Parser.impl"

/* EOF */
