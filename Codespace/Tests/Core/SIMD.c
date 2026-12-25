#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Core/SIMD/SIMD.h"
#include "../../Cosmeron/Modules/Test/Test.h"

#include <math.h>
#include <string.h>

static void CaseF32x4AndF32x8(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  MODULE_TYPE(SIMD, F32x4) a = MODULE_FUNC(SIMD, F32x4, Set)(1.0f, 2.0f, 3.0f, 4.0f);
  MODULE_TYPE(SIMD, F32x4) b = MODULE_FUNC(SIMD, F32x4, Set)(5.0f, 6.0f, 7.0f, 8.0f);
  MODULE_TYPE(SIMD, F32x4) c = MODULE_FUNC(SIMD, F32x4, Splat)(1.0f);
  float dot = MODULE_FUNC(SIMD, F32x4, Dot)(a, b);
  TEST_EXPECT_TRUE(ctx, fabsf(dot - 70.0f) < 1e-4f);

  float out[4];
  MODULE_FUNC(SIMD, F32x4, Store)(out, MODULE_FUNC(SIMD, F32x4, Fma)(a, b, c));
  TEST_EXPECT_TRUE(ctx, fabsf(out[0] - 6.0f) < 1e-4f);
  TEST_EXPECT_TRUE(ctx, fabsf(out[3] - 33.0f) < 1e-4f);

  MODULE_FUNC(SIMD, F32x4, Store)(
      out, MODULE_FUNC(SIMD, F32x4, Sqrt)(MODULE_FUNC(SIMD, F32x4, Splat)(9.0f)));
  TEST_EXPECT_TRUE(ctx, fabsf(out[2] - 3.0f) < 1e-4f);

  const float v8a[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  const float v8b[8] = {2, 2, 2, 2, 2, 2, 2, 2};
  float sum8 = MODULE_FUNC(SIMD, F32x8, HorizontalSum)(
      MODULE_FUNC(SIMD, F32x8, Mul)(MODULE_FUNC(SIMD, F32x8, Load)(v8a),
                                    MODULE_FUNC(SIMD, F32x8, Load)(v8b)));
  TEST_EXPECT_TRUE(ctx, fabsf(sum8 - 72.0f) < 1e-4f);
}

static void CaseI32x4AndU8x16(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  MODULE_TYPE(SIMD, I32x4) a = MODULE_FUNC(SIMD, I32x4, Set)(1, 5, -3, 10);
  MODULE_TYPE(SIMD, I32x4) b = MODULE_FUNC(SIMD, I32x4, Set)(4, 2, 0, 10);
  int32_t out[4];
  MODULE_FUNC(SIMD, I32x4, Store)(out, MODULE_FUNC(SIMD, I32x4, Min)(a, b));
  TEST_EXPECT_EQ_I64(ctx, out[0], 1);
  TEST_EXPECT_EQ_I64(ctx, out[1], 2);
  TEST_EXPECT_EQ_I64(ctx, out[2], -3);
  TEST_EXPECT_EQ_I64(ctx, out[3], 10);

  MODULE_TYPE(SIMD, U8x16) u1 = MODULE_FUNC(SIMD, U8x16, Splat)(200U);
  MODULE_TYPE(SIMD, U8x16) u2 = MODULE_FUNC(SIMD, U8x16, Splat)(100U);
  uint8_t uout[16];
  MODULE_FUNC(SIMD, U8x16, Store)(uout, MODULE_FUNC(SIMD, U8x16, AddSat)(u1, u2));
  TEST_EXPECT_EQ_U64(ctx, uout[0], 255U);

  const char *hay = "0123456789abcdefXYZ";
  int pos = MODULE_FUNC(SIMD, U8x16, FindByte)((const uint8_t *)hay, strlen(hay),
                                               'Y');
  TEST_EXPECT_EQ_I64(ctx, pos, 17);
  TEST_EXPECT_EQ_I64(ctx, MODULE_FUNC(SIMD, U8x16, FindByte)(
                              (const uint8_t *)hay, strlen(hay), '?'),
                     -1);
}

int main(void) {
  MODULE_TYPE(Test, Suite) suite;
  memset(&suite, 0, sizeof(suite));
  if (MODULE_FUNC(Test, Suite, Create)(&suite, "SIMD") !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "F32x4AndF32x8",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseF32x4AndF32x8, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "I32x4AndU8x16",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseI32x4AndU8x16, NULL));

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
