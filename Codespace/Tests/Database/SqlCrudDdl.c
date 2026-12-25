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

static OPSTATUS CountVisitor(const MODULE_TYPE(Database, SqlRowView) *row,
                             bool *outContinue, void *ctx) {
  size_t *counter = (size_t *)ctx;
  (void)row;
  ++(*counter);
  *outContinue = true;
  return STATUS_CONST(SUCCESS);
}

int main(void) {
  TrackCtx tctx;
  MODULE_TYPE(Database, SqlOptions) opts;
  MODULE_TYPE(Database, SqlDatabase) db;
  MODULE_TYPE(Database, SqlStatement) stmt;
  bool hasRow = false;
  char bigText[6000];
  unsigned char bigBlob[5000];
  size_t i;

  memset(&tctx, 0, sizeof(tctx));
  memset(&db, 0, sizeof(db));
  memset(&stmt, 0, sizeof(stmt));

  opts = MODULE_FUNC(Database, SqlDatabase, DefaultOptions)();
  opts.pagerOptions.allocator.context = &tctx;
  opts.pagerOptions.allocator.ops = &kOps;

  assert(MODULE_CALL(Database, SqlDatabase, Open, (&db, ":memory:", &opts)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlDatabase, IsOpen, (&db)));

  /* CREATE TABLE with constraints */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db,
                      "CREATE TABLE users ("
                      "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                      "  email TEXT NOT NULL UNIQUE,"
                      "  age INT DEFAULT 18 CHECK (age >= 0),"
                      "  bio TEXT,"
                      "  avatar BLOB"
                      ");"
                      "CREATE INDEX idx_users_age ON users (age DESC);")) ==
         STATUS_CONST(SUCCESS));

  /* INSERT multiple rows + default value */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db,
                      "INSERT INTO users (email, age) VALUES ('ada@example.com', 36);"
                      "INSERT INTO users (email) VALUES ('grace@example.com');")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlDatabase, LastInsertRowId, (&db)) == 2);
  assert(MODULE_CALL(Database, SqlDatabase, TotalChanges, (&db)) == 2);

  /* NOT NULL violation */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db, "INSERT INTO users (age) VALUES (20);")) !=
         STATUS_CONST(SUCCESS));

  /* UNIQUE violation */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db,
                      "INSERT INTO users (email, age) VALUES ('ada@example.com', 40);")) !=
         STATUS_CONST(SUCCESS));

  /* CHECK violation */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db,
                      "INSERT INTO users (email, age) VALUES ('neg@example.com', -5);")) !=
         STATUS_CONST(SUCCESS));

  /* INSERT OR IGNORE */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db,
                      "INSERT OR IGNORE INTO users (email, age) VALUES ('ada@example.com', 99);")) ==
         STATUS_CONST(SUCCESS));

  /* INSERT OR REPLACE */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db,
                      "INSERT OR REPLACE INTO users (email, age) VALUES ('ada@example.com', 37);")) ==
         STATUS_CONST(SUCCESS));

  /* ON CONFLICT DO UPDATE with excluded.* and RETURNING */
  assert(MODULE_CALL(Database, SqlDatabase, Prepare,
                     (&db,
                      "INSERT INTO users (email, age) VALUES ('ada@example.com', 38) "
                      "ON CONFLICT(email) DO UPDATE SET age = excluded.age RETURNING email, age;",
                      &stmt)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, Step, (&stmt, &hasRow)) ==
             STATUS_CONST(SUCCESS) &&
         hasRow);
  assert(strcmp(MODULE_CALL(Database, SqlStatement, ColumnText, (&stmt, 0)),
                "ada@example.com") == 0);
  assert(MODULE_CALL(Database, SqlStatement, ColumnInt, (&stmt, 1)) == 38);
  assert(MODULE_CALL(Database, SqlStatement, Finalize, (&stmt)) ==
         STATUS_CONST(SUCCESS));

  /* Large TEXT & BLOB overflow (> 4 KB MagnetarBlob) via named bind params */
  for (i = 0U; i < sizeof(bigText) - 1U; ++i) {
    bigText[i] = (char)('A' + (i % 26U));
  }
  bigText[sizeof(bigText) - 1U] = '\0';
  for (i = 0U; i < sizeof(bigBlob); ++i) {
    bigBlob[i] = (unsigned char)(i & 0xFFU);
  }

  assert(MODULE_CALL(Database, SqlDatabase, Prepare,
                     (&db,
                      "INSERT INTO users (email, age, bio, avatar) VALUES (:email, :age, :bio, :avatar);",
                      &stmt)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, BindByNameText,
                     (&stmt, ":email", "alan@example.com", 16U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, BindByNameInt,
                     (&stmt, ":age", 41)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, BindByNameText,
                     (&stmt, ":bio", bigText, sizeof(bigText) - 1U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, BindByNameBlob,
                     (&stmt, ":avatar", bigBlob, sizeof(bigBlob))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, Step, (&stmt, &hasRow)) ==
             STATUS_CONST(SUCCESS) &&
         !hasRow);
  assert(MODULE_CALL(Database, SqlStatement, Finalize, (&stmt)) ==
         STATUS_CONST(SUCCESS));

  /* Read back large TEXT & BLOB */
  assert(MODULE_CALL(Database, SqlDatabase, Prepare,
                     (&db, "SELECT bio, avatar FROM users WHERE email = ?;",
                      &stmt)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, BindText,
                     (&stmt, 1U, "alan@example.com", 16U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, Step, (&stmt, &hasRow)) ==
             STATUS_CONST(SUCCESS) &&
         hasRow);
  assert(MODULE_CALL(Database, SqlStatement, ColumnBytes, (&stmt, 0)) ==
         sizeof(bigText) - 1U);
  assert(memcmp(MODULE_CALL(Database, SqlStatement, ColumnText, (&stmt, 0)),
                bigText, sizeof(bigText) - 1U) == 0);
  assert(MODULE_CALL(Database, SqlStatement, ColumnBytes, (&stmt, 1)) ==
         sizeof(bigBlob));
  assert(memcmp(MODULE_CALL(Database, SqlStatement, ColumnBlob, (&stmt, 1)),
                bigBlob, sizeof(bigBlob)) == 0);
  assert(MODULE_CALL(Database, SqlStatement, Finalize, (&stmt)) ==
         STATUS_CONST(SUCCESS));

  /* QueryEach with TDELEGATE(SqlRowVisitor) */
  {
    size_t rowCount = 0U;
    MODULE_DELEGATE(Database, SqlRowVisitor) visitor =
        NS(MODULE_DELEGATE_FUNC(Database, SqlRowVisitor), Bind)(CountVisitor,
                                                                &rowCount);
    assert(MODULE_CALL(Database, SqlDatabase, QueryEach,
                       (&db, "SELECT id FROM users;", visitor)) ==
           STATUS_CONST(SUCCESS));
    assert(rowCount == 3U);
  }

  /* UPDATE + DELETE + ALTER TABLE + DROP TABLE */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db,
                      "UPDATE users SET age = 42 WHERE email = 'alan@example.com';"
                      "DELETE FROM users WHERE email = 'grace@example.com';"
                      "ALTER TABLE users ADD COLUMN role TEXT DEFAULT 'member';"
                      "ALTER TABLE users RENAME COLUMN bio TO biography;"
                      "DROP TABLE users;")) == STATUS_CONST(SUCCESS));

  /* Composite PRIMARY KEY (a, b) and UNIQUE (c, d) */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db,
                      "CREATE TABLE pairs (a INT, b INT, c TEXT, d INT, "
                      "  PRIMARY KEY (a, b), UNIQUE (c, d));"
                      "INSERT INTO pairs VALUES (1, 1, 'x', 10);"
                      "INSERT INTO pairs VALUES (1, 2, 'x', 20);"
                      "INSERT INTO pairs VALUES (2, 1, 'y', 10);")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db, "INSERT INTO pairs VALUES (1, 1, 'z', 30);")) !=
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db, "INSERT INTO pairs VALUES (3, 3, 'x', 10);")) !=
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlDatabase, Exec, (&db, "DROP TABLE pairs;")) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Database, SqlDatabase, Close, (&db)) ==
         STATUS_CONST(SUCCESS));
  assert(tctx.activeAllocs == 0U);
  assert(tctx.activeBytes == 0U);
  printf("SqlCrudDdl tests passed!\n");
  return 0;
}
