#include "../../Cosmeron/Modules/Parsing/Parsing.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static bool NearEqual(double a, double b, double tol) {
  double d = a - b;
  return d > -tol && d < tol;
}

static void TestSlice(void) {
  MODULE_TYPE(Text, View8) s1 =
      MODULE_CALL(Parsing, Slice, Create, ("42", 2U));
  MODULE_TYPE(Text, View8) s2 =
      MODULE_CALL(Parsing, Slice, Create, ("42", 2U));
  uint64_t u64 = 0U;
  int64_t i64 = 0;
  double f64 = 0.0;
  bool b = false;

  assert(MODULE_CALL(Parsing, Slice, Equal, (s1, s2)));
  assert(MODULE_CALL(Parsing, Slice, U64, (s1, &u64)) == STATUS_CONST(SUCCESS));
  assert(u64 == 42U);

  assert(MODULE_CALL(Parsing, Slice, I64,
                     (MODULE_CALL(Parsing, Slice, Create, ("-9223372036854775808", 20U)),
                      &i64)) == STATUS_CONST(SUCCESS));
  assert(i64 == INT64_MIN);

  assert(MODULE_CALL(Parsing, Slice, F64,
                     (MODULE_CALL(Parsing, Slice, Create, ("3.25e2", 6U)),
                      &f64)) == STATUS_CONST(SUCCESS));
  assert(NearEqual(f64, 325.0, 1e-9));

  assert(MODULE_CALL(Parsing, Slice, Bool,
                     (MODULE_CALL(Parsing, Slice, Create, ("true", 4U)),
                      &b)) == STATUS_CONST(SUCCESS));
  assert(b == true);
  assert(MODULE_CALL(Parsing, Slice, Bool,
                     (MODULE_CALL(Parsing, Slice, Create, ("false", 5U)),
                      &b)) == STATUS_CONST(SUCCESS));
  assert(b == false);

  assert(MODULE_CALL(Parsing, Slice, U64,
                     (MODULE_CALL(Parsing, Slice, Create, ("abc", 3U)),
                      &u64)) == STATUS_CONST(INVALID_SEQUENCE));

  /* Long decimal string (>128 chars) exercising heap fallback in Slice_F64 */
  {
    char longNum[160];
    double longVal = 0.0;
    longNum[0] = '1';
    longNum[1] = '.';
    memset(longNum + 2, '5', 148U);
    longNum[150] = '\0';
    assert(MODULE_CALL(Parsing, Slice, F64,
                       (MODULE_CALL(Parsing, Slice, Create, (longNum, 150U)),
                        &longVal)) == STATUS_CONST(SUCCESS));
    assert(NearEqual(longVal, 1.555555555, 1e-6));
  }
}

static void TestCSV(void) {
  const char *src = "name,score,note\r\n\"Ada, Lovelace\",100,\"hi \"\"world\"\"\"\r\n";
  MODULE_TYPE(Parsing, CSVDocument) doc = {0};
  MODULE_TYPE(Parsing, Diagnostic) diag = {0};
  MODULE_TYPE(Text, View8) val = {0};
  char out[256];
  size_t outSize = 0U;

  assert(MODULE_CALL(Parsing, CSV, Parse,
                     (src, strlen(src), ',', &doc, &diag)) ==
         STATUS_CONST(SUCCESS));
  assert(doc.recordCount == 2U);
  assert(MODULE_CALL(Parsing, CSV, Field, (&doc.records[1], 0U, &val)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Text, View8, EqualCStr, (val, "Ada, Lovelace")));
  assert(MODULE_CALL(Parsing, CSV, Field, (&doc.records[1], 2U, &val)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Text, View8, EqualCStr, (val, "hi \"world\"")));

  assert(MODULE_CALL(Parsing, CSV, Set,
                     (&doc, 1U, 1U,
                      MODULE_CALL(Parsing, Slice, Create, ("99", 2U)))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, CSV, Write,
                     (&doc, out, sizeof(out), &outSize)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(out, "99") != NULL);

  MODULE_CALL(Parsing, CSV, Free, (&doc));
  assert(doc.recordCount == 0U);
}

static void TestINI(void) {
  const char *src = "\xef\xbb\xbfglobal=yes\n[server]\nhost = 127.0.0.1 ; comment\nport = 8080\n";
  MODULE_TYPE(Parsing, INIDocument) doc = {0};
  MODULE_TYPE(Parsing, Diagnostic) diag = {0};
  MODULE_TYPE(Text, View8) val = {0};
  char out[256];
  size_t outSize = 0U;

  assert(MODULE_CALL(Parsing, INI, Parse, (src, strlen(src), &doc, &diag)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, INI, Get, (&doc, "", "global", &val)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Text, View8, EqualCStr, (val, "yes")));
  assert(MODULE_CALL(Parsing, INI, Get, (&doc, "server", "port", &val)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Text, View8, EqualCStr, (val, "8080")));

  assert(MODULE_CALL(Parsing, INI, Set, (&doc, "server", "port", "9090")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, INI, Remove, (&doc, "", "global")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, INI, Write,
                     (&doc, out, sizeof(out), &outSize)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(out, "port=9090") != NULL);
  assert(strstr(out, "global") == NULL);

  MODULE_CALL(Parsing, INI, Free, (&doc));
}

static void TestJSON(void) {
  const char *src = "{\"name\":\"Cosmeron \\u0041\\uD83D\\uDE00\",\"nums\":[1,2,3],\"ok\":true,\"nil\":null}";
  MODULE_TYPE(Parsing, JSONDocument) doc = {0};
  MODULE_TYPE(Parsing, Diagnostic) diag = {0};
  const MODULE_TYPE(Parsing, JSONValue) *root = NULL;
  const MODULE_TYPE(Parsing, JSONValue) *node = NULL;
  MODULE_TYPE(Text, View8) str = {0};
  int64_t i64 = 0;
  bool b = false;
  char out[256];
  size_t outSize = 0U;

  assert(MODULE_CALL(Parsing, JSON, Parse, (src, strlen(src), &doc, &diag)) ==
         STATUS_CONST(SUCCESS));
  root = MODULE_CALL(Parsing, JSON, Root, (&doc));
  assert(root != NULL);
  assert(MODULE_CALL(Parsing, JSON, Size, (root)) == 4U);

  assert(MODULE_CALL(Parsing, JSON, Get, (root, "name", &node)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, JSON, String, (node, &str)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Text, View8, EqualCStr, (str, "Cosmeron A\xF0\x9F\x98\x80")));

  assert(MODULE_CALL(Parsing, JSON, Get, (root, "nums", &node)) ==
         STATUS_CONST(SUCCESS));
  {
    const MODULE_TYPE(Parsing, JSONValue) *elem = NULL;
    assert(MODULE_CALL(Parsing, JSON, At, (node, 2U, &elem)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Parsing, JSON, I64, (elem, &i64)) ==
           STATUS_CONST(SUCCESS));
    assert(i64 == 3);
  }

  assert(MODULE_CALL(Parsing, JSON, Get, (root, "ok", &node)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, JSON, Bool, (node, &b)) == STATUS_CONST(SUCCESS));
  assert(b == true);

  /* Mutation & Write */
  assert(MODULE_CALL(Parsing, JSON, Set,
                     (doc.root, "added", "42", 2U, &diag)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, JSON, Remove, (doc.root, "nil")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, JSON, Write,
                     (&doc, out, sizeof(out), &outSize)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(out, "\"added\":42") != NULL);
  assert(strstr(out, "\"nil\"") == NULL);
  MODULE_CALL(Parsing, JSON, Free, (&doc));

  /* Pull reader */
  {
    MODULE_TYPE(Parsing, JSONReader) reader = {0};
    MODULE_TYPE(Parsing, JSONToken) tok = {0};
    bool end = false;
    size_t count = 0U;
    const char *pullSrc = "{\"k\":\"v\\n\"}";
    assert(MODULE_CALL(Parsing, JSON, ReaderCreate,
                       (pullSrc, strlen(pullSrc), &reader, &diag)) ==
           STATUS_CONST(SUCCESS));
    while (MODULE_CALL(Parsing, JSON, Next, (&reader, &tok, &end)) ==
               STATUS_CONST(SUCCESS) &&
           !end) {
      ++count;
      if (tok.kind == MODULE_CONST(Parsing, JSONTokenKind, STRING)) {
        char decoded[16];
        size_t dsize = 0U;
        assert(MODULE_CALL(Parsing, JSON, TokenWrite,
                           (&tok, decoded, sizeof(decoded), &dsize)) ==
               STATUS_CONST(SUCCESS));
        assert(strcmp(decoded, "v\n") == 0);
      }
    }
    assert(count == 4U);
  }

  /* Negative & diagnostic tests */
  {
    MODULE_TYPE(Parsing, JSONDocument) bad = {0};
    MODULE_TYPE(Parsing, Diagnostic) d = {0};
    const unsigned char badUtf8[] = {'"', 0xFFU, '"', 0U};
    const char *dupKey = "{\"a\":1,\"a\":2}";
    const char *badSurr = "\"\\uD800\"";
    MODULE_TYPE(Parsing, Limits) tinyLimit = {1U, 100U, 1024U};

    assert(strcmp(MODULE_CALL(Parsing, Diagnostic, CodeName,
                              (MODULE_CONST(Parsing, DiagnosticCode, SYNTAX))),
                  "SYNTAX") == 0);

    assert(MODULE_CALL(Parsing, JSON, Parse,
                       ((const char *)badUtf8, 3U, &bad, &d)) ==
           STATUS_CONST(INVALID_SEQUENCE));
    assert(d.code == MODULE_CONST(Parsing, DiagnosticCode, ENCODING));

    assert(MODULE_CALL(Parsing, JSON, Parse,
                       (dupKey, strlen(dupKey), &bad, &d)) ==
           STATUS_CONST(ALREADY_EXISTS));
    assert(d.code == MODULE_CONST(Parsing, DiagnosticCode, DUPLICATE));

    assert(MODULE_CALL(Parsing, JSON, Parse,
                       (badSurr, strlen(badSurr), &bad, &d)) ==
           STATUS_CONST(INVALID_SEQUENCE));
    assert(d.code == MODULE_CONST(Parsing, DiagnosticCode, SYNTAX));

    assert(MODULE_CALL(Parsing, JSON, ParseWithLimits,
                       ("[[1]]", 5U, &tinyLimit, &bad, &d)) ==
           STATUS_CONST(OUT_OF_RANGE));
    assert(d.code == MODULE_CONST(Parsing, DiagnosticCode, DEPTH));
  }
}

static void TestTOML(void) {
  const char *src = "title = \"Cosmeron\"\nhex = 0x2A\nfl = 1_234.5\nflag = true\n[db]\nports = [8000, 8001]\n";
  MODULE_TYPE(Parsing, TOMLDocument) doc = {0};
  MODULE_TYPE(Parsing, Diagnostic) diag = {0};
  const MODULE_TYPE(Parsing, TOMLValue) *val = NULL;
  MODULE_TYPE(Text, View8) str = {0};
  int64_t i64 = 0;
  double f64 = 0.0;
  bool b = false;
  char out[256];
  size_t outSize = 0U;

  assert(MODULE_CALL(Parsing, TOML, Parse, (src, strlen(src), &doc, &diag)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, TOML, Get, (doc.root, "title", &val)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, TOML, String, (val, &str)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Text, View8, EqualCStr, (str, "Cosmeron")));

  assert(MODULE_CALL(Parsing, TOML, Get, (doc.root, "hex", &val)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, TOML, I64, (val, &i64)) ==
         STATUS_CONST(SUCCESS));
  assert(i64 == 42);

  assert(MODULE_CALL(Parsing, TOML, Get, (doc.root, "fl", &val)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, TOML, F64, (val, &f64)) ==
         STATUS_CONST(SUCCESS));
  assert(NearEqual(f64, 1234.5, 1e-9));

  assert(MODULE_CALL(Parsing, TOML, Get, (doc.root, "flag", &val)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, TOML, Bool, (val, &b)) == STATUS_CONST(SUCCESS));
  assert(b == true);

  assert(MODULE_CALL(Parsing, TOML, Set, (&doc, "hex", "100", 3U, &diag)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, TOML, Remove, (&doc, "flag")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, TOML, Write,
                     (&doc, out, sizeof(out), &outSize)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(out, "\"hex\" = 100") != NULL);

  /* Nested table mutation via GetMutable / AtMutable / SetInTable / RemoveFromTable */
  {
    MODULE_TYPE(Parsing, TOMLValue) *dbTable = NULL;
    MODULE_TYPE(Parsing, TOMLValue) *portsArr = NULL;
    MODULE_TYPE(Parsing, TOMLValue) *firstPort = NULL;
    int64_t portVal = 0;

    assert(MODULE_CALL(Parsing, TOML, GetMutable, (doc.root, "db", &dbTable)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Parsing, TOML, GetMutable,
                       (dbTable, "ports", &portsArr)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Parsing, TOML, AtMutable, (portsArr, 0U, &firstPort)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Parsing, TOML, I64, (firstPort, &portVal)) ==
           STATUS_CONST(SUCCESS));
    assert(portVal == 8000);

    assert(MODULE_CALL(Parsing, TOML, SetInTable,
                       (dbTable, "host", "\"localhost\"", 11U, &diag)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Parsing, TOML, Get, (dbTable, "host", &val)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Parsing, TOML, RemoveFromTable, (dbTable, "host")) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Parsing, TOML, Get, (dbTable, "host", &val)) ==
           STATUS_CONST(NOT_FOUND));
  }

  MODULE_CALL(Parsing, TOML, Free, (&doc));
}

static void TestXML(void) {
  const char *src = "<?xml version=\"1.0\" encoding=\"UTF-8\"?><root id=\"1\">hi &amp; bye</root>";
  MODULE_TYPE(Parsing, XMLDocument) doc = {0};
  MODULE_TYPE(Parsing, Diagnostic) diag = {0};
  MODULE_TYPE(Text, View8) attr = {0};
  char out[256];
  size_t outSize = 0U;

  assert(MODULE_CALL(Parsing, XML, Parse, (src, strlen(src), &doc, &diag)) ==
         STATUS_CONST(SUCCESS));
  assert(doc.eventCount >= 4U);
  assert(MODULE_CALL(Parsing, XML, Attribute, (&doc, 1U, "id", &attr)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Text, View8, EqualCStr, (attr, "1")));

  assert(MODULE_CALL(Parsing, XML, SetAttribute,
                     (&doc, 1U, "role",
                      MODULE_CALL(Parsing, Slice, Create, ("main", 4U)))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, XML, Write,
                     (&doc, out, sizeof(out), &outSize)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(out, "role=\"main\"") != NULL);
  assert(strstr(out, "hi &amp; bye") != NULL);

  MODULE_CALL(Parsing, XML, Free, (&doc));

  /* XML depth & node limit diagnostics */
  {
    MODULE_TYPE(Parsing, XMLReader) reader = {0};
    MODULE_TYPE(Parsing, XMLEvent) ev = {0};
    MODULE_TYPE(Parsing, Diagnostic) d = {0};
    bool end = false;
    char deepXml[256];
    size_t pos = 0U;
    size_t k;
    for (k = 0U; k < 66U; ++k) {
      deepXml[pos++] = '<';
      deepXml[pos++] = 'a';
      deepXml[pos++] = '>';
    }
    deepXml[pos] = '\0';
    assert(MODULE_CALL(Parsing, XML, ReaderCreate,
                       (deepXml, pos, &reader, &d)) == STATUS_CONST(SUCCESS));
    {
      OPSTATUS st = STATUS_CONST(SUCCESS);
      while ((st = MODULE_CALL(Parsing, XML, Next, (&reader, &ev, &end))) ==
                 STATUS_CONST(SUCCESS) &&
             !end) {
      }
      assert(st == STATUS_CONST(OUT_OF_RANGE));
      assert(d.code == MODULE_CONST(Parsing, DiagnosticCode, DEPTH));
    }

    assert(MODULE_CALL(Parsing, XML, ReaderCreate,
                       ("<a><b/></a>", 11U, &reader, &d)) ==
           STATUS_CONST(SUCCESS));
    reader.cursor.limits.maxNodes = 1U;
    assert(MODULE_CALL(Parsing, XML, Next, (&reader, &ev, &end)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Parsing, XML, Next, (&reader, &ev, &end)) ==
           STATUS_CONST(OUT_OF_RANGE));
    assert(d.code == MODULE_CONST(Parsing, DiagnosticCode, LIMIT));
  }
}

static void TestYAML(void) {
  const char *src = "name: Cosmeron\nitems:\n  - one\n  - two\n";
  MODULE_TYPE(Parsing, YAMLDocument) doc = {0};
  MODULE_TYPE(Parsing, Diagnostic) diag = {0};
  const MODULE_TYPE(Parsing, YAMLValue) *val = NULL;
  const MODULE_TYPE(Parsing, YAMLValue) *elem = NULL;
  MODULE_TYPE(Text, View8) scalar = {0};
  MODULE_TYPE(Parsing, YAMLValue) *mutVal = NULL;
  char out[256];
  size_t outSize = 0U;

  assert(MODULE_CALL(Parsing, YAML, Parse, (src, strlen(src), &doc, &diag)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, YAML, Get, (doc.root, "name", &val)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, YAML, Scalar, (val, &scalar)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Text, View8, EqualCStr, (scalar, "Cosmeron")));

  assert(MODULE_CALL(Parsing, YAML, Get, (doc.root, "items", &val)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, YAML, At, (val, 1U, &elem)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, YAML, Scalar, (elem, &scalar)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Text, View8, EqualCStr, (scalar, "two")));

  assert(MODULE_CALL(Parsing, YAML, GetMutable, (doc.root, "name", &mutVal)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, YAML, SetScalar,
                     (mutVal,
                      MODULE_CALL(Parsing, Slice, Create, ("Polaris", 7U)))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Parsing, YAML, Write,
                     (&doc, out, sizeof(out), &outSize)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(out, "\"Polaris\"") != NULL);

  MODULE_CALL(Parsing, YAML, Free, (&doc));
}

int main(void) {
  TestSlice();
  TestCSV();
  TestINI();
  TestJSON();
  TestTOML();
  TestXML();
  TestYAML();
  printf("All Parsing tests passed!\n");
  return 0;
}
