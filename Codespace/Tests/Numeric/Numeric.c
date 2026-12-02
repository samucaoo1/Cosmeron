#include "../../Cosmeron/Modules/Numeric/Numeric.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static void TestDecimalCore(void) {
  char buf[256];
  MODULE_TYPE(Numeric, Decimal128) a = {0};
  MODULE_TYPE(Numeric, Decimal128) b = {0};
  MODULE_TYPE(Numeric, Decimal128) c = {0};
  assert(MODULE_FUNC(Numeric, Decimal128, Init)(&a) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Decimal128, Init)(&b) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Decimal128, Init)(&c) == STATUS_CONST(SUCCESS));

  /* 0.1 + 0.2 == 0.3 */
  assert(OBJECT_CALL(&a, FromCString, "0.1") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&b, FromCString, "0.2") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&c, FromCString, "0.3") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Add, &b) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Equal, &c));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "0.3") == 0);

  /* FromUInt64, FromInt64 (INT64_MIN), FromParts (-0 canonicalization) */
  assert(OBJECT_CALL(&a, FromUInt64, 42ULL) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "42") == 0);
  assert(!OBJECT_CALL_0(&a, IsNegative));

  assert(OBJECT_CALL(&a, FromInt64, INT64_MIN) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&a, IsNegative));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "-9223372036854775808") == 0);

  assert(OBJECT_CALL(&a, FromParts, 0ULL, 2U, true) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&a, IsZero));
  assert(!OBJECT_CALL_0(&a, IsNegative));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "0.00") == 0);

  /* Invalid CString inputs */
  assert(OBJECT_CALL(&a, FromCString, "") == STATUS_CONST(INVALID_ARGUMENT));
  assert(OBJECT_CALL(&a, FromCString, "-") == STATUS_CONST(INVALID_ARGUMENT));
  assert(OBJECT_CALL(&a, FromCString, ".") == STATUS_CONST(INVALID_ARGUMENT));
  assert(OBJECT_CALL(&a, FromCString, "1.2.3") ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(OBJECT_CALL(&a, FromCString, "12a") == STATUS_CONST(INVALID_ARGUMENT));
  assert(OBJECT_CALL(&a, FromCString, NULL) == STATUS_CONST(INVALID_ARGUMENT));

  /* Signed Add / Sub / Mul */
  assert(OBJECT_CALL(&a, FromCString, "-12.50") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&b, FromCString, "5.25") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Add, &b) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "-7.25") == 0);

  assert(OBJECT_CALL(&a, Sub, &b) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "-12.50") == 0);

  assert(OBJECT_CALL(&a, FromCString, "-0.05") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&b, FromCString, "0.10") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Mul, &b) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&a, Scale) == 4U);
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "-0.0050") == 0);
  assert(OBJECT_CALL_0(&a, Normalize) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&a, Scale) == 3U);
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "-0.005") == 0);

  /* Negate & Abs */
  assert(OBJECT_CALL_0(&a, Abs) == STATUS_CONST(SUCCESS));
  assert(!OBJECT_CALL_0(&a, IsNegative));
  assert(OBJECT_CALL_0(&a, Negate) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&a, IsNegative));

  /* Mod with different scales: 10.5 % 3 == 1.5, -10.5 % 3 == -1.5 */
  assert(OBJECT_CALL(&a, FromCString, "10.5") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&b, FromCString, "3") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Mod, &b) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "1.5") == 0);

  assert(OBJECT_CALL(&a, FromCString, "-10.5") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Mod, &b) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "-1.5") == 0);

  /* Division by zero */
  assert(OBJECT_CALL(&c, FromUInt64, 0ULL) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Div, &c, 2U,
                     MODULE_CONST(Numeric, RoundingMode, HALF_EVEN)) ==
         STATUS_CONST(DIVISION_BY_ZERO));
  assert(OBJECT_CALL(&a, Mod, &c) == STATUS_CONST(DIVISION_BY_ZERO));

  /* Rescale & Round */
  assert(OBJECT_CALL(&a, FromCString, "1.23") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Rescale, 4U,
                     MODULE_CONST(Numeric, RoundingMode, HALF_EVEN)) ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "1.2300") == 0);

  /* ToCString buffer too small */
  assert(OBJECT_CALL(&a, ToCString, buf, 4U) == STATUS_CONST(OUT_OF_RANGE));
}

static void TestDecimalRoundingAndCompare(void) {
  char buf[128];
  MODULE_TYPE(Numeric, Decimal128) a = {0};
  MODULE_TYPE(Numeric, Decimal128) b = {0};
  assert(MODULE_FUNC(Numeric, Decimal128, Init)(&a) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Decimal128, Init)(&b) == STATUS_CONST(SUCCESS));

  /* 5 / 2 = 2.5 at scale 0 */
  assert(OBJECT_CALL(&a, FromInt64, 5) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&b, FromInt64, 2) == STATUS_CONST(SUCCESS));

  assert(OBJECT_CALL(&a, Div, &b, 0U,
                     MODULE_CONST(Numeric, RoundingMode, HALF_EVEN)) ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "2") == 0);

  assert(OBJECT_CALL(&a, FromInt64, 7) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Div, &b, 0U,
                     MODULE_CONST(Numeric, RoundingMode, HALF_EVEN)) ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "4") == 0);

  assert(OBJECT_CALL(&a, FromInt64, 5) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Div, &b, 0U,
                     MODULE_CONST(Numeric, RoundingMode, HALF_UP)) ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "3") == 0);

  assert(OBJECT_CALL(&a, FromInt64, 5) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Div, &b, 0U,
                     MODULE_CONST(Numeric, RoundingMode, TRUNC)) ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "2") == 0);

  assert(OBJECT_CALL(&a, FromInt64, -5) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Div, &b, 0U,
                     MODULE_CONST(Numeric, RoundingMode, FLOOR)) ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "-3") == 0);

  assert(OBJECT_CALL(&a, FromInt64, -5) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Div, &b, 0U,
                     MODULE_CONST(Numeric, RoundingMode, CEIL)) ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "-2") == 0);

  /* Round ties on negative -2.55 -> -2.6 (HALF_EVEN/HALF_UP) vs -2.5 (TRUNC) */
  assert(OBJECT_CALL(&a, FromCString, "-2.55") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Round, 1U,
                     MODULE_CONST(Numeric, RoundingMode, HALF_EVEN)) ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "-2.6") == 0);

  assert(OBJECT_CALL(&a, FromCString, "-2.55") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Round, 1U,
                     MODULE_CONST(Numeric, RoundingMode, TRUNC)) ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "-2.5") == 0);

  /* Comparisons across scales and signs */
  assert(OBJECT_CALL(&a, FromCString, "1") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&b, FromCString, "1.000") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Compare, &b) == COMPARISON_CONST(EQUAL));
  assert(OBJECT_CALL(&a, Equal, &b));

  assert(OBJECT_CALL(&a, FromCString, "-2.5") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&b, FromCString, "-1.5") == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, LessThan, &b));
  assert(OBJECT_CALL(&b, GreaterThan, &a));

  /* Extreme scale difference in Compare (overflow fallback) */
  assert(OBJECT_CALL(&a, FromCString, "1000000000000000000000000000000") ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&b, FromCString,
                     "0.000000000000000000000000000001") ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, GreaterThan, &b));
  assert(OBJECT_CALL(&b, LessThan, &a));

  /* Decimal256 high precision */
  MODULE_TYPE(Numeric, Decimal256) d256 = {0};
  MODULE_TYPE(Numeric, Decimal256) oneThird = {0};
  assert(MODULE_FUNC(Numeric, Decimal256, Init)(&d256) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Decimal256, Init)(&oneThird) ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&d256, FromInt64, 1) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&oneThird, FromInt64, 3) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&d256, Div, &oneThird, 20U,
                     MODULE_CONST(Numeric, RoundingMode, HALF_EVEN)) ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&d256, ToCString, buf, sizeof(buf)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "0.33333333333333333333") == 0);
}

static void TestRationalEdgeCases(void) {
  MODULE_TYPED(Numeric, Rational, Int32) a, b, out;
  /* INT32_MIN / -2 = 1073741824 / 1 */
  assert(MODULE_FUNC(Numeric, Rational, Int32, Make)(INT32_MIN, -2, &a) ==
         STATUS_CONST(SUCCESS));
  assert(a.numerator == 1073741824 && a.denominator == 1);

  /* INT32_MIN / -1 overflows Int32 */
  assert(MODULE_FUNC(Numeric, Rational, Int32, Make)(INT32_MIN, -1, &a) ==
         STATUS_CONST(ARITHMETIC_OVERFLOW));

  /* Overflow in Add & Mul */
  assert(MODULE_FUNC(Numeric, Rational, Int32, Make)(INT32_MAX, 1, &a) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Rational, Int32, Make)(1, 1, &b) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Rational, Int32, Add)(a, b, &out) ==
         STATUS_CONST(ARITHMETIC_OVERFLOW));
  assert(MODULE_FUNC(Numeric, Rational, Int32, Make)(2, 1, &b) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Rational, Int32, Mul)(a, b, &out) ==
         STATUS_CONST(ARITHMETIC_OVERFLOW));

  /* Exact 128-bit Compare without overflow: 50000/1 > 1/50000 */
  assert(MODULE_FUNC(Numeric, Rational, Int32, Make)(50000, 1, &a) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Rational, Int32, Make)(1, 50000, &b) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Rational, Int32, Compare)(a, b) ==
         COMPARISON_CONST(HIGHER));

  /* Compare with unnormalized negative denominator */
  MODULE_TYPED(Numeric, Rational, Int32) negDen = {.numerator = 1,
                                                   .denominator = -2};
  MODULE_TYPED(Numeric, Rational, Int32) posHalf = {.numerator = 1,
                                                    .denominator = 2};
  assert(MODULE_FUNC(Numeric, Rational, Int32, Compare)(negDen, posHalf) ==
         COMPARISON_CONST(LOWER));

  /* Int64 INT64_MIN reduction */
  MODULE_TYPED(Numeric, Rational, Int64) r64;
  assert(MODULE_FUNC(Numeric, Rational, Int64, Make)(INT64_MIN, -2, &r64) ==
         STATUS_CONST(SUCCESS));
  assert(r64.numerator == 4611686018427387904LL && r64.denominator == 1LL);
}

static void TestComplexEdgeCases(void) {
  /* Large magnitude without overflow/NaN */
  MODULE_TYPED(Numeric, Complex, Float64) big =
      MODULE_FUNC(Numeric, Complex, Float64, Make)(3.0e200, 4.0e200);
  double mag = MODULE_FUNC(Numeric, Complex, Float64, Magnitude)(big);
  assert(mag > 4.999999e200 && mag < 5.000001e200);

  /* Small magnitude without underflow */
  MODULE_TYPED(Numeric, Complex, Float64) tiny =
      MODULE_FUNC(Numeric, Complex, Float64, Make)(3.0e-200, 4.0e-200);
  double tinyMag = MODULE_FUNC(Numeric, Complex, Float64, Magnitude)(tiny);
  assert(tinyMag > 4.999999e-200 && tinyMag < 5.000001e-200);

  /* Smith's Div at large and small scales */
  MODULE_TYPED(Numeric, Complex, Float64) denom =
      MODULE_FUNC(Numeric, Complex, Float64, Make)(1.0e200, 1.0e200);
  MODULE_TYPED(Numeric, Complex, Float64) q;
  assert(MODULE_FUNC(Numeric, Complex, Float64, Div)(big, denom, &q) ==
         STATUS_CONST(SUCCESS));
  /* (3+4i)/(1+i) = 3.5 + 0.5i */
  assert(q.real > 3.499999 && q.real < 3.500001);
  assert(q.imag > 0.499999 && q.imag < 0.500001);

  /* Zero divisor -> DIVISION_BY_ZERO */
  MODULE_TYPED(Numeric, Complex, Float64) zero =
      MODULE_FUNC(Numeric, Complex, Float64, Make)(0.0, 0.0);
  assert(MODULE_FUNC(Numeric, Complex, Float64, Div)(big, zero, &q) ==
         STATUS_CONST(DIVISION_BY_ZERO));
}

static void TestFixedEdgeCases(void) {
  /* Negative FromInt, ToInt, Mul, Div */
  MODULE_TYPED(Numeric, Fixed, Q16_16) neg3 =
      MODULE_FUNC(Numeric, Fixed, Q16_16, FromInt)(-3);
  assert(MODULE_FUNC(Numeric, Fixed, Q16_16, ToInt)(neg3) == -3);

  MODULE_TYPED(Numeric, Fixed, Q16_16) half =
      MODULE_FUNC(Numeric, Fixed, Q16_16, FromFloat64)(0.5);
  MODULE_TYPED(Numeric, Fixed, Q16_16) prod =
      MODULE_FUNC(Numeric, Fixed, Q16_16, Mul)(neg3, half);
  double val = MODULE_FUNC(Numeric, Fixed, Q16_16, ToFloat64)(prod);
  assert(val > -1.5001 && val < -1.4999);

  MODULE_TYPED(Numeric, Fixed, Q16_16) q;
  assert(MODULE_FUNC(Numeric, Fixed, Q16_16, Div)(neg3, half, &q) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Fixed, Q16_16, ToInt)(q) == -6);

  /* Division by zero */
  MODULE_TYPED(Numeric, Fixed, Q16_16) zero =
      MODULE_FUNC(Numeric, Fixed, Q16_16, FromInt)(0);
  assert(MODULE_FUNC(Numeric, Fixed, Q16_16, Div)(neg3, zero, &q) ==
         STATUS_CONST(DIVISION_BY_ZERO));

  /* Overflow in Q8_8 Div */
  MODULE_TYPED(Numeric, Fixed, Q8_8) big8 =
      MODULE_FUNC(Numeric, Fixed, Q8_8, FromInt)(100);
  MODULE_TYPED(Numeric, Fixed, Q8_8) tiny8 =
      MODULE_FUNC(Numeric, Fixed, Q8_8, FromRaw)(1);
  MODULE_TYPED(Numeric, Fixed, Q8_8) q8;
  assert(MODULE_FUNC(Numeric, Fixed, Q8_8, Div)(big8, tiny8, &q8) ==
         STATUS_CONST(ARITHMETIC_OVERFLOW));
}

static void TestBigintCore(void) {
  char buf[256];
  MODULE_TYPE(Numeric, Bigint128) a = {0};
  MODULE_TYPE(Numeric, Bigint128) b = {0};
  MODULE_TYPE(Numeric, Bigint128) q = {0};
  MODULE_TYPE(Numeric, Bigint128) r = {0};
  assert(MODULE_FUNC(Numeric, Bigint128, Init)(&a) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Bigint128, Init)(&b) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Bigint128, Init)(&q) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Bigint128, Init)(&r) == STATUS_CONST(SUCCESS));

  /* FromUInt64, FromCString, FromCStringBase, ToUInt64 */
  assert(OBJECT_CALL(&a, FromCString, "100000000000000000000") ==
         STATUS_CONST(SUCCESS));
  uint64_t u64 = 0U;
  assert(OBJECT_CALL(&a, ToUInt64, &u64) == STATUS_CONST(ARITHMETIC_OVERFLOW));

  assert(OBJECT_CALL(&b, FromCStringBase, "FF", 16U) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&b, ToUInt64, &u64) == STATUS_CONST(SUCCESS));
  assert(u64 == 255ULL);

  /* Mul (schoolbook) */
  assert(OBJECT_CALL(&a, FromUInt64, 1000000000000ULL) ==
         STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&b, FromUInt64, 1000000000ULL) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Mul, &b) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToCString, buf, sizeof(buf)) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "1000000000000000000000") == 0);

  /* Div & Mod preserve self->api! */
  assert(OBJECT_CALL(&a, FromUInt64, 100ULL) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&b, FromUInt64, 7ULL) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Div, &b) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToUInt64, &u64) == STATUS_CONST(SUCCESS));
  assert(u64 == 14ULL);

  assert(OBJECT_CALL(&a, FromUInt64, 100ULL) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, Mod, &b) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToUInt64, &u64) == STATUS_CONST(SUCCESS));
  assert(u64 == 2ULL);

  /* DivMod aliasing safety (outQuotient == self) */
  assert(OBJECT_CALL(&a, FromUInt64, 100ULL) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, DivMod, &b, &a, &r) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToUInt64, &u64) == STATUS_CONST(SUCCESS));
  assert(u64 == 14ULL);
  assert(OBJECT_CALL(&r, ToUInt64, &u64) == STATUS_CONST(SUCCESS));
  assert(u64 == 2ULL);

  /* Compare returns CMPOUT */
  assert(OBJECT_CALL(&a, Compare, &r) == COMPARISON_CONST(HIGHER));
  assert(OBJECT_CALL(&r, Compare, &a) == COMPARISON_CONST(LOWER));

  /* Shift, Rotate, Bit */
  assert(OBJECT_CALL(&a, FromUInt64, 1ULL) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ShiftLeft, 70U) == STATUS_CONST(SUCCESS));
  bool bitSet = false;
  assert(OBJECT_CALL(&a, BitCheck, 70U, &bitSet) == STATUS_CONST(SUCCESS));
  assert(bitSet);
  assert(OBJECT_CALL(&a, RotateRight, 70U) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&a, ToUInt64, &u64) == STATUS_CONST(SUCCESS));
  assert(u64 == 1ULL);
}

int main(void) {
  /* 1. Rational: 1/3 + 1/6 = 1/2 */
  MODULE_TYPED(Numeric, Rational, Int32) r1, r2, rSum, rDiv;
  assert(MODULE_FUNC(Numeric, Rational, Int32, Make)(1, 3, &r1) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Rational, Int32, Make)(1, 6, &r2) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Rational, Int32, Add)(r1, r2, &rSum) ==
         STATUS_CONST(SUCCESS));
  assert(rSum.numerator == 1 && rSum.denominator == 2);

  MODULE_TYPED(Numeric, Rational, Int32) rZero = {.numerator = 0,
                                                  .denominator = 1};
  assert(MODULE_FUNC(Numeric, Rational, Int32, Div)(r1, rZero, &rDiv) ==
         STATUS_CONST(DIVISION_BY_ZERO));

  /* 2. Complex: (3 + 4i) -> magnitude 5 */
  MODULE_TYPED(Numeric, Complex, Float64) c1 =
      MODULE_FUNC(Numeric, Complex, Float64, Make)(3.0, 4.0);
  double mag = MODULE_FUNC(Numeric, Complex, Float64, Magnitude)(c1);
  assert(mag > 4.999999 && mag < 5.000001);

  MODULE_TYPED(Numeric, Complex, Float64) c2 =
      MODULE_FUNC(Numeric, Complex, Float64, Make)(1.0, -2.0);
  MODULE_TYPED(Numeric, Complex, Float64) cProd =
      MODULE_FUNC(Numeric, Complex, Float64, Mul)(c1, c2);
  /* (3+4i)(1-2i) = 11 - 2i */
  assert(cProd.real > 10.999999 && cProd.real < 11.000001);
  assert(cProd.imag > -2.000001 && cProd.imag < -1.999999);

  /* 3. Fixed: Q16_16 (2.5 * 3.0 = 7.5) */
  MODULE_TYPED(Numeric, Fixed, Q16_16) f1 =
      MODULE_FUNC(Numeric, Fixed, Q16_16, FromFloat64)(2.5);
  MODULE_TYPED(Numeric, Fixed, Q16_16) f2 =
      MODULE_FUNC(Numeric, Fixed, Q16_16, FromInt)(3);
  MODULE_TYPED(Numeric, Fixed, Q16_16) fProd =
      MODULE_FUNC(Numeric, Fixed, Q16_16, Mul)(f1, f2);
  double fVal = MODULE_FUNC(Numeric, Fixed, Q16_16, ToFloat64)(fProd);
  assert(fVal > 7.4999 && fVal < 7.5001);

  /* 4. Bigint128 */
  MODULE_TYPE(Numeric, Bigint128) biA = {0};
  MODULE_TYPE(Numeric, Bigint128) biB = {0};
  assert(MODULE_FUNC(Numeric, Bigint128, Init)(&biA) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Numeric, Bigint128, Init)(&biB) == STATUS_CONST(SUCCESS));
  biA.limb[0] = 40ULL;
  biB.limb[0] = 2ULL;
  assert(OBJECT_CALL(&biA, Add, &biB) == STATUS_CONST(SUCCESS));
  assert(biA.limb[0] == 42ULL);

  /* 5. Comprehensive suites */
  TestRationalEdgeCases();
  TestComplexEdgeCases();
  TestFixedEdgeCases();
  TestBigintCore();
  TestDecimalCore();
  TestDecimalRoundingAndCompare();

  printf("Numeric tests passed!\n");
  return 0;
}
