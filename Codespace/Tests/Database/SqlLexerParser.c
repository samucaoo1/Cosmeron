#include "../../Cosmeron/Modules/Database/Database.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct TrackCtx {
  size_t activeAllocs;
  size_t activeBytes;
} TrackCtx;

static OPSTATUS TrackAlloc(void *ctx, size_t size, size_t alignment,
                           void **outPtr) {
  TrackCtx *t = (TrackCtx *)ctx;
  void *p;
  (void)alignment;
  p = malloc(size > 0U ? size : 1U);
  if (p == NULL) {
    return STATUS_CONST(OUT_OF_MEMORY);
  }
  ++t->activeAllocs;
  t->activeBytes += size;
  *outPtr = p;
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS TrackRealloc(void *ctx, void *ptr, size_t oldSize,
                             size_t newSize, size_t alignment, void **outPtr) {
  TrackCtx *t = (TrackCtx *)ctx;
  void *p;
  (void)alignment;
  p = realloc(ptr, newSize > 0U ? newSize : 1U);
  if (p == NULL) {
    return STATUS_CONST(OUT_OF_MEMORY);
  }
  t->activeBytes = t->activeBytes - oldSize + newSize;
  *outPtr = p;
  return STATUS_CONST(SUCCESS);
}

static void TrackFree(void *ctx, void *ptr, size_t size) {
  TrackCtx *t = (TrackCtx *)ctx;
  if (ptr == NULL) {
    return;
  }
  assert(t->activeAllocs > 0U);
  assert(t->activeBytes >= size);
  --t->activeAllocs;
  t->activeBytes -= size;
  free(ptr);
}

static MODULE_TYPE(Memory, Allocator_Ops) kOps = {
    TrackAlloc, TrackRealloc, TrackFree,
    (uint32_t)MODULE_CONST(Memory, SUPPORTS_REALLOC) |
        (uint32_t)MODULE_CONST(Memory, SUPPORTS_FREE)};

static MODULE_TYPE(Memory, Allocator) MakeAlloc(TrackCtx *ctx) {
  MODULE_TYPE(Memory, Allocator) a;
  a.context = ctx;
  a.ops = &kOps;
  return a;
}

static void TestLexerBasics(TrackCtx *tctx) {
  const char *sql =
      "-- line comment\n"
      "SELECT /* block */ \"id\", [name], `val`, 'it''s', X'DEADBEEF', "
      "42, 3.5e1, 0x10, ?, ?3, :user_id FROM tbl WHERE a <> 1 AND b <= 2;";
  MODULE_TYPE(Memory, Allocator) alloc = MakeAlloc(tctx);
  MODULE_TYPE(Database, SqlLexer) lex;
  MODULE_TYPE(Database, SqlToken) tok;
  MODULE_ITYPE(Database, SqlByteBuf) buf;
  char ident[64];

  MODULE_FUNC(Database, SqlLexer, Init)(&lex, sql, strlen(sql));

  tok = MODULE_FUNC(Database, SqlLexer, Next)(&lex);
  assert(tok.kind == MODULE_CONST(Database, SqlTokenKind, KW_SELECT));
  assert(tok.line == 2U);

  tok = MODULE_FUNC(Database, SqlLexer, Next)(&lex);
  assert(tok.kind == MODULE_CONST(Database, SqlTokenKind, IDENT));
  assert(MODULE_FUNC(Database, SqlLexer, UnquoteIdent)(&tok, ident,
                                                       sizeof(ident)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(ident, "id") == 0);

  assert(MODULE_FUNC(Database, SqlLexer, Next)(&lex).kind ==
         MODULE_CONST(Database, SqlTokenKind, COMMA));

  tok = MODULE_FUNC(Database, SqlLexer, Next)(&lex);
  assert(tok.kind == MODULE_CONST(Database, SqlTokenKind, IDENT));
  assert(MODULE_FUNC(Database, SqlLexer, UnquoteIdent)(&tok, ident,
                                                       sizeof(ident)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(ident, "name") == 0);

  assert(MODULE_FUNC(Database, SqlLexer, Next)(&lex).kind ==
         MODULE_CONST(Database, SqlTokenKind, COMMA));

  tok = MODULE_FUNC(Database, SqlLexer, Next)(&lex);
  assert(tok.kind == MODULE_CONST(Database, SqlTokenKind, IDENT));
  assert(MODULE_FUNC(Database, SqlLexer, UnquoteIdent)(&tok, ident,
                                                       sizeof(ident)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(ident, "val") == 0);

  assert(MODULE_FUNC(Database, SqlLexer, Next)(&lex).kind ==
         MODULE_CONST(Database, SqlTokenKind, COMMA));

  tok = MODULE_FUNC(Database, SqlLexer, Next)(&lex);
  assert(tok.kind == MODULE_CONST(Database, SqlTokenKind, STRING_LIT));
  MODULE_IFUNC(Database, SqlCommon, BufInit)(&buf, &alloc);
  assert(MODULE_FUNC(Database, SqlLexer, UnescapeString)(&tok, &buf) ==
         STATUS_CONST(SUCCESS));
  assert(buf.length == 4U && memcmp(buf.data, "it's", 4U) == 0);
  MODULE_IFUNC(Database, SqlCommon, BufFree)(&buf);

  assert(MODULE_FUNC(Database, SqlLexer, Next)(&lex).kind ==
         MODULE_CONST(Database, SqlTokenKind, COMMA));

  tok = MODULE_FUNC(Database, SqlLexer, Next)(&lex);
  assert(tok.kind == MODULE_CONST(Database, SqlTokenKind, BLOB_LIT));
  MODULE_IFUNC(Database, SqlCommon, BufInit)(&buf, &alloc);
  assert(MODULE_FUNC(Database, SqlLexer, DecodeBlobLiteral)(&tok, &buf) ==
         STATUS_CONST(SUCCESS));
  assert(buf.length == 4U && buf.data[0] == 0xDEU && buf.data[1] == 0xADU &&
         buf.data[2] == 0xBEU && buf.data[3] == 0xEFU);
  MODULE_IFUNC(Database, SqlCommon, BufFree)(&buf);

  assert(MODULE_FUNC(Database, SqlLexer, Next)(&lex).kind ==
         MODULE_CONST(Database, SqlTokenKind, COMMA));
  tok = MODULE_FUNC(Database, SqlLexer, Next)(&lex);
  assert(tok.kind == MODULE_CONST(Database, SqlTokenKind, INT_LIT) &&
         tok.intVal == 42);
  assert(MODULE_FUNC(Database, SqlLexer, Next)(&lex).kind ==
         MODULE_CONST(Database, SqlTokenKind, COMMA));
  tok = MODULE_FUNC(Database, SqlLexer, Next)(&lex);
  assert(tok.kind == MODULE_CONST(Database, SqlTokenKind, REAL_LIT) &&
         tok.realVal == 35.0);
  assert(MODULE_FUNC(Database, SqlLexer, Next)(&lex).kind ==
         MODULE_CONST(Database, SqlTokenKind, COMMA));
  tok = MODULE_FUNC(Database, SqlLexer, Next)(&lex);
  assert(tok.kind == MODULE_CONST(Database, SqlTokenKind, INT_LIT) &&
         tok.intVal == 16);
  assert(MODULE_FUNC(Database, SqlLexer, Next)(&lex).kind ==
         MODULE_CONST(Database, SqlTokenKind, COMMA));
  tok = MODULE_FUNC(Database, SqlLexer, Next)(&lex);
  assert(tok.kind == MODULE_CONST(Database, SqlTokenKind, QMARK) &&
         tok.paramIndex == 1U);
  assert(MODULE_FUNC(Database, SqlLexer, Next)(&lex).kind ==
         MODULE_CONST(Database, SqlTokenKind, COMMA));
  tok = MODULE_FUNC(Database, SqlLexer, Next)(&lex);
  assert(tok.kind == MODULE_CONST(Database, SqlTokenKind, PARAM_NUM) &&
         tok.paramIndex == 3U);
  assert(MODULE_FUNC(Database, SqlLexer, Next)(&lex).kind ==
         MODULE_CONST(Database, SqlTokenKind, COMMA));
  tok = MODULE_FUNC(Database, SqlLexer, Next)(&lex);
  assert(tok.kind == MODULE_CONST(Database, SqlTokenKind, PARAM_NAME));
}

static void TestParserPrecedenceAndStmts(TrackCtx *tctx) {
  MODULE_TYPE(Memory, Allocator) alloc = MakeAlloc(tctx);
  MODULE_ITYPE(Database, SqlParseResult) pr;
  MODULE_TYPE(Database, SqlErrorInfo) err;
  size_t consumed = 0U;

  /* 1 + 2 * 3 should bind * tighter than + */
  {
    MODULE_ITYPE(Database, SqlArena) arena;
    MODULE_ITYPE(Database, SqlExpr) *expr = NULL;
    const char *eSql = "1 + 2 * 3";
    assert(MODULE_FUNC(Database, SqlParser, ParseExpression)(
               &alloc, 4096U, eSql, strlen(eSql), &arena, &expr, &err) ==
           STATUS_CONST(SUCCESS));
    assert(expr != NULL &&
           expr->kind == MODULE_CONST(Database, SqlExprKind, BINARY));
    assert(expr->op == MODULE_CONST(Database, SqlTokenKind, PLUS));
    assert(expr->right != NULL &&
           expr->right->op == MODULE_CONST(Database, SqlTokenKind, STAR));
    MODULE_IFUNC(Database, SqlCommon, ArenaDestroy)(&arena);
  }

  /* CTE + Compound SELECT + ORDER BY + LIMIT */
  {
    const char *sql =
        "WITH RECURSIVE cnt(x) AS (SELECT 1 UNION ALL SELECT x+1 FROM cnt WHERE x < 5) "
        "SELECT x FROM cnt ORDER BY x DESC NULLS LAST LIMIT 3 OFFSET 1;";
    assert(MODULE_FUNC(Database, SqlParser, ParseStatement)(
               &alloc, 8192U, sql, strlen(sql), &pr, &consumed, &err) ==
           STATUS_CONST(SUCCESS));
    assert(pr.stmt != NULL &&
           pr.stmt->kind == MODULE_CONST(Database, SqlStmtKind, SELECT));
    assert(pr.stmt->select->recursive);
    assert(pr.stmt->select->cteCount == 1U);
    assert(pr.stmt->select->orderByCount == 1U);
    assert(pr.stmt->select->orderBy[0].desc);
    assert(pr.stmt->select->orderBy[0].hasNullsSpec &&
           !pr.stmt->select->orderBy[0].nullsFirst);
    MODULE_FUNC(Database, SqlParser, DestroyResult)(&pr);
  }

  /* INSERT ... ON CONFLICT ... DO UPDATE ... RETURNING */
  {
    const char *sql =
        "INSERT INTO kv (k, v) VALUES (:k, :v) "
        "ON CONFLICT(k) DO UPDATE SET v = :v RETURNING k, v;";
    assert(MODULE_FUNC(Database, SqlParser, ParseStatement)(
               &alloc, 8192U, sql, strlen(sql), &pr, &consumed, &err) ==
           STATUS_CONST(SUCCESS));
    assert(pr.stmt->kind == MODULE_CONST(Database, SqlStmtKind, INSERT));
    assert(pr.stmt->hasOnConflict && pr.stmt->onConflictDoUpdate);
    assert(pr.stmt->returningCount == 2U);
    assert(pr.paramCount == 2U);
    MODULE_FUNC(Database, SqlParser, DestroyResult)(&pr);
  }

  /* CREATE TRIGGER */
  {
    const char *sql =
        "CREATE TRIGGER tr_audit AFTER INSERT ON users FOR EACH ROW "
        "WHEN NEW.id > 0 BEGIN INSERT INTO log(msg) VALUES ('added'); END;";
    assert(MODULE_FUNC(Database, SqlParser, ParseStatement)(
               &alloc, 8192U, sql, strlen(sql), &pr, &consumed, &err) ==
           STATUS_CONST(SUCCESS));
    assert(pr.stmt->kind == MODULE_CONST(Database, SqlStmtKind, CREATE_TRIGGER));
    assert(pr.stmt->triggerTiming ==
           MODULE_CONST(Database, SqlTriggerTiming, AFTER));
    assert(pr.stmt->triggerEvent ==
           MODULE_CONST(Database, SqlTriggerEvent, INSERT));
    assert(pr.stmt->triggerWhenSql != NULL);
    assert(pr.stmt->triggerBodySql != NULL);
    MODULE_FUNC(Database, SqlParser, DestroyResult)(&pr);
  }

  /* Syntax error reports line/column */
  {
    const char *bad = "SELECT\nFROM WHERE;";
    assert(MODULE_FUNC(Database, SqlParser, ParseStatement)(
               &alloc, 4096U, bad, strlen(bad), &pr, &consumed, &err) !=
           STATUS_CONST(SUCCESS));
    assert(err.line == 2U);
    assert(err.message[0] != '\0');
  }
}

int main(void) {
  TrackCtx tctx;
  memset(&tctx, 0, sizeof(tctx));
  TestLexerBasics(&tctx);
  TestParserPrecedenceAndStmts(&tctx);
  assert(tctx.activeAllocs == 0U);
  assert(tctx.activeBytes == 0U);
  printf("SqlLexerParser tests passed!\n");
  return 0;
}
