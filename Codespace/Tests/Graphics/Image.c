#include "../../Cosmeron/Modules/Graphics/Graphics.h"

#include <assert.h>
#include <stdio.h>

static void FillPatternCanvas(MODULE_TYPE(Graphics, Canvas) *cv,
                              bool withAlpha) {
  for (uint32_t y = 0U; y < cv->size.y; ++y) {
    for (uint32_t x = 0U; x < cv->size.x; ++x) {
      uint8_t r = (uint8_t)((x * 37U + y * 13U) & 0xFFU);
      uint8_t g = (uint8_t)((x * 11U + y * 53U) & 0xFFU);
      uint8_t b = (uint8_t)((x * 7U + y * 29U) & 0xFFU);
      uint8_t a = withAlpha ? (uint8_t)(((x + y) % 3U == 0U) ? 0x80U : 0xFFU)
                            : 0xFFU;
      if (x >= 2U && x <= 5U && y == 1U) {
        r = 0xAAU;
        g = 0xBBU;
        b = 0xCCU;
        a = 0xFFU;
      }
      assert(MODULE_CALL(Graphics, Canvas, SetPixel,
                         (cv, (MODULE_TYPED(Tuple, Dual, UInt32)){.x = x, .y = y},
                          MODULE_CALL(Graphics, Color, Pack, (a, r, g, b)))) ==
             STATUS_CONST(SUCCESS));
    }
  }
}

static void TestPPMRoundtrip(void) {
  MODULE_TYPE(Graphics, Canvas) src = {0};
  MODULE_TYPE(Graphics, Canvas) dst = {0};
  uint8_t *buf = NULL;
  size_t len = 0U;

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&src, (MODULE_TYPED(Tuple, Dual, UInt32)){
                                .x = 8U, .y = 6U})) == STATUS_CONST(SUCCESS));
  FillPatternCanvas(&src, false);

  assert(MODULE_CALL(Graphics, Image, EncodePPM, (&src, &buf, &len)) ==
         STATUS_CONST(SUCCESS));
  assert(buf != NULL && len > 0U);
  assert(MODULE_CALL(Graphics, Image, DecodeAuto, (buf, len, &dst)) ==
         STATUS_CONST(SUCCESS));
  assert(dst.size.x == 8U && dst.size.y == 6U);

  for (uint32_t y = 0U; y < 6U; ++y) {
    for (uint32_t x = 0U; x < 8U; ++x) {
      uint32_t c0 = 0U;
      uint32_t c1 = 0U;
      assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                         (&src,
                          (MODULE_TYPED(Tuple, Dual, UInt32)){.x = x, .y = y},
                          &c0)) == STATUS_CONST(SUCCESS));
      assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                         (&dst,
                          (MODULE_TYPED(Tuple, Dual, UInt32)){.x = x, .y = y},
                          &c1)) == STATUS_CONST(SUCCESS));
      assert(c0 == c1);
    }
  }

  MODULE_CALL(Graphics, Image, FreeBuffer, (&buf));
  assert(buf == NULL);
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&dst)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&src)) ==
         STATUS_CONST(SUCCESS));
}

static void TestBMPRoundtrip(void) {
  MODULE_TYPE(Graphics, Canvas) src = {0};
  MODULE_TYPE(Graphics, Canvas) dst = {0};
  uint8_t *buf = NULL;
  size_t len = 0U;

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&src, (MODULE_TYPED(Tuple, Dual, UInt32)){
                                .x = 9U, .y = 7U})) == STATUS_CONST(SUCCESS));
  FillPatternCanvas(&src, true);

  assert(MODULE_CALL(Graphics, Image, EncodeBMP, (&src, &buf, &len)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Image, DecodeAuto, (buf, len, &dst)) ==
         STATUS_CONST(SUCCESS));
  assert(dst.size.x == 9U && dst.size.y == 7U);

  for (uint32_t y = 0U; y < 7U; ++y) {
    for (uint32_t x = 0U; x < 9U; ++x) {
      uint32_t c0 = 0U;
      uint32_t c1 = 0U;
      assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                         (&src,
                          (MODULE_TYPED(Tuple, Dual, UInt32)){.x = x, .y = y},
                          &c0)) == STATUS_CONST(SUCCESS));
      assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                         (&dst,
                          (MODULE_TYPED(Tuple, Dual, UInt32)){.x = x, .y = y},
                          &c1)) == STATUS_CONST(SUCCESS));
      assert(c0 == c1);
    }
  }

  MODULE_CALL(Graphics, Image, FreeBuffer, (&buf));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&dst)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&src)) ==
         STATUS_CONST(SUCCESS));
}

static void TestQOIRoundtripAndInvalid(void) {
  MODULE_TYPE(Graphics, Canvas) src = {0};
  MODULE_TYPE(Graphics, Canvas) dst = {0};
  uint8_t *buf = NULL;
  size_t len = 0U;
  static const uint8_t badData[16] = {0};

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&src, (MODULE_TYPED(Tuple, Dual, UInt32)){
                                .x = 12U, .y = 10U})) == STATUS_CONST(SUCCESS));
  FillPatternCanvas(&src, true);

  assert(MODULE_CALL(Graphics, Image, EncodeQOI, (&src, &buf, &len)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Image, DecodeAuto, (buf, len, &dst)) ==
         STATUS_CONST(SUCCESS));
  assert(dst.size.x == 12U && dst.size.y == 10U);

  for (uint32_t y = 0U; y < 10U; ++y) {
    for (uint32_t x = 0U; x < 12U; ++x) {
      uint32_t c0 = 0U;
      uint32_t c1 = 0U;
      assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                         (&src,
                          (MODULE_TYPED(Tuple, Dual, UInt32)){.x = x, .y = y},
                          &c0)) == STATUS_CONST(SUCCESS));
      assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                         (&dst,
                          (MODULE_TYPED(Tuple, Dual, UInt32)){.x = x, .y = y},
                          &c1)) == STATUS_CONST(SUCCESS));
      assert(c0 == c1);
    }
  }

  assert(MODULE_CALL(Graphics, Image, DecodeAuto,
                     (badData, sizeof(badData), &dst)) ==
         STATUS_CONST(INVALID_SEQUENCE));

  MODULE_CALL(Graphics, Image, FreeBuffer, (&buf));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&dst)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&src)) ==
         STATUS_CONST(SUCCESS));
}

static void TestPNGRoundtripAndCRC(void) {
  MODULE_TYPE(Graphics, Canvas) src = {0};
  MODULE_TYPE(Graphics, Canvas) dst = {0};
  uint8_t *buf = NULL;
  size_t len = 0U;

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&src, (MODULE_TYPED(Tuple, Dual, UInt32)){
                                .x = 11U, .y = 9U})) == STATUS_CONST(SUCCESS));
  FillPatternCanvas(&src, true);

  assert(MODULE_CALL(Graphics, Image, EncodePNG, (&src, &buf, &len)) ==
         STATUS_CONST(SUCCESS));
  assert(buf != NULL && len > 33U);
  assert(MODULE_CALL(Graphics, Image, DecodeAuto, (buf, len, &dst)) ==
         STATUS_CONST(SUCCESS));
  assert(dst.size.x == 11U && dst.size.y == 9U);

  for (uint32_t y = 0U; y < 9U; ++y) {
    for (uint32_t x = 0U; x < 11U; ++x) {
      uint32_t c0 = 0U;
      uint32_t c1 = 0U;
      assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                         (&src,
                          (MODULE_TYPED(Tuple, Dual, UInt32)){.x = x, .y = y},
                          &c0)) == STATUS_CONST(SUCCESS));
      assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                         (&dst,
                          (MODULE_TYPED(Tuple, Dual, UInt32)){.x = x, .y = y},
                          &c1)) == STATUS_CONST(SUCCESS));
      assert(c0 == c1);
    }
  }

  /* Corrupt a byte in IHDR payload to trigger CRC mismatch */
  buf[18] ^= 0x01U;
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&dst)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Image, DecodePNG, (buf, len, &dst)) ==
         STATUS_CONST(INVALID_SEQUENCE));

  MODULE_CALL(Graphics, Image, FreeBuffer, (&buf));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&src)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  TestPPMRoundtrip();
  TestBMPRoundtrip();
  TestQOIRoundtripAndInvalid();
  TestPNGRoundtripAndCRC();
  printf("Graphics/Image tests passed!\n");
  return 0;
}
