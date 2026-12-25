#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/Concurrency/Thread/Thread.h"
#include "../../Cosmeron/Modules/IPC/IPC.h"
#include "../../Cosmeron/Modules/Test/Test.h"

#include <string.h>

static void CaseNameValidation(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  TEST_EXPECT_STATUS_OK(ctx, MODULE_IFUNC(IPC, ValidateName)("valid_name-1"));
  TEST_EXPECT_EQ_U64(ctx, MODULE_IFUNC(IPC, ValidateName)("../bad"),
                     STATUS_CONST(INVALID_SEQUENCE));
  TEST_EXPECT_EQ_U64(ctx, MODULE_IFUNC(IPC, ValidateName)(""),
                     STATUS_CONST(INVALID_ARGUMENT));
}

#if OS_POSIX
static void CaseSharedMemory(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  const char *name = "csm_test_shm_01";
  MODULE_TYPE(IPC, SharedMemory) shmA;
  MODULE_TYPE(IPC, SharedMemory) shmB;
  (void)MODULE_FUNC(IPC, SharedMemory, Unlink)(&shmA, name);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(IPC, SharedMemory, Create)(&shmA, name, 256U));
  memcpy(MODULE_FUNC(IPC, SharedMemory, Data)(&shmA), "hello-shm", 9U);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(IPC, SharedMemory, Open)(&shmB, name, 256U));
  TEST_EXPECT_TRUE(
      ctx, memcmp(MODULE_FUNC(IPC, SharedMemory, Data)(&shmB), "hello-shm",
                  9U) == 0);

  MODULE_FUNC(IPC, SharedMemory, Close)(&shmB);
  MODULE_FUNC(IPC, SharedMemory, Close)(&shmA);
  TEST_EXPECT_STATUS_OK(ctx,
                        MODULE_FUNC(IPC, SharedMemory, Unlink)(&shmA, name));
}

static void CaseSemaphore(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  const char *name = "csm_test_sem_01";
  MODULE_TYPE(IPC, NamedSemaphore) semA;
  MODULE_TYPE(IPC, NamedSemaphore) semB;
  (void)MODULE_FUNC(IPC, NamedSemaphore, Unlink)(&semA, name);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(IPC, NamedSemaphore, Create)(&semA, name, 0U));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(IPC, NamedSemaphore, TryWait)(&semA),
                     STATUS_CONST(WOULD_BLOCK));
  MODULE_TYPE(Chrono, Span) shortWait = {10000000};
  TEST_EXPECT_EQ_U64(
      ctx, MODULE_FUNC(IPC, NamedSemaphore, WaitFor)(&semA, shortWait),
      STATUS_CONST(TIMEOUT));

  TEST_EXPECT_STATUS_OK(ctx,
                        MODULE_FUNC(IPC, NamedSemaphore, Open)(&semB, name));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(IPC, NamedSemaphore, Post)(&semB));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(IPC, NamedSemaphore, Wait)(&semA));

  MODULE_FUNC(IPC, NamedSemaphore, Close)(&semB);
  MODULE_FUNC(IPC, NamedSemaphore, Close)(&semA);
  TEST_EXPECT_STATUS_OK(ctx,
                        MODULE_FUNC(IPC, NamedSemaphore, Unlink)(&semA, name));
}

typedef struct {
  MODULE_TYPE(IPC, ChannelListener) *listener;
  bool ok;
} ChannelTestState;

static void ChannelServerThread(void *arg) {
  ChannelTestState *st = (ChannelTestState *)arg;
  MODULE_TYPE(IPC, Channel) srv;
  if (MODULE_FUNC(IPC, ChannelListener, Accept)(st->listener, &srv) !=
      STATUS_CONST(SUCCESS)) {
    return;
  }
  char buf[64];
  size_t got = 0U;
  if (MODULE_FUNC(IPC, Channel, RecvMessage)(&srv, buf, sizeof(buf), &got) ==
          STATUS_CONST(SUCCESS) &&
      got == 4U && memcmp(buf, "ping", 4U) == 0) {
    st->ok = MODULE_FUNC(IPC, Channel, SendMessage)(&srv, "pong", 4U) ==
             STATUS_CONST(SUCCESS);
  }
  MODULE_FUNC(IPC, Channel, Close)(&srv);
}

static void CaseChannel(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  const char *name = "csm_test_chan_01";
  MODULE_TYPE(IPC, ChannelListener) listener;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(IPC, ChannelListener, Listen)(&listener, name));

  ChannelTestState st = {&listener, false};
  MODULE_TYPE(Concurrency, Thread) thr;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Concurrency, Thread, Create)(
               &thr, DELEGATE_FUNC(ConcurrencyThreadEntry_Bind)(
                         ChannelServerThread, &st)));

  MODULE_TYPE(IPC, Channel) cli;
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(IPC, Channel, Connect)(&cli, name));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(IPC, Channel, SendMessage)(&cli, "ping", 4U));
  char reply[64];
  size_t rlen = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(IPC, Channel, RecvMessage)(&cli, reply, sizeof(reply),
                                                  &rlen));
  TEST_EXPECT_EQ_U64(ctx, rlen, 4U);
  TEST_EXPECT_TRUE(ctx, memcmp(reply, "pong", 4U) == 0);
  MODULE_FUNC(IPC, Channel, Close)(&cli);

  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Concurrency, Thread, Join)(&thr));
  TEST_EXPECT_TRUE(ctx, st.ok);
  MODULE_FUNC(IPC, ChannelListener, Close)(&listener);
}
#endif

int main(void) {
  MODULE_TYPE(Test, Suite) suite;
  memset(&suite, 0, sizeof(suite));
  if (MODULE_FUNC(Test, Suite, Create)(&suite, "IPC") !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "NameValidation",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseNameValidation, NULL));
#if OS_POSIX
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "SharedMemory",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseSharedMemory, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "Semaphore",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseSemaphore, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "Channel", DELEGATE_FUNC(TestCaseFn_Bind)(CaseChannel, NULL));
#endif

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
  return (st == STATUS_CONST(SUCCESS) && summary.failed == 0U) ? 0 : 1;
}
