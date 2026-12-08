#include "../../Cosmeron/Modules/Sort/Sort.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct SortTestItem {
  int key;
  int order;
} SortTestItem;

static CMPOUT CompareI32(const void *left, const void *right, void *context) {
  int32_t a = *(const int32_t *)left;
  int32_t b = *(const int32_t *)right;
  (void)context;
  if (a < b) {
    return COMPARISON_CONST(LOWER);
  }
  if (a > b) {
    return COMPARISON_CONST(HIGHER);
  }
  return COMPARISON_CONST(EQUAL);
}

static CMPOUT CompareItem(const void *left, const void *right, void *context) {
  const SortTestItem *a = (const SortTestItem *)left;
  const SortTestItem *b = (const SortTestItem *)right;
  (void)context;
  if (a->key < b->key) {
    return COMPARISON_CONST(LOWER);
  }
  if (a->key > b->key) {
    return COMPARISON_CONST(HIGHER);
  }
  return COMPARISON_CONST(EQUAL);
}

static CMPOUT CompareTypedI32(const int32_t *left, const int32_t *right) {
  if (*left < *right) {
    return COMPARISON_CONST(LOWER);
  }
  if (*left > *right) {
    return COMPARISON_CONST(HIGHER);
  }
  return COMPARISON_CONST(EQUAL);
}

TEMPLATE_INSTANTIATE(Sort, Typed, I32, int32_t, CompareTypedI32);

static void TestUtility(void) {
  int32_t values[] = {1, 2, 3, 4, 5};
  TDELEGATE(Comparison) cmp = DELEGATE_FUNC(Comparison_Bind)(CompareI32, NULL);
  bool sorted = false;

  assert(MODULE_CALL(Sort, Utility, IsSorted,
                     (values, 5U, sizeof(int32_t), cmp, &sorted)) ==
         STATUS_CONST(SUCCESS));
  assert(sorted);

  assert(MODULE_CALL(Sort, Utility, Reverse, (values, 5U, sizeof(int32_t))) ==
         STATUS_CONST(SUCCESS));
  assert(values[0] == 5 && values[1] == 4 && values[2] == 3 && values[3] == 2 &&
         values[4] == 1);

  assert(MODULE_CALL(Sort, Utility, IsSorted,
                     (values, 5U, sizeof(int32_t), cmp, &sorted)) ==
         STATUS_CONST(SUCCESS));
  assert(!sorted);

  assert(MODULE_CALL(Sort, Utility, IsSorted,
                     (NULL, 1U, sizeof(int32_t), cmp, &sorted)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Sort, Utility, IsSorted,
                     (values, 5U, sizeof(int32_t), cmp, NULL)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Sort, Utility, Reverse, (values, 5U, 0U)) ==
         STATUS_CONST(INVALID_ARGUMENT));
}

static void TestArraySorts(void) {
  const int32_t expected[] = {-9, -1, 0, 2, 3, 3, 5, 8, 12, 42};
  const int32_t input[] = {12, 3, -1, 42, 0, 3, -9, 8, 5, 2};
  TDELEGATE(Comparison) cmp = DELEGATE_FUNC(Comparison_Bind)(CompareI32, NULL);
  int32_t work[10];
  int32_t scratch[10];
  size_t i;

  for (i = 0U; i < 6U; ++i) {
    memcpy(work, input, sizeof(input));
    switch (i) {
      case 0U:
        assert(MODULE_CALL(Sort, Array, Sort,
                           (work, 10U, sizeof(int32_t), cmp)) ==
               STATUS_CONST(SUCCESS));
        break;
      case 1U:
        assert(MODULE_CALL(Sort, Array, Stable,
                           (work, 10U, sizeof(int32_t), cmp)) ==
               STATUS_CONST(SUCCESS));
        break;
      case 2U:
        assert(MODULE_CALL(Sort, Array, Insertion,
                           (work, 10U, sizeof(int32_t), cmp)) ==
               STATUS_CONST(SUCCESS));
        break;
      case 3U:
        assert(MODULE_CALL(Sort, Array, Heap,
                           (work, 10U, sizeof(int32_t), cmp)) ==
               STATUS_CONST(SUCCESS));
        break;
      case 4U:
        assert(MODULE_CALL(Sort, Array, Intro,
                           (work, 10U, sizeof(int32_t), cmp)) ==
               STATUS_CONST(SUCCESS));
        break;
      default:
        assert(MODULE_CALL(Sort, Array, Merge,
                           (work, 10U, sizeof(int32_t), cmp)) ==
               STATUS_CONST(SUCCESS));
        break;
    }
    assert(memcmp(work, expected, sizeof(expected)) == 0);
  }

  memcpy(work, input, sizeof(input));
  assert(MODULE_CALL(Sort, Array, StableWithBuffer,
                     (work, 10U, sizeof(int32_t), cmp, scratch,
                      sizeof(int32_t))) == STATUS_CONST(INSUFFICIENT_SPACE));
  assert(MODULE_CALL(Sort, Array, StableWithBuffer,
                     (work, 10U, sizeof(int32_t), cmp, scratch,
                      sizeof(scratch))) == STATUS_CONST(SUCCESS));
  assert(memcmp(work, expected, sizeof(expected)) == 0);

  /* Stability check */
  {
    SortTestItem items[] = {{3, 1}, {1, 1}, {3, 2}, {2, 1}, {3, 3}, {1, 2}};
    TDELEGATE(Comparison) itemCmp =
        DELEGATE_FUNC(Comparison_Bind)(CompareItem, NULL);
    assert(MODULE_CALL(Sort, Array, Stable,
                       (items, 6U, sizeof(SortTestItem), itemCmp)) ==
           STATUS_CONST(SUCCESS));
    assert(items[0].key == 1 && items[0].order == 1);
    assert(items[1].key == 1 && items[1].order == 2);
    assert(items[2].key == 2 && items[2].order == 1);
    assert(items[3].key == 3 && items[3].order == 1);
    assert(items[4].key == 3 && items[4].order == 2);
    assert(items[5].key == 3 && items[5].order == 3);
  }
}

static void TestClassicalSorts(void) {
  const int32_t expected[] = {-5, 0, 1, 2, 2, 4, 7, 9};
  const int32_t input[] = {9, 2, 7, -5, 4, 2, 0, 1};
  TDELEGATE(Comparison) cmp = DELEGATE_FUNC(Comparison_Bind)(CompareI32, NULL);
  int32_t work[8];

#define RUN_CLASSICAL(NAME)                                                    \
  do {                                                                         \
    memcpy(work, input, sizeof(input));                                        \
    assert(MODULE_CALL(Sort, Classical, NAME,                                  \
                       (work, 8U, sizeof(int32_t), cmp)) ==                    \
           STATUS_CONST(SUCCESS));                                             \
    assert(memcmp(work, expected, sizeof(expected)) == 0);                     \
  } while (0)

  RUN_CLASSICAL(Bubble);
  RUN_CLASSICAL(Cocktail);
  RUN_CLASSICAL(Comb);
  RUN_CLASSICAL(Gnome);
  RUN_CLASSICAL(OddEven);
  RUN_CLASSICAL(Selection);
  RUN_CLASSICAL(DoubleSelection);
  RUN_CLASSICAL(Shell);
  RUN_CLASSICAL(Pancake);
  RUN_CLASSICAL(Quick);
  RUN_CLASSICAL(QuickThreeWay);

#undef RUN_CLASSICAL
}

static void TestIntegerRadix(void) {
  uint32_t u32[] = {500U, 10U, 0U, 999999U, 42U};
  uint32_t u32Buf[5];
  int32_t i32[] = {10, -100, 0, 50, -1};
  uint64_t u64[] = {UINT64_C(999999999999), UINT64_C(1), UINT64_C(5000)};
  int64_t i64[] = {INT64_C(10000000000), INT64_C(-10000000000), INT64_C(0)};

  assert(MODULE_CALL(Sort, Integer, Radix_U32,
                     (u32, 5U, MODULE_CONST(Sort, Order, ASCENDING))) ==
         STATUS_CONST(SUCCESS));
  assert(u32[0] == 0U && u32[1] == 10U && u32[2] == 42U && u32[3] == 500U &&
         u32[4] == 999999U);

  assert(MODULE_CALL(Sort, Integer, RadixWithBuffer_U32,
                     (u32, 5U, MODULE_CONST(Sort, Order, DESCENDING), u32Buf,
                      5U)) == STATUS_CONST(SUCCESS));
  assert(u32[0] == 999999U && u32[4] == 0U);

  assert(MODULE_CALL(Sort, Integer, Radix_I32,
                     (i32, 5U, MODULE_CONST(Sort, Order, ASCENDING))) ==
         STATUS_CONST(SUCCESS));
  assert(i32[0] == -100 && i32[1] == -1 && i32[2] == 0 && i32[3] == 10 &&
         i32[4] == 50);

  assert(MODULE_CALL(Sort, Integer, Radix_U64,
                     (u64, 3U, MODULE_CONST(Sort, Order, DESCENDING))) ==
         STATUS_CONST(SUCCESS));
  assert(u64[0] == UINT64_C(999999999999) && u64[2] == UINT64_C(1));

  assert(MODULE_CALL(Sort, Integer, Radix_I64,
                     (i64, 3U, MODULE_CONST(Sort, Order, ASCENDING))) ==
         STATUS_CONST(SUCCESS));
  assert(i64[0] == INT64_C(-10000000000) && i64[1] == 0 &&
         i64[2] == INT64_C(10000000000));
}

static void TestEsotericAndTyped(void) {
  TDELEGATE(Comparison) cmp = DELEGATE_FUNC(Comparison_Bind)(CompareI32, NULL);
  int32_t stalinData[] = {1, 3, 2, 4, 3, 5};
  size_t kept = 0U;
  int32_t stoogeData[] = {4, 1, 3, 2};
  int32_t slowData[] = {3, 1, 2};
  int32_t bogoData[] = {3, 2, 1};
  int32_t bozoData[] = {2, 1};
  int32_t miracleSorted[] = {1, 2, 3};
  int32_t miracleUnsorted[] = {3, 1, 2};
  int32_t bigDummy[130] = {0};
  int32_t typedData[] = {7, 2, 9, 1, 5};
  bool isSorted = false;

  assert(MODULE_CALL(Sort, Esoteric, Stalin,
                     (stalinData, 6U, sizeof(int32_t), cmp, &kept)) ==
         STATUS_CONST(SUCCESS));
  assert(kept == 4U && stalinData[0] == 1 && stalinData[1] == 3 &&
         stalinData[2] == 4 && stalinData[3] == 5);

  assert(MODULE_CALL(Sort, Esoteric, Stooge,
                     (stoogeData, 4U, sizeof(int32_t), cmp)) ==
         STATUS_CONST(SUCCESS));
  assert(stoogeData[0] == 1 && stoogeData[3] == 4);

  assert(MODULE_CALL(Sort, Esoteric, Slow,
                     (slowData, 3U, sizeof(int32_t), cmp)) ==
         STATUS_CONST(SUCCESS));
  assert(slowData[0] == 1 && slowData[1] == 2 && slowData[2] == 3);

  assert(MODULE_CALL(Sort, Esoteric, Bogo,
                     (bogoData, 3U, sizeof(int32_t), cmp, 42U, 10000U)) ==
         STATUS_CONST(SUCCESS));
  assert(bogoData[0] == 1 && bogoData[1] == 2 && bogoData[2] == 3);

  assert(MODULE_CALL(Sort, Esoteric, Bozo,
                     (bozoData, 2U, sizeof(int32_t), cmp, 7U, 1000U)) ==
         STATUS_CONST(SUCCESS));
  assert(bozoData[0] == 1 && bozoData[1] == 2);

  assert(MODULE_CALL(Sort, Esoteric, Miracle,
                     (miracleSorted, 3U, sizeof(int32_t), cmp, 2U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Sort, Esoteric, Miracle,
                     (miracleUnsorted, 3U, sizeof(int32_t), cmp, 2U)) ==
         STATUS_CONST(TIMEOUT));

  assert(MODULE_CALL(Sort, Esoteric, Stooge,
                     (bigDummy, 129U, sizeof(int32_t), cmp)) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_CALL(Sort, Esoteric, Slow,
                     (bigDummy, 21U, sizeof(int32_t), cmp)) ==
         STATUS_CONST(OUT_OF_RANGE));

  assert(MODULE_FUNC(Sort, Typed_I32, Sort)(typedData, 5U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Sort, Typed_I32, IsSorted)(typedData, 5U, &isSorted) ==
         STATUS_CONST(SUCCESS));
  assert(isSorted);
}

int main(void) {
  TestUtility();
  TestArraySorts();
  TestClassicalSorts();
  TestIntegerRadix();
  TestEsotericAndTyped();
  printf("Sort tests passed.\n");
  return 0;
}
