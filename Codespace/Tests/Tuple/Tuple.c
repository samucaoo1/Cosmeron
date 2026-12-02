#include "../../Cosmeron/Modules/Tuple/Tuple.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Mode 1: Macro-export heterogeneous Pair instantiation */
TEMPLATE_INSTANTIATE(Tuple, Pair, KeyVal, const char *, int32_t);

/* Mode 2: Direct-include heterogeneous Pair instantiation */
#define SUFFIX IdScore
#define FIRST_TYPE uint32_t
#define SECOND_TYPE double
#include "../../Cosmeron/Modules/Tuple/Pair.def"

/* Custom struct instantiation with Dual */
typedef struct TestCustomPoint {
  int32_t x;
  int32_t y;
} TestCustomPoint;

TEMPLATE_INSTANTIATE(Tuple, Dual, TestCustomPoint, TestCustomPoint);

static void TestPair(void) {
  MODULE_TYPED(Tuple, Pair, KeyVal) pair = {.key = "answer", .value = 42};
  assert(strcmp(pair.first, "answer") == 0);
  assert(pair.second == 42);
  assert(pair.a != NULL && pair.b == 42);

  MODULE_TYPED(Tuple, Pair, KeyVal) packed =
      MODULE_FUNC(Tuple, Pair, KeyVal, Pack)("hello", -7);
  const char *outKey = NULL;
  int32_t outVal = 0;
  assert(MODULE_FUNC(Tuple, Pair, KeyVal, Unpack)(packed, &outKey, &outVal) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(outKey, "hello") == 0 && outVal == -7);
  assert(MODULE_FUNC(Tuple, Pair, KeyVal, Unpack)(packed, NULL, &outVal) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Tuple, Pair, KeyVal, Unpack)(packed, &outKey, NULL) ==
         STATUS_CONST(INVALID_ARGUMENT));

  MODULE_TYPED(Tuple, Pair, IdScore) score =
      MODULE_FUNC(Tuple, Pair, IdScore, Pack)(99U, 3.5);
  assert(score.first == 99U && score.second == 3.5);
  uint32_t outId = 0U;
  double outScore = 0.0;
  assert(MODULE_FUNC(Tuple, Pair, IdScore, Unpack)(score, &outId, &outScore) ==
         STATUS_CONST(SUCCESS));
  assert(outId == 99U && outScore == 3.5);
}

static void TestDual(void) {
  assert(sizeof(MODULE_TYPED(Tuple, Dual, Int32)) == 2U * sizeof(int32_t));

  MODULE_TYPED(Tuple, Dual, Int32) dual =
      MODULE_FUNC(Tuple, Dual, Int32, Pack)(10, 20);
  assert(dual.first == 10 && dual.second == 20);
  assert(dual.col == 10 && dual.row == 20);
  assert(dual.x == 10 && dual.y == 20);
  assert(dual.begin == 10 && dual.end == 20);
  assert(dual.value[0] == 10 && dual.values[1] == 20);

  int32_t a = 0, b = 0;
  assert(MODULE_FUNC(Tuple, Dual, Int32, Unpack)(dual, &a, &b) ==
         STATUS_CONST(SUCCESS));
  assert(a == 10 && b == 20);
  assert(MODULE_FUNC(Tuple, Dual, Int32, Unpack)(dual, NULL, &b) ==
         STATUS_CONST(INVALID_ARGUMENT));

  MODULE_TYPED(Tuple, Dual, TestCustomPoint) custom =
      MODULE_FUNC(Tuple, Dual, TestCustomPoint, Pack)(
          (TestCustomPoint){.x = 1, .y = 2},
          (TestCustomPoint){.x = 3, .y = 4});
  TestCustomPoint p1 = {0}, p2 = {0};
  assert(MODULE_FUNC(Tuple, Dual, TestCustomPoint, Unpack)(custom, &p1, &p2) ==
         STATUS_CONST(SUCCESS));
  assert(p1.x == 1 && p1.y == 2 && p2.x == 3 && p2.y == 4);
}

static void TestTriple(void) {
  assert(sizeof(MODULE_TYPED(Tuple, Triple, UInt32)) == 3U * sizeof(uint32_t));

  MODULE_TYPED(Tuple, Triple, UInt32) triple = {
      .first = 1U, .second = 2U, .third = 3U};
  assert(triple.x == 1U && triple.y == 2U && triple.z == 3U);
  assert(triple.red == 1U && triple.green == 2U && triple.blue == 3U);
  assert(triple.values[0] == 1U && triple.values[1] == 2U &&
         triple.values[2] == 3U);

  MODULE_TYPED(Tuple, Triple, UInt32) packed =
      MODULE_FUNC(Tuple, Triple, UInt32, Pack)(10U, 20U, 30U);
  uint32_t a = 0U, b = 0U, c = 0U;
  assert(MODULE_FUNC(Tuple, Triple, UInt32, Unpack)(packed, &a, &b, &c) ==
         STATUS_CONST(SUCCESS));
  assert(a == 10U && b == 20U && c == 30U);
  assert(MODULE_FUNC(Tuple, Triple, UInt32, Unpack)(packed, &a, NULL, &c) ==
         STATUS_CONST(INVALID_ARGUMENT));
}

static void TestQuad(void) {
  assert(sizeof(MODULE_TYPED(Tuple, Quad, Int64)) == 4U * sizeof(int64_t));

  MODULE_TYPED(Tuple, Quad, Int64) quad = {
      .first = -1, .second = 2, .third = -3, .fourth = 4};
  assert(quad.left == -1 && quad.right == 2 && quad.top == -3 &&
         quad.bottom == 4);
  assert(quad.red == -1 && quad.green == 2 && quad.blue == -3 &&
         quad.alpha == 4);
  assert(quad.value[0] == -1 && quad.value[1] == 2 && quad.value[2] == -3 &&
         quad.value[3] == 4);

  MODULE_TYPED(Tuple, Quad, Int64) packed =
      MODULE_FUNC(Tuple, Quad, Int64, Pack)(5, 6, 7, 8);
  int64_t a = 0, b = 0, c = 0, d = 0;
  assert(MODULE_FUNC(Tuple, Quad, Int64, Unpack)(packed, &a, &b, &c, &d) ==
         STATUS_CONST(SUCCESS));
  assert(a == 5 && b == 6 && c == 7 && d == 8);
  assert(MODULE_FUNC(Tuple, Quad, Int64, Unpack)(packed, &a, &b, &c, NULL) ==
         STATUS_CONST(INVALID_ARGUMENT));
}

static void TestPenta(void) {
  assert(sizeof(MODULE_TYPED(Tuple, Penta, Int32)) == 5U * sizeof(int32_t));

  MODULE_TYPED(Tuple, Penta, Int32) penta =
      MODULE_FUNC(Tuple, Penta, Int32, Pack)(1, 2, 3, 4, 5);
  assert(penta.first == 1 && penta.second == 2 && penta.third == 3 &&
         penta.fourth == 4 && penta.fifth == 5);
  assert(penta.a == 1 && penta.b == 2 && penta.c == 3 && penta.d == 4 &&
         penta.e == 5);
  assert(penta.values[0] == 1 && penta.values[1] == 2 && penta.values[2] == 3 &&
         penta.values[3] == 4 && penta.values[4] == 5);

  int32_t a = 0, b = 0, c = 0, d = 0, e = 0;
  assert(MODULE_FUNC(Tuple, Penta, Int32, Unpack)(penta, &a, &b, &c, &d, &e) ==
         STATUS_CONST(SUCCESS));
  assert(a == 1 && b == 2 && c == 3 && d == 4 && e == 5);
  assert(MODULE_FUNC(Tuple, Penta, Int32, Unpack)(penta, &a, &b, &c, &d,
                                                  NULL) ==
         STATUS_CONST(INVALID_ARGUMENT));
}

int main(void) {
  TestPair();
  TestDual();
  TestTriple();
  TestQuad();
  TestPenta();

  printf("Tuple tests passed!\n");
  return 0;
}
