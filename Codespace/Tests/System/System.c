#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/System/System.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct TestEnvCtx {
  bool foundMarker;
  size_t count;
} TestEnvCtx;

static bool OnEnvEntry(const char *key, const char *value, void *context) {
  TestEnvCtx *ctx = (TestEnvCtx *)context;
  ctx->count++;
  if (strcmp(key, "COSMERON_SYSTEM_TEST_VAR") == 0 &&
      strcmp(value, "magnetar_ok") == 0) {
    ctx->foundMarker = true;
  }
  return true;
}

typedef struct TestSignalCtx {
  int count;
  MODULE_ENUM(System, SignalKind) lastSignal;
} TestSignalCtx;

static void OnSignalDispatched(MODULE_ENUM(System, SignalKind) sig,
                               void *context) {
  TestSignalCtx *ctx = (TestSignalCtx *)context;
  ctx->count++;
  ctx->lastSignal = sig;
}

static void TestEnv(void) {
  char buf[128];
  size_t req = 0U;

  /* Invalid arguments */
  assert(MODULE_FUNC(System, Env, Get)(NULL, buf, sizeof(buf), &req) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(System, Env, Get)("", buf, sizeof(buf), &req) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(System, Env, Get)("BAD=KEY", buf, sizeof(buf), &req) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(System, Env, Set)("BAD=KEY", "1") ==
         STATUS_CONST(INVALID_ARGUMENT));

  /* Set, Exists, Get */
  assert(MODULE_FUNC(System, Env, Set)("COSMERON_SYSTEM_TEST_VAR",
                                       "magnetar_ok") == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(System, Env, Exists)("COSMERON_SYSTEM_TEST_VAR"));

  /* Insufficient space check */
  assert(MODULE_FUNC(System, Env, Get)("COSMERON_SYSTEM_TEST_VAR", buf, 4U,
                                       &req) ==
         STATUS_CONST(INSUFFICIENT_SPACE));
  assert(req == strlen("magnetar_ok") + 1U);

  assert(MODULE_FUNC(System, Env, Get)("COSMERON_SYSTEM_TEST_VAR", buf,
                                       sizeof(buf), &req) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "magnetar_ok") == 0);

  /* Iterate */
  TestEnvCtx envCtx = {false, 0U};
  TDELEGATE(SystemEnvVisitor) visitor =
      DELEGATE_FUNC(SystemEnvVisitor_Bind)(OnEnvEntry, &envCtx);
  assert(MODULE_FUNC(System, Env, Iterate)(visitor) == STATUS_CONST(SUCCESS));
  assert(envCtx.count > 0U);
  assert(envCtx.foundMarker);

  /* Unset & NOT_FOUND */
  assert(MODULE_FUNC(System, Env, Unset)("COSMERON_SYSTEM_TEST_VAR") ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_FUNC(System, Env, Exists)("COSMERON_SYSTEM_TEST_VAR"));
  assert(MODULE_FUNC(System, Env, Get)("COSMERON_SYSTEM_TEST_VAR", buf,
                                       sizeof(buf), &req) ==
         STATUS_CONST(NOT_FOUND));
}

static void TestPaths(void) {
  char buf[4096];
  char origCwd[4096];
  size_t req = 0U;

  /* Temp */
  assert(MODULE_FUNC(System, Paths, Temp)(buf, 1U, &req) ==
         STATUS_CONST(INSUFFICIENT_SPACE));
  assert(req > 1U);
  assert(MODULE_FUNC(System, Paths, Temp)(buf, sizeof(buf), &req) ==
         STATUS_CONST(SUCCESS));
  assert(buf[0] != '\0');

  /* StandardDir dispatch */
  assert(MODULE_FUNC(System, Paths, Get)(
             MODULE_CONST(System, StandardDir, TEMP), buf, sizeof(buf),
             &req) == STATUS_CONST(SUCCESS));
  assert(buf[0] != '\0');

  /* CurrentDir & SetCurrentDir */
  assert(MODULE_FUNC(System, Paths, CurrentDir)(origCwd, sizeof(origCwd),
                                                &req) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(System, Paths, SetCurrentDir)("/tmp") ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(System, Paths, CurrentDir)(buf, sizeof(buf), &req) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "/tmp") == 0);
  assert(MODULE_FUNC(System, Paths, SetCurrentDir)(origCwd) ==
         STATUS_CONST(SUCCESS));

  /* Executable */
  assert(MODULE_FUNC(System, Paths, Executable)(buf, sizeof(buf), &req) ==
         STATUS_CONST(SUCCESS));
  assert(buf[0] != '\0');
}

static void TestInfo(void) {
  uint32_t cpus = MODULE_FUNC(System, Info, CpuCount)();
  assert(cpus >= 1U);

  size_t pageSize = MODULE_FUNC(System, Info, PageSize)();
  assert(pageSize >= 4096U);
  assert((pageSize & (pageSize - 1U)) == 0U);

  uint64_t totalMem = 0U;
  uint64_t availMem = 0U;
  assert(MODULE_FUNC(System, Info, PhysicalMemory)(&totalMem, &availMem) ==
         STATUS_CONST(SUCCESS));
  assert(totalMem > 0U);

  char host[256];
  size_t req = 0U;
  assert(MODULE_FUNC(System, Info, Hostname)(host, sizeof(host), &req) ==
         STATUS_CONST(SUCCESS));
  assert(host[0] != '\0');

  assert(MODULE_FUNC(System, Info, ProcessId)() > 0U);
  assert(MODULE_FUNC(System, Info, OsName)() != NULL);
  assert(MODULE_FUNC(System, Info, ArchName)() != NULL);

  MODULE_TYPE(System, SystemInfo) snap;
  memset(&snap, 0, sizeof(snap));
  assert(MODULE_FUNC(System, Info, Snapshot)(&snap) == STATUS_CONST(SUCCESS));
  assert(snap.cpuCount == cpus);
  assert(snap.pageSize == pageSize);
  assert(snap.totalMemoryBytes == totalMem);
  assert(snap.processId == MODULE_FUNC(System, Info, ProcessId)());
}

static void TestSignal(void) {
  intptr_t readFd = -1;
  assert(MODULE_FUNC(System, Signal, EnableWakeupPipe)(&readFd) ==
         STATUS_CONST(SUCCESS));
  assert(readFd >= 0);

  assert(MODULE_FUNC(System, Signal, Watch)(
             MODULE_CONST(System, SignalKind, USER1)) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(System, Signal, Ignore)(
             MODULE_CONST(System, SignalKind, PIPE)) == STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(System, Signal, Raise)(
             MODULE_CONST(System, SignalKind, USER1)) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(System, Signal, HasPending)(
      MODULE_CONST(System, SignalKind, USER1)));

  TestSignalCtx sigCtx = {0, MODULE_CONST(System, SignalKind, NONE)};
  TDELEGATE(SystemSignalHandler) handler =
      DELEGATE_FUNC(SystemSignalHandler_Bind)(OnSignalDispatched, &sigCtx);
  assert(MODULE_FUNC(System, Signal, Dispatch)(handler) ==
         STATUS_CONST(SUCCESS));
  assert(sigCtx.count == 1);
  assert(sigCtx.lastSignal == MODULE_CONST(System, SignalKind, USER1));
  assert(!MODULE_FUNC(System, Signal, HasPending)(
      MODULE_CONST(System, SignalKind, USER1)));

  MODULE_FUNC(System, Signal, DrainWakeupPipe)();
  MODULE_FUNC(System, Signal, DisableWakeupPipe)();
  assert(MODULE_FUNC(System, Signal, Unwatch)(
             MODULE_CONST(System, SignalKind, USER1)) == STATUS_CONST(SUCCESS));
}

static void TestDynLib(void) {
  char formatted[64];
  size_t req = 0U;
  assert(MODULE_FUNC(System, DynLibPath, Format)("m", formatted,
                                                 sizeof(formatted), &req) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(formatted, "libm.so") == 0);

  MODULE_TYPE(System, DynLib) lib;
  memset(&lib, 0, sizeof(lib));
  MODULE_FUNC(System, DynLib, Init)(&lib);

  /* Nonexistent library */
  assert(MODULE_FUNC(System, DynLib, Open)(
             &lib, "/nonexistent_cosmeron_lib_12345.so") ==
         STATUS_CONST(NOT_FOUND));
  assert(!MODULE_FUNC(System, DynLib, IsOpen)(&lib));

  /* Self handle */
  assert(MODULE_FUNC(System, DynLib, Open)(&lib, NULL) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(System, DynLib, IsOpen)(&lib));
  void *sym = NULL;
  assert(MODULE_FUNC(System, DynLib, Symbol)(&lib, "malloc", &sym) ==
         STATUS_CONST(SUCCESS));
  assert(sym != NULL);
  assert(MODULE_FUNC(System, DynLib, Symbol)(
             &lib, "nonexistent_cosmeron_sym_12345", &sym) ==
         STATUS_CONST(NOT_FOUND));
  assert(MODULE_FUNC(System, DynLib, Close)(&lib) == STATUS_CONST(SUCCESS));
  assert(!MODULE_FUNC(System, DynLib, IsOpen)(&lib));
}

static void TestProcessAndPipe(void) {
  /* Spawn nonexistent executable */
  MODULE_TYPE(System, Process) proc;
  memset(&proc, 0, sizeof(proc));
  MODULE_FUNC(System, Process, Init)(&proc);

  MODULE_TYPE(System, ProcessOptions) missingOpts;
  memset(&missingOpts, 0, sizeof(missingOpts));
  missingOpts.executable = "/nonexistent_cosmeron_bin_12345";
  assert(MODULE_FUNC(System, Process, Spawn)(&proc, &missingOpts) ==
         STATUS_CONST(NOT_FOUND));

  /* Spawn cat with stdin/stdout pipes */
  const char *catArgs[] = {"/bin/sh", "-c", "cat", NULL};
  MODULE_TYPE(System, ProcessOptions) catOpts;
  memset(&catOpts, 0, sizeof(catOpts));
  catOpts.executable = "/bin/sh";
  catOpts.args = catArgs;
  catOpts.stdinMode = MODULE_CONST(System, PipeMode, PIPE);
  catOpts.stdoutMode = MODULE_CONST(System, PipeMode, PIPE);

  assert(MODULE_FUNC(System, Process, Spawn)(&proc, &catOpts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(System, Process, IsRunning)(&proc));
  assert(MODULE_FUNC(System, Process, Pid)(&proc) > 0U);

  const char msg[] = "hello cosmeron pipes";
  size_t written = 0U;
  assert(MODULE_FUNC(System, Pipe, Write)(MODULE_FUNC(System, Process, Stdin)(
                                              &proc),
                                          msg, strlen(msg), &written) ==
         STATUS_CONST(SUCCESS));
  assert(written == strlen(msg));
  assert(MODULE_FUNC(System, Pipe, Close)(
             MODULE_FUNC(System, Process, Stdin)(&proc)) ==
         STATUS_CONST(SUCCESS));

  char outBuf[64];
  size_t readTotal = 0U;
  for (;;) {
    size_t n = 0U;
    assert(MODULE_FUNC(System, Pipe, Read)(
               MODULE_FUNC(System, Process, Stdout)(&proc), outBuf + readTotal,
               sizeof(outBuf) - 1U - readTotal, &n) == STATUS_CONST(SUCCESS));
    if (n == 0U) {
      break;
    }
    readTotal += n;
  }
  outBuf[readTotal] = '\0';
  assert(strcmp(outBuf, msg) == 0);

  MODULE_TYPE(System, ProcessExit) exitInfo;
  memset(&exitInfo, 0, sizeof(exitInfo));
  assert(MODULE_FUNC(System, Process, Wait)(&proc, &exitInfo) ==
         STATUS_CONST(SUCCESS));
  assert(exitInfo.exitedNormally && exitInfo.exitCode == 0);
  assert(!MODULE_FUNC(System, Process, IsRunning)(&proc));
  assert(MODULE_FUNC(System, Process, Close)(&proc) == STATUS_CONST(SUCCESS));

  /* WaitTimeout + Kill */
  const char *sleepArgs[] = {"/bin/sh", "-c", "sleep 5", NULL};
  MODULE_TYPE(System, ProcessOptions) sleepOpts;
  memset(&sleepOpts, 0, sizeof(sleepOpts));
  sleepOpts.executable = "/bin/sh";
  sleepOpts.args = sleepArgs;

  assert(MODULE_FUNC(System, Process, Spawn)(&proc, &sleepOpts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(System, Process, WaitTimeout)(&proc, 50U, &exitInfo) ==
         STATUS_CONST(TIMEOUT));
  assert(exitInfo.timedOut);
  assert(MODULE_FUNC(System, Process, Kill)(&proc) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(System, Process, Wait)(&proc, &exitInfo) ==
         STATUS_CONST(SUCCESS));
  assert(exitInfo.terminatedBySignal);
  assert(MODULE_FUNC(System, Process, Close)(&proc) == STATUS_CONST(SUCCESS));
}

static void TestCommand(void) {
  MODULE_TYPE(System, ProcessExit) exitInfo;
  memset(&exitInfo, 0, sizeof(exitInfo));

  /* Run exit 42 */
  const char *exitArgs[] = {"/bin/sh", "-c", "exit 42", NULL};
  MODULE_TYPE(System, ProcessOptions) exitOpts;
  memset(&exitOpts, 0, sizeof(exitOpts));
  exitOpts.executable = "/bin/sh";
  exitOpts.args = exitArgs;

  assert(MODULE_FUNC(System, Command, Run)(&exitOpts, 2000U, &exitInfo) ==
         STATUS_CONST(SUCCESS));
  assert(exitInfo.exitedNormally && exitInfo.exitCode == 42);

  /* Capture stdout + stderr concurrently */
  const char *capArgs[] = {"/bin/sh", "-c",
                           "echo OUT_LINE; echo ERR_LINE >&2", NULL};
  MODULE_TYPE(System, ProcessOptions) capOpts;
  memset(&capOpts, 0, sizeof(capOpts));
  capOpts.executable = "/bin/sh";
  capOpts.args = capArgs;

  char stdoutBuf[128];
  char stderrBuf[128];
  MODULE_TYPE(System, CommandCapture) cap;
  memset(&cap, 0, sizeof(cap));
  cap.stdoutBuffer = stdoutBuf;
  cap.stdoutCapacity = sizeof(stdoutBuf);
  cap.stderrBuffer = stderrBuf;
  cap.stderrCapacity = sizeof(stderrBuf);

  assert(MODULE_FUNC(System, Command, Capture)(&capOpts, 2000U, &cap,
                                               &exitInfo) ==
         STATUS_CONST(SUCCESS));
  assert(exitInfo.exitedNormally && exitInfo.exitCode == 0);
  assert(strstr(stdoutBuf, "OUT_LINE") != NULL);
  assert(strstr(stderrBuf, "ERR_LINE") != NULL);
  assert(!cap.stdoutTruncated && !cap.stderrTruncated);

  /* Capture timeout */
  const char *slowArgs[] = {"/bin/sh", "-c", "sleep 5", NULL};
  MODULE_TYPE(System, ProcessOptions) slowOpts;
  memset(&slowOpts, 0, sizeof(slowOpts));
  slowOpts.executable = "/bin/sh";
  slowOpts.args = slowArgs;
  assert(MODULE_FUNC(System, Command, Capture)(&slowOpts, 50U, &cap,
                                               &exitInfo) ==
         STATUS_CONST(TIMEOUT));
  assert(exitInfo.timedOut);
}

int main(void) {
  TestEnv();
  TestPaths();
  TestInfo();
  TestSignal();
  TestDynLib();
  TestProcessAndPipe();
  TestCommand();
  printf("All System tests passed!\n");
  return 0;
}
