#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/Concurrency/Thread/Thread.h"
#include "../../Cosmeron/Modules/File/Directory/Directory.h"
#include "../../Cosmeron/Modules/Reactor/Reactor.h"
#include "../../Cosmeron/Modules/Test/Test.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* ========================================================================== */
/* TimerQueue Tests                                                           */
/* ========================================================================== */

typedef struct {
  uint64_t order[8];
  size_t count;
  size_t intervalCount;
  MODULE_TYPE(Reactor, TimerQueue) *tq;
} TimerTestState;

static void OnTimerRecord(uint64_t timerId, void *context) {
  TimerTestState *st = (TimerTestState *)context;
  if (st->count < 8U) {
    st->order[st->count++] = timerId;
  }
}

static void OnTimerIntervalCancel(uint64_t timerId, void *context) {
  TimerTestState *st = (TimerTestState *)context;
  st->intervalCount++;
  if (st->intervalCount >= 3U) {
    (void)MODULE_FUNC(Reactor, TimerQueue, Cancel)(st->tq, timerId);
  }
}

static void CaseTimerQueueOrderingAndCancel(MODULE_TYPE(Test, Context) *ctx,
                                            void *context) {
  (void)context;
  MODULE_TYPE(Reactor, TimerQueue) tq;
  memset(&tq, 0, sizeof(tq));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Reactor, TimerQueue, Create)(&tq));

  TimerTestState st;
  memset(&st, 0, sizeof(st));
  st.tq = &tq;

  TDELEGATE(ReactorTimerFn) cb =
      DELEGATE_FUNC(ReactorTimerFn_Bind)(OnTimerRecord, &st);
  uint64_t idLate = 0U, idEarly = 0U, idCancel = 0U;
  MODULE_TYPE(Chrono, Span) late = {30000000};
  MODULE_TYPE(Chrono, Span) early = {10000000};
  MODULE_TYPE(Chrono, Span) mid = {20000000};

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, TimerQueue, AddAfter)(&tq, late, cb, &idLate));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, TimerQueue, AddAfter)(&tq, early, cb, &idEarly));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, TimerQueue, AddAfter)(&tq, mid, cb, &idCancel));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Reactor, TimerQueue, Cancel)(&tq, idCancel));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Reactor, TimerQueue, ActiveCount)(&tq), 2U);

  MODULE_TYPE(Chrono, Span) waitSpan = {40000000};
  (void)MODULE_FUNC(Chrono, Clock, Sleep)(waitSpan);
  MODULE_TYPE(Chrono, ClockPoint) now;
  (void)MODULE_FUNC(Chrono, Clock, Now)(&now);
  size_t fired = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, TimerQueue, FireDue)(&tq, now, &fired));
  TEST_EXPECT_EQ_U64(ctx, fired, 2U);
  TEST_EXPECT_EQ_U64(ctx, st.count, 2U);
  TEST_EXPECT_EQ_U64(ctx, st.order[0], idEarly);
  TEST_EXPECT_EQ_U64(ctx, st.order[1], idLate);

  /* Interval timer firing 3 times and self-cancelling */
  TDELEGATE(ReactorTimerFn) icb =
      DELEGATE_FUNC(ReactorTimerFn_Bind)(OnTimerIntervalCancel, &st);
  MODULE_TYPE(Chrono, Span) iv = {5000000};
  uint64_t ivId = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, TimerQueue, AddInterval)(&tq, iv, icb, &ivId));
  for (int i = 0; i < 6 && st.intervalCount < 3U; ++i) {
    MODULE_TYPE(Chrono, Span) step = {6000000};
    (void)MODULE_FUNC(Chrono, Clock, Sleep)(step);
    (void)MODULE_FUNC(Chrono, Clock, Now)(&now);
    (void)MODULE_FUNC(Reactor, TimerQueue, FireDue)(&tq, now, &fired);
  }
  TEST_EXPECT_EQ_U64(ctx, st.intervalCount, 3U);
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Reactor, TimerQueue, ActiveCount)(&tq), 0U);

  MODULE_FUNC(Reactor, TimerQueue, Destroy)(&tq);
}

/* ========================================================================== */
/* Loop I/O, Modify, OneShot & Self-Remove Tests                              */
/* ========================================================================== */

typedef struct {
  MODULE_TYPE(Reactor, Loop) *loop;
  int readFd;
  uint64_t token;
  size_t readCount;
  char lastByte;
} PipeTestState;

static void OnPipeRead(const MODULE_TYPE(Reactor, IOEvent) *event,
                       void *context) {
  PipeTestState *st = (PipeTestState *)context;
  (void)event;
  char ch = 0;
  ssize_t n = read(st->readFd, &ch, 1U);
  if (n == 1) {
    st->lastByte = ch;
    st->readCount++;
  }
  /* Remove handle safely from inside callback */
  (void)MODULE_FUNC(Reactor, Loop, RemoveHandle)(st->loop, st->token);
}

static void CaseLoopIOAndModifyRemove(MODULE_TYPE(Test, Context) *ctx,
                                      void *context) {
  (void)context;
  MODULE_TYPE(Reactor, Loop) loop;
  memset(&loop, 0, sizeof(loop));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Reactor, Loop, Create)(&loop));

  int fds[2] = {-1, -1};
  TEST_EXPECT_EQ_I64(ctx, pipe(fds), 0);

  PipeTestState st;
  memset(&st, 0, sizeof(st));
  st.loop = &loop;
  st.readFd = fds[0];

  TDELEGATE(ReactorIOFn) cb = DELEGATE_FUNC(ReactorIOFn_Bind)(OnPipeRead, &st);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Loop, AddHandle)(
               &loop, (intptr_t)fds[0],
               (uint32_t)CNS(Reactor, Interest, WRITE), cb, &st.token));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Loop, ModifyHandle)(
               &loop, st.token, (uint32_t)CNS(Reactor, Interest, READ)));

  char msg = 'Z';
  TEST_EXPECT_EQ_I64(ctx, write(fds[1], &msg, 1U), 1);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Loop, Run)(
               &loop, CNS(Reactor, RunMode, ONCE)));
  TEST_EXPECT_EQ_U64(ctx, st.readCount, 1U);
  TEST_EXPECT_EQ_I64(ctx, (int64_t)st.lastByte, (int64_t)'Z');

  /* Second byte should not trigger callback since handle was removed */
  TEST_EXPECT_EQ_I64(ctx, write(fds[1], &msg, 1U), 1);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Loop, Run)(
               &loop, CNS(Reactor, RunMode, NOWAIT)));
  TEST_EXPECT_EQ_U64(ctx, st.readCount, 1U);

  close(fds[0]);
  close(fds[1]);
  MODULE_FUNC(Reactor, Loop, Destroy)(&loop);
}

/* ========================================================================== */
/* Cross-Thread Wakeup & Post Test                                            */
/* ========================================================================== */

typedef struct {
  MODULE_TYPE(Reactor, Loop) *loop;
  volatile bool taskRan;
} CrossThreadState;

static void OnPostedTask(void *context) {
  CrossThreadState *st = (CrossThreadState *)context;
  st->taskRan = true;
  MODULE_FUNC(Reactor, Loop, Stop)(st->loop);
}

static void WorkerThreadProc(void *context) {
  CrossThreadState *st = (CrossThreadState *)context;
  MODULE_TYPE(Chrono, Span) delay = {15000000};
  (void)MODULE_FUNC(Chrono, Clock, Sleep)(delay);
  TDELEGATE(ReactorTaskFn) task =
      DELEGATE_FUNC(ReactorTaskFn_Bind)(OnPostedTask, st);
  (void)MODULE_FUNC(Reactor, Loop, Post)(st->loop, task);
}

static void CaseLoopCrossThreadWakeAndPost(MODULE_TYPE(Test, Context) *ctx,
                                           void *context) {
  (void)context;
  MODULE_TYPE(Reactor, Loop) loop;
  memset(&loop, 0, sizeof(loop));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Reactor, Loop, Create)(&loop));

  CrossThreadState st;
  st.loop = &loop;
  st.taskRan = false;

  /* Keep loop alive until worker wakes it with a safety timeout timer */
  MODULE_TYPE(Chrono, Span) maxWait = {2000000000LL};
  MODULE_TYPE(Concurrency, Thread) worker;
  memset(&worker, 0, sizeof(worker));
  TDELEGATE(ConcurrencyThreadEntry) entry =
      DELEGATE_FUNC(ConcurrencyThreadEntry_Bind)(WorkerThreadProc, &st);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Concurrency, Thread, Create)(&worker, entry));

  size_t events = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Loop, RunWithTimeout)(&loop, maxWait, &events));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Concurrency, Thread, Join)(&worker));
  TEST_EXPECT_TRUE(ctx, st.taskRan);

  MODULE_TYPE(Reactor, LoopStats) stats;
  memset(&stats, 0, sizeof(stats));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Reactor, Loop, Stats)(&loop, &stats));
  TEST_EXPECT_GE_U64(ctx, stats.tasksExecuted, 1U);

  MODULE_FUNC(Reactor, Loop, Destroy)(&loop);
}

/* ========================================================================== */
/* Integration: System/Signal                                                 */
/* ========================================================================== */

static void OnSignalReceived(MODULE_ENUM(System, SignalKind) signal,
                             void *context) {
  MODULE_ENUM(System, SignalKind) *out =
      (MODULE_ENUM(System, SignalKind) *)context;
  *out = signal;
}

static void CaseIntegrationSignals(MODULE_TYPE(Test, Context) *ctx,
                                   void *context) {
  (void)context;
  MODULE_TYPE(Reactor, Loop) loop;
  memset(&loop, 0, sizeof(loop));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Reactor, Loop, Create)(&loop));

  MODULE_ENUM(System, SignalKind) received =
      MODULE_CONST(System, SignalKind, NONE);
  MODULE_TYPE(Reactor, SignalBinding) binding;
  memset(&binding, 0, sizeof(binding));
  TDELEGATE(ReactorSignalFn) sigCb =
      DELEGATE_FUNC(ReactorSignalFn_Bind)(OnSignalReceived, &received);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Integration, AttachSignals)(
               &loop, sigCb, &binding));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(System, Signal, Watch)(
               MODULE_CONST(System, SignalKind, USER1)));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(System, Signal, Raise)(
               MODULE_CONST(System, SignalKind, USER1)));

  MODULE_TYPE(Chrono, Span) timeout = {200000000};
  size_t events = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Loop, RunWithTimeout)(&loop, timeout, &events));
  TEST_EXPECT_EQ_I64(ctx, (int64_t)received,
                     (int64_t)MODULE_CONST(System, SignalKind, USER1));

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Integration, DetachSignals)(&loop, &binding));
  (void)MODULE_FUNC(System, Signal, Unwatch)(
      MODULE_CONST(System, SignalKind, USER1));
  MODULE_FUNC(Reactor, Loop, Destroy)(&loop);
}

/* ========================================================================== */
/* Integration: File/Watch                                                    */
/* ========================================================================== */

typedef struct {
  MODULE_TYPE(Reactor, Loop) *loop;
  bool gotEvent;
} WatchTestState;

static void OnFileWatchEvent(const MODULE_TYPE(File, WatchEvent) *event,
                             void *context) {
  WatchTestState *st = (WatchTestState *)context;
  (void)event;
  st->gotEvent = true;
  MODULE_FUNC(Reactor, Loop, Stop)(st->loop);
}

static void OnCreateWatchFile(uint64_t timerId, void *context) {
  (void)timerId;
  const char *filePath = (const char *)context;
  if (filePath == NULL) {
    return;
  }
  FILE *f = fopen(filePath, "wb");
  if (f != NULL) {
    fputs("ok", f);
    fclose(f);
  }
}

static void CaseIntegrationFileWatch(MODULE_TYPE(Test, Context) *ctx,
                                     void *context) {
  (void)context;
  char tmpDir[384];
  char dir[512];
  char filePath[576];
  size_t req = 0U;

  TEST_ASSERT_STATUS_OK(
      ctx, MODULE_FUNC(File, Path, TempDir)(tmpDir, sizeof(tmpDir), &req));

  unsigned long pid = 0UL;
#if OS_WINDOWS
  pid = (unsigned long)GetCurrentProcessId();
#elif !OS_WASI
  pid = (unsigned long)getpid();
#endif

  char leaf[64];
  snprintf(leaf, sizeof(leaf), "cosmeron_reactor_watch_test_%lu", pid);
  TEST_ASSERT_STATUS_OK(
      ctx, MODULE_FUNC(File, Path, Join)(tmpDir, leaf, dir, sizeof(dir), &req));
  TEST_ASSERT_STATUS_OK(
      ctx, MODULE_FUNC(File, Path, Join)(dir, "hello.txt", filePath,
                                         sizeof(filePath), &req));

  (void)MODULE_FUNC(File, Directory, RemoveAll)(dir);
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(File, Directory, CreateAll)(dir));

  MODULE_TYPE(File, Watcher) watcher;
  memset(&watcher, 0, sizeof(watcher));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(File, Watcher, Start)(&watcher));
  int32_t watchId = -1;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(File, Watcher, Add)(
               &watcher, dir, MODULE_CONST(File, WatchEventKind, ALL),
               &watchId));

  MODULE_TYPE(Reactor, Loop) loop;
  memset(&loop, 0, sizeof(loop));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Reactor, Loop, Create)(&loop));

  WatchTestState st;
  st.loop = &loop;
  st.gotEvent = false;
  MODULE_TYPE(Reactor, FileWatchBinding) binding;
  memset(&binding, 0, sizeof(binding));
  TDELEGATE(ReactorFileWatchFn) wcb =
      DELEGATE_FUNC(ReactorFileWatchFn_Bind)(OnFileWatchEvent, &st);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Integration, AttachFileWatcher)(
               &loop, &watcher, wcb, &binding));

  MODULE_TYPE(Chrono, Span) delay = {10000000};
  TDELEGATE(ReactorTimerFn) tcb =
      DELEGATE_FUNC(ReactorTimerFn_Bind)(OnCreateWatchFile, filePath);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Loop, AddTimer)(&loop, delay, tcb, NULL));

  MODULE_TYPE(Chrono, Span) maxWait = {1000000000LL};
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Loop, RunWithTimeout)(&loop, maxWait, NULL));
  TEST_EXPECT_TRUE(ctx, st.gotEvent);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Integration, DetachFileWatcher)(&loop, &binding));
  MODULE_FUNC(Reactor, Loop, Destroy)(&loop);
  (void)MODULE_FUNC(File, Watcher, Stop)(&watcher);
  (void)MODULE_FUNC(File, Directory, RemoveAll)(dir);
}

/* ========================================================================== */
/* Integration: Network                                                       */
/* ========================================================================== */

typedef struct {
  MODULE_TYPE(Reactor, Loop) *loop;
  bool accepted;
} NetTestState;

static void OnListenerReady(const MODULE_TYPE(Reactor, IOEvent) *event,
                            void *context) {
  NetTestState *st = (NetTestState *)context;
  (void)event;
  st->accepted = true;
  MODULE_FUNC(Reactor, Loop, Stop)(st->loop);
}

static void CaseIntegrationNetwork(MODULE_TYPE(Test, Context) *ctx,
                                   void *context) {
  (void)context;
  MODULE_TYPE(Network, Listener) listener;
  memset(&listener, 0, sizeof(listener));
  MODULE_ENUM(Network, Error) netErr = MODULE_CONST(Network, Error, NONE);
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Network, Listener, Create)(&listener));

  MODULE_TYPE(Network, Endpoint) listenEp;
  memset(&listenEp, 0, sizeof(listenEp));
  MODULE_FUNC(Network, Address, IPv4, Loopback)(&listenEp.address);
  listenEp.port = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Network, Listener, ListenAt)(&listener, &listenEp, &netErr));

  MODULE_TYPE(Network, Endpoint) boundEp;
  memset(&boundEp, 0, sizeof(boundEp));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Network, Listener, LocalEndpoint)(&listener, &boundEp));

  MODULE_TYPE(Reactor, Loop) loop;
  memset(&loop, 0, sizeof(loop));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Reactor, Loop, Create)(&loop));

  NetTestState st;
  st.loop = &loop;
  st.accepted = false;
  uint64_t tok = 0U;
  TDELEGATE(ReactorIOFn) lcb =
      DELEGATE_FUNC(ReactorIOFn_Bind)(OnListenerReady, &st);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Integration, AddListener)(
               &loop, &listener, lcb, &tok));

  MODULE_TYPE(Network, Connection) client;
  memset(&client, 0, sizeof(client));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Network, Connection, Create)(&client));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Network, Connection, Connect)(
               &client, "127.0.0.1", boundEp.port, &netErr));

  MODULE_TYPE(Chrono, Span) maxWait = {1000000000LL};
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Reactor, Loop, RunWithTimeout)(&loop, maxWait, NULL));
  TEST_EXPECT_TRUE(ctx, st.accepted);

  MODULE_FUNC(Network, Connection, Close)(&client);
  (void)MODULE_FUNC(Reactor, Loop, RemoveHandle)(&loop, tok);
  MODULE_FUNC(Reactor, Loop, Destroy)(&loop);
  MODULE_FUNC(Network, Listener, Close)(&listener);
}

/* ========================================================================== */
/* Entry Point                                                                */
/* ========================================================================== */

int main(void) {
  MODULE_TYPE(Test, Suite) suite;
  memset(&suite, 0, sizeof(suite));
  if (MODULE_FUNC(Test, Suite, Create)(&suite, "Reactor") !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }

  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "TimerQueueOrderingAndCancel",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseTimerQueueOrderingAndCancel, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "LoopIOAndModifyRemove",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseLoopIOAndModifyRemove, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "LoopCrossThreadWakeAndPost",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseLoopCrossThreadWakeAndPost, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "IntegrationSignals",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseIntegrationSignals, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "IntegrationFileWatch",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseIntegrationFileWatch, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "IntegrationNetwork",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseIntegrationNetwork, NULL));

  MODULE_TYPE(Test, Runner) runner;
  memset(&runner, 0, sizeof(runner));
  if (MODULE_FUNC(Test, Runner, Create)(&runner) != STATUS_CONST(SUCCESS)) {
    MODULE_FUNC(Test, Suite, Destroy)(&suite);
    return 1;
  }
  (void)MODULE_FUNC(Test, Runner, AddSuite)(&runner, &suite);

  MODULE_TYPE(Test, RunnerOptions) opts;
  memset(&opts, 0, sizeof(opts));
  opts.format = MODULE_CONST(Test, OutputFormat, PRETTY);

  MODULE_TYPE(Test, RunSummary) summary;
  memset(&summary, 0, sizeof(summary));
  OPSTATUS st = MODULE_FUNC(Test, Runner, Run)(&runner, &opts, &summary);
  MODULE_FUNC(Test, Runner, Destroy)(&runner);
  MODULE_FUNC(Test, Suite, Destroy)(&suite);

  if (st != STATUS_CONST(SUCCESS) || summary.failed > 0U) {
    return 1;
  }
  return 0;
}
