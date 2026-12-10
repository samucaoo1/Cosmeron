#include "../../Cosmeron/Modules/Concurrency/Concurrency.h"

#include <assert.h>
#include <stdio.h>
#include <stdint.h>

/* ========================================================================== */
/* 1. Atomics                                                                 */
/* ========================================================================== */

static void TestAtomics(void) {
  MODULE_TYPE(Concurrency, AtomicU32) u32 = { .value = 10U };
  assert(MODULE_CALL(Concurrency, AtomicU32, Load,
                     (&u32, MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST))) ==
         10U);
  MODULE_CALL(Concurrency, AtomicU32, Store,
              (&u32, 20U, MODULE_CONST(Concurrency, MemoryOrder, RELEASE)));
  assert(MODULE_CALL(Concurrency, AtomicU32, Load,
                     (&u32, MODULE_CONST(Concurrency, MemoryOrder, ACQUIRE))) ==
         20U);
  assert(MODULE_CALL(Concurrency, AtomicU32, Exchange,
                     (&u32, 30U, MODULE_CONST(Concurrency, MemoryOrder, ACQ_REL))) ==
         20U);

  uint32_t expected32 = 99U;
  assert(!MODULE_CALL(Concurrency, AtomicU32, CompareExchange,
                      (&u32, &expected32, 40U,
                       MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST),
                       MODULE_CONST(Concurrency, MemoryOrder, RELAXED))));
  assert(expected32 == 30U);
  assert(MODULE_CALL(Concurrency, AtomicU32, CompareExchange,
                     (&u32, &expected32, 40U,
                      MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST),
                      MODULE_CONST(Concurrency, MemoryOrder, RELAXED))));
  assert(MODULE_CALL(Concurrency, AtomicU32, FetchAdd,
                     (&u32, 5U, MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST))) ==
         40U);
  assert(MODULE_CALL(Concurrency, AtomicU32, FetchSub,
                     (&u32, 15U, MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST))) ==
         45U);
  assert(MODULE_CALL(Concurrency, AtomicU32, FetchOr,
                     (&u32, 0x0FU, MODULE_CONST(Concurrency, MemoryOrder, RELAXED))) ==
         30U);
  assert(MODULE_CALL(Concurrency, AtomicU32, FetchAnd,
                     (&u32, 0x03U, MODULE_CONST(Concurrency, MemoryOrder, RELAXED))) ==
         31U);
  assert(MODULE_CALL(Concurrency, AtomicU32, FetchXor,
                     (&u32, 0x01U, MODULE_CONST(Concurrency, MemoryOrder, RELAXED))) ==
         3U);
  assert(MODULE_CALL(Concurrency, AtomicU32, Load,
                     (&u32, MODULE_CONST(Concurrency, MemoryOrder, RELAXED))) ==
         2U);

#if CONCURRENCY_HAS_ATOMIC_U64
  MODULE_TYPE(Concurrency, AtomicU64) u64 = { .value = 100ULL };
  assert(MODULE_CALL(Concurrency, AtomicU64, Load,
                     (&u64, MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST))) ==
         100ULL);
  MODULE_CALL(Concurrency, AtomicU64, Store,
              (&u64, 200ULL, MODULE_CONST(Concurrency, MemoryOrder, RELEASE)));
  assert(MODULE_CALL(Concurrency, AtomicU64, Exchange,
                     (&u64, 300ULL, MODULE_CONST(Concurrency, MemoryOrder, ACQ_REL))) ==
         200ULL);

  uint64_t expected64 = 0ULL;
  assert(!MODULE_CALL(Concurrency, AtomicU64, CompareExchange,
                      (&u64, &expected64, 400ULL,
                       MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST),
                       MODULE_CONST(Concurrency, MemoryOrder, RELAXED))));
  assert(expected64 == 300ULL);
  assert(MODULE_CALL(Concurrency, AtomicU64, CompareExchange,
                     (&u64, &expected64, 400ULL,
                      MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST),
                      MODULE_CONST(Concurrency, MemoryOrder, RELAXED))));
  assert(MODULE_CALL(Concurrency, AtomicU64, FetchAdd,
                     (&u64, 50ULL, MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST))) ==
         400ULL);
  assert(MODULE_CALL(Concurrency, AtomicU64, FetchSub,
                     (&u64, 150ULL, MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST))) ==
         450ULL);
  assert(MODULE_CALL(Concurrency, AtomicU64, FetchOr,
                     (&u64, 0x0FULL, MODULE_CONST(Concurrency, MemoryOrder, RELAXED))) ==
         300ULL);
  assert(MODULE_CALL(Concurrency, AtomicU64, FetchAnd,
                     (&u64, 0x0FFULL, MODULE_CONST(Concurrency, MemoryOrder, RELAXED))) ==
         303ULL);
  assert(MODULE_CALL(Concurrency, AtomicU64, FetchXor,
                     (&u64, 0x0FULL, MODULE_CONST(Concurrency, MemoryOrder, RELAXED))) ==
         47ULL);
  assert(MODULE_CALL(Concurrency, AtomicU64, Load,
                     (&u64, MODULE_CONST(Concurrency, MemoryOrder, RELAXED))) ==
         32ULL);
#endif

  int targetA = 1;
  int targetB = 2;
  MODULE_TYPE(Concurrency, AtomicPtr) ptr = { .value = (uintptr_t)&targetA };
  assert(MODULE_CALL(Concurrency, AtomicPtr, Load,
                     (&ptr, MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST))) ==
         (uintptr_t)&targetA);
  uintptr_t expectedPtr = (uintptr_t)&targetA;
  assert(MODULE_CALL(Concurrency, AtomicPtr, CompareExchange,
                     (&ptr, &expectedPtr, (uintptr_t)&targetB,
                      MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST),
                      MODULE_CONST(Concurrency, MemoryOrder, RELAXED))));
  assert(MODULE_CALL(Concurrency, AtomicPtr, Exchange,
                     (&ptr, (uintptr_t)&targetA,
                      MODULE_CONST(Concurrency, MemoryOrder, ACQ_REL))) ==
         (uintptr_t)&targetB);
  MODULE_CALL(Concurrency, AtomicPtr, Store,
              (&ptr, (uintptr_t)0U,
               MODULE_CONST(Concurrency, MemoryOrder, RELEASE)));
  assert(MODULE_CALL(Concurrency, AtomicPtr, Load,
                     (&ptr, MODULE_CONST(Concurrency, MemoryOrder, ACQUIRE))) ==
         (uintptr_t)0U);

  MODULE_TYPE(Concurrency, AtomicBool) flag = { .value = 0 };
  assert(!MODULE_CALL(Concurrency, AtomicBool, Load,
                      (&flag, MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST))));
  MODULE_CALL(Concurrency, AtomicBool, Store,
              (&flag, true, MODULE_CONST(Concurrency, MemoryOrder, RELEASE)));
  assert(MODULE_CALL(Concurrency, AtomicBool, Load,
                     (&flag, MODULE_CONST(Concurrency, MemoryOrder, ACQUIRE))));
  assert(MODULE_CALL(Concurrency, AtomicBool, Exchange,
                     (&flag, false, MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST))));
  assert(!MODULE_CALL(Concurrency, AtomicBool, Load,
                      (&flag, MODULE_CONST(Concurrency, MemoryOrder, RELAXED))));

  bool expectedBool = true;
  assert(!MODULE_CALL(Concurrency, AtomicBool, CompareExchange,
                      (&flag, &expectedBool, true,
                       MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST),
                       MODULE_CONST(Concurrency, MemoryOrder, RELAXED))));
  assert(!expectedBool);
  assert(MODULE_CALL(Concurrency, AtomicBool, CompareExchange,
                     (&flag, &expectedBool, true,
                      MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST),
                      MODULE_CONST(Concurrency, MemoryOrder, RELAXED))));
  assert(MODULE_CALL(Concurrency, AtomicBool, Load,
                     (&flag, MODULE_CONST(Concurrency, MemoryOrder, ACQUIRE))));

  MODULE_CALL(Concurrency, AtomicFence, ThreadFence,
              (MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST)));
  MODULE_CALL(Concurrency, AtomicFence, SignalFence,
              (MODULE_CONST(Concurrency, MemoryOrder, ACQ_REL)));
}

/* ========================================================================== */
/* 2. Coroutines                                                              */
/* ========================================================================== */

typedef struct CoroutineCounterCtx {
  int step;
  int sum;
} CoroutineCounterCtx;

static void CounterCoroutine(MODULE_TYPE(Concurrency, Coroutine) *co,
                             void *context) {
  CoroutineCounterCtx *ctx = (CoroutineCounterCtx *)context;
  COROUTINE_BEGIN(co);
  ctx->step = 1;
  ctx->sum += 10;
  COROUTINE_YIELD(co);
  ctx->step = 2;
  ctx->sum += 20;
  COROUTINE_YIELD(co);
  ctx->step = 3;
  ctx->sum += 30;
  COROUTINE_END(co);
}

static void StatelessCoroutine(MODULE_TYPE(Concurrency, Coroutine) *co) {
  COROUTINE_BEGIN(co);
  COROUTINE_YIELD(co);
  COROUTINE_END(co);
}

static void EarlyReturnCoroutine(MODULE_TYPE(Concurrency, Coroutine) *co) {
  COROUTINE_BEGIN(co);
  return;
  COROUTINE_END(co);
}

static void TestCoroutines(void) {
  MODULE_TYPE(Concurrency, Coroutine) co;
  CoroutineCounterCtx ctx = {0, 0};
  MODULE_ENUM(Concurrency, CoroutineState) state =
      MODULE_CONST(Concurrency, CoroutineState, FINISHED);

  assert(MODULE_CALL(Concurrency, Coroutine, Create,
                     (NULL, DELEGATE_FUNC(ConcurrencyCoroutine_Empty)())) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Concurrency, Coroutine, Create,
                     (&co, DELEGATE_FUNC(ConcurrencyCoroutine_Bind)(
                               CounterCoroutine, &ctx))) ==
         STATUS_CONST(SUCCESS));

#if !defined(CONCURRENCY_DISABLE_FUNCTION_TABLE)
  assert(OBJECT_CALL_0(&co, IsReady));
#endif
  assert(MODULE_CALL(Concurrency, Coroutine, IsReady, (&co)));
  assert(!MODULE_CALL(Concurrency, Coroutine, IsSuspended, (&co)));
  assert(!MODULE_CALL(Concurrency, Coroutine, IsFinished, (&co)));
  assert(MODULE_CALL(Concurrency, Coroutine, GetState, (&co, &state)) ==
         STATUS_CONST(SUCCESS));
  assert(state == MODULE_CONST(Concurrency, CoroutineState, READY));

  assert(MODULE_CALL(Concurrency, Coroutine, Resume, (&co)) ==
         STATUS_CONST(SUCCESS));
  assert(ctx.step == 1 && ctx.sum == 10);
  assert(MODULE_CALL(Concurrency, Coroutine, IsSuspended, (&co)));

  assert(MODULE_CALL(Concurrency, Coroutine, Resume, (&co)) ==
         STATUS_CONST(SUCCESS));
  assert(ctx.step == 2 && ctx.sum == 30);
  assert(MODULE_CALL(Concurrency, Coroutine, IsSuspended, (&co)));

  assert(MODULE_CALL(Concurrency, Coroutine, Resume, (&co)) ==
         STATUS_CONST(SUCCESS));
  assert(ctx.step == 3 && ctx.sum == 60);
  assert(MODULE_CALL(Concurrency, Coroutine, IsFinished, (&co)));
  assert(MODULE_CALL(Concurrency, Coroutine, Resume, (&co)) ==
         STATUS_CONST(NOT_AVAILABLE));

  assert(MODULE_CALL(Concurrency, Coroutine, Reset, (&co)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Coroutine, IsReady, (&co)));
  assert(MODULE_CALL(Concurrency, Coroutine, Resume, (&co)) ==
         STATUS_CONST(SUCCESS));
  assert(ctx.step == 1 && ctx.sum == 70);

  MODULE_TYPE(Concurrency, Coroutine) statelessCo;
  assert(MODULE_CALL(Concurrency, Coroutine, Create,
                     (&statelessCo,
                      DELEGATE_FUNC(ConcurrencyCoroutine_FromCallable)(
                          StatelessCoroutine))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Coroutine, Resume, (&statelessCo)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Coroutine, IsSuspended, (&statelessCo)));
  assert(MODULE_CALL(Concurrency, Coroutine, Resume, (&statelessCo)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Coroutine, IsFinished, (&statelessCo)));

  MODULE_TYPE(Concurrency, Coroutine) earlyCo;
  assert(MODULE_CALL(Concurrency, Coroutine, Create,
                     (&earlyCo,
                      DELEGATE_FUNC(ConcurrencyCoroutine_FromCallable)(
                          EarlyReturnCoroutine))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Coroutine, Resume, (&earlyCo)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Coroutine, IsFinished, (&earlyCo)));
  assert(MODULE_CALL(Concurrency, Coroutine, Reset, (&earlyCo)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Coroutine, IsReady, (&earlyCo)));
}

/* ========================================================================== */
/* 3. Task & Executor                                                         */
/* ========================================================================== */

static int gStatelessTaskCalls = 0;

static void StatelessTaskWork(void) {
  ++gStatelessTaskCalls;
}

static void StatefulTaskWork(void *context) {
  int *value = (int *)context;
  *value += 42;
}

static OPSTATUS RecordingSubmit(MODULE_TYPE(Concurrency, Task) task,
                                void *context) {
  int *submittedCount = (int *)context;
  ++(*submittedCount);
  return MODULE_CALL(Concurrency, Task, Run, (&task));
}

static void TestTasksAndExecutor(void) {
  MODULE_TYPE(Concurrency, Task) emptyTask = { .work = DELEGATE_EMPTY };
  assert(!MODULE_CALL(Concurrency, Task, IsValid, (&emptyTask)));
  assert(MODULE_CALL(Concurrency, Task, Run, (&emptyTask)) ==
         STATUS_CONST(INVALID_ARGUMENT));

  gStatelessTaskCalls = 0;
  MODULE_TYPE(Concurrency, Task) statelessTask = {
      .work = DELEGATE_FUNC(ConcurrencyTask_FromCallable)(StatelessTaskWork)
  };
  assert(MODULE_CALL(Concurrency, Task, IsValid, (&statelessTask)));
  assert(MODULE_CALL(Concurrency, Executor, RunInline, (statelessTask)) ==
         STATUS_CONST(SUCCESS));
  assert(gStatelessTaskCalls == 1);

  int counter = 0;
  MODULE_TYPE(Concurrency, Task) statefulTask = {
      .work = DELEGATE_FUNC(ConcurrencyTask_Bind)(StatefulTaskWork, &counter)
  };
  int submitted = 0;
  MODULE_TYPE(Concurrency, Executor) exec = {
      .submit = DELEGATE_FUNC(ConcurrencyExecutorSubmit_Bind)(RecordingSubmit,
                                                              &submitted)
  };
  assert(MODULE_CALL(Concurrency, Executor, Submit, (&exec, statefulTask)) ==
         STATUS_CONST(SUCCESS));
  assert(submitted == 1);
  assert(counter == 42);
}

/* ========================================================================== */
/* 4. Thread, CurrentThread, Sleep                                            */
/* ========================================================================== */

static void ThreadIncrementWorker(void *context) {
  MODULE_TYPE(Concurrency, AtomicU32) *counter =
      (MODULE_TYPE(Concurrency, AtomicU32) *)context;
  MODULE_CALL(Concurrency, AtomicU32, FetchAdd,
              (counter, 1U, MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST)));
  MODULE_CALL(Concurrency, CurrentThread, Yield, ());
}

static void DetachedNoopWorker(void *context) {
  MODULE_TYPE(Concurrency, AtomicBool) *done =
      (MODULE_TYPE(Concurrency, AtomicBool) *)context;
  MODULE_CALL(Concurrency, AtomicBool, Store,
              (done, true, MODULE_CONST(Concurrency, MemoryOrder, RELEASE)));
}

static void TestThreadsAndSleep(void) {
  MODULE_TYPE(Concurrency, AtomicU32) counter = { .value = 0U };
  MODULE_TYPE(Concurrency, Thread) t1;
  MODULE_TYPE(Concurrency, Thread) t2;

  assert(MODULE_CALL(Concurrency, Thread, Create,
                     (&t1, DELEGATE_FUNC(ConcurrencyThreadEntry_Bind)(
                               ThreadIncrementWorker, &counter))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Thread, Create,
                     (&t2, DELEGATE_FUNC(ConcurrencyThreadEntry_Bind)(
                               ThreadIncrementWorker, &counter))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Thread, IsJoinable, (&t1)));
  assert(!MODULE_CALL(Concurrency, CurrentThread, Equal,
                      (MODULE_CALL(Concurrency, CurrentThread, Id, ()), t1.id)));

  assert(MODULE_CALL(Concurrency, Thread, Join, (&t1)) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Concurrency, Thread, IsJoinable, (&t1)));
  assert(MODULE_CALL(Concurrency, Thread, Join, (&t1)) ==
         STATUS_CONST(NOT_AVAILABLE));
  assert(MODULE_CALL(Concurrency, Thread, Join, (&t2)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, AtomicU32, Load,
                     (&counter, MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST))) ==
         2U);

  MODULE_TYPE(Concurrency, AtomicBool) detachedDone = { .value = 0 };
  MODULE_TYPE(Concurrency, Thread) detached;
  assert(MODULE_CALL(Concurrency, Thread, Create,
                     (&detached, DELEGATE_FUNC(ConcurrencyThreadEntry_Bind)(
                                     DetachedNoopWorker, &detachedDone))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Thread, Detach, (&detached)) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Concurrency, Thread, IsJoinable, (&detached)));

  MODULE_TYPE(Chrono, Span) shortSleep = { .nanoseconds = 5000000LL }; /* 5 ms */
  assert(MODULE_CALL(Concurrency, Sleep, For, (shortSleep)) ==
         STATUS_CONST(SUCCESS));

  while (!MODULE_CALL(Concurrency, AtomicBool, Load,
                      (&detachedDone,
                       MODULE_CONST(Concurrency, MemoryOrder, ACQUIRE)))) {
    MODULE_CALL(Concurrency, Sleep, For, ((MODULE_TYPE(Chrono, Span)){ .nanoseconds = 1000000LL }));
  }

  MODULE_TYPE(Chrono, ClockPoint) now = {0};
  assert(MODULE_CALL(Chrono, Clock, Now, (&now)) == STATUS_CONST(SUCCESS));
  MODULE_TYPE(Chrono, ClockPoint) deadline = {
      .nanoseconds = now.nanoseconds + 2000000ULL
  };
  assert(MODULE_CALL(Concurrency, Sleep, Until, (deadline)) ==
         STATUS_CONST(SUCCESS));
}

/* ========================================================================== */
/* 5. Synchronization Primitives                                              */
/* ========================================================================== */

static MODULE_TYPE(Concurrency, AtomicU32) gOnceCount = { .value = 0U };

static void OnceIncrementCallback(void) {
  MODULE_CALL(Concurrency, AtomicU32, FetchAdd,
              (&gOnceCount, 1U,
               MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST)));
}

typedef struct SyncSharedCtx {
  MODULE_TYPE(Concurrency, Mutex) mutex;
  MODULE_TYPE(Concurrency, Condition) cond;
  MODULE_TYPE(Concurrency, RWLock) rwlock;
  MODULE_TYPE(Concurrency, Semaphore) sem;
  MODULE_TYPE(Concurrency, Barrier) barrier;
  MODULE_TYPE(Concurrency, Latch) latch;
  MODULE_TYPE(Concurrency, SpinLock) spinlock;
  MODULE_TYPE(Concurrency, Once) once;
  int sharedCounter;
  bool signaled;
  int barrierPhase1;
  int barrierPhase2;
  MODULE_TYPE(Concurrency, AtomicU32) barrierLeaders;
} SyncSharedCtx;

static void MutexAndOnceWorker(void *context) {
  SyncSharedCtx *ctx = (SyncSharedCtx *)context;
  assert(MODULE_CALL(Concurrency, Once, Call,
                     (&ctx->once, OnceIncrementCallback)) ==
         STATUS_CONST(SUCCESS));
  for (int i = 0; i < 1000; ++i) {
    assert(MODULE_CALL(Concurrency, Mutex, Lock, (&ctx->mutex)) ==
           STATUS_CONST(SUCCESS));
    ++ctx->sharedCounter;
    assert(MODULE_CALL(Concurrency, Mutex, Unlock, (&ctx->mutex)) ==
           STATUS_CONST(SUCCESS));
  }
}

static void ConditionProducer(void *context) {
  SyncSharedCtx *ctx = (SyncSharedCtx *)context;
  assert(MODULE_CALL(Concurrency, Mutex, Lock, (&ctx->mutex)) ==
         STATUS_CONST(SUCCESS));
  ctx->signaled = true;
  assert(MODULE_CALL(Concurrency, Condition, NotifyOne, (&ctx->cond)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Mutex, Unlock, (&ctx->mutex)) ==
         STATUS_CONST(SUCCESS));
}

static void BarrierWorker(void *context) {
  SyncSharedCtx *ctx = (SyncSharedCtx *)context;
  assert(MODULE_CALL(Concurrency, Mutex, Lock, (&ctx->mutex)) ==
         STATUS_CONST(SUCCESS));
  ++ctx->barrierPhase1;
  assert(MODULE_CALL(Concurrency, Mutex, Unlock, (&ctx->mutex)) ==
         STATUS_CONST(SUCCESS));

  bool isLeader = false;
  assert(MODULE_CALL(Concurrency, Barrier, WaitEx,
                     (&ctx->barrier, &isLeader)) == STATUS_CONST(SUCCESS));
  if (isLeader) {
    MODULE_CALL(Concurrency, AtomicU32, FetchAdd,
                (&ctx->barrierLeaders, 1U,
                 MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST)));
  }

  assert(MODULE_CALL(Concurrency, Mutex, Lock, (&ctx->mutex)) ==
         STATUS_CONST(SUCCESS));
  assert(ctx->barrierPhase1 == 3);
  ++ctx->barrierPhase2;
  assert(MODULE_CALL(Concurrency, Mutex, Unlock, (&ctx->mutex)) ==
         STATUS_CONST(SUCCESS));

  isLeader = false;
  assert(MODULE_CALL(Concurrency, Barrier, WaitEx,
                     (&ctx->barrier, &isLeader)) == STATUS_CONST(SUCCESS));
  if (isLeader) {
    MODULE_CALL(Concurrency, AtomicU32, FetchAdd,
                (&ctx->barrierLeaders, 1U,
                 MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST)));
  }
}

static void SpinLockWorker(void *context) {
  SyncSharedCtx *ctx = (SyncSharedCtx *)context;
  for (int i = 0; i < 500; ++i) {
    assert(MODULE_CALL(Concurrency, SpinLock, Lock, (&ctx->spinlock)) ==
           STATUS_CONST(SUCCESS));
    ++ctx->sharedCounter;
    assert(MODULE_CALL(Concurrency, SpinLock, Unlock, (&ctx->spinlock)) ==
           STATUS_CONST(SUCCESS));
  }
}

static void LatchWorker(void *context) {
  SyncSharedCtx *ctx = (SyncSharedCtx *)context;
  assert(MODULE_CALL(Concurrency, Latch, CountDown, (&ctx->latch)) ==
         STATUS_CONST(SUCCESS));
}

static void TestSynchronization(void) {
  SyncSharedCtx ctx;
  ctx.once = (MODULE_TYPE(Concurrency, Once))CONCURRENCY_ONCE_INIT;
  ctx.sharedCounter = 0;
  ctx.signaled = false;
  ctx.barrierPhase1 = 0;
  ctx.barrierPhase2 = 0;
  ctx.barrierLeaders = (MODULE_TYPE(Concurrency, AtomicU32)){ .value = 0U };

  assert(MODULE_CALL(Concurrency, Mutex, Create, (&ctx.mutex)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Condition, Create, (&ctx.cond)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, RWLock, Create, (&ctx.rwlock)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Semaphore, Create, (&ctx.sem, 1U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Barrier, Create, (&ctx.barrier, 3U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Latch, Create, (&ctx.latch, 2U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, SpinLock, Create, (&ctx.spinlock)) ==
         STATUS_CONST(SUCCESS));

  /* Mutex TryLock */
  bool acquired = false;
  assert(MODULE_CALL(Concurrency, Mutex, TryLock, (&ctx.mutex, &acquired)) ==
         STATUS_CONST(SUCCESS));
  assert(acquired);
  assert(MODULE_CALL(Concurrency, Mutex, Unlock, (&ctx.mutex)) ==
         STATUS_CONST(SUCCESS));

  /* RWLock */
  assert(MODULE_CALL(Concurrency, RWLock, ReadLock, (&ctx.rwlock)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, RWLock, TryReadLock, (&ctx.rwlock, &acquired)) ==
         STATUS_CONST(SUCCESS));
  assert(acquired);
  assert(MODULE_CALL(Concurrency, RWLock, ReadUnlock, (&ctx.rwlock)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, RWLock, ReadUnlock, (&ctx.rwlock)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, RWLock, TryWriteLock,
                     (&ctx.rwlock, &acquired)) == STATUS_CONST(SUCCESS));
  assert(acquired);
  assert(MODULE_CALL(Concurrency, RWLock, WriteUnlock, (&ctx.rwlock)) ==
         STATUS_CONST(SUCCESS));

  /* Semaphore + WaitFor timeout */
  assert(MODULE_CALL(Concurrency, Semaphore, TryWait, (&ctx.sem, &acquired)) ==
         STATUS_CONST(SUCCESS));
  assert(acquired);
  assert(MODULE_CALL(Concurrency, Semaphore, TryWait, (&ctx.sem, &acquired)) ==
         STATUS_CONST(SUCCESS));
  assert(!acquired);
  assert(MODULE_CALL(Concurrency, Semaphore, WaitFor,
                     (&ctx.sem, (MODULE_TYPE(Chrono, Span)){ .nanoseconds = 1000000LL })) ==
         STATUS_CONST(TIMEOUT));
  assert(MODULE_CALL(Concurrency, Semaphore, Post, (&ctx.sem)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Semaphore, Wait, (&ctx.sem)) ==
         STATUS_CONST(SUCCESS));

  /* Condition WaitFor timeout */
  assert(MODULE_CALL(Concurrency, Mutex, Lock, (&ctx.mutex)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Condition, WaitFor,
                     (&ctx.cond, &ctx.mutex,
                      (MODULE_TYPE(Chrono, Span)){ .nanoseconds = 1000000LL })) ==
         STATUS_CONST(TIMEOUT));
  assert(MODULE_CALL(Concurrency, Mutex, Unlock, (&ctx.mutex)) ==
         STATUS_CONST(SUCCESS));

  /* SpinLock */
  assert(!MODULE_CALL(Concurrency, SpinLock, IsLocked, (&ctx.spinlock)));
  assert(MODULE_CALL(Concurrency, SpinLock, TryLock,
                     (&ctx.spinlock, &acquired)) == STATUS_CONST(SUCCESS));
  assert(acquired);
  assert(MODULE_CALL(Concurrency, SpinLock, IsLocked, (&ctx.spinlock)));
  assert(MODULE_CALL(Concurrency, SpinLock, TryLock,
                     (&ctx.spinlock, &acquired)) == STATUS_CONST(SUCCESS));
  assert(!acquired);
  assert(MODULE_CALL(Concurrency, SpinLock, Unlock, (&ctx.spinlock)) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Concurrency, SpinLock, IsLocked, (&ctx.spinlock)));

  ctx.sharedCounter = 0;
  MODULE_TYPE(Concurrency, Thread) spinThreads[2];
  for (size_t i = 0U; i < 2U; ++i) {
    assert(MODULE_CALL(Concurrency, Thread, Create,
                       (&spinThreads[i],
                        DELEGATE_FUNC(ConcurrencyThreadEntry_Bind)(
                            SpinLockWorker, &ctx))) ==
           STATUS_CONST(SUCCESS));
  }
  for (size_t i = 0U; i < 2U; ++i) {
    assert(MODULE_CALL(Concurrency, Thread, Join, (&spinThreads[i])) ==
           STATUS_CONST(SUCCESS));
  }
  assert(ctx.sharedCounter == 1000);
  ctx.sharedCounter = 0;

  /* Mutex + Once across 4 threads */
  MODULE_TYPE(Concurrency, AtomicU32) zero = { .value = 0U };
  gOnceCount = zero;
  MODULE_TYPE(Concurrency, Thread) workers[4];
  for (size_t i = 0U; i < 4U; ++i) {
    assert(MODULE_CALL(Concurrency, Thread, Create,
                       (&workers[i],
                        DELEGATE_FUNC(ConcurrencyThreadEntry_Bind)(
                            MutexAndOnceWorker, &ctx))) ==
           STATUS_CONST(SUCCESS));
  }
  for (size_t i = 0U; i < 4U; ++i) {
    assert(MODULE_CALL(Concurrency, Thread, Join, (&workers[i])) ==
           STATUS_CONST(SUCCESS));
  }
  assert(ctx.sharedCounter == 4000);
  assert(MODULE_CALL(Concurrency, AtomicU32, Load,
                     (&gOnceCount,
                      MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST))) == 1U);

  /* Condition variable */
  MODULE_TYPE(Concurrency, Thread) producer;
  assert(MODULE_CALL(Concurrency, Thread, Create,
                     (&producer, DELEGATE_FUNC(ConcurrencyThreadEntry_Bind)(
                                     ConditionProducer, &ctx))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Mutex, Lock, (&ctx.mutex)) ==
         STATUS_CONST(SUCCESS));
  while (!ctx.signaled) {
    assert(MODULE_CALL(Concurrency, Condition, Wait,
                       (&ctx.cond, &ctx.mutex)) == STATUS_CONST(SUCCESS));
  }
  assert(MODULE_CALL(Concurrency, Mutex, Unlock, (&ctx.mutex)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Thread, Join, (&producer)) ==
         STATUS_CONST(SUCCESS));

  /* Barrier (two generations) */
  MODULE_TYPE(Concurrency, Thread) bThreads[2];
  for (size_t i = 0U; i < 2U; ++i) {
    assert(MODULE_CALL(Concurrency, Thread, Create,
                       (&bThreads[i],
                        DELEGATE_FUNC(ConcurrencyThreadEntry_Bind)(
                            BarrierWorker, &ctx))) ==
           STATUS_CONST(SUCCESS));
  }
  BarrierWorker(&ctx);
  for (size_t i = 0U; i < 2U; ++i) {
    assert(MODULE_CALL(Concurrency, Thread, Join, (&bThreads[i])) ==
           STATUS_CONST(SUCCESS));
  }
  assert(ctx.barrierPhase1 == 3);
  assert(ctx.barrierPhase2 == 3);
  assert(MODULE_CALL(Concurrency, AtomicU32, Load,
                     (&ctx.barrierLeaders,
                      MODULE_CONST(Concurrency, MemoryOrder, SEQ_CST))) == 2U);

  /* Latch */
  bool latchReady = true;
  assert(MODULE_CALL(Concurrency, Latch, Count, (&ctx.latch)) == 2U);
  assert(MODULE_CALL(Concurrency, Latch, TryWait,
                     (&ctx.latch, &latchReady)) == STATUS_CONST(SUCCESS));
  assert(!latchReady);
  assert(MODULE_CALL(Concurrency, Latch, WaitFor,
                     (&ctx.latch, (MODULE_TYPE(Chrono, Span)){ .nanoseconds = 1000000LL })) ==
         STATUS_CONST(TIMEOUT));

  MODULE_TYPE(Concurrency, Thread) latchThreads[2];
  for (size_t i = 0U; i < 2U; ++i) {
    assert(MODULE_CALL(Concurrency, Thread, Create,
                       (&latchThreads[i],
                        DELEGATE_FUNC(ConcurrencyThreadEntry_Bind)(
                            LatchWorker, &ctx))) == STATUS_CONST(SUCCESS));
  }
  assert(MODULE_CALL(Concurrency, Latch, Wait, (&ctx.latch)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Latch, TryWait,
                     (&ctx.latch, &latchReady)) == STATUS_CONST(SUCCESS));
  assert(latchReady);
  for (size_t i = 0U; i < 2U; ++i) {
    assert(MODULE_CALL(Concurrency, Thread, Join, (&latchThreads[i])) ==
           STATUS_CONST(SUCCESS));
  }

  assert(MODULE_CALL(Concurrency, Latch, Destroy, (&ctx.latch)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Barrier, Destroy, (&ctx.barrier)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Semaphore, Destroy, (&ctx.sem)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, RWLock, Destroy, (&ctx.rwlock)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Condition, Destroy, (&ctx.cond)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Mutex, Destroy, (&ctx.mutex)) ==
         STATUS_CONST(SUCCESS));
}

/* ========================================================================== */
/* 6. Future & ThreadPool                                                     */
/* ========================================================================== */

static OPSTATUS ComputeSquareFuture(void **outResult, void *context) {
  intptr_t input = (intptr_t)context;
  if (outResult == NULL) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  *outResult = (void *)(input * input);
  return STATUS_CONST(SUCCESS);
}

static void TestFutureAndThreadPool(void) {
  MODULE_TYPE(Concurrency, Thread) poolThreads[3];
  MODULE_TYPE(Concurrency, Task) poolQueue[8];
  MODULE_TYPE(Concurrency, ThreadPool) pool;

  assert(MODULE_CALL(Concurrency, ThreadPool, Create,
                     (&pool, poolThreads, 3U, poolQueue, 8U)) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Concurrency, Future) futures[5];
  MODULE_TYPE(Concurrency, FutureTask) futureTasks[5];

  for (intptr_t i = 0; i < 5; ++i) {
    assert(MODULE_CALL(Concurrency, Future, Create, (&futures[i])) ==
           STATUS_CONST(SUCCESS));
    assert(!MODULE_CALL(Concurrency, Future, IsReady, (&futures[i])));

    MODULE_TYPE(Concurrency, Task) task;
    assert(MODULE_CALL(Concurrency, FutureTask, Bind,
                       (&futureTasks[i], &futures[i],
                        DELEGATE_FUNC(ConcurrencyFutureWork_Bind)(
                            ComputeSquareFuture, (void *)(i + 2)),
                        &task)) == STATUS_CONST(SUCCESS));

    if ((i % 2) == 0) {
      assert(MODULE_CALL(Concurrency, ThreadPool, Submit, (&pool, task)) ==
             STATUS_CONST(SUCCESS));
    } else {
      bool submitted = false;
      assert(MODULE_CALL(Concurrency, ThreadPool, TrySubmit,
                         (&pool, task, &submitted)) == STATUS_CONST(SUCCESS));
      assert(submitted);
    }
  }

  for (intptr_t i = 0; i < 5; ++i) {
    void *result = NULL;
    OPSTATUS workStatus = STATUS_CONST(GENERIC_ERROR);
    assert(MODULE_CALL(Concurrency, Future, Wait, (&futures[i])) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Concurrency, Future, IsReady, (&futures[i])));
    assert(MODULE_CALL(Concurrency, Future, Get,
                       (&futures[i], &result, &workStatus)) ==
           STATUS_CONST(SUCCESS));
    assert(workStatus == STATUS_CONST(SUCCESS));
    assert((intptr_t)result == (i + 2) * (i + 2));
    assert(MODULE_CALL(Concurrency, Future, Destroy, (&futures[i])) ==
           STATUS_CONST(SUCCESS));
  }

  MODULE_TYPE(Concurrency, Future) timeoutFuture;
  assert(MODULE_CALL(Concurrency, Future, Create, (&timeoutFuture)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Future, WaitFor,
                     (&timeoutFuture,
                      (MODULE_TYPE(Chrono, Span)){ .nanoseconds = 1000000LL })) ==
         STATUS_CONST(TIMEOUT));
  assert(MODULE_CALL(Concurrency, Future, Complete,
                     (&timeoutFuture, (void *)(intptr_t)77,
                      STATUS_CONST(SUCCESS))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Future, IsReady, (&timeoutFuture)));
  assert(MODULE_CALL(Concurrency, Future, Get,
                     (&timeoutFuture, NULL, NULL)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Future, Destroy, (&timeoutFuture)) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Concurrency, Executor) poolExec =
      MODULE_CALL(Concurrency, ThreadPool, AsExecutor, (&pool));
  MODULE_TYPE(Concurrency, Future) execFuture;
  MODULE_TYPE(Concurrency, FutureTask) execFutureTask;
  assert(MODULE_CALL(Concurrency, Future, Create, (&execFuture)) ==
         STATUS_CONST(SUCCESS));
  MODULE_TYPE(Concurrency, Task) execTask;
  assert(MODULE_CALL(Concurrency, FutureTask, Bind,
                     (&execFutureTask, &execFuture,
                      DELEGATE_FUNC(ConcurrencyFutureWork_Bind)(
                          ComputeSquareFuture, (void *)(intptr_t)9),
                      &execTask)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, Executor, Submit, (&poolExec, execTask)) ==
         STATUS_CONST(SUCCESS));
  void *execResult = NULL;
  assert(MODULE_CALL(Concurrency, Future, Get,
                     (&execFuture, &execResult, NULL)) == STATUS_CONST(SUCCESS));
  assert((intptr_t)execResult == 81);
  assert(MODULE_CALL(Concurrency, Future, Destroy, (&execFuture)) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Concurrency, ThreadPool, Shutdown, (&pool)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Concurrency, ThreadPool, Destroy, (&pool)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  TestAtomics();
  TestCoroutines();
  TestTasksAndExecutor();
  TestThreadsAndSleep();
  TestSynchronization();
  TestFutureAndThreadPool();
  printf("Concurrency tests passed!\n");
  return 0;
}
