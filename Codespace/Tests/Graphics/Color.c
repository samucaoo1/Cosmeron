#include "../../Cosmeron/Modules/Graphics/Graphics.h"

#include <assert.h>
#include <stdio.h>

static void TestColorHelpers(void) {
  uint32_t c = MODULE_CALL(Graphics, Color, Pack, (0x80U, 0xFFU, 0x40U, 0x20U));
  assert(MODULE_CALL(Graphics, Color, Alpha, (c)) == 0x80U);
  assert(MODULE_CALL(Graphics, Color, Red, (c)) == 0xFFU);
  assert(MODULE_CALL(Graphics, Color, Green, (c)) == 0x40U);
  assert(MODULE_CALL(Graphics, Color, Blue, (c)) == 0x20U);
  assert(MODULE_CALL(Graphics, Color, ToRGB, (c)) == UINT32_C(0x00FF4020));
  assert(MODULE_CALL(Graphics, Color, FromRGB, (UINT32_C(0x00112233))) ==
         UINT32_C(0xFF112233));

  uint32_t blended = MODULE_CALL(Graphics, Color, Blend,
                                 (UINT32_C(0xFF000000), UINT32_C(0x80FF0000),
                                  MODULE_CONST(Graphics, BlendMode, ALPHA)));
  assert(MODULE_CALL(Graphics, Color, Red, (blended)) >= 127U);

  uint32_t added = MODULE_CALL(Graphics, Color, Blend,
                               (UINT32_C(0xFF808080), UINT32_C(0xFF909090),
                                MODULE_CONST(Graphics, BlendMode, ADD)));
  assert(added == UINT32_C(0xFFFFFFFF));

  uint32_t lerped = MODULE_CALL(Graphics, Color, Lerp,
                                (UINT32_C(0xFF000000), UINT32_C(0xFFFFFFFF),
                                 0.5f));
  assert(MODULE_CALL(Graphics, Color, Red, (lerped)) >= 127U &&
         MODULE_CALL(Graphics, Color, Red, (lerped)) <= 128U);
}

static void TestPalette(void) {
  MODULE_TYPE(Graphics, Palette) pal = {0};
  assert(MODULE_CALL(Graphics, Palette, Create, (&pal, 256U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Palette, LoadANSI16, (&pal)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Palette, Count, (&pal)) == 16U);

  size_t idx = 999U;
  assert(MODULE_CALL(Graphics, Palette, FindNearest,
                     (&pal, UINT32_C(0xFFFE0102), &idx)) ==
         STATUS_CONST(SUCCESS));
  assert(idx == 9U);

  assert(MODULE_CALL(Graphics, Palette, LoadXTerm256, (&pal)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Palette, Count, (&pal)) == 256U);

  uint32_t color = 0U;
  assert(MODULE_CALL(Graphics, Palette, GetColor, (&pal, 232U, &color)) ==
         STATUS_CONST(SUCCESS));
  assert(color == UINT32_C(0xFF080808));

  assert(MODULE_CALL(Graphics, Palette, Destroy, (&pal)) ==
         STATUS_CONST(SUCCESS));
}

static void TestGradient(void) {
  MODULE_TYPE(Graphics, Gradient) grad = {0};
  assert(MODULE_CALL(Graphics, Gradient, Create, (&grad, 4U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Gradient, AddStop,
                     (&grad, 1.0f, UINT32_C(0xFF0000FF))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Gradient, AddStop,
                     (&grad, 0.0f, UINT32_C(0xFFFF0000))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Gradient, Count, (&grad)) == 2U);

  uint32_t mid = MODULE_CALL(Graphics, Gradient, Sample, (&grad, 0.5f));
  assert(MODULE_CALL(Graphics, Color, Red, (mid)) >= 127U);
  assert(MODULE_CALL(Graphics, Color, Blue, (mid)) >= 127U);

  uint32_t ramp[5] = {0};
  assert(MODULE_CALL(Graphics, Gradient, SampleRange, (&grad, ramp, 5U)) ==
         STATUS_CONST(SUCCESS));
  assert(ramp[0] == UINT32_C(0xFFFF0000));
  assert(ramp[4] == UINT32_C(0xFF0000FF));

  assert(MODULE_CALL(Graphics, Gradient, Destroy, (&grad)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  TestColorHelpers();
  TestPalette();
  TestGradient();
  printf("Graphics/Color tests passed!\n");
  return 0;
}
