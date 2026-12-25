#include "../../Cosmeron/Modules/Database/Database.h"
#include "../../Cosmeron/Modules/File/File.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if OS_WINDOWS
#include <windows.h>
#elif !OS_WASI
#include <unistd.h>
#endif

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

static int64_t QueryInt(MODULE_TYPE(Database, SqlDatabase) *db,
                        const char *sql) {
  MODULE_TYPE(Database, SqlStatement) stmt;
  bool hasRow = false;
  int64_t v = -1;
  stmt.native = NULL;
  assert(MODULE_CALL(Database, SqlDatabase, Prepare, (db, sql, &stmt)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, Step, (&stmt, &hasRow)) ==
             STATUS_CONST(SUCCESS) &&
         hasRow);
  v = MODULE_CALL(Database, SqlStatement, ColumnInt, (&stmt, 0));
  assert(MODULE_CALL(Database, SqlStatement, Finalize, (&stmt)) ==
         STATUS_CONST(SUCCESS));
  return v;
}

static uint64_t GetFileSize(const char *path) {
  FILE *f = fopen(path, "rb");
  long sz = 0L;
  assert(f != NULL);
  assert(fseek(f, 0L, SEEK_END) == 0);
  sz = ftell(f);
  assert(sz >= 0L);
  (void)fclose(f);
  return (uint64_t)sz;
}

int main(void) {
  char tmpDir[384];
  char leaf[96];
  char testRoot[512];
  char dbPath[512];
  char payload[128];
  size_t req = 0U;
  unsigned long pid = 0UL;
  TrackCtx tctx;
  MODULE_TYPE(Database, SqlOptions) opts;
  MODULE_TYPE(Database, SqlDatabase) db;
  MODULE_TYPE(Database, SqlStatement) stmt;
  bool hasRow = false;
  int64_t i;
  uint64_t sizeBefore = 0U;
  uint64_t sizeAfter = 0U;

  memset(&tctx, 0, sizeof(tctx));
  memset(&db, 0, sizeof(db));
  memset(&stmt, 0, sizeof(stmt));
  memset(payload, 'X', sizeof(payload) - 1U);
  payload[sizeof(payload) - 1U] = '\0';

#if OS_WINDOWS
  pid = (unsigned long)GetCurrentProcessId();
#elif !OS_WASI
  pid = (unsigned long)getpid();
#endif
  assert(MODULE_CALL(File, Path, TempDir, (tmpDir, sizeof(tmpDir), &req)) ==
         STATUS_CONST(SUCCESS));
  (void)snprintf(leaf, sizeof(leaf), "cosmeron_magnetarsql_stress_%lu", pid);
  assert(MODULE_CALL(File, Path, Join,
                     (tmpDir, leaf, testRoot, sizeof(testRoot), &req)) ==
         STATUS_CONST(SUCCESS));
  (void)MODULE_CALL(File, Directory, RemoveAll, (testRoot));
  assert(MODULE_CALL(File, Directory, Create, (testRoot)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Path, Join,
                     (testRoot, "stress.db", dbPath, sizeof(dbPath), &req)) ==
         STATUS_CONST(SUCCESS));

  opts = MODULE_FUNC(Database, SqlDatabase, DefaultOptions)();
  opts.pagerOptions.allocator.context = &tctx;
  opts.pagerOptions.allocator.ops = &kOps;

  assert(MODULE_CALL(Database, SqlDatabase, Open, (&db, dbPath, &opts)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(
             Database, SqlDatabase, Exec,
             (&db,
              "CREATE TABLE items (id INTEGER PRIMARY KEY, bucket INT, score INT, payload TEXT);"
              "CREATE INDEX idx_items_score ON items (score);")) ==
         STATUS_CONST(SUCCESS));

  /* Bulk insert 2,500 rows inside a transaction to trigger B-Tree splits */
  assert(MODULE_CALL(Database, SqlDatabase, Exec, (&db, "BEGIN;")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(
             Database, SqlDatabase, Prepare,
             (&db,
              "INSERT INTO items (id, bucket, score, payload) VALUES (?, ?, ?, ?);",
              &stmt)) == STATUS_CONST(SUCCESS));
  for (i = 1; i <= 2500; ++i) {
    assert(MODULE_CALL(Database, SqlStatement, BindInt, (&stmt, 1U, i)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Database, SqlStatement, BindInt,
                       (&stmt, 2U, i % 10)) == STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Database, SqlStatement, BindInt, (&stmt, 3U, i)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Database, SqlStatement, BindText,
                       (&stmt, 4U, payload, sizeof(payload) - 1U)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Database, SqlStatement, Step, (&stmt, &hasRow)) ==
               STATUS_CONST(SUCCESS) &&
           !hasRow);
    assert(MODULE_CALL(Database, SqlStatement, Reset, (&stmt)) ==
           STATUS_CONST(SUCCESS));
  }
  assert(MODULE_CALL(Database, SqlStatement, Finalize, (&stmt)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlDatabase, Exec, (&db, "COMMIT;")) ==
         STATUS_CONST(SUCCESS));

  assert(QueryInt(&db, "SELECT COUNT(*) FROM items;") == 2500);
  assert(QueryInt(&db, "SELECT score FROM items WHERE id = 1750;") == 1750);
  assert(QueryInt(&db,
                  "SELECT COUNT(*) FROM items WHERE score BETWEEN 100 AND 199;") ==
         100);

  /* Bulk UPDATE > 1,024 rows (exercises dynamic matchIds) */
  assert(MODULE_CALL(
             Database, SqlDatabase, Exec,
             (&db, "UPDATE items SET score = score + 1000 WHERE id > 500;")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlDatabase, Changes, (&db)) == 2000);
  assert(QueryInt(&db, "SELECT score FROM items WHERE id = 1750;") == 2750);
  assert(QueryInt(&db, "SELECT score FROM items WHERE id = 500;") == 500);

  /* Bulk DELETE 2,000 rows */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db, "DELETE FROM items WHERE id <= 2000;")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlDatabase, Changes, (&db)) == 2000);
  assert(QueryInt(&db, "SELECT COUNT(*) FROM items;") == 500);

  /* VACUUM reclaims disk space */
  sizeBefore = GetFileSize(dbPath);
  assert(MODULE_CALL(Database, SqlDatabase, Exec, (&db, "VACUUM;")) ==
         STATUS_CONST(SUCCESS));
  sizeAfter = GetFileSize(dbPath);
  printf("SqlStress: size before VACUUM=%llu, after=%llu\n",
         (unsigned long long)sizeBefore, (unsigned long long)sizeAfter);
  assert(sizeAfter < sizeBefore);

  /* Integrity check after VACUUM */
  assert(MODULE_CALL(Database, SqlDatabase, Prepare,
                     (&db, "PRAGMA integrity_check;", &stmt)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, Step, (&stmt, &hasRow)) ==
             STATUS_CONST(SUCCESS) &&
         hasRow);
  assert(strcmp(MODULE_CALL(Database, SqlStatement, ColumnText, (&stmt, 0)),
                "ok") == 0);
  assert(MODULE_CALL(Database, SqlStatement, Finalize, (&stmt)) ==
         STATUS_CONST(SUCCESS));

  /* Reopen & verify survival */
  assert(MODULE_CALL(Database, SqlDatabase, Close, (&db)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlDatabase, Open, (&db, dbPath, &opts)) ==
         STATUS_CONST(SUCCESS));
  assert(QueryInt(&db, "SELECT COUNT(*) FROM items;") == 500);
  assert(QueryInt(&db, "SELECT score FROM items WHERE id = 2500;") == 3500);
  assert(MODULE_CALL(Database, SqlDatabase, Close, (&db)) ==
         STATUS_CONST(SUCCESS));

  (void)MODULE_CALL(File, Directory, RemoveAll, (testRoot));
  assert(tctx.activeAllocs == 0U);
  assert(tctx.activeBytes == 0U);
  printf("SqlStress tests passed!\n");
  return 0;
}
