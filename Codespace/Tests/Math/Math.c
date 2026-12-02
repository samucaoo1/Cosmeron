#include "../../Cosmeron/Modules/Math/Math.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static void TestValue(void) {
  /* Clamp: normal & inverted bounds */
  assert(MODULE_FUNC(Math, Clamp, Int32, Apply)(15, 0, 10) == 10);
  assert(MODULE_FUNC(Math, Clamp, Int32, Apply)(-5, 0, 10) == 0);
  assert(MODULE_FUNC(Math, Clamp, Int32, Apply)(5, 0, 10) == 5);
  assert(MODULE_FUNC(Math, Clamp, Int32, Apply)(5, 10, 0) == 5);
  assert(MODULE_FUNC(Math, Clamp, Int32, Apply)(15, 10, 0) == 10);
  assert(MODULE_FUNC(Math, Clamp, Int32, Apply)(-5, 10, 0) == 0);

  /* Between: normal, inverted bounds, and NaN */
  assert(MODULE_FUNC(Math, Between, Int32, Is)(5, 0, 10));
  assert(!MODULE_FUNC(Math, Between, Int32, Is)(11, 0, 10));
  assert(MODULE_FUNC(Math, Between, Int32, Classify)(-1, 0, 10) ==
         CNS(Math, BELOW_RANGE));
  assert(MODULE_FUNC(Math, Between, Int32, Classify)(15, 0, 10) ==
         CNS(Math, ABOVE_RANGE));
  assert(MODULE_FUNC(Math, Between, Int32, Classify)(5, 0, 10) ==
         CNS(Math, IN_RANGE));
  assert(MODULE_FUNC(Math, Between, Int32, Classify)(5, 10, 0) ==
         CNS(Math, INVALID_RANGE));

  assert(!MODULE_FUNC(Math, Between, Float64, Is)(NAN, 0.0, 10.0));
  assert(MODULE_FUNC(Math, Between, Float64, Classify)(NAN, 0.0, 10.0) ==
         CNS(Math, INVALID_RANGE));
  assert(MODULE_FUNC(Math, Between, Float64, Classify)(5.0, NAN, 10.0) ==
         CNS(Math, INVALID_RANGE));
  assert(MODULE_FUNC(Math, Between, Float64, Classify)(5.0, 0.0, NAN) ==
         CNS(Math, INVALID_RANGE));

  /* MaxAndMin */
  assert(MODULE_FUNC(Math, MaxAndMin, Int32, Max)(3, 7) == 7);
  assert(MODULE_FUNC(Math, MaxAndMin, Int32, Min)(3, 7) == 3);
}

static void TestArithmetic(void) {
  int32_t res = 0;
  assert(MODULE_FUNC(Math, Arithmetic, Int32, Add)(10, 20, &res) ==
         STATUS_CONST(SUCCESS));
  assert(res == 30);
  assert(MODULE_FUNC(Math, Arithmetic, Int32, Add)(INT32_MAX, 1, &res) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_FUNC(Math, Arithmetic, Int32, Add)(INT32_MIN, -1, &res) ==
         STATUS_CONST(OUT_OF_RANGE));

  assert(MODULE_FUNC(Math, Arithmetic, Int32, Sub)(10, 25, &res) ==
         STATUS_CONST(SUCCESS));
  assert(res == -15);
  assert(MODULE_FUNC(Math, Arithmetic, Int32, Sub)(INT32_MIN, 1, &res) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_FUNC(Math, Arithmetic, Int32, Sub)(INT32_MAX, -1, &res) ==
         STATUS_CONST(OUT_OF_RANGE));

  assert(MODULE_FUNC(Math, Arithmetic, Int32, Mul)(6, -7, &res) ==
         STATUS_CONST(SUCCESS));
  assert(res == -42);
  assert(MODULE_FUNC(Math, Arithmetic, Int32, Mul)(INT32_MAX, 2, &res) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_FUNC(Math, Arithmetic, Int32, Mul)(INT32_MIN, -1, &res) ==
         STATUS_CONST(OUT_OF_RANGE));

  int64_t res64 = 0;
  assert(MODULE_FUNC(Math, Arithmetic, Int64, Mul)(INT64_MIN, -1, &res64) ==
         STATUS_CONST(OUT_OF_RANGE));

  assert(MODULE_FUNC(Math, Arithmetic, Int32, Div)(10, 0, &res) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Math, Arithmetic, Int32, Div)(INT32_MIN, -1, &res) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_FUNC(Math, Arithmetic, Int32, Div)(-21, 5, &res) ==
         STATUS_CONST(SUCCESS));
  assert(res == -4);

  res = 99;
  assert(MODULE_FUNC(Math, Arithmetic, Int32, Mod)(INT32_MIN, -1, &res) ==
         STATUS_CONST(SUCCESS));
  assert(res == 0);
  assert(MODULE_FUNC(Math, Arithmetic, Int32, Mod)(10, 0, &res) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Math, Arithmetic, Int32, Add)(1, 2, NULL) ==
         STATUS_CONST(INVALID_ARGUMENT));

  /* Unsigned */
  uint32_t ures = 0U;
  assert(MODULE_FUNC(Math, Arithmetic, UInt32, Add)(UINT32_MAX, 1U, &ures) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_FUNC(Math, Arithmetic, UInt32, Sub)(5U, 20U, &ures) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_FUNC(Math, Arithmetic, UInt32, Mul)(UINT32_MAX, 2U, &ures) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_FUNC(Math, Arithmetic, UInt32, Div)(10U, 0U, &ures) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Math, Arithmetic, UInt32, Mod)(10U, 3U, &ures) ==
         STATUS_CONST(SUCCESS));
  assert(ures == 1U);
  assert(MODULE_FUNC(Math, Arithmetic, UInt32, Add)(1U, 2U, NULL) ==
         STATUS_CONST(INVALID_ARGUMENT));
}

static void TestClampedArithmetic(void) {
  /* Normal and inverted [min, max] on normal & overflow paths */
  assert(MODULE_FUNC(Math, ClampedArithmetic, Int32, ClampAdd)(
             10, 20, 0, 25) == 25);
  assert(MODULE_FUNC(Math, ClampedArithmetic, Int32, ClampAdd)(
             INT32_MAX, 10, 0, 100) == 100);
  assert(MODULE_FUNC(Math, ClampedArithmetic, Int32, ClampAdd)(
             INT32_MAX, 10, 100, 0) == 100);
  assert(MODULE_FUNC(Math, ClampedArithmetic, Int32, ClampSub)(
             INT32_MIN, 10, 100, -50) == -50);
  assert(MODULE_FUNC(Math, ClampedArithmetic, Int32, ClampSub)(
             INT32_MAX, -10, 100, 0) == 100);
  assert(MODULE_FUNC(Math, ClampedArithmetic, Int32, ClampMul)(
             INT32_MAX, 2, 100, -100) == 100);
  assert(MODULE_FUNC(Math, ClampedArithmetic, Int32, ClampMul)(
             INT32_MAX, -2, 100, -100) == -100);

  assert(MODULE_FUNC(Math, ClampedArithmetic, Int32, SaturatingAdd)(
             INT32_MAX, 10) == INT32_MAX);
  assert(MODULE_FUNC(Math, ClampedArithmetic, Int32, SaturatingSub)(
             INT32_MIN, 10) == INT32_MIN);
  assert(MODULE_FUNC(Math, ClampedArithmetic, Int32, SaturatingMul)(
             INT32_MIN, -2) == INT32_MAX);

  assert(MODULE_FUNC(Math, ClampedArithmetic, UInt32, ClampAdd)(
             UINT32_MAX, 5U, 100U, 10U) == 100U);
  assert(MODULE_FUNC(Math, ClampedArithmetic, UInt32, ClampSub)(
             5U, 20U, 100U, 10U) == 10U);
  assert(MODULE_FUNC(Math, ClampedArithmetic, UInt32, ClampMul)(
             UINT32_MAX, 2U, 100U, 10U) == 100U);
  assert(MODULE_FUNC(Math, ClampedArithmetic, UInt32, SaturatingAdd)(
             UINT32_MAX, 10U) == UINT32_MAX);
  assert(MODULE_FUNC(Math, ClampedArithmetic, UInt32, SaturatingSub)(5U, 20U) ==
         0U);
  assert(MODULE_FUNC(Math, ClampedArithmetic, UInt32, SaturatingMul)(
             UINT32_MAX, 2U) == UINT32_MAX);
}

static void TestEquation(void) {
  double x = 0.0;
  MODULE_ENUM(Math, Solution) sol = CNS(Math, NONE);

  /* Linear: ONE, NONE, INFINITE, non-finite */
  assert(MODULE_FUNC(Math, LinearEquation, Float64, Solve)(
             2.0, -6.0, &x, &sol) == STATUS_CONST(SUCCESS));
  assert(sol == CNS(Math, ONE));
  assert(x > 2.999999 && x < 3.000001);

  assert(MODULE_FUNC(Math, LinearEquation, Float64, Solve)(
             0.0, 5.0, &x, &sol) == STATUS_CONST(SUCCESS));
  assert(sol == CNS(Math, NONE));

  assert(MODULE_FUNC(Math, LinearEquation, Float64, Solve)(
             0.0, 0.0, &x, &sol) == STATUS_CONST(SUCCESS));
  assert(sol == CNS(Math, INFINITE));

  assert(MODULE_FUNC(Math, LinearEquation, Float64, Solve)(
             NAN, 1.0, &x, &sol) == STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Math, LinearEquation, Float64, Solve)(
             1.0, INFINITY, &x, &sol) == STATUS_CONST(INVALID_ARGUMENT));

  /* Quadratic Sqrt */
  assert(MODULE_FUNC(Math, QuadraticEquation, Float64, Sqrt)(0.0) == 0.0);
  assert(MODULE_FUNC(Math, QuadraticEquation, Float64, Sqrt)(-1.0) == 0.0);
  assert(isnan(MODULE_FUNC(Math, QuadraticEquation, Float64, Sqrt)(NAN)));
  assert(isinf(MODULE_FUNC(Math, QuadraticEquation, Float64, Sqrt)(INFINITY)));

  double sqBig = MODULE_FUNC(Math, QuadraticEquation, Float64, Sqrt)(1e300);
  assert(sqBig > 0.999999e150 && sqBig < 1.000001e150);

  double sqSmall = MODULE_FUNC(Math, QuadraticEquation, Float64, Sqrt)(1e-300);
  assert(sqSmall > 0.999999e-150 && sqSmall < 1.000001e-150);

  double sqSubnormal =
      MODULE_FUNC(Math, QuadraticEquation, Float64, Sqrt)(1e-320);
  assert(sqSubnormal > 0.999e-160 && sqSubnormal < 1.001e-160);

  /* Quadratic Solve: TWO, ONE, COMPLEX, a == 0, a < 0 ordering */
  double r1 = 0.0;
  double r2 = 0.0;
  assert(MODULE_FUNC(Math, QuadraticEquation, Float64, Solve)(
             1.0, -5.0, 6.0, &r1, &r2, &sol) == STATUS_CONST(SUCCESS));
  assert(sol == CNS(Math, TWO));
  assert(r1 > 1.999999 && r1 < 2.000001);
  assert(r2 > 2.999999 && r2 < 3.000001);

  assert(MODULE_FUNC(Math, QuadraticEquation, Float64, Solve)(
             -1.0, 5.0, -6.0, &r1, &r2, &sol) == STATUS_CONST(SUCCESS));
  assert(sol == CNS(Math, TWO));
  assert(r1 <= r2);
  assert(r1 > 1.999999 && r1 < 2.000001);
  assert(r2 > 2.999999 && r2 < 3.000001);

  assert(MODULE_FUNC(Math, QuadraticEquation, Float64, Solve)(
             1.0, -4.0, 4.0, &r1, &r2, &sol) == STATUS_CONST(SUCCESS));
  assert(sol == CNS(Math, ONE));
  assert(r1 > 1.999999 && r1 < 2.000001 && r1 == r2);

  assert(MODULE_FUNC(Math, QuadraticEquation, Float64, Solve)(
             1.0, 0.0, 1.0, &r1, &r2, &sol) == STATUS_CONST(SUCCESS));
  assert(sol == CNS(Math, COMPLEX));

  assert(MODULE_FUNC(Math, QuadraticEquation, Float64, Solve)(
             0.0, 2.0, -6.0, &r1, &r2, &sol) == STATUS_CONST(SUCCESS));
  assert(sol == CNS(Math, ONE));
  assert(r1 > 2.999999 && r1 < 3.000001);

  /* Catastrophic cancellation: x^2 + 1e8 x + 1 = 0 -> smaller root ~ -1e8,
     larger root ~ -1e-8 */
  assert(MODULE_FUNC(Math, QuadraticEquation, Float64, Solve)(
             1.0, 1e8, 1.0, &r1, &r2, &sol) == STATUS_CONST(SUCCESS));
  assert(sol == CNS(Math, TWO));
  assert(r1 < -9.999999e7 && r1 > -1.000001e8);
  assert(r2 < -0.999999e-8 && r2 > -1.000001e-8);

  /* Discriminant overflow and non-finite inputs */
  assert(MODULE_FUNC(Math, QuadraticEquation, Float64, Solve)(
             1.0, 1e200, 1.0, &r1, &r2, &sol) == STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_FUNC(Math, QuadraticEquation, Float64, Solve)(
             NAN, 1.0, 1.0, &r1, &r2, &sol) == STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Math, QuadraticEquation, Float64, Solve)(
             1.0, INFINITY, 1.0, &r1, &r2, &sol) ==
         STATUS_CONST(INVALID_ARGUMENT));
}

int main(void) {
  TestValue();
  TestArithmetic();
  TestClampedArithmetic();
  TestEquation();
  printf("Math tests passed!\n");
  return 0;
}
