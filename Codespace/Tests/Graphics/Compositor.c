#include "../../Cosmeron/Modules/Graphics/Graphics.h"

#include <assert.h>
#include <stdio.h>

static void TestCompositorText(void) {
  MODULE_TYPE(Graphics, Canvas) dst = {0};
  MODULE_TYPE(Graphics, Canvas) bg = {0};
  MODULE_TYPE(Graphics, Canvas) fg = {0};
  MODULE_TYPE(Graphics, Compositor) comp = {0};
  MODULE_TYPE(Text, Attribute, Cell) stBg =
      MODULE_FUNC(Text, Attribute, Default)();
  MODULE_TYPE(Text, Attribute, Cell) stFg =
      MODULE_FUNC(Text, Attribute, Default)();

  stBg.foreground = MODULE_FUNC(Text, Attribute, Color, RGB)(0U, 0U, 0U);
  stBg.background = MODULE_FUNC(Text, Attribute, Color, RGB)(10U, 20U, 30U);
  stFg.foreground = MODULE_FUNC(Text, Attribute, Color, RGB)(200U, 100U, 50U);
  stFg.background = MODULE_FUNC(Text, Attribute, Color, RGB)(210U, 220U, 230U);

  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&dst,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 8U,
                                                          .row = 4U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&bg,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 8U,
                                                          .row = 4U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&fg,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 3U,
                                                          .row = 2U})) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Canvas, Fill, (&bg, (uint32_t)'.', stBg)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Fill, (&fg, (uint32_t)' ', stFg)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Set,
                     (&fg,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 1U, .row = 1U},
                      (uint32_t)'X', stFg)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Compositor, Create, (&comp, 4U)) ==
         STATUS_CONST(SUCCESS));
  size_t iBg = 0U;
  size_t iFg = 0U;
  assert(MODULE_CALL(Graphics, Compositor, AddLayer,
                     (&comp, &fg, 10,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 2, .y = 1},
                      1.0f, &iFg)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Compositor, AddLayer,
                     (&comp, &bg, 1,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 0, .y = 0},
                      1.0f, &iBg)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Compositor, SetLayerColorKey,
                     (&comp, iFg, true, (uint32_t)' ')) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Compositor, Compose, (&comp, &dst)) ==
         STATUS_CONST(SUCCESS));

  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) outAttr = {0};
  /* Color-keyed space in fg leaves bg '.' visible */
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&dst,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 2U, .row = 1U},
                      &cp, &outAttr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'.');
  /* Non-keyed 'X' at fg(1,1) -> dst(3,2) */
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&dst,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 3U, .row = 2U},
                      &cp, &outAttr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'X');

  assert(MODULE_CALL(Graphics, Compositor, Destroy, (&comp)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&fg)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&bg)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&dst)) ==
         STATUS_CONST(SUCCESS));
}

static void TestCompositorPixelAndMismatch(void) {
  MODULE_TYPE(Graphics, Canvas) dst = {0};
  MODULE_TYPE(Graphics, Canvas) layerA = {0};
  MODULE_TYPE(Graphics, Canvas) layerB = {0};
  MODULE_TYPE(Graphics, Canvas) textMismatch = {0};
  MODULE_TYPE(Graphics, Compositor) comp = {0};

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&dst,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 6U, .y = 6U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&layerA,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 6U, .y = 6U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&layerB,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 4U, .y = 4U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&textMismatch,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 4U,
                                                          .row = 4U})) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&layerA, UINT32_C(0xFF000000))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&layerB, UINT32_C(0xFFFF0000))) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Compositor, Create, (&comp, 4U)) ==
         STATUS_CONST(SUCCESS));
  size_t iA = 0U;
  size_t iB = 0U;
  assert(MODULE_CALL(Graphics, Compositor, AddLayer,
                     (&comp, &layerA, 0,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 0, .y = 0},
                      1.0f, &iA)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Compositor, AddLayer,
                     (&comp, &layerB, 5,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 1, .y = 1},
                      0.5f, &iB)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Compositor, Compose, (&comp, &dst)) ==
         STATUS_CONST(SUCCESS));

  uint32_t c = 0U;
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&dst,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 2U, .y = 2U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Color, Red, (c)) >= 127U);

  /* Mode mismatch returns NOT_SUPPORTED */
  assert(MODULE_CALL(Graphics, Compositor, Compose, (&comp, &textMismatch)) ==
         STATUS_CONST(NOT_SUPPORTED));

  assert(MODULE_CALL(Graphics, Compositor, Destroy, (&comp)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&textMismatch)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&layerB)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&layerA)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&dst)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  TestCompositorText();
  TestCompositorPixelAndMismatch();
  printf("Graphics/Compositor tests passed!\n");
  return 0;
}
