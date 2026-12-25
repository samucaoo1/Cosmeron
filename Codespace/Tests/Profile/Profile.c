#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/Profile/Profile.h"
#include "../../Cosmeron/Modules/Test/Test.h"

#include <string.h>

static void CaseTraceAndJson(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  MODULE_TYPE(Profile, Tracer) tracer;
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Profile, Tracer, Create)(&tracer, 32U));

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Tracer, BeginZone)(&tracer, "Outer", "work"));
  PROFILE_ZONE(&tracer, "Inner", "work") {
    TEST_EXPECT_STATUS_OK(
        ctx, MODULE_FUNC(Profile, Tracer, Instant)(&tracer, "Mark", "event"));
  }
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Tracer, RecordCounter)(&tracer, "fps", 60.0));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Tracer, EndZone)(&tracer, "Outer", "work"));

  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Profile, Tracer, EventCount)(&tracer),
                     5U);

  char json[4096];
  size_t written = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Tracer, ExportChromeJson)(&tracer, json,
                                                          sizeof(json),
                                                          &written));
  TEST_EXPECT_TRUE(ctx, written > 0U);
  TEST_EXPECT_TRUE(ctx, strstr(json, "\"traceEvents\":[") != NULL);
  TEST_EXPECT_TRUE(ctx, strstr(json, "\"name\":\"Inner\"") != NULL);
  TEST_EXPECT_TRUE(ctx, strstr(json, "\"ph\":\"X\"") != NULL);
  TEST_EXPECT_TRUE(ctx, strstr(json, "\"ph\":\"C\"") != NULL);

  uint8_t streamBuf[4096];
  MODULE_TYPE(Memory, Stream) stream;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Memory, Stream, InitWrite)(&stream, streamBuf,
                                                  sizeof(streamBuf)));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Tracer, ExportChromeJsonToStream)(&tracer,
                                                                  &stream));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Memory, Stream, Position)(&stream),
                     written);

  MODULE_FUNC(Profile, Tracer, Destroy)(&tracer);
}

static void CaseMetricsAndRegistry(MODULE_TYPE(Test, Context) *ctx,
                                   void *context) {
  (void)context;
  MODULE_TYPE(Profile, Counter) reqs;
  MODULE_TYPE(Profile, Gauge) active;
  MODULE_TYPE(Profile, Histogram) lat;
  MODULE_TYPE(Profile, Registry) reg;

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Counter, Create)(&reqs, "requests"));
  MODULE_FUNC(Profile, Counter, Increment)(&reqs);
  MODULE_FUNC(Profile, Counter, Add)(&reqs, 4ULL);
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Profile, Counter, Value)(&reqs), 5U);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Gauge, Create)(&active, "active"));
  MODULE_FUNC(Profile, Gauge, Set)(&active, 10LL);
  MODULE_FUNC(Profile, Gauge, Decrement)(&active);
  MODULE_FUNC(Profile, Gauge, Increment)(&active);
  TEST_EXPECT_EQ_I64(ctx, MODULE_FUNC(Profile, Gauge, Value)(&active), 10LL);

  const double bounds[] = {1.0, 5.0, 10.0, 50.0};
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Histogram, Create)(&lat, "latency_ms", bounds,
                                                   4U));
  MODULE_FUNC(Profile, Histogram, Observe)(&lat, 0.5);
  MODULE_FUNC(Profile, Histogram, Observe)(&lat, 3.0);
  MODULE_FUNC(Profile, Histogram, Observe)(&lat, 8.0);
  MODULE_FUNC(Profile, Histogram, Observe)(&lat, 25.0);
  MODULE_FUNC(Profile, Histogram, Observe)(&lat, 100.0);

  MODULE_TYPE(Profile, HistogramSnapshot) snap;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Histogram, Snapshot)(&lat, &snap));
  TEST_EXPECT_EQ_U64(ctx, snap.count, 5U);
  double p50 = 0.0;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Histogram, Quantile)(&lat, 0.50, &p50));
  TEST_EXPECT_TRUE(ctx, p50 == 10.0);

  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Profile, Registry, Create)(&reg, 8U));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Registry, RegisterCounter)(&reg, &reqs));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Registry, RegisterGauge)(&reg, &active));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Registry, RegisterHistogram)(&reg, &lat));

  char out[1024];
  size_t w = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Profile, Registry, ExportJson)(&reg, out, sizeof(out),
                                                      &w));
  TEST_EXPECT_TRUE(ctx, strstr(out, "\"requests\":5") != NULL);
  TEST_EXPECT_TRUE(ctx, strstr(out, "\"active\":10") != NULL);
  TEST_EXPECT_TRUE(ctx, strstr(out, "\"latency_ms\":{\"count\":5") != NULL);

  MODULE_FUNC(Profile, Registry, Destroy)(&reg);
  MODULE_FUNC(Profile, Histogram, Destroy)(&lat);
  MODULE_FUNC(Profile, Gauge, Destroy)(&active);
  MODULE_FUNC(Profile, Counter, Destroy)(&reqs);
}

int main(void) {
  MODULE_TYPE(Test, Suite) suite;
  memset(&suite, 0, sizeof(suite));
  if (MODULE_FUNC(Test, Suite, Create)(&suite, "Profile") !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "TraceAndJson",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseTraceAndJson, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "MetricsAndRegistry",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseMetricsAndRegistry, NULL));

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
