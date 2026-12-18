#include "../../Cosmeron/Modules/Graphics/Graphics.h"

#include <assert.h>
#include <stdio.h>

static void TestRasterTextCanvas(void) {
  MODULE_TYPE(Graphics, Canvas) canvas = {0};
  MODULE_TYPE(Text, Attribute, Cell) style =
      MODULE_FUNC(Text, Attribute, Default)();
  MODULE_TYPE(Graphics, Brush) brush =
      MODULE_CALL(Graphics, Raster, BrushCell, ((uint32_t)'#', style));

  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 20U,
                                                          .row = 12U})) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Raster, Line,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 0, .y = 0},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 5, .y = 0},
                      brush)) == STATUS_CONST(SUCCESS));

  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) attr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 3U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'#');

  assert(MODULE_CALL(Graphics, Raster, Rectangle,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 2U, .top = 2U, .right = 7U, .bottom = 6U},
                      brush)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Raster, FloodFill,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 4, .y = 4},
                      MODULE_CALL(Graphics, Raster, BrushCell,
                                  ((uint32_t)'.', style)))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 4U, .row = 4U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'.');

  assert(MODULE_CALL(Graphics, Raster, LineStyled,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 0, .y = 10},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 15, .y = 10},
                      MODULE_CONST(Graphics, LineStyle, DASHED), brush)) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&canvas)) ==
         STATUS_CONST(SUCCESS));
}

static void TestRasterPixelCanvasAndViews(void) {
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Canvas) view = {0};
  MODULE_TYPE(Graphics, Brush) red =
      MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFFFF0000)));
  MODULE_TYPE(Graphics, Brush) blue =
      MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFF0000FF)));
  MODULE_TYPE(Graphics, Brush) greenBlend = MODULE_CALL(
      Graphics, Raster, BrushColorBlended,
      (UINT32_C(0x8000FF00), MODULE_CONST(Graphics, BlendMode, ALPHA)));

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 32U,
                                                          .y = 32U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&px, UINT32_C(0xFF000000))) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Raster, FillCircle,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 16, .y = 16}, 5U,
                      red)) == STATUS_CONST(SUCCESS));

  uint32_t c = 0U;
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 16U, .y = 16U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFFFF0000));

  /* Alpha-blended point over red center */
  assert(MODULE_CALL(Graphics, Raster, Point,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 16, .y = 16},
                      greenBlend)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 16U, .y = 16U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Color, Green, (c)) >= 127U);
  assert(MODULE_CALL(Graphics, Color, Red, (c)) >= 126U);

  /* Triangle, Polygon, Arc, Beziers inside a clipped View */
  assert(MODULE_CALL(Graphics, Canvas, View,
                     (&px,
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 2U, .top = 2U, .right = 20U, .bottom = 20U},
                      &view)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Raster, FillTriangle,
                     (&view,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 1, .y = 1},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 8, .y = 1},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 4, .y = 6},
                      blue)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 6U, .y = 4U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF0000FF));

  assert(MODULE_CALL(Graphics, Raster, Arc,
                     (&view,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 10, .y = 10},
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 5U, .y = 5U},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 5, .y = 0},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 0, .y = 5},
                      true, red)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Raster, BezierQuadratic,
                     (&view,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 0, .y = 0},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 9, .y = 18},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 18, .y = 0},
                      blue)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Raster, BezierCubic,
                     (&view,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 0, .y = 18},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 6, .y = 0},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 12, .y = 18},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 18, .y = 0},
                      red)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&px)) ==
         STATUS_CONST(SUCCESS));
}

static void TestRoundedRectConcavePolyAndScanlineFlood(void) {
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Canvas) tx = {0};
  MODULE_TYPE(Text, Attribute, Cell) style =
      MODULE_FUNC(Text, Attribute, Default)();
  MODULE_TYPE(Graphics, Brush) white =
      MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFFFFFFFF)));
  MODULE_TYPE(Graphics, Brush) cyan =
      MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFF00FFFF)));
  MODULE_TYPE(Graphics, Brush) yellowAlpha = MODULE_CALL(
      Graphics, Raster, BrushColorBlended,
      (UINT32_C(0x80FFFF00), MODULE_CONST(Graphics, BlendMode, ALPHA)));
  uint32_t c = 0U;

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 40U,
                                                          .y = 40U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&px, UINT32_C(0xFF000000))) == STATUS_CONST(SUCCESS));

  /* FillRoundedRectangle: outer corner (2, 2) must stay black; center & straight edge filled */
  assert(MODULE_CALL(Graphics, Raster, FillRoundedRectangle,
                     (&px,
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 2U, .top = 2U, .right = 21U, .bottom = 17U},
                      5U, white)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 2U, .y = 2U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF000000));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 11U, .y = 2U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFFFFFFFF));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 11U, .y = 10U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFFFFFFFF));

  /* RoundedRectangle outline on TEXT canvas */
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&tx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 20U,
                                                          .row = 12U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Raster, RoundedRectangle,
                     (&tx,
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 1U, .top = 1U, .right = 15U, .bottom = 10U},
                      3U,
                      MODULE_CALL(Graphics, Raster, BrushCell,
                                  ((uint32_t)'*', style)))) ==
         STATUS_CONST(SUCCESS));
  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) outAttr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&tx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 1U, .row = 1U},
                      &cp, &outAttr)) == STATUS_CONST(SUCCESS));
  assert(cp == 0U);
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&tx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 8U, .row = 1U},
                      &cp, &outAttr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'*');

  /* Concave L-shape polygon scanline fill */
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&px, UINT32_C(0xFF000000))) == STATUS_CONST(SUCCESS));
  MODULE_TYPED(Tuple, Dual, Int32) lPoly[6] = {
      {.x = 4, .y = 4},   {.x = 12, .y = 4},  {.x = 12, .y = 12},
      {.x = 24, .y = 12}, {.x = 24, .y = 24}, {.x = 4, .y = 24},
  };
  assert(MODULE_CALL(Graphics, Raster, FillPolygon, (&px, lPoly, 6U, cyan)) ==
         STATUS_CONST(SUCCESS));
  /* Inside L-body */
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 8U, .y = 8U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF00FFFF));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 18U, .y = 18U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF00FFFF));
  /* Inside concave notch (must remain black) */
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 18U, .y = 8U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF000000));

  /* Scanline FloodFill (REPLACE and ALPHA on PIXEL) */
  assert(MODULE_CALL(Graphics, Raster, FloodFill,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 8, .y = 8},
                      white)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 18U, .y = 18U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFFFFFFFF));

  assert(MODULE_CALL(Graphics, Raster, FloodFill,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 18, .y = 8},
                      yellowAlpha)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 18U, .y = 8U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Color, Red, (c)) >= 127U);

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&tx)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&px)) ==
         STATUS_CONST(SUCCESS));
}

static void TestAAAndThickAndClip(void) {
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Brush) white =
      MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFFFFFFFF)));
  uint32_t c = 0U;

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 40U,
                                                          .y = 40U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&px, UINT32_C(0xFF000000))) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Raster, LineAA,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 2, .y = 2},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 30, .y = 12},
                      white)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 2U, .y = 2U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c != UINT32_C(0xFF000000));

  assert(MODULE_CALL(Graphics, Raster, CircleAA,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 20, .y = 20},
                      10U, white)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 30U, .y = 20U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c != UINT32_C(0xFF000000));

  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&px, UINT32_C(0xFF000000))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, SetClip,
                     (&px,
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 10U, .top = 10U, .right = 20U, .bottom = 20U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Raster, LineThick,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 0, .y = 15},
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 35, .y = 15},
                      5U, white)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 5U, .y = 15U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF000000));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 15U, .y = 17U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFFFFFFFF));

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&px)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  TestRasterTextCanvas();
  TestRasterPixelCanvasAndViews();
  TestRoundedRectConcavePolyAndScanlineFlood();
  TestAAAndThickAndClip();
  printf("Graphics/Rasterization tests passed!\n");
  return 0;
}
