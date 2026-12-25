#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/Math/Math.h"
#include "../../Cosmeron/Modules/Test/Test.h"

#include <math.h>
#include <string.h>

static void CaseLinearAlgebra(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  MODULE_TYPE(Math, Vec3) a = MODULE_FUNC(Math, Vec3, Create)(1.0f, 0.0f, 0.0f);
  MODULE_TYPE(Math, Vec3) b = MODULE_FUNC(Math, Vec3, Create)(0.0f, 1.0f, 0.0f);
  MODULE_TYPE(Math, Vec3) c = MODULE_FUNC(Math, Vec3, Cross)(a, b);
  TEST_EXPECT_TRUE(ctx, fabsf(c.z - 1.0f) < 1e-5f);

  MODULE_TYPE(Math, Vec4) v4 = MODULE_FUNC(Math, Vec4, Create)(1, 2, 3, 4);
  TEST_EXPECT_TRUE(ctx, fabsf(MODULE_FUNC(Math, Vec4, Dot)(v4, v4) - 30.0f) < 1e-4f);

  MODULE_TYPE(Math, Mat4) tr =
      MODULE_FUNC(Math, Mat4, Translate)(MODULE_FUNC(Math, Vec3, Create)(3, 4, 5));
  MODULE_TYPE(Math, Mat4) inv;
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Math, Mat4, Inverse)(tr, &inv));
  MODULE_TYPE(Math, Mat4) id = MODULE_FUNC(Math, Mat4, Mul)(tr, inv);
  TEST_EXPECT_TRUE(ctx, fabsf(id.m[0] - 1.0f) < 1e-5f);
  TEST_EXPECT_TRUE(ctx, fabsf(id.m[12]) < 1e-5f);

  MODULE_TYPE(Math, Quat) q = MODULE_FUNC(Math, Quat, FromAxisAngle)(
      MODULE_FUNC(Math, Vec3, Create)(0, 0, 1), 1.57079632679f);
  MODULE_TYPE(Math, Vec3) rv = MODULE_FUNC(Math, Quat, RotateVec3)(q, a);
  TEST_EXPECT_TRUE(ctx, fabsf(rv.x) < 1e-4f && fabsf(rv.y - 1.0f) < 1e-4f);

  TEST_EXPECT_TRUE(
      ctx, fabsf(MODULE_FUNC(Math, Interp, SmoothStep)(0.0f, 1.0f, 0.5f) - 0.5f) <
               1e-5f);
}

static void CaseDSPAndFFT(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  const size_t N = 16U;
  float signal[16];
  const float twoPi = 6.28318530717958647692f;
  for (size_t i = 0U; i < N; ++i) {
    signal[i] = sinf(twoPi * 3.0f * (float)i / (float)N);
  }
  MODULE_TYPE(Math, Complex) spec[16];
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Math, DSP, RealFFT)(signal, spec, N));
  float mag[16];
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Math, DSP, Magnitude)(spec, mag, N));
  TEST_EXPECT_TRUE(ctx, mag[3] > 7.9f && mag[3] < 8.1f);
  TEST_EXPECT_TRUE(ctx, mag[0] < 1e-4f);

  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Math, DSP, IFFT)(spec, N));
  for (size_t i = 0U; i < N; ++i) {
    TEST_EXPECT_TRUE(ctx, fabsf(spec[i].re - signal[i]) < 1e-4f);
  }

  const float kA[2] = {1.0f, 2.0f};
  const float kB[2] = {3.0f, 4.0f};
  float conv[3];
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Math, DSP, Convolve)(kA, 2U, kB, 2U, conv, 3U));
  TEST_EXPECT_TRUE(ctx, fabsf(conv[0] - 3.0f) < 1e-5f &&
                            fabsf(conv[1] - 10.0f) < 1e-5f &&
                            fabsf(conv[2] - 8.0f) < 1e-5f);

  MODULE_TYPE(Math, BiquadState) lp =
      MODULE_FUNC(Math, DSP, BiquadLowPass)(48000.0f, 1000.0f, 0.707f);
  float y = MODULE_FUNC(Math, DSP, BiquadProcess)(&lp, 1.0f);
  TEST_EXPECT_TRUE(ctx, y > 0.0f && y < 1.0f);
}

int main(void) {
  MODULE_TYPE(Test, Suite) suite;
  memset(&suite, 0, sizeof(suite));
  if (MODULE_FUNC(Test, Suite, Create)(&suite, "MathLinearDSP") !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "LinearAlgebra",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseLinearAlgebra, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "DSPAndFFT",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseDSPAndFFT, NULL));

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
