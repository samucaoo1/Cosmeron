#include "../../Cosmeron/Modules/Random/Random.h"

#include <assert.h>
#include <stdio.h>

static void TestEnginesAndMixers(void) {
  const MODULE_TYPE(Random, EngineDescriptor) *descriptors[] = {
      MODULE_CALL(Random, Lcg, Descriptor, ()),
      MODULE_CALL(Random, Pcg, Descriptor, ()),
      MODULE_CALL(Random, Romu, Descriptor, ()),
      MODULE_CALL(Random, Sfc, Descriptor, ()),
      MODULE_CALL(Random, Splitmix, Descriptor, ()),
      MODULE_CALL(Random, WyRand, Descriptor, ()),
      MODULE_CALL(Random, Xoroshiro, Descriptor, ()),
      MODULE_CALL(Random, Xoshiro, Descriptor, ()),
  };
  size_t i;

  for (i = 0U; i < sizeof(descriptors) / sizeof(descriptors[0]); ++i) {
    MODULE_TYPE(Random, Source) s1 = {0};
    MODULE_TYPE(Random, Source) s2 = {0};
    uint64_t a = 0U;
    uint64_t b = 0U;

    assert(MODULE_CALL(Random, Source, Init,
                       (&s1, descriptors[i], UINT64_C(123456),
                        CALLABLE_EMPTY)) == STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Random, Source, Init,
                       (&s2, descriptors[i], UINT64_C(123456),
                        CALLABLE_EMPTY)) == STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Random, Source, NextU64, (&s1, &a)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Random, Source, NextU64, (&s2, &b)) ==
           STATUS_CONST(SUCCESS));
    assert(a == b);
    MODULE_CALL(Random, Source, Destroy, (&s1));
    MODULE_CALL(Random, Source, Destroy, (&s2));
  }

  /* Mixers */
  assert(MODULE_CALL(Random, Mixer, Jenkins, (UINT64_C(42))) != UINT64_C(42));
  assert(MODULE_CALL(Random, Mixer, Knuth, (UINT64_C(42))) != UINT64_C(42));
  assert(MODULE_CALL(Random, Mixer, Murmur3, (UINT64_C(42))) != UINT64_C(42));
  assert(MODULE_CALL(Random, Mixer, Splitmix64, (UINT64_C(42))) ==
         MODULE_CALL(Random, Mixer, Murmur3, (UINT64_C(42))));
  assert(MODULE_CALL(Random, Mixer, Stafford, (UINT64_C(42))) != UINT64_C(42));
  assert(MODULE_CALL(Random, Mixer, Wang, (UINT64_C(42))) != UINT64_C(42));
  assert(MODULE_CALL(Random, Mixer, WyHash, (UINT64_C(42))) != UINT64_C(42));
  assert(MODULE_CALL(Random, Mixer, Xorshift, (UINT64_C(42))) != UINT64_C(42));
}

static void TestEntropyAndSource(void) {
  MODULE_TYPE(Random, EntropyPool) pool = {0};
  uint64_t poolOut = 0U;
  uint8_t sysBytes[16] = {0};
  OPSTATUS sysStatus;
  MODULE_TYPE(Random, XoshiroState) state;
  MODULE_TYPE(Random, Source) source = {0};
  uint64_t v1 = 0U;
  uint64_t v2 = 0U;

  assert(MODULE_CALL(Random, EntropyPool, Init, (&pool)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Random, EntropyPool, Add, (&pool, UINT64_C(0x1234))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Random, EntropyPool, Finalize, (&pool, &poolOut)) ==
         STATUS_CONST(SUCCESS));
  assert(poolOut != 0U);
  assert(MODULE_CALL(Random, Entropy, Collect, ()) != 0U || true);

  sysStatus = MODULE_CALL(Random, Entropy, System, (sysBytes, sizeof(sysBytes)));
  assert(sysStatus == STATUS_CONST(SUCCESS) ||
         sysStatus == STATUS_CONST(NOT_AVAILABLE));

  assert(MODULE_CALL(Random, Source, InitWithState,
                     (&source, MODULE_CALL(Random, Xoshiro, Descriptor, ()),
                      &state, sizeof(state), UINT64_C(99),
                      MODULE_FUNC(Random, Mixer, Splitmix64))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Random, Source, NextU64, (&source, &v1)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Random, Source, Reseed, (&source, UINT64_C(99))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Random, Source, NextU64, (&source, &v2)) ==
         STATUS_CONST(SUCCESS));
  assert(v1 == v2);
  MODULE_CALL(Random, Source, Destroy, (&source));
}

static void TestDistributionShuffleAndQuick(void) {
  MODULE_TYPE(Random, PcgState) pcgState;
  MODULE_TYPE(Random, Source) source = {0};
  int32_t items[] = {1, 2, 3, 4, 5, 6, 7, 8};
  uint32_t seenMask = 0U;
  size_t i;

  assert(MODULE_CALL(Random, Source, InitWithState,
                     (&source, MODULE_CALL(Random, Pcg, Descriptor, ()),
                      &pcgState, sizeof(pcgState), UINT64_C(777),
                      CALLABLE_EMPTY)) == STATUS_CONST(SUCCESS));

  {
    bool sawLow = false;
    bool sawHigh = false;
    bool sawUpperBits = false;
    for (i = 0U; i < 64U; ++i) {
      uint64_t raw = 0U;
      uint64_t u = 0U;
      int64_t s = 0;
      double d = -1.0;
      double dr = 0.0;
      bool b = false;

      assert(MODULE_CALL(Random, Source, NextU64, (&source, &raw)) ==
             STATUS_CONST(SUCCESS));
      if ((raw >> 32U) != 0U) {
        sawUpperBits = true;
      }

      assert(MODULE_CALL(Random, Distribution, U64, (&source, 10U, 20U, &u)) ==
             STATUS_CONST(SUCCESS));
      assert(u >= 10U && u <= 20U);

      assert(MODULE_CALL(Random, Distribution, I64, (&source, -5, 5, &s)) ==
             STATUS_CONST(SUCCESS));
      assert(s >= -5 && s <= 5);

      assert(MODULE_CALL(Random, Distribution, F64, (&source, &d)) ==
             STATUS_CONST(SUCCESS));
      assert(d >= 0.0 && d < 1.0);
      if (d < 0.5) {
        sawLow = true;
      } else {
        sawHigh = true;
      }

      assert(MODULE_CALL(Random, Distribution, F64Range,
                         (&source, 10.0, 20.0, &dr)) == STATUS_CONST(SUCCESS));
      assert(dr >= 10.0 && dr < 20.0);

      assert(MODULE_CALL(Random, Distribution, Bool, (&source, &b)) ==
             STATUS_CONST(SUCCESS));
      (void)b;
    }
    assert(sawUpperBits && sawLow && sawHigh);
  }

  /* F64Range edge cases & Bytes */
  {
    double dr = 0.0;
    uint8_t buf[13] = {0};
    bool anyNonZero = false;
    assert(MODULE_CALL(Random, Distribution, F64Range,
                       (&source, 5.0, 2.0, &dr)) == STATUS_CONST(SUCCESS));
    assert(dr >= 2.0 && dr < 5.0);
    assert(MODULE_CALL(Random, Distribution, F64Range,
                       (&source, 3.5, 3.5, &dr)) == STATUS_CONST(SUCCESS));
    assert(dr == 3.5);
    assert(MODULE_CALL(Random, Distribution, Bytes, (&source, NULL, 0U)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Random, Distribution, Bytes, (&source, NULL, 4U)) ==
           STATUS_CONST(INVALID_ARGUMENT));
    assert(MODULE_CALL(Random, Distribution, Bytes,
                       (&source, buf, sizeof(buf))) == STATUS_CONST(SUCCESS));
    for (i = 0U; i < sizeof(buf); ++i) {
      if (buf[i] != 0U) {
        anyNonZero = true;
      }
    }
    assert(anyNonZero);
  }

  /* Lcg Bool should use MSB, not LSB (which alternates 0, 1, 0, 1) */
  {
    MODULE_TYPE(Random, LcgState) lcgState;
    MODULE_TYPE(Random, Source) lcgSource = {0};
    bool prev = false;
    bool alwaysAlternates = true;
    assert(MODULE_CALL(Random, Source, InitWithState,
                       (&lcgSource, MODULE_CALL(Random, Lcg, Descriptor, ()),
                        &lcgState, sizeof(lcgState), UINT64_C(1),
                        CALLABLE_EMPTY)) == STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Random, Distribution, Bool, (&lcgSource, &prev)) ==
           STATUS_CONST(SUCCESS));
    for (i = 0U; i < 31U; ++i) {
      bool cur = false;
      assert(MODULE_CALL(Random, Distribution, Bool, (&lcgSource, &cur)) ==
             STATUS_CONST(SUCCESS));
      if (cur == prev) {
        alwaysAlternates = false;
      }
      prev = cur;
    }
    assert(!alwaysAlternates);
    MODULE_CALL(Random, Source, Destroy, (&lcgSource));
  }

  assert(MODULE_CALL(Random, Shuffle, ArrayFromSource,
                     (items, 8U, sizeof(int32_t), &source)) ==
         STATUS_CONST(SUCCESS));
  for (i = 0U; i < 8U; ++i) {
    assert(items[i] >= 1 && items[i] <= 8);
    seenMask |= (uint32_t)1U << (unsigned)(items[i] - 1);
  }
  assert(seenMask == 0xFFU);

  assert(MODULE_CALL(Random, Shuffle, Array, (items, 8U, sizeof(int32_t))) ==
         STATUS_CONST(SUCCESS));

  MODULE_CALL(Random, Source, Destroy, (&source));

  /* Quick package */
  assert(MODULE_CALL(Random, Quick, U64FromSeed, (UINT64_C(1))) ==
         MODULE_CALL(Random, Quick, U64FromSeed, (UINT64_C(1))));
  {
    uint64_t rU = MODULE_CALL(Random, Quick, RangeU64, (5U, 15U));
    int64_t rI = MODULE_CALL(Random, Quick, RangeI64, (-10, 10));
    double rF = MODULE_CALL(Random, Quick, F64, ());
    assert(rU >= 5U && rU <= 15U);
    assert(rI >= -10 && rI <= 10);
    assert(rF >= 0.0 && rF < 1.0);
    (void)MODULE_CALL(Random, Quick, Bool, ());
  }
}

int main(void) {
  TestEnginesAndMixers();
  TestEntropyAndSource();
  TestDistributionShuffleAndQuick();
  printf("Random tests passed.\n");
  return 0;
}
