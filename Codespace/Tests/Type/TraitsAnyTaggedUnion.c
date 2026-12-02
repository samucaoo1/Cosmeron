#include "../../Cosmeron/Core/Types/Any.h"
#include "../../Cosmeron/Core/Types/ByteTag.h"
#include "../../Cosmeron/Core/Types/Cast/Cast.h"
#include "../../Cosmeron/Core/Types/Optional.h"
#include "../../Cosmeron/Core/Types/Result.h"
#include "../../Cosmeron/Core/Types/TaggedUnion.h"
#include "../../Cosmeron/Core/Types/Traits.h"

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

TEMPLATE_INSTANTIATE(Optional, Int32, int32_t);
TEMPLATE_INSTANTIATE(Result, Int32, int32_t);

#define CHECK_TRUE(COND)                                                       \
  do {                                                                         \
    if (!(COND)) {                                                             \
      fprintf(stderr, "CHECK_TRUE failed at line %d: %s\n", __LINE__, #COND);  \
      return __LINE__;                                                         \
    }                                                                          \
  } while (0)

#define CHECK_STATUS(EXPR, EXPECTED)                                           \
  do {                                                                         \
    OPSTATUS _st = (EXPR);                                                     \
    if (_st != (EXPECTED)) {                                                   \
      fprintf(stderr, "CHECK_STATUS failed at line %d: got %d, expected %d\n", \
              __LINE__, (int)_st, (int)(EXPECTED));                            \
      return __LINE__;                                                         \
    }                                                                          \
  } while (0)

/* ========================================================================== */
/* Custom Lifecycle Test Types                                                */
/* ========================================================================== */

static int g_initCount = 0;
static int g_copyCount = 0;
static int g_moveCount = 0;
static int g_disposeCount = 0;

static void resetCounters(void) {
  g_initCount = 0;
  g_copyCount = 0;
  g_moveCount = 0;
  g_disposeCount = 0;
}

typedef struct SmallTracked {
  int32_t id;
  struct SmallTracked *selfPtr;
} SmallTracked;

typedef struct LargeTracked {
  int32_t id;
  struct LargeTracked *selfPtr;
  uint8_t padding[80];
} LargeTracked;

typedef struct OverAlignedType {
  _Alignas(64) uint8_t bytes[64];
} OverAlignedType;

static OPSTATUS smallInit(void *instance) {
  SmallTracked *s = (SmallTracked *)instance;
  s->id = 0;
  s->selfPtr = s;
  ++g_initCount;
  return STATUS_CONST(SUCCESS);
}

static void smallDispose(void *instance) {
  SmallTracked *s = (SmallTracked *)instance;
  s->id = -1;
  s->selfPtr = NULL;
  ++g_disposeCount;
}

static OPSTATUS smallCopy(void *destination, const void *source) {
  SmallTracked *dst = (SmallTracked *)destination;
  const SmallTracked *src = (const SmallTracked *)source;
  dst->id = src->id;
  dst->selfPtr = dst;
  ++g_copyCount;
  return STATUS_CONST(SUCCESS);
}

static void smallMove(void *destination, void *source) {
  SmallTracked *dst = (SmallTracked *)destination;
  SmallTracked *src = (SmallTracked *)source;
  dst->id = src->id;
  dst->selfPtr = dst;
  src->id = 0;
  src->selfPtr = NULL;
  ++g_moveCount;
}

static CMPOUT smallCompare(const void *left, const void *right) {
  const SmallTracked *a = (const SmallTracked *)left;
  const SmallTracked *b = (const SmallTracked *)right;
  if (a->id < b->id)
    return COMPARISON_CONST(LOWER);
  if (a->id > b->id)
    return COMPARISON_CONST(HIGHER);
  return COMPARISON_CONST(EQUAL);
}

static size_t smallHash(const void *instance) {
  const SmallTracked *s = (const SmallTracked *)instance;
  return (size_t)s->id * 2654435761U;
}

static const MODULE_TYPE(Type, Traits) * getSmallTrackedTraits(void) {
  static const MODULE_TYPE(Type, Traits) traits = {
      .name = "SmallTracked",
      .size = sizeof(SmallTracked),
      .alignment = _Alignof(SmallTracked),
      .category = MODULE_CONST(Type, Category, OBJECT),
      .flags = MODULE_CONST(Type, TraitFlag, NEEDS_DISPOSE),
      .init = smallInit,
      .dispose = smallDispose,
      .copy = smallCopy,
      .move = smallMove,
      .compare = smallCompare,
      .hash = smallHash};
  return &traits;
}

static OPSTATUS largeInit(void *instance) {
  LargeTracked *l = (LargeTracked *)instance;
  memset(l, 0, sizeof(*l));
  l->selfPtr = l;
  ++g_initCount;
  return STATUS_CONST(SUCCESS);
}

static void largeDispose(void *instance) {
  LargeTracked *l = (LargeTracked *)instance;
  l->id = -1;
  l->selfPtr = NULL;
  ++g_disposeCount;
}

static OPSTATUS largeCopy(void *destination, const void *source) {
  LargeTracked *dst = (LargeTracked *)destination;
  const LargeTracked *src = (const LargeTracked *)source;
  memcpy(dst, src, sizeof(*dst));
  dst->selfPtr = dst;
  ++g_copyCount;
  return STATUS_CONST(SUCCESS);
}

static void largeMove(void *destination, void *source) {
  LargeTracked *dst = (LargeTracked *)destination;
  LargeTracked *src = (LargeTracked *)source;
  memcpy(dst, src, sizeof(*dst));
  dst->selfPtr = dst;
  memset(src, 0, sizeof(*src));
  ++g_moveCount;
}

static CMPOUT largeCompare(const void *left, const void *right) {
  const LargeTracked *a = (const LargeTracked *)left;
  const LargeTracked *b = (const LargeTracked *)right;
  if (a->id < b->id)
    return COMPARISON_CONST(LOWER);
  if (a->id > b->id)
    return COMPARISON_CONST(HIGHER);
  return COMPARISON_CONST(EQUAL);
}

static const MODULE_TYPE(Type, Traits) * getLargeTrackedTraits(void) {
  static const MODULE_TYPE(Type, Traits) traits = {
      .name = "LargeTracked",
      .size = sizeof(LargeTracked),
      .alignment = _Alignof(LargeTracked),
      .category = MODULE_CONST(Type, Category, OBJECT),
      .flags = MODULE_CONST(Type, TraitFlag, NEEDS_DISPOSE) |
               MODULE_CONST(Type, TraitFlag, IS_DYNAMIC),
      .init = largeInit,
      .dispose = largeDispose,
      .copy = largeCopy,
      .move = largeMove,
      .compare = largeCompare,
      .hash = NULL};
  return &traits;
}

static const MODULE_TYPE(Type, Traits) * getOverAlignedTraits(void) {
  static const MODULE_TYPE(Type, Traits) traits = {
      .name = "OverAlignedType",
      .size = sizeof(OverAlignedType),
      .alignment = _Alignof(OverAlignedType),
      .category = MODULE_CONST(Type, Category, COMPOSITE),
      .flags = MODULE_CONST(Type, TraitFlag, TRIVIAL_COPY),
      .init = NULL,
      .dispose = NULL,
      .copy = NULL,
      .move = NULL,
      .compare = NULL,
      .hash = NULL};
  return &traits;
}

static const MODULE_TYPE(Type, Traits) * getOpaqueTraits(void) {
  static const MODULE_TYPE(Type, Traits) traits = {
      .name = "OpaqueType",
      .size = 16U,
      .alignment = 8U,
      .category = MODULE_CONST(Type, Category, COMPOSITE),
      .flags = MODULE_CONST(Type, TraitFlag, TRIVIAL_COPY),
      .init = NULL,
      .dispose = NULL,
      .copy = NULL,
      .move = NULL,
      .compare = NULL,
      .hash = NULL};
  return &traits;
}

/* ========================================================================== */
/* Optional & Result Self-Aliasing Helpers                                    */
/* ========================================================================== */

static OPSTATUS optAddTen(int32_t value, MODULE_TYPED(Optional, Int32) * out,
                          void *ctx) {
  (void)ctx;
  return MODULE_FUNC(Optional, Int32, Some)(out, value + 10);
}

static OPSTATUS resAddTen(int32_t value, MODULE_TYPED(Result, Int32) * out,
                          void *ctx) {
  (void)ctx;
  return MODULE_FUNC(Result, Int32, Ok)(out, value + 10);
}

static int32_t doubleInt32(int32_t value, void *ctx) {
  (void)ctx;
  return value * 2;
}

/* ========================================================================== */
/* Test Suites                                                                */
/* ========================================================================== */

static int testTraits(void) {
  const MODULE_TYPE(Type, Traits) *i32 = MODULE_FUNC(Type, Traits, Int32)();
  CHECK_TRUE(MODULE_FUNC(Type, Traits, IsValid)(i32));
  CHECK_TRUE(MODULE_FUNC(Type, Traits, IsNumeric)(i32));
  CHECK_TRUE(MODULE_FUNC(Type, Traits, IsSigned)(i32));
  CHECK_TRUE(MODULE_FUNC(Type, Traits, IsInteger)(i32));
  CHECK_TRUE(!MODULE_FUNC(Type, Traits, IsFloat)(i32));
  CHECK_TRUE(MODULE_FUNC(Type, Traits, IsTrivial)(i32));

  /* Float/Double/LongDouble +0.0 vs -0.0 hash consistency */
  float pf = 0.0f, nf = -0.0f;
  const MODULE_TYPE(Type, Traits) *f32 = MODULE_FUNC(Type, Traits, Float32)();
  CHECK_TRUE(MODULE_FUNC(Type, Traits, Equals)(f32, &pf, &nf));
  CHECK_TRUE(MODULE_FUNC(Type, Traits, Hash)(f32, &pf) ==
             MODULE_FUNC(Type, Traits, Hash)(f32, &nf));

  double pd = 0.0, nd = -0.0;
  const MODULE_TYPE(Type, Traits) *f64 = MODULE_FUNC(Type, Traits, Float64)();
  CHECK_TRUE(MODULE_FUNC(Type, Traits, Equals)(f64, &pd, &nd));
  CHECK_TRUE(MODULE_FUNC(Type, Traits, Hash)(f64, &pd) ==
             MODULE_FUNC(Type, Traits, Hash)(f64, &nd));

  long double pld = 0.0L, nld = -0.0L;
  const MODULE_TYPE(Type, Traits) *ldTraits =
      MODULE_FUNC(Type, Traits, LongDouble)();
  CHECK_TRUE(MODULE_FUNC(Type, Traits, Equals)(ldTraits, &pld, &nld));
  CHECK_TRUE(MODULE_FUNC(Type, Traits, Hash)(ldTraits, &pld) ==
             MODULE_FUNC(Type, Traits, Hash)(ldTraits, &nld));

  /* Non-zero long double deterministic hash (no uninitialized padding read) */
  long double ld1, ld2;
  memset(&ld1, 0xAA, sizeof(ld1));
  memset(&ld2, 0x55, sizeof(ld2));
  ld1 = 3.14159265358979323846L;
  ld2 = 3.14159265358979323846L;
  CHECK_TRUE(MODULE_FUNC(Type, Traits, Hash)(ldTraits, &ld1) ==
             MODULE_FUNC(Type, Traits, Hash)(ldTraits, &ld2));

  /* Compare/Equals consistency for NULL and non-comparable opaque types */
  const MODULE_TYPE(Type, Traits) *opaque = getOpaqueTraits();
  uint8_t bufA[16] = {1};
  uint8_t bufB[16] = {2};
  CHECK_TRUE(MODULE_FUNC(Type, Traits, Equals)(opaque, NULL, NULL));
  CHECK_TRUE(MODULE_FUNC(Type, Traits, Equals)(opaque, bufA, bufA));
  CHECK_TRUE(!MODULE_FUNC(Type, Traits, Equals)(opaque, bufA, bufB));
  CHECK_TRUE(MODULE_FUNC(Type, Traits, Compare)(opaque, bufA, bufB) !=
             COMPARISON_CONST(EQUAL));

  /* Swap with >64B custom movable type must invoke move (not raw memcpy) */
  resetCounters();
  const MODULE_TYPE(Type, Traits) *lt = getLargeTrackedTraits();
  LargeTracked la, lb;
  CHECK_STATUS(MODULE_FUNC(Type, Traits, Init)(lt, &la), STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Type, Traits, Init)(lt, &lb), STATUS_CONST(SUCCESS));
  la.id = 111;
  lb.id = 222;
  CHECK_STATUS(MODULE_FUNC(Type, Traits, Swap)(lt, &la, &lb),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(la.id == 222 && la.selfPtr == &la);
  CHECK_TRUE(lb.id == 111 && lb.selfPtr == &lb);
  CHECK_TRUE(g_moveCount == 3);

  /* Swap with <=64B custom movable type (aligned stack buffer) */
  resetCounters();
  const MODULE_TYPE(Type, Traits) *st = getSmallTrackedTraits();
  SmallTracked sa, sb;
  CHECK_STATUS(MODULE_FUNC(Type, Traits, Init)(st, &sa), STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Type, Traits, Init)(st, &sb), STATUS_CONST(SUCCESS));
  sa.id = 10;
  sb.id = 20;
  CHECK_STATUS(MODULE_FUNC(Type, Traits, Swap)(st, &sa, &sb),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(sa.id == 20 && sa.selfPtr == &sa);
  CHECK_TRUE(sb.id == 10 && sb.selfPtr == &sb);
  CHECK_TRUE(g_moveCount == 3);

  /* MoveArray with overlap in both directions (dest > src and dest < src) */
  SmallTracked arr[6];
  CHECK_STATUS(MODULE_FUNC(Type, Traits, InitArray)(st, arr, 6U),
               STATUS_CONST(SUCCESS));
  for (int32_t i = 0; i < 6; ++i) {
    arr[i].id = i + 1;
  }
  /* Shift right: arr[0..3] -> arr[2..5] */
  CHECK_STATUS(MODULE_FUNC(Type, Traits, MoveArray)(st, &arr[2], &arr[0], 4U),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(arr[2].id == 1 && arr[2].selfPtr == &arr[2]);
  CHECK_TRUE(arr[3].id == 2 && arr[3].selfPtr == &arr[3]);
  CHECK_TRUE(arr[4].id == 3 && arr[4].selfPtr == &arr[4]);
  CHECK_TRUE(arr[5].id == 4 && arr[5].selfPtr == &arr[5]);
  /* Shift left: arr[2..5] -> arr[0..3] */
  CHECK_STATUS(MODULE_FUNC(Type, Traits, MoveArray)(st, &arr[0], &arr[2], 4U),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(arr[0].id == 1 && arr[0].selfPtr == &arr[0]);
  CHECK_TRUE(arr[1].id == 2 && arr[1].selfPtr == &arr[1]);
  CHECK_TRUE(arr[2].id == 3 && arr[2].selfPtr == &arr[2]);
  CHECK_TRUE(arr[3].id == 4 && arr[3].selfPtr == &arr[3]);
  MODULE_FUNC(Type, Traits, DisposeArray)(st, arr, 6U);

  return 0;
}

static int testAny(void) {
  /* Traits descriptor names */
  CHECK_TRUE(strcmp(MODULE_FUNC(Type, Any, Traits)()->name, "TType_Any") == 0);
  CHECK_TRUE(strcmp(MODULE_FUNC(Type, Any32, Traits)()->name, "TType_Any32") ==
             0);
  CHECK_TRUE(strcmp(MODULE_FUNC(Type, Any64, Traits)()->name, "TType_Any64") ==
             0);

  /* SBO inline primitives */
  MODULE_TYPE(Type, Any) anyA = {0};
  MODULE_FUNC(Type, Any, Init)(&anyA);
  CHECK_TRUE(MODULE_FUNC(Type, Any, IsEmpty)(&anyA));
  CHECK_STATUS(MODULE_FUNC(Type, Any, Set_Int32)(&anyA, 42),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Type, Any, IsInline)(&anyA));
  int32_t outVal = 0;
  CHECK_STATUS(MODULE_FUNC(Type, Any, Get_Int32)(&anyA, &outVal),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(outVal == 42);

  /* Over-aligned type rejected cleanly */
  OverAlignedType over = {0};
  CHECK_STATUS(
      MODULE_FUNC(Type, Any, Emplace)(&anyA, getOverAlignedTraits(), &over),
      STATUS_CONST(NOT_SUPPORTED));
  /* Original value preserved on Emplace failure */
  CHECK_TRUE(MODULE_FUNC(Type, Any, IsType)(
      &anyA, MODULE_FUNC(Type, Traits, Int32)()));
  MODULE_FUNC(Type, Any, Dispose)(&anyA);

  /* Custom SmallTracked (inline in Any32) & LargeTracked (heap in Any, inline
   * in Any128) */
  resetCounters();
  const MODULE_TYPE(Type, Traits) *st = getSmallTrackedTraits();
  const MODULE_TYPE(Type, Traits) *lt = getLargeTrackedTraits();

  SmallTracked sSrc;
  smallInit(&sSrc);
  sSrc.id = 77;
  MODULE_TYPE(Type, Any32) a32 = {0};
  MODULE_FUNC(Type, Any32, Init)(&a32);
  CHECK_STATUS(MODULE_FUNC(Type, Any32, Emplace)(&a32, st, &sSrc),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Type, Any32, IsInline)(&a32));
  const SmallTracked *sPtr =
      (const SmallTracked *)MODULE_FUNC(Type, Any32, RawPointer)(&a32);
  CHECK_TRUE(sPtr != NULL && sPtr->id == 77 && sPtr->selfPtr == sPtr);

  /* View / ConstView cross-size CloneView & MoveView */
  MODULE_TYPE(Type, Any64) a64 = {0};
  MODULE_FUNC(Type, Any64, Init)(&a64);
  CHECK_STATUS(
      MODULE_FUNC(Type, AnyConversion, CloneView)(
          MODULE_FUNC(Type, Any64, View)(&a64),
          MODULE_FUNC(Type, Any32, ConstView)(&a32)),
      STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Type, Any64, Equals)(
      &a64, &(MODULE_TYPE(Type, Any64)){0}) == false);
  const SmallTracked *sPtr64 =
      (const SmallTracked *)MODULE_FUNC(Type, Any64, RawPointer)(&a64);
  CHECK_TRUE(sPtr64 != NULL && sPtr64->id == 77 && sPtr64->selfPtr == sPtr64);

  /* Heap-to-heap Swap on Any */
  LargeTracked l1, l2;
  largeInit(&l1);
  largeInit(&l2);
  l1.id = 1001;
  l2.id = 2002;
  MODULE_TYPE(Type, Any) h1 = {0}, h2 = {0};
  MODULE_FUNC(Type, Any, Init)(&h1);
  MODULE_FUNC(Type, Any, Init)(&h2);
  CHECK_STATUS(MODULE_FUNC(Type, Any, Emplace)(&h1, lt, &l1),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Type, Any, Emplace)(&h2, lt, &l2),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(!MODULE_FUNC(Type, Any, IsInline)(&h1));
  CHECK_TRUE(!MODULE_FUNC(Type, Any, IsInline)(&h2));
  const void *p1Before = MODULE_FUNC(Type, Any, RawPointer)(&h1);
  const void *p2Before = MODULE_FUNC(Type, Any, RawPointer)(&h2);
  CHECK_STATUS(MODULE_FUNC(Type, Any, Swap)(&h1, &h2), STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Type, Any, RawPointer)(&h1) == p2Before);
  CHECK_TRUE(MODULE_FUNC(Type, Any, RawPointer)(&h2) == p1Before);

  /* TaggedUnion <-> Any roundtrip */
  MODULE_TYPE(Type, TaggedUnion) tu =
      MODULE_FUNC(Type, TaggedUnion, From_CString)("hello");
  MODULE_TYPE(Type, Any) fromTu = {0};
  MODULE_FUNC(Type, Any, Init)(&fromTu);
  CHECK_STATUS(MODULE_FUNC(Type, Any, FromTaggedUnion)(&fromTu, &tu),
               STATUS_CONST(SUCCESS));
  MODULE_TYPE(Type, TaggedUnion) backTu = {0};
  CHECK_STATUS(MODULE_FUNC(Type, Any, ToTaggedUnion)(&fromTu, &backTu),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Type, TaggedUnion, Equals)(&tu, &backTu));

  MODULE_FUNC(Type, Any, Dispose)(&fromTu);
  MODULE_FUNC(Type, Any, Dispose)(&h1);
  MODULE_FUNC(Type, Any, Dispose)(&h2);
  MODULE_FUNC(Type, Any32, Dispose)(&a32);
  MODULE_FUNC(Type, Any64, Dispose)(&a64);
  smallDispose(&sSrc);
  largeDispose(&l1);
  largeDispose(&l2);
  return 0;
}

static int testTaggedUnion(void) {
  /* NULL safety on ByteSliceTraits->compare and RawPointerTraits->compare */
  MODULE_TYPE(Type, TaggedUnion) tuBytes =
      MODULE_FUNC(Type, TaggedUnion, From_Bytes)("abc", 3U);
  const MODULE_TYPE(Type, Traits) *bsTraits =
      MODULE_FUNC(Type, TaggedUnion, TraitsOf)(&tuBytes);
  CHECK_TRUE(bsTraits != NULL);
  CHECK_TRUE(strcmp(bsTraits->name, "TType_ByteSlice") == 0);
  CHECK_TRUE(bsTraits->compare(NULL, &tuBytes.value.as.bytes) ==
             COMPARISON_CONST(LOWER));
  CHECK_TRUE(bsTraits->compare(&tuBytes.value.as.bytes, NULL) ==
             COMPARISON_CONST(HIGHER));

  int dummy = 1;
  MODULE_TYPE(Type, TaggedUnion) tuPtr =
      MODULE_FUNC(Type, TaggedUnion, From_RawPointer)(&dummy);
  const MODULE_TYPE(Type, Traits) *rpTraits =
      MODULE_FUNC(Type, TaggedUnion, TraitsOf)(&tuPtr);
  CHECK_TRUE(rpTraits != NULL);
  CHECK_TRUE(rpTraits->compare(NULL, &tuPtr.value.as.rawPointer) ==
             COMPARISON_CONST(LOWER));
  CHECK_TRUE(rpTraits->compare(&tuPtr.value.as.rawPointer, NULL) ==
             COMPARISON_CONST(HIGHER));

  /* CoerceFloat64 overflow from LongDouble */
  MODULE_TYPE(Type, TaggedUnion) tuLd =
      MODULE_FUNC(Type, TaggedUnion, From_LongDouble)(LDBL_MAX);
  double outD = 0.0;
  if ((long double)DBL_MAX < LDBL_MAX) {
    CHECK_STATUS(MODULE_FUNC(Type, TaggedUnion, CoerceFloat64)(&tuLd, &outD),
                 STATUS_CONST(ARITHMETIC_OVERFLOW));
  }
  MODULE_TYPE(Type, TaggedUnion) tuLdOk =
      MODULE_FUNC(Type, TaggedUnion, From_LongDouble)(123.5L);
  CHECK_STATUS(MODULE_FUNC(Type, TaggedUnion, CoerceFloat64)(&tuLdOk, &outD),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(outD == 123.5);

  return 0;
}

static int testOptionalResultByteTagCast(void) {
  /* Optional_AndThen self-aliasing */
  MODULE_TYPED(Optional, Int32) opt = {0};
  CHECK_STATUS(MODULE_FUNC(Optional, Int32, Some)(&opt, 5),
               STATUS_CONST(SUCCESS));
  MODULE_DELEGATE(Optional, Int32, BindFunction) optBind =
      MODULE_DELEGATE_FUNC(Optional, Int32, BindFunction_Bind)(optAddTen, NULL);
  CHECK_STATUS(MODULE_FUNC(Optional, Int32, AndThen)(&opt, optBind, &opt),
               STATUS_CONST(SUCCESS));
  int32_t ov = 0;
  CHECK_STATUS(MODULE_FUNC(Optional, Int32, Value)(&opt, &ov),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(ov == 15);

  /* Result_AndThen and Result_Err/Map self-aliasing */
  MODULE_TYPED(Result, Int32) res = {0};
  CHECK_STATUS(MODULE_FUNC(Result, Int32, Ok)(&res, 7),
               STATUS_CONST(SUCCESS));
  MODULE_DELEGATE(Result, Int32, BindFunction) resBind =
      MODULE_DELEGATE_FUNC(Result, Int32, BindFunction_Bind)(resAddTen, NULL);
  CHECK_STATUS(MODULE_FUNC(Result, Int32, AndThen)(&res, resBind, &res),
               STATUS_CONST(SUCCESS));
  int32_t rv = 0;
  CHECK_STATUS(MODULE_FUNC(Result, Int32, Value)(&res, &rv),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(rv == 17);

  MODULE_TYPE(Condition, Error) err;
  MODULE_FUNC(Condition, Error, Create)(&err, STATUS_CONST(NOT_FOUND),
                                        "missing");
  CHECK_STATUS(MODULE_FUNC(Result, Int32, Err)(&res, &err),
               STATUS_CONST(SUCCESS));
  MODULE_DELEGATE(Result, Int32, MapFunction) resMap =
      MODULE_DELEGATE_FUNC(Result, Int32, MapFunction_Bind)(doubleInt32, NULL);
  CHECK_STATUS(MODULE_FUNC(Result, Int32, Map)(&res, resMap, &res),
               STATUS_CONST(SUCCESS));
  MODULE_TYPE(Condition, Error) outErr = {0};
  CHECK_STATUS(MODULE_FUNC(Result, Int32, Error)(&res, &outErr),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(outErr.code == STATUS_CONST(NOT_FOUND));

  /* ByteTag_Compare direct CMPOUT */
  MODULE_TYPE(Type, ByteTag32) t1 = {0}, t2 = {0};
  Type_ByteTag32_Init(&t1);
  Type_ByteTag32_Init(&t2);
  CHECK_STATUS(OBJECT_CALL(&t1, FromString, "AAAA"), STATUS_CONST(SUCCESS));
  CHECK_STATUS(OBJECT_CALL(&t2, FromString, "BBBB"), STATUS_CONST(SUCCESS));
  CHECK_TRUE(OBJECT_CALL(&t1, Compare, &t2) == COMPARISON_CONST(LOWER));
  CHECK_TRUE(OBJECT_CALL(&t2, Compare, &t1) == COMPARISON_CONST(HIGHER));
  CHECK_TRUE(OBJECT_CALL(&t1, Compare, &t1) == COMPARISON_CONST(EQUAL));
  CHECK_TRUE(Type_ByteTag32_Compare(NULL, &t1) == COMPARISON_CONST(LOWER));
  CHECK_TRUE(Type_ByteTag32_Compare(&t1, NULL) == COMPARISON_CONST(HIGHER));

  /* Cast float -> int32/uint32 boundary UB fix */
  int32_t ci32 = 0;
  uint32_t cu32 = 0;
  CHECK_STATUS(MODULE_FUNC(Cast, Float, FloattoI32)(2147483648.0f, &ci32),
               STATUS_CONST(ARITHMETIC_OVERFLOW));
  CHECK_STATUS(MODULE_FUNC(Cast, Float, FloattoU32)(4294967296.0f, &cu32),
               STATUS_CONST(ARITHMETIC_OVERFLOW));
  CHECK_STATUS(MODULE_FUNC(Cast, Float, FloattoI32)(2147483520.0f, &ci32),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(ci32 == 2147483520);
  CHECK_STATUS(MODULE_FUNC(Cast, Float, FloattoU32)(4294967040.0f, &cu32),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(cu32 == 4294967040U);

  return 0;
}

int main(void) {
  int rc = testTraits();
  if (rc != 0)
    return rc;
  rc = testAny();
  if (rc != 0)
    return rc;
  rc = testTaggedUnion();
  if (rc != 0)
    return rc;
  rc = testOptionalResultByteTagCast();
  if (rc != 0)
    return rc;
  return 0;
}
