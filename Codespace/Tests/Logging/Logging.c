#include "../../Cosmeron/Modules/Logging/Logging.h"
#include "../../Cosmeron/Modules/File/File.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct CustomSinkCtx {
  size_t count;
  MODULE_ENUM(Logging, Level) lastLevel;
  char lastMessage[128];
} CustomSinkCtx;

static OPSTATUS CustomSinkWrite(const MODULE_TYPE(Logging, Record) *record,
                                void *context) {
  CustomSinkCtx *ctx = (CustomSinkCtx *)context;
  if (ctx == NULL || record == NULL) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  ctx->count += 1U;
  ctx->lastLevel = record->level;
  snprintf(ctx->lastMessage, sizeof(ctx->lastMessage), "%s",
           record->message != NULL ? record->message : "");
  return STATUS_CONST(SUCCESS);
}

typedef struct LoggedEventCtx {
  size_t count;
  MODULE_ENUM(Logging, Level) lastLevel;
} LoggedEventCtx;

static void OnLoggedEvent(const MODULE_TYPE(Logging, Record) *record,
                          void *context) {
  LoggedEventCtx *ctx = (LoggedEventCtx *)context;
  if (ctx != NULL && record != NULL) {
    ctx->count += 1U;
    ctx->lastLevel = record->level;
  }
}

static bool TagFilter(const MODULE_TYPE(Logging, Record) *record,
                      void *context) {
  const char *blockedTag = (const char *)context;
  if (record == NULL || blockedTag == NULL) {
    return true;
  }
  return strcmp(record->tag, blockedTag) != 0;
}

static void TestLevelAndRecord(void) {
  assert(strcmp(MODULE_CALL(Logging, Level, Name,
                            (MODULE_CONST(Logging, Level, TRACE))),
                "TRACE") == 0);
  assert(strcmp(MODULE_CALL(Logging, Level, Name,
                            (MODULE_CONST(Logging, Level, WARN))),
                "WARN") == 0);
  assert(strcmp(MODULE_CALL(Logging, Level, Name,
                            ((MODULE_ENUM(Logging, Level))99)),
                "UNKNOWN") == 0);
  assert(strcmp(MODULE_CALL(Logging, Level, Color,
                            (MODULE_CONST(Logging, Level, ERROR))),
                "\x1b[31m") == 0);
  assert(strcmp(MODULE_CALL(Logging, Level, ResetColor, ()), "\x1b[0m") == 0);

  MODULE_ENUM(Logging, Level) lvl = MODULE_CONST(Logging, Level, OFF);
  assert(MODULE_CALL(Logging, Level, FromName, ("debug", &lvl)) ==
         STATUS_CONST(SUCCESS));
  assert(lvl == MODULE_CONST(Logging, Level, DEBUG));
  assert(MODULE_CALL(Logging, Level, FromName, ("WARNING", &lvl)) ==
         STATUS_CONST(SUCCESS));
  assert(lvl == MODULE_CONST(Logging, Level, WARN));
  assert(MODULE_CALL(Logging, Level, FromName, ("nope", &lvl)) ==
         STATUS_CONST(INVALID_ARGUMENT));

  MODULE_TYPE(Logging, Record) rec;
  assert(MODULE_CALL(Logging, Record, Create,
                     (&rec, MODULE_CONST(Logging, Level, INFO), "Core",
                      "Started", "main.c", 42U, "main")) ==
         STATUS_CONST(SUCCESS));
  assert(rec.level == MODULE_CONST(Logging, Level, INFO));
  assert(strcmp(rec.tag, "Core") == 0);
  assert(strcmp(rec.message, "Started") == 0);
  assert(strcmp(rec.file, "main.c") == 0);
  assert(rec.line == 42U);
  assert(strcmp(rec.function, "main") == 0);
  assert(rec.fieldCount == 0U);

  /* Structured fields */
  assert(MODULE_CALL(Logging, Record, AddField,
                     (&rec, MODULE_FUNC(Logging, Field, String)("env", "prod"))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Record, AddField,
                     (&rec, MODULE_FUNC(Logging, Field, Int64)("port", 8080))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Record, AddField,
                     (&rec, MODULE_FUNC(Logging, Field, Bool)("tls", true))) ==
         STATUS_CONST(SUCCESS));
  assert(rec.fieldCount == 3U);

  /* FromContext integration */
  MODULE_TYPE(Diagnostic, Context) diagCtx;
  assert(MODULE_CALL(Diagnostic, Context, Create,
                     (&diagCtx, "ctx.c", 77U, "InitCtx", "desc", NULL)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Record, FromContext,
                     (&rec, MODULE_CONST(Logging, Level, WARN), "Diag",
                      "FromCtx", &diagCtx)) == STATUS_CONST(SUCCESS));
  assert(strcmp(rec.file, "ctx.c") == 0);
  assert(rec.line == 77U);
  assert(strcmp(rec.function, "InitCtx") == 0);
}

static void TestFormat(void) {
  MODULE_TYPE(Logging, Record) rec;
  assert(MODULE_CALL(Logging, Record, Create,
                     (&rec, MODULE_CONST(Logging, Level, WARN), "Net",
                      "Timeout", "net.c", 10U, "Connect")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Record, AddField,
                     (&rec, MODULE_FUNC(Logging, Field, UInt64)("ms", 250ULL))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Record, AddField,
                     (&rec, MODULE_FUNC(Logging, Field, Bool)("retry", false))) ==
         STATUS_CONST(SUCCESS));

  char buf[1024];
  size_t req = 0U;

  /* Size query with capacity == 0 */
  uint32_t defaultFlags =
      (uint32_t)MODULE_CONST(Logging, FormatFlag, DEFAULT);
  assert(MODULE_CALL(Logging, Format, Text,
                     (&rec, defaultFlags, NULL, 0U, &req)) ==
         STATUS_CONST(SUCCESS));
  assert(req == strlen("[WARN] [Net] Timeout (net.c:10) ms=250 retry=false"));

  assert(MODULE_CALL(Logging, Format, Text,
                     (&rec, defaultFlags, buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "[WARN] [Net] Timeout (net.c:10) ms=250 retry=false") ==
         0);

  /* With ISO-8601 timestamp + ANSI colors + function */
  uint32_t richFlags = defaultFlags |
                       (uint32_t)MODULE_CONST(Logging, FormatFlag, TIMESTAMP) |
                       (uint32_t)MODULE_CONST(Logging, FormatFlag, COLORS) |
                       (uint32_t)MODULE_CONST(Logging, FormatFlag, FUNCTION);
  assert(MODULE_CALL(Logging, Format, Text,
                     (&rec, richFlags, buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strchr(buf, 'T') != NULL);
  assert(strchr(buf, 'Z') != NULL);
  assert(strstr(buf, "\x1b[33m[WARN]\x1b[0m") != NULL);
  assert(strstr(buf, "(net.c:10 in Connect())") != NULL);

  /* Truncation returns INSUFFICIENT_SPACE and NUL-terminates */
  char small[8];
  assert(MODULE_CALL(Logging, Format, Text,
                     (&rec, defaultFlags, small, sizeof(small), &req)) ==
         STATUS_CONST(INSUFFICIENT_SPACE));
  assert(strcmp(small, "[WARN] ") == 0);

  /* JSON escaping & native fields */
  MODULE_TYPE(Logging, Record) escRec;
  assert(MODULE_CALL(Logging, Record, Create,
                     (&escRec, MODULE_CONST(Logging, Level, ERROR), "App\"1",
                      "Line1\nLine2\t\\x\x01", "a\\b.c", 7U, "fn")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Record, AddField,
                     (&escRec,
                      MODULE_FUNC(Logging, Field, String)("k", "v\"1"))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Record, AddField,
                     (&escRec, MODULE_FUNC(Logging, Field, Int64)("code", -5))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Record, AddField,
                     (&escRec, MODULE_FUNC(Logging, Field, Bool)("ok", true))) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Logging, Format, JSON,
                     (&escRec, buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(buf, "\"level\":\"ERROR\"") != NULL);
  assert(strstr(buf, "\"tag\":\"App\\\"1\"") != NULL);
  assert(strstr(buf, "\"message\":\"Line1\\nLine2\\t\\\\x\\u0001\"") != NULL);
  assert(strstr(buf, "\"file\":\"a\\\\b.c\"") != NULL);
  assert(strstr(buf, "\"line\":7") != NULL);
  assert(strstr(buf, "\"fields\":{\"k\":\"v\\\"1\",\"code\":-5,\"ok\":true}") !=
         NULL);
}

static void TestSink(void) {
  char logBuf[256];
  MODULE_TYPE(Logging, Sink) sink;
  assert(MODULE_CALL(Logging, Sink, ConfigureBuffer,
                     (&sink, MODULE_CONST(Logging, Level, INFO), logBuf,
                      sizeof(logBuf), MODULE_CONST(Logging, FormatKind, TEXT))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, Kind, (&sink)) ==
         MODULE_CONST(Logging, SinkKind, BUFFER));

  MODULE_TYPE(Logging, Record) recDebug;
  assert(MODULE_CALL(Logging, Record, Create,
                     (&recDebug, MODULE_CONST(Logging, Level, DEBUG), "T",
                      "ignored", NULL, 0U, NULL)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, Write, (&sink, &recDebug)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, Written, (&sink)) == 0U);

  MODULE_TYPE(Logging, Record) recInfo;
  assert(MODULE_CALL(Logging, Record, Create,
                     (&recInfo, MODULE_CONST(Logging, Level, INFO), "T",
                      "hello", NULL, 0U, NULL)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, Write, (&sink, &recInfo)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(logBuf, "[INFO] [T] hello\n") == 0);
  assert(MODULE_CALL(Logging, Sink, Written, (&sink)) ==
         strlen("[INFO] [T] hello\n"));

  /* Filter delegate on Sink */
  TDELEGATE(LoggingFilter) filter =
      DELEGATE_FUNC(LoggingFilter_Bind)(TagFilter, (void *)"Skip");
  MODULE_CALL(Logging, Sink, SetFilter, (&sink, filter));
  MODULE_TYPE(Logging, Record) recSkip;
  assert(MODULE_CALL(Logging, Record, Create,
                     (&recSkip, MODULE_CONST(Logging, Level, ERROR), "Skip",
                      "filtered", NULL, 0U, NULL)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, Write, (&sink, &recSkip)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, Written, (&sink)) ==
         strlen("[INFO] [T] hello\n"));
  MODULE_CALL(Logging, Sink, ClearFilter, (&sink));

  MODULE_CALL(Logging, Sink, ResetBuffer, (&sink));
  assert(MODULE_CALL(Logging, Sink, Written, (&sink)) == 0U);

  /* Custom delegate sink */
  CustomSinkCtx customCtx = {0};
  TDELEGATE(LoggingSinkWriter) writer =
      DELEGATE_FUNC(LoggingSinkWriter_Bind)(CustomSinkWrite, &customCtx);
  assert(MODULE_CALL(Logging, Sink, ConfigureCustom,
                     (&sink, MODULE_CONST(Logging, Level, WARN), writer)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, Write, (&sink, &recInfo)) ==
         STATUS_CONST(SUCCESS));
  assert(customCtx.count == 0U);

  MODULE_TYPE(Logging, Record) recErr;
  assert(MODULE_CALL(Logging, Record, Create,
                     (&recErr, MODULE_CONST(Logging, Level, ERROR), "T",
                      "boom", NULL, 0U, NULL)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, Write, (&sink, &recErr)) ==
         STATUS_CONST(SUCCESS));
  assert(customCtx.count == 1U);
  assert(customCtx.lastLevel == MODULE_CONST(Logging, Level, ERROR));
  assert(strcmp(customCtx.lastMessage, "boom") == 0);

  /* RotatingFile sink */
  char tmpDir[256];
  char rotPath[384];
  char rotBackup[400];
  size_t req = 0U;
  assert(MODULE_CALL(File, Path, TempDir, (tmpDir, sizeof(tmpDir), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Path, Join,
                     (tmpDir, "cosmeron_rot_test.log", rotPath,
                      sizeof(rotPath), &req)) == STATUS_CONST(SUCCESS));
  snprintf(rotBackup, sizeof(rotBackup), "%s.1", rotPath);
  (void)MODULE_CALL(File, Entry, Remove, (rotPath));
  (void)MODULE_CALL(File, Entry, Remove, (rotBackup));

  assert(MODULE_CALL(Logging, Sink, ConfigureRotatingFile,
                     (&sink, MODULE_CONST(Logging, Level, INFO), rotPath, 24U,
                      1U, MODULE_CONST(Logging, FormatKind, TEXT))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, Write, (&sink, &recInfo)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, Write, (&sink, &recInfo)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, Flush, (&sink)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, Close, (&sink)) == STATUS_CONST(SUCCESS));

  bool existsPath = false;
  bool existsBackup = false;
  assert(MODULE_CALL(File, Entry, Exists, (rotPath, &existsPath)) ==
             STATUS_CONST(SUCCESS) &&
         existsPath);
  assert(MODULE_CALL(File, Entry, Exists, (rotBackup, &existsBackup)) ==
             STATUS_CONST(SUCCESS) &&
         existsBackup);
  (void)MODULE_CALL(File, Entry, Remove, (rotPath));
  (void)MODULE_CALL(File, Entry, Remove, (rotBackup));
}

static void TestLoggerAndDiagnosticIntegration(void) {
  MODULE_TYPE(Logging, Logger) logger;
  assert(MODULE_CALL(Logging, Logger, Configure,
                     (&logger, "Engine", MODULE_CONST(Logging, Level, INFO))) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(MODULE_CALL(Logging, Logger, Name, (&logger)), "Engine") == 0);

  char buf1[1024];
  char buf2[1024];
  MODULE_TYPE(Logging, Sink) s1;
  MODULE_TYPE(Logging, Sink) s2;
  assert(MODULE_CALL(Logging, Sink, ConfigureBuffer,
                     (&s1, MODULE_CONST(Logging, Level, TRACE), buf1,
                      sizeof(buf1), MODULE_CONST(Logging, FormatKind, TEXT))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Sink, ConfigureBuffer,
                     (&s2, MODULE_CONST(Logging, Level, WARN), buf2,
                      sizeof(buf2), MODULE_CONST(Logging, FormatKind, JSON))) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Logging, Logger, AddSink, (&logger, &s1)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Logger, AddSink, (&logger, &s2)) ==
         STATUS_CONST(SUCCESS));

  LoggedEventCtx evCtx = {0};
  TDELEGATE(Logging_Logger_Logged) evListener =
      DELEGATE_FUNC(Logging_Logger_Logged_Bind)(OnLoggedEvent, &evCtx);
  assert(MODULE_CALL(Logging, Logger, Logged, Subscribe,
                     (&logger, evListener)) == STATUS_CONST(SUCCESS));

  /* Level shortcuts & LogWithTag */
  assert(MODULE_CALL(Logging, Logger, Info, (&logger, "Boot")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Logger, LogWithTag,
                     (&logger, MODULE_CONST(Logging, Level, INFO), "Net.TLS",
                      "Handshake", "tls.c", 12U, "Handshake")) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(buf1, "[INFO] [Engine] Boot\n") != NULL);
  assert(strstr(buf1, "[INFO] [Net.TLS] Handshake (tls.c:12)\n") != NULL);

  /* LogWithContext */
  MODULE_TYPE(Diagnostic, Context) dctx;
  assert(MODULE_CALL(Diagnostic, Context, Create,
                     (&dctx, "mod.c", 55U, "Load", NULL, NULL)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Logger, LogWithContext,
                     (&logger, MODULE_CONST(Logging, Level, WARN), "Slow",
                      &dctx)) == STATUS_CONST(SUCCESS));
  assert(strstr(buf1, "[WARN] [Engine] Slow (mod.c:55)\n") != NULL);

  /* LogError with chained Condition_TError */
  MODULE_TYPE(Condition, Error) rootErr;
  MODULE_TYPE(Condition, Error) topErr;
  assert(MODULE_CALL(Condition, Error, Create,
                     (&rootErr, STATUS_CONST(NOT_FOUND), "Missing file")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Condition, Error, Create,
                     (&topErr, STATUS_CONST(GENERIC_ERROR), "Init failed")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Condition, Error, SetOrigin,
                     (&topErr, "app.c", 88U, "Start", NULL, NULL)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Condition, Error, SetCause, (&topErr, &rootErr)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Logging, Logger, LogError,
                     (&logger, MODULE_CONST(Logging, Level, ERROR), &topErr)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(buf1, "Init failed") != NULL);
  assert(strstr(buf1, "caused by:") != NULL);
  assert(strstr(buf1, "status=GENERIC_ERROR") != NULL);
  assert(strstr(buf2, "\"status\":\"GENERIC_ERROR\"") != NULL);

  /* LogStacktrace */
  MODULE_TYPE(Diagnostic, Stacktrace) st;
  (void)MODULE_CALL(Diagnostic, Stacktrace, Capture, (&st, 0U, 4U));
  assert(MODULE_CALL(Logging, Logger, LogStacktrace,
                     (&logger, MODULE_CONST(Logging, Level, FATAL),
                      "Crash dump", &st, "crash.c", 1U, "Abort")) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(buf1, "[FATAL] [Engine] Crash dump") != NULL);

  /* Diagnostic counters */
  assert(MODULE_CALL(Logging, Logger, LoggedCount, (&logger)) == 5ULL);
  assert(MODULE_CALL(Logging, Logger, DroppedCount, (&logger)) == 0ULL);

  /* Registry default */
  MODULE_CALL(Logging, Registry, SetDefault, (&logger));
  assert(MODULE_CALL(Logging, Registry, GetDefault, ()) == &logger);

  MODULE_CALL(Logging, Logger, Destroy, (&logger));
  assert(MODULE_CALL(Logging, Registry, GetDefault, ()) == NULL);
}

int main(void) {
  TestLevelAndRecord();
  TestFormat();
  TestSink();
  TestLoggerAndDiagnosticIntegration();
  printf("Logging tests passed!\n");
  return 0;
}
