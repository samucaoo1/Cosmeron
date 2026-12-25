#pragma once

#include "../Value/Value.h"

/* ========================================================================== */
/* Structs & Package Declaration: Database_SqlLexer                           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    STRUCT(SqlToken,
        FIELDS(
            MODULE_ENUM(Database, SqlTokenKind) kind;
            const char *start;
            size_t length;
            uint32_t line;
            uint32_t column;
            int64_t intVal;
            double realVal;
            uint32_t paramIndex;
        )
    ),

    STRUCT(SqlLexer,
        FIELDS(
            const char *src;
            size_t length;
            size_t pos;
            uint32_t line;
            uint32_t column;
            bool hasPeeked;
            MODULE_TYPE(Database, SqlToken) peeked;
            uint32_t nextParamIndex;
        )
    ),

    PACKAGE(SqlLexer,
        PROCEDURE(Init,
                  (MODULE_TYPE(Database, SqlLexer) *lexer, const char *sql,
                   size_t length)),
        FUNCTION(MODULE_TYPE(Database, SqlToken), Next,
                 (MODULE_TYPE(Database, SqlLexer) *lexer)),
        FUNCTION(MODULE_TYPE(Database, SqlToken), Peek,
                 (MODULE_TYPE(Database, SqlLexer) *lexer)),
        FUNCTION(MODULE_ENUM(Database, SqlTokenKind), KeywordLookup,
                 (const char *word, size_t len)),
        OPERATION(UnescapeString,
                  (const MODULE_TYPE(Database, SqlToken) *tok,
                   MODULE_ITYPE(Database, SqlByteBuf) *outBuf)),
        OPERATION(DecodeBlobLiteral,
                  (const MODULE_TYPE(Database, SqlToken) *tok,
                   MODULE_ITYPE(Database, SqlByteBuf) *outBuf)),
        OPERATION(UnquoteIdent,
                  (const MODULE_TYPE(Database, SqlToken) *tok, char *outBuf,
                   size_t outCap))
    )
));

#include "Impl/Lexer.impl"

/* EOF */
