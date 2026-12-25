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

int main(void) {
  char tmpDir[384];
  char leaf[96];
  char testRoot[512];
  char dbPath[512];
  size_t req = 0U;
  unsigned long pid = 0UL;
  MODULE_TYPE(Database, SqlDatabase) db;
  MODULE_TYPE(Database, SqlStatement) stmt;
  MODULE_TYPE(Database, MagnetarPagerStats) stats;
  uint64_t checked = 0U;
  bool hasRow = false;

#if OS_WINDOWS
  pid = (unsigned long)GetCurrentProcessId();
#elif !OS_WASI
  pid = (unsigned long)getpid();
#endif
  assert(MODULE_CALL(File, Path, TempDir, (tmpDir, sizeof(tmpDir), &req)) ==
         STATUS_CONST(SUCCESS));
  (void)snprintf(leaf, sizeof(leaf), "cosmeron_magnetarsql_%lu", pid);
  assert(MODULE_CALL(File, Path, Join,
                     (tmpDir, leaf, testRoot, sizeof(testRoot), &req)) ==
         STATUS_CONST(SUCCESS));
  (void)MODULE_CALL(File, Directory, RemoveAll, (testRoot));
  assert(MODULE_CALL(File, Directory, Create, (testRoot)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Path, Join,
                     (testRoot, "test.db", dbPath, sizeof(dbPath), &req)) ==
         STATUS_CONST(SUCCESS));

  memset(&db, 0, sizeof(db));
  memset(&stmt, 0, sizeof(stmt));

  /* Open disk database */
  assert(MODULE_CALL(Database, SqlDatabase, Open, (&db, dbPath, NULL)) ==
         STATUS_CONST(SUCCESS));

  {
    OPSTATUS st = MODULE_CALL(
        Database, SqlDatabase, Exec,
        (&db,
         "PRAGMA foreign_keys = ON;"
         "PRAGMA user_version = 42;"
         "CREATE TABLE parents (id INTEGER PRIMARY KEY, name TEXT);"
         "CREATE TABLE children ("
         "  id INTEGER PRIMARY KEY,"
         "  parent_id INT REFERENCES parents(id) ON DELETE CASCADE,"
         "  label TEXT"
         ");"
         "CREATE TABLE audit (msg TEXT);"
         "CREATE TRIGGER tr_parent_ins AFTER INSERT ON parents FOR EACH ROW "
         "BEGIN INSERT INTO audit (msg) VALUES (NEW.name); END;"));
    if (st != STATUS_CONST(SUCCESS)) {
      const MODULE_TYPE(Database, SqlErrorInfo) *err =
          MODULE_CALL(Database, SqlDatabase, LastError, (&db));
      fprintf(stderr, "EXEC FAIL st=%d line=%u col=%u msg=[%s]\n", (int)st,
              err ? err->line : 0U, err ? err->column : 0U,
              err ? err->message : "");
      assert(0);
    }
  }

  /* Insert valid parent + child (trigger fires) */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db,
                      "INSERT INTO parents VALUES (1, 'P1'), (2, 'P2');"
                      "INSERT INTO children VALUES (10, 1, 'C1'), (11, 1, 'C2'), (12, 2, 'C3');")) ==
         STATUS_CONST(SUCCESS));
  assert(QueryInt(&db, "SELECT COUNT(*) FROM audit;") == 2);

  /* Foreign key rejects orphan child */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db, "INSERT INTO children VALUES (99, 999, 'orphan');")) !=
         STATUS_CONST(SUCCESS));

  /* Transactions: ROLLBACK discards changes */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db,
                      "BEGIN;"
                      "INSERT INTO parents VALUES (3, 'Temp');"
                      "ROLLBACK;")) == STATUS_CONST(SUCCESS));
  assert(QueryInt(&db, "SELECT COUNT(*) FROM parents;") == 2);

  /* Savepoints: nested SAVEPOINT + ROLLBACK TO + RELEASE */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db,
                      "BEGIN;"
                      "INSERT INTO parents VALUES (3, 'Outer');"
                      "SAVEPOINT sp1;"
                      "INSERT INTO parents VALUES (4, 'Inner');"
                      "ROLLBACK TO sp1;"
                      "RELEASE sp1;"
                      "COMMIT;")) == STATUS_CONST(SUCCESS));
  assert(QueryInt(&db, "SELECT COUNT(*) FROM parents;") == 3);

  /* ON DELETE CASCADE removes children of parent 1 */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db, "DELETE FROM parents WHERE id = 1;")) ==
         STATUS_CONST(SUCCESS));
  assert(QueryInt(&db, "SELECT COUNT(*) FROM children;") == 1);

  /* PRAGMAs */
  assert(QueryInt(&db, "PRAGMA user_version;") == 42);
  assert(QueryInt(&db, "PRAGMA foreign_keys;") == 1);
  assert(MODULE_CALL(Database, SqlDatabase, Prepare,
                     (&db, "PRAGMA table_info(parents);", &stmt)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, Step, (&stmt, &hasRow)) ==
             STATUS_CONST(SUCCESS) &&
         hasRow);
  assert(MODULE_CALL(Database, SqlStatement, Finalize, (&stmt)) ==
         STATUS_CONST(SUCCESS));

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

  assert(MODULE_CALL(Database, SqlDatabase, Exec, (&db, "VACUUM;")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlDatabase, Verify, (&db, &checked)) ==
         STATUS_CONST(SUCCESS));
  assert(checked > 0U);
  assert(MODULE_CALL(Database, SqlDatabase, Stats, (&db, &stats)) ==
         STATUS_CONST(SUCCESS));

  /* ON UPDATE CASCADE / SET NULL / RESTRICT */
  assert(MODULE_CALL(
             Database, SqlDatabase, Exec,
             (&db,
              "CREATE TABLE fk_p (id INTEGER PRIMARY KEY, code INT UNIQUE);"
              "CREATE TABLE fk_casc (id INTEGER PRIMARY KEY, pcode INT REFERENCES fk_p(code) ON UPDATE CASCADE);"
              "CREATE TABLE fk_null (id INTEGER PRIMARY KEY, pcode INT REFERENCES fk_p(code) ON UPDATE SET NULL);"
              "INSERT INTO fk_p VALUES (1, 100);"
              "INSERT INTO fk_casc VALUES (1, 100);"
              "INSERT INTO fk_null VALUES (1, 100);"
              "UPDATE fk_p SET code = 200 WHERE id = 1;")) ==
         STATUS_CONST(SUCCESS));
  assert(QueryInt(&db, "SELECT pcode FROM fk_casc WHERE id = 1;") == 200);
  assert(QueryInt(&db, "SELECT COUNT(*) FROM fk_null WHERE pcode IS NULL;") == 1);
  assert(MODULE_CALL(
             Database, SqlDatabase, Exec,
             (&db,
              "CREATE TABLE fk_res (id INTEGER PRIMARY KEY, pcode INT REFERENCES fk_p(code) ON UPDATE RESTRICT);"
              "INSERT INTO fk_res VALUES (1, 200);")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db, "UPDATE fk_p SET code = 300 WHERE id = 1;")) !=
         STATUS_CONST(SUCCESS));
  assert(QueryInt(&db, "SELECT code FROM fk_p WHERE id = 1;") == 200);
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db, "DROP TABLE fk_res; DROP TABLE fk_null; DROP TABLE fk_casc; DROP TABLE fk_p;")) ==
         STATUS_CONST(SUCCESS));

  /* Close & reopen to verify disk persistence */
  assert(MODULE_CALL(Database, SqlDatabase, Close, (&db)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlDatabase, Open, (&db, dbPath, NULL)) ==
         STATUS_CONST(SUCCESS));
  assert(QueryInt(&db, "SELECT COUNT(*) FROM parents;") == 2);
  assert(QueryInt(&db, "SELECT COUNT(*) FROM children;") == 1);
  assert(QueryInt(&db, "PRAGMA user_version;") == 42);
  assert(MODULE_CALL(Database, SqlDatabase, Close, (&db)) ==
         STATUS_CONST(SUCCESS));

  (void)MODULE_CALL(File, Directory, RemoveAll, (testRoot));
  printf("SqlPersistenceTx tests passed!\n");
  return 0;
}
