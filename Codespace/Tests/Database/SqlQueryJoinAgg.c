#include "../../Cosmeron/Modules/Database/Database.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void AssertQuerySingleInt(MODULE_TYPE(Database, SqlDatabase) *db,
                                 const char *sql, int64_t expected) {
  MODULE_TYPE(Database, SqlStatement) stmt;
  bool hasRow = false;
  stmt.native = NULL;
  assert(MODULE_CALL(Database, SqlDatabase, Prepare, (db, sql, &stmt)) ==
         STATUS_CONST(SUCCESS));
  OPSTATUS st = MODULE_CALL(Database, SqlStatement, Step, (&stmt, &hasRow));
  if (st != STATUS_CONST(SUCCESS) || !hasRow) {
    const MODULE_TYPE(Database, SqlErrorInfo) *err =
        MODULE_CALL(Database, SqlDatabase, LastError, (db));
    fprintf(stderr, "FAIL sql=[%s] st=%d hasRow=%d err=[%s]\n", sql, (int)st,
            (int)hasRow, err ? err->message : "");
    assert(0);
  }
  assert(MODULE_CALL(Database, SqlStatement, ColumnInt, (&stmt, 0)) ==
         expected);
  assert(MODULE_CALL(Database, SqlStatement, Finalize, (&stmt)) ==
         STATUS_CONST(SUCCESS));
}

static void AssertQuerySingleText(MODULE_TYPE(Database, SqlDatabase) *db,
                                  const char *sql, const char *expected) {
  MODULE_TYPE(Database, SqlStatement) stmt;
  bool hasRow = false;
  const char *got;
  stmt.native = NULL;
  assert(MODULE_CALL(Database, SqlDatabase, Prepare, (db, sql, &stmt)) ==
         STATUS_CONST(SUCCESS));
  OPSTATUS st = MODULE_CALL(Database, SqlStatement, Step, (&stmt, &hasRow));
  if (st != STATUS_CONST(SUCCESS) || !hasRow) {
    const MODULE_TYPE(Database, SqlErrorInfo) *err =
        MODULE_CALL(Database, SqlDatabase, LastError, (db));
    fprintf(stderr, "FAIL sql=[%s] st=%d hasRow=%d err=[%s]\n", sql, (int)st,
            (int)hasRow, err ? err->message : "");
    assert(0);
  }
  got = MODULE_CALL(Database, SqlStatement, ColumnText, (&stmt, 0));
  assert(got != NULL && strcmp(got, expected) == 0);
  assert(MODULE_CALL(Database, SqlStatement, Finalize, (&stmt)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  MODULE_TYPE(Database, SqlDatabase) db;
  MODULE_TYPE(Database, SqlStatement) stmt;
  bool hasRow = false;
  memset(&db, 0, sizeof(db));
  memset(&stmt, 0, sizeof(stmt));

  assert(MODULE_CALL(Database, SqlDatabase, Open, (&db, ":memory:", NULL)) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(
             Database, SqlDatabase, Exec,
             (&db,
              "CREATE TABLE dept (id INTEGER PRIMARY KEY, name TEXT NOT NULL);"
              "CREATE TABLE emp (id INTEGER PRIMARY KEY, name TEXT, dept_id INT, salary INT);"
              "INSERT INTO dept VALUES (1, 'Eng'), (2, 'Ops'), (3, 'Empty');"
              "INSERT INTO emp VALUES (1, 'Ada', 1, 100), (2, 'Alan', 1, 120), "
              "(3, 'Grace', 2, 110), (4, 'Linus', 2, 90), (5, 'NoDept', NULL, 50);")) ==
         STATUS_CONST(SUCCESS));

  /* Scalar functions, CASE, CAST, LIKE, GLOB, IN, BETWEEN */
  AssertQuerySingleInt(&db, "SELECT ABS(-42);", 42);
  AssertQuerySingleText(&db, "SELECT UPPER(TRIM('  hello  '));", "HELLO");
  AssertQuerySingleText(&db, "SELECT SUBSTR('MagnetarSQL', 9, 3);", "SQL");
  AssertQuerySingleText(&db, "SELECT REPLACE('a-b-c', '-', ':');", "a:b:c");
  AssertQuerySingleInt(&db, "SELECT INSTR('hello world', 'world');", 7);
  AssertQuerySingleText(&db, "SELECT COALESCE(NULL, NULL, 'ok');", "ok");
  AssertQuerySingleText(&db, "SELECT TYPEOF(CAST('123' AS INTEGER));",
                        "integer");
  AssertQuerySingleText(
      &db, "SELECT CASE WHEN 10 > 5 THEN 'big' ELSE 'small' END;", "big");
  AssertQuerySingleInt(&db, "SELECT 'Magnetar' LIKE 'mag%';", 1);
  AssertQuerySingleInt(&db, "SELECT 'Magnetar' GLOB 'Mag*';", 1);
  AssertQuerySingleInt(&db, "SELECT 5 BETWEEN 3 AND 7;", 1);
  AssertQuerySingleInt(&db, "SELECT 2 IN (1, 2, 3);", 1);
  AssertQuerySingleInt(&db, "SELECT NULL IN (1, 2) IS NULL;", 1);
  AssertQuerySingleText(&db, "SELECT HEX(X'0A1B');", "0A1B");
  AssertQuerySingleText(&db, "SELECT QUOTE('a''b');", "'a''b'");
  AssertQuerySingleText(&db, "SELECT PRINTF('%s=%d', 'x', 42);", "x=42");
  AssertQuerySingleInt(&db, "SELECT LENGTH(STRFTIME('%Y', 'now'));", 4);

  /* INNER JOIN */
  AssertQuerySingleInt(
      &db,
      "SELECT COUNT(*) FROM emp e INNER JOIN dept d ON e.dept_id = d.id;", 4);

  /* LEFT JOIN keeps unmatched rows */
  AssertQuerySingleInt(
      &db,
      "SELECT COUNT(*) FROM dept d LEFT JOIN emp e ON d.id = e.dept_id;", 5);

  /* GROUP BY + HAVING + Aggregates */
  assert(MODULE_CALL(Database, SqlDatabase, Prepare,
                     (&db,
                      "SELECT d.name, COUNT(e.id), SUM(e.salary), AVG(e.salary) "
                      "FROM dept d INNER JOIN emp e ON d.id = e.dept_id "
                      "GROUP BY d.name HAVING SUM(e.salary) > 200 "
                      "ORDER BY d.name;",
                      &stmt)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, Step, (&stmt, &hasRow)) ==
             STATUS_CONST(SUCCESS) &&
         hasRow);
  assert(strcmp(MODULE_CALL(Database, SqlStatement, ColumnText, (&stmt, 0)),
                "Eng") == 0);
  assert(MODULE_CALL(Database, SqlStatement, ColumnInt, (&stmt, 1)) == 2);
  assert(MODULE_CALL(Database, SqlStatement, ColumnInt, (&stmt, 2)) == 220);
  assert(MODULE_IFUNC(Database, SqlCommon, Fabs)(
             MODULE_CALL(Database, SqlStatement, ColumnReal, (&stmt, 3)) -
             110.0) < 0.001);
  assert(MODULE_CALL(Database, SqlStatement, Finalize, (&stmt)) ==
         STATUS_CONST(SUCCESS));

  /* GROUP_CONCAT */
  AssertQuerySingleText(
      &db,
      "SELECT GROUP_CONCAT(name, '|') FROM (SELECT name FROM dept ORDER BY id);",
      "Eng|Ops|Empty");

  /* UNION / UNION ALL / INTERSECT / EXCEPT */
  AssertQuerySingleInt(
      &db,
      "SELECT COUNT(*) FROM (SELECT 1 AS x UNION SELECT 1 UNION SELECT 2);", 2);
  AssertQuerySingleInt(
      &db,
      "SELECT COUNT(*) FROM (SELECT 1 AS x UNION ALL SELECT 1 UNION ALL SELECT 2);",
      3);
  AssertQuerySingleInt(
      &db,
      "SELECT x FROM (SELECT 1 AS x UNION SELECT 2 INTERSECT SELECT 2 UNION SELECT 3) LIMIT 1;",
      2);
  AssertQuerySingleInt(
      &db,
      "SELECT COUNT(*) FROM (SELECT id FROM dept EXCEPT SELECT dept_id FROM emp WHERE dept_id IS NOT NULL);",
      1);

  /* Subqueries: IN, EXISTS, scalar */
  AssertQuerySingleInt(
      &db,
      "SELECT COUNT(*) FROM emp WHERE dept_id IN (SELECT id FROM dept WHERE name = 'Eng');",
      2);
  AssertQuerySingleInt(
      &db,
      "SELECT COUNT(*) FROM dept d WHERE EXISTS (SELECT 1 FROM emp e WHERE e.dept_id = d.id);",
      2);
  AssertQuerySingleInt(&db, "SELECT (SELECT MAX(salary) FROM emp);", 120);

  /* ORDER BY NULLS FIRST / LAST + LIMIT OFFSET */
  /* ORDER BY on non-projected column + NULLS FIRST + LIMIT */
  assert(MODULE_CALL(Database, SqlDatabase, Prepare,
                     (&db,
                      "SELECT name FROM emp ORDER BY dept_id ASC NULLS FIRST LIMIT 1;",
                      &stmt)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Database, SqlStatement, Step, (&stmt, &hasRow)) ==
             STATUS_CONST(SUCCESS) &&
         hasRow);
  assert(strcmp(MODULE_CALL(Database, SqlStatement, ColumnText, (&stmt, 0)),
                "NoDept") == 0);
  assert(MODULE_CALL(Database, SqlStatement, Finalize, (&stmt)) ==
         STATUS_CONST(SUCCESS));

  /* WITH RECURSIVE CTE */
  AssertQuerySingleInt(
      &db,
      "WITH RECURSIVE seq(n) AS (SELECT 1 UNION ALL SELECT n + 1 FROM seq WHERE n < 10) "
      "SELECT SUM(n) FROM seq;",
      55);

  /* VIEW + sqlite_master + EXPLAIN QUERY PLAN */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db,
                      "CREATE VIEW high_earners AS SELECT name, salary FROM emp WHERE salary >= 100;")) ==
         STATUS_CONST(SUCCESS));
  AssertQuerySingleInt(&db, "SELECT COUNT(*) FROM high_earners;", 3);
  AssertQuerySingleInt(
      &db, "SELECT COUNT(*) FROM sqlite_master WHERE type = 'table';", 2);
  AssertQuerySingleInt(
      &db, "SELECT COUNT(*) FROM sqlite_master WHERE type = 'view';", 1);
  AssertQuerySingleText(&db, "EXPLAIN QUERY PLAN SELECT * FROM emp;",
                        "SCAN TABLE emp");
  AssertQuerySingleText(
      &db, "EXPLAIN QUERY PLAN SELECT * FROM emp WHERE id = 1;",
      "SEARCH TABLE emp USING INTEGER PRIMARY KEY (rowid=?)");
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db, "CREATE INDEX idx_emp_salary ON emp (salary);")) ==
         STATUS_CONST(SUCCESS));
  AssertQuerySingleText(
      &db, "EXPLAIN QUERY PLAN SELECT * FROM emp WHERE salary = 120;",
      "SEARCH TABLE emp USING INDEX idx_emp_salary");
  AssertQuerySingleInt(&db, "SELECT id FROM emp WHERE salary = 120;", 2);
  /* Range scans on PK and secondary index */
  AssertQuerySingleText(
      &db, "EXPLAIN QUERY PLAN SELECT * FROM emp WHERE id BETWEEN 2 AND 4;",
      "SEARCH TABLE emp USING INTEGER PRIMARY KEY (rowid>? AND rowid<?)");
  AssertQuerySingleInt(
      &db, "SELECT COUNT(*) FROM emp WHERE id BETWEEN 2 AND 4;", 3);
  AssertQuerySingleInt(&db, "SELECT COUNT(*) FROM emp WHERE id > 3;", 2);
  AssertQuerySingleInt(&db, "SELECT COUNT(*) FROM emp WHERE id <= 2;", 2);
  AssertQuerySingleText(
      &db, "EXPLAIN QUERY PLAN SELECT * FROM emp WHERE salary >= 100;",
      "SEARCH TABLE emp USING INDEX idx_emp_salary");
  AssertQuerySingleInt(
      &db, "SELECT COUNT(*) FROM emp WHERE salary BETWEEN 90 AND 110;", 3);
  AssertQuerySingleInt(&db, "SELECT COUNT(*) FROM emp WHERE salary > 100;", 2);
  AssertQuerySingleInt(&db, "SELECT COUNT(*) FROM emp WHERE salary < 100;", 2);
  /* Indexed UPDATE / DELETE */
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db, "UPDATE emp SET salary = 125 WHERE id = 2;")) ==
         STATUS_CONST(SUCCESS));
  AssertQuerySingleInt(&db, "SELECT salary FROM emp WHERE id = 2;", 125);
  assert(MODULE_CALL(Database, SqlDatabase, Exec,
                     (&db, "DELETE FROM emp WHERE id = 5;")) ==
         STATUS_CONST(SUCCESS));
  AssertQuerySingleInt(&db, "SELECT COUNT(*) FROM emp;", 4);

  assert(MODULE_CALL(Database, SqlDatabase, Close, (&db)) ==
         STATUS_CONST(SUCCESS));
  printf("SqlQueryJoinAgg tests passed!\n");
  return 0;
}
