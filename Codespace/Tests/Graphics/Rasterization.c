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

int main(void) {
  TestRasterTextCanvas();
  TestRasterPixelCanvasAndViews();
  printf("Graphics/Rasterization tests passed!\n");
  return 0;
}
