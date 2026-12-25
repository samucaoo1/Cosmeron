#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/Test/Test.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int gBeforeCount = 0;
static int gAfterCount = 0;

static void HookBefore(void *context) {
  (void)context;
  gBeforeCount++;
}

static void HookAfter(void *context) {
  (void)context;
  gAfterCount++;
}

static void CaseAssertionsPass(MODULE_TYPE(Test, Context) *ctx,
                               void *context) {
  (void)context;
  int x = 42;
  TEST_EXPECT_TRUE(ctx, x == 42);
  TEST_EXPECT_FALSE(ctx, x == 0);
  TEST_EXPECT_NULL(ctx, NULL);
  TEST_EXPECT_NOT_NULL(ctx, &x);
  TEST_EXPECT_STATUS_OK(ctx, STATUS_CONST(SUCCESS));
  TEST_EXPECT_STATUS_EQ(ctx, STATUS_CONST(NOT_FOUND), STATUS_CONST(NOT_FOUND));
  TEST_EXPECT_CMP_EQ(ctx, COMPARISON_CONST(EQUAL), COMPARISON_CONST(EQUAL));

  MODULE_TYPE(Text, View8) v1 =
      MODULE_FUNC(Text, View8, FromCStr)("hello cosmeron");
  MODULE_TYPE(Text, View8) v2 =
      MODULE_FUNC(Text, View8, FromCStr)("hello cosmeron");
  MODULE_TYPE(Text, View8) sub = MODULE_FUNC(Text, View8, FromCStr)("cosmeron");
  TEST_EXPECT_VIEW8_EQ(ctx, v1, v2);
  TEST_EXPECT_VIEW8_CONTAINS(ctx, v1, sub);

  TEST_EXPECT_EQ_I64(ctx, -10, -10);
  TEST_EXPECT_NE_I64(ctx, -10, 10);
  TEST_EXPECT_LT_I64(ctx, 1, 2);
  TEST_EXPECT_LE_I64(ctx, 2, 2);
  TEST_EXPECT_GT_I64(ctx, 5, 3);
  TEST_EXPECT_GE_I64(ctx, 5, 5);

  TEST_EXPECT_EQ_U64(ctx, 100U, 100U);
  TEST_EXPECT_NE_U64(ctx, 100U, 200U);
  TEST_EXPECT_LT_U64(ctx, 1U, 2U);
  TEST_EXPECT_LE_U64(ctx, 2U, 2U);
  TEST_EXPECT_GT_U64(ctx, 9U, 3U);
  TEST_EXPECT_GE_U64(ctx, 9U, 9U);

  TEST_EXPECT_NEAR_F64(ctx, 3.14159, 3.14160, 0.001);
  TEST_EXPECT_STR_EQ(ctx, "cosmeron", "cosmeron");
  TEST_EXPECT_STR_NE(ctx, "alpha", "beta");

  const uint8_t a[4] = {1U, 2U, 3U, 4U};
  const uint8_t b[4] = {1U, 2U, 3U, 4U};
  TEST_EXPECT_MEM_EQ(ctx, a, b, sizeof(a));

  TEST_ASSERT_TRUE(ctx, true);
  TEST_ASSERT_EQ_I64(ctx, 7, 7);
}

static void CaseIntentionalFail(MODULE_TYPE(Test, Context) *ctx,
                                void *context) {
  (void)context;
  TEST_ASSERT_EQ_I64(ctx, 1, 2);
  /* Must never be reached */
  TEST_EXPECT_TRUE(ctx, false);
}

static void CaseSkipped(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)ctx;
  (void)context;
}

static void BenchSumLoop(MODULE_TYPE(Test, BenchState) *state, void *context) {
  (void)context;
  volatile uint64_t acc = 0U;
  size_t iters = MODULE_FUNC(Test, BenchState, Iterations)(state);
  for (size_t i = 0U; i < iters; ++i) {
    acc += (uint64_t)i;
  }
  MODULE_FUNC(Test, Benchmark, DoNotOptimize)((const void *)&acc);
  MODULE_FUNC(Test, BenchState, SetBytesProcessed)(state,
                                                   (uint64_t)iters * 8U);
}

static bool PropAddCommutative(MODULE_TYPE(Test, Context) *ctx,
                               MODULE_TYPE(Test, Gen) *gen, void *context) {
  (void)context;
  uint64_t a = MODULE_FUNC(Test, Gen, EdgeU64)(gen);
  uint64_t b = MODULE_FUNC(Test, Gen, EdgeU64)(gen);
  return MODULE_FUNC(Test, Assert, EqU64)(ctx, __FILE__, (uint32_t)__LINE__,
                                          "a + b == b + a", a + b, b + a);
}

static bool PropAlwaysFailsOn10(MODULE_TYPE(Test, Context) *ctx,
                                MODULE_TYPE(Test, Gen) *gen, void *context) {
  int *counter = (int *)context;
  (void)gen;
  int current = (*counter)++;
  return MODULE_FUNC(Test, Assert, LtI64)(ctx, __FILE__, (uint32_t)__LINE__,
                                          "current < 10", current, 10);
}

static void TestIsolatedAssert(void) {
  MODULE_TYPE(Test, Context) ctx;
  memset(&ctx, 0, sizeof(ctx));
  MODULE_FUNC(Test, Context, Init)(&ctx);
  MODULE_FUNC(Test, Context, Reset)(&ctx, "iso", "fail", false);

  TEST_EXPECT_STATUS_OK(&ctx, STATUS_CONST(NOT_FOUND));
  assert(MODULE_FUNC(Test, Context, HasFailed)(&ctx));
  assert(MODULE_FUNC(Test, Context, FailureCount)(&ctx) == 1U);
  assert(strstr(ctx.firstFailure.message, "NOT_FOUND") != NULL);

  const uint8_t x[3] = {1U, 2U, 3U};
  const uint8_t y[3] = {1U, 9U, 3U};
  TEST_EXPECT_MEM_EQ(&ctx, x, y, sizeof(x));
  assert(MODULE_FUNC(Test, Context, FailureCount)(&ctx) == 2U);
}

static void TestSuiteAndRunnerFormats(void) {
  MODULE_TYPE(Test, Suite) suite;
  memset(&suite, 0, sizeof(suite));
  MODULE_FUNC(Test, Suite, Init)(&suite);
  assert(MODULE_FUNC(Test, Suite, Create)(&suite, "CoreSuite") ==
         STATUS_CONST(SUCCESS));
  MODULE_FUNC(Test, Suite, SetBeforeEach)(
      &suite, DELEGATE_FUNC(TestHookFn_Bind)(HookBefore, NULL));
  MODULE_FUNC(Test, Suite, SetAfterEach)(
      &suite, DELEGATE_FUNC(TestHookFn_Bind)(HookAfter, NULL));

  assert(MODULE_FUNC(Test, Suite, AddCase)(
             &suite, "AssertionsPass",
             DELEGATE_FUNC(TestCaseFn_Bind)(CaseAssertionsPass, NULL)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Test, Suite, AddSkippedCase)(
             &suite, "SkippedOne",
             DELEGATE_FUNC(TestCaseFn_Bind)(CaseSkipped, NULL),
             "not needed") == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Test, Suite, AddCase)(
             &suite, "IntentionalFail",
             DELEGATE_FUNC(TestCaseFn_Bind)(CaseIntentionalFail, NULL)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Test, Suite, Count)(&suite) == 3U);

  MODULE_TYPE(Test, Runner) runner;
  memset(&runner, 0, sizeof(runner));
  MODULE_FUNC(Test, Runner, Init)(&runner);
  assert(MODULE_FUNC(Test, Runner, Create)(&runner) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Test, Runner, AddSuite)(&runner, &suite) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Test, Runner, Count)(&runner) == 3U);

  /* ParseArgs test */
  const char *fakeArgv[] = {"prog", "--filter=AssertionsPass", "--format=json",
                            "--fail-fast", "--quiet"};
  MODULE_TYPE(Test, RunnerOptions) opts;
  assert(MODULE_FUNC(Test, Runner, ParseArgs)(&runner, 5, fakeArgv, &opts) ==
         STATUS_CONST(SUCCESS));
  assert(opts.format == MODULE_CONST(Test, OutputFormat, JSON));
  assert(opts.failFast);
  assert(opts.quiet);
  assert(strcmp(opts.filter, "AssertionsPass") == 0);

  /* Filtered run (should pass 100%) */
  FILE *sink = tmpfile();
  assert(sink != NULL);
  opts.output = sink;
  MODULE_TYPE(Test, RunSummary) summary;
  gBeforeCount = 0;
  gAfterCount = 0;
  assert(MODULE_FUNC(Test, Runner, Run)(&runner, &opts, &summary) ==
         STATUS_CONST(SUCCESS));
  assert(summary.total == 1U && summary.passed == 1U && summary.failed == 0U);
  assert(gBeforeCount == 1 && gAfterCount == 1);

  /* Verify JSON output contains "cases" and "summary" */
  rewind(sink);
  char outBuf[4096];
  size_t nread = fread(outBuf, 1U, sizeof(outBuf) - 1U, sink);
  outBuf[nread] = '\0';
  assert(strstr(outBuf, "\"cases\":[") != NULL);
  assert(strstr(outBuf, "\"summary\":{") != NULL);
  (void)fclose(sink);

  /* TAP format with pass + skip + fail */
  sink = tmpfile();
  assert(sink != NULL);
  memset(&opts, 0, sizeof(opts));
  opts.format = MODULE_CONST(Test, OutputFormat, TAP);
  opts.output = sink;
  assert(MODULE_FUNC(Test, Runner, Run)(&runner, &opts, &summary) ==
         STATUS_CONST(GENERIC_ERROR));
  assert(summary.total == 3U && summary.passed == 1U && summary.skipped == 1U &&
         summary.failed == 1U);
  rewind(sink);
  nread = fread(outBuf, 1U, sizeof(outBuf) - 1U, sink);
  outBuf[nread] = '\0';
  assert(strstr(outBuf, "TAP version 14") != NULL);
  assert(strstr(outBuf, "1..3") != NULL);
  assert(strstr(outBuf, "# SKIP not needed") != NULL);
  assert(strstr(outBuf, "not ok 3 - CoreSuite.IntentionalFail") != NULL);
  (void)fclose(sink);

  /* PLAIN format */
  sink = tmpfile();
  assert(sink != NULL);
  memset(&opts, 0, sizeof(opts));
  opts.format = MODULE_CONST(Test, OutputFormat, PLAIN);
  opts.output = sink;
  assert(MODULE_FUNC(Test, Runner, Run)(&runner, &opts, &summary) ==
         STATUS_CONST(GENERIC_ERROR));
  (void)fclose(sink);

  /* PRETTY format */
  sink = tmpfile();
  assert(sink != NULL);
  memset(&opts, 0, sizeof(opts));
  opts.format = MODULE_CONST(Test, OutputFormat, PRETTY);
  opts.useColor = true;
  opts.output = sink;
  assert(MODULE_FUNC(Test, Runner, Run)(&runner, &opts, &summary) ==
         STATUS_CONST(GENERIC_ERROR));
  (void)fclose(sink);

  MODULE_FUNC(Test, Runner, Destroy)(&runner);
  MODULE_FUNC(Test, Suite, Destroy)(&suite);
}

static void TestBenchmark(void) {
  MODULE_TYPE(Test, BenchOptions) bopts;
  memset(&bopts, 0, sizeof(bopts));
  bopts.warmupMs = 5U;
  bopts.minTimeMs = 5U;
  bopts.minIterations = 64U;
  bopts.samples = 5U;

  MODULE_TYPE(Test, BenchResult) res;
  memset(&res, 0, sizeof(res));
  assert(MODULE_FUNC(Test, Benchmark, Run)(
             "SumLoop", DELEGATE_FUNC(TestBenchFn_Bind)(BenchSumLoop, NULL),
             &bopts, &res) == STATUS_CONST(SUCCESS));
  assert(res.iterationsPerSample >= 64U);
  assert(res.samples == 5U);
  assert(res.minNs <= res.medianNs && res.medianNs <= res.maxNs);

  FILE *sink = tmpfile();
  assert(sink != NULL);
  assert(MODULE_FUNC(Test, Benchmark, FormatResult)(
             &res, MODULE_CONST(Test, OutputFormat, PLAIN), sink) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Test, Benchmark, FormatResult)(
             &res, MODULE_CONST(Test, OutputFormat, JSON), sink) ==
         STATUS_CONST(SUCCESS));
  (void)fclose(sink);
}

static void TestProperty(void) {
  /* Deterministic Gen check */
  MODULE_TYPE(Test, Gen) g1;
  MODULE_TYPE(Test, Gen) g2;
  memset(&g1, 0, sizeof(g1));
  memset(&g2, 0, sizeof(g2));
  MODULE_FUNC(Test, Gen, Init)(&g1);
  MODULE_FUNC(Test, Gen, Init)(&g2);
  MODULE_FUNC(Test, Gen, Seed)(&g1, 123456789ULL);
  MODULE_FUNC(Test, Gen, Seed)(&g2, 123456789ULL);
  for (int i = 0; i < 16; ++i) {
    assert(MODULE_FUNC(Test, Gen, U64)(&g1) ==
           MODULE_FUNC(Test, Gen, U64)(&g2));
  }

  /* Range + string generation */
  int64_t r = MODULE_FUNC(Test, Gen, I64Range)(&g1, -50, 50);
  assert(r >= -50 && r <= 50);
  char sbuf[32];
  size_t slen = 0U;
  assert(MODULE_FUNC(Test, Gen, AsciiString)(&g1, sbuf, sizeof(sbuf), 5U, 15U,
                                             &slen) == STATUS_CONST(SUCCESS));
  assert(slen >= 5U && slen <= 15U && sbuf[slen] == '\0');

  /* Passing property */
  MODULE_TYPE(Test, PropertyOptions) popts;
  memset(&popts, 0, sizeof(popts));
  popts.trials = 100U;
  popts.seed = 0xCAFEBABEULL;

  MODULE_TYPE(Test, PropertyResult) pres;
  memset(&pres, 0, sizeof(pres));
  assert(MODULE_FUNC(Test, Property, Check)(
             "AddCommutative",
             DELEGATE_FUNC(TestPropertyFn_Bind)(PropAddCommutative, NULL),
             &popts, &pres) == STATUS_CONST(SUCCESS));
  assert(pres.passed && pres.trialsRun == 100U && pres.seed == 0xCAFEBABEULL);

  /* Failing property */
  int counter = 0;
  assert(MODULE_FUNC(Test, Property, Check)(
             "FailAt10",
             DELEGATE_FUNC(TestPropertyFn_Bind)(PropAlwaysFailsOn10, &counter),
             &popts, &pres) == STATUS_CONST(SUCCESS));
  assert(!pres.passed && pres.failingTrial == 10U && pres.trialsRun == 11U);

  /* CheckInContext */
  MODULE_TYPE(Test, Context) ctx;
  memset(&ctx, 0, sizeof(ctx));
  MODULE_FUNC(Test, Context, Init)(&ctx);
  MODULE_FUNC(Test, Context, Reset)(&ctx, "prop", "ctx", false);
  assert(MODULE_FUNC(Test, Property, CheckInContext)(
             &ctx, "AddCommutative",
             DELEGATE_FUNC(TestPropertyFn_Bind)(PropAddCommutative, NULL),
             &popts) == STATUS_CONST(SUCCESS));
  assert(!MODULE_FUNC(Test, Context, HasFailed)(&ctx));

  /* Shrink helpers */
  assert(MODULE_FUNC(Test, Property, ShrinkI64)(-10) == -5);
  assert(MODULE_FUNC(Test, Property, ShrinkI64)(0) == 0);
  assert(MODULE_FUNC(Test, Property, ShrinkU64)(100U) == 50U);
}

static void TestTempDir(void) {
  MODULE_TYPE(Test, TempDir) tmp;
  memset(&tmp, 0, sizeof(tmp));
  assert(MODULE_FUNC(Test, TempDir, Create)(&tmp, "self_test") ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Test, TempDir, IsCreated)(&tmp));

  const char *root = MODULE_FUNC(Test, TempDir, Path)(&tmp);
  assert(root != NULL && root[0] != '\0');

  bool exists = false;
  assert(MODULE_FUNC(File, Entry, Exists)(root, &exists) ==
             STATUS_CONST(SUCCESS) &&
         exists);

  assert(MODULE_FUNC(Test, TempDir, CreateSubDir)(&tmp, "a/b") ==
         STATUS_CONST(SUCCESS));
  const char payload[] = "hello";
  assert(MODULE_FUNC(Test, TempDir, WriteFile)(&tmp, "a/b/c.txt", payload,
                                               sizeof(payload) - 1U) ==
         STATUS_CONST(SUCCESS));

  char savedRoot[512];
  size_t rootLen = strlen(root);
  assert(rootLen < sizeof(savedRoot));
  memcpy(savedRoot, root, rootLen + 1U);

  char filePath[512];
  size_t req = 0U;
  assert(MODULE_FUNC(Test, TempDir, Join)(&tmp, "a/b/c.txt", filePath,
                                          sizeof(filePath), &req) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(File, Entry, Exists)(filePath, &exists) ==
             STATUS_CONST(SUCCESS) &&
         exists);

  MODULE_FUNC(Test, TempDir, Destroy)(&tmp);
  assert(!MODULE_FUNC(Test, TempDir, IsCreated)(&tmp));
  assert(MODULE_FUNC(File, Entry, Exists)(savedRoot, &exists) ==
             STATUS_CONST(SUCCESS) &&
         !exists);
}

int main(void) {
  TestIsolatedAssert();
  TestSuiteAndRunnerFormats();
  TestBenchmark();
  TestProperty();
  TestTempDir();
  printf("All Test module self-tests passed!\n");
  return 0;
}
