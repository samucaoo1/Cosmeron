#include "../../Cosmeron/Modules/Graphics/Graphics.h"
#include "../../Cosmeron/Modules/Graphics/Font/Fonts/Readable.asf"
#include "../../Cosmeron/Modules/Graphics/Font/Fonts/VGA8x8.asf"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void TestFontTextAndPixel(void) {
  MODULE_TYPED(Tuple, Dual, UInt32) size = {0};
  MODULE_TYPE(Graphics, Canvas) textCv = {0};
  MODULE_TYPE(Graphics, Canvas) pixelCv = {0};
  MODULE_TYPE(Text, Attribute, Cell) style =
      MODULE_FUNC(Text, Attribute, Default)();
  MODULE_TYPE(Graphics, Brush) textBrush =
      MODULE_CALL(Graphics, Raster, BrushCell, ((uint32_t)' ', style));
  MODULE_TYPE(Graphics, Brush) pxBrush =
      MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFF00FF00)));

  assert(MODULE_CALL(Graphics, Font, Measure,
                     (&MODULE_NS(Graphics, Font, Readable), "AB", &size)) ==
         STATUS_CONST(SUCCESS));
  assert(size.col == 10U && size.row == 3U);

  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&textCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 12U,
                                                          .row = 5U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Font, Draw,
                     (&textCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 1U, .row = 1U},
                      &MODULE_NS(Graphics, Font, Readable), "AB", textBrush)) ==
         STATUS_CONST(SUCCESS));

  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) attr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&textCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 3U, .row = 1U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'A');

  /* VGA8x8 on PIXEL canvas */
  assert(MODULE_CALL(Graphics, Font, Measure,
                     (&MODULE_NS(Graphics, Font, VGA8x8), "Hi", &size)) ==
         STATUS_CONST(SUCCESS));
  assert(size.col == 17U && size.row == 8U);

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&pixelCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 24U,
                                                          .y = 12U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&pixelCv, UINT32_C(0xFF000000))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Font, Draw,
                     (&pixelCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 1U},
                      &MODULE_NS(Graphics, Font, VGA8x8), "Hi", pxBrush)) ==
         STATUS_CONST(SUCCESS));

  /* 'H' in VGA8x8 has '#' at (1, 1) -> canvas (2, 2) */
  uint32_t pxColor = 0U;
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&pixelCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 2U, .y = 2U},
                      &pxColor)) == STATUS_CONST(SUCCESS));
  assert(pxColor == UINT32_C(0xFF00FF00));

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&pixelCv)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&textCv)) ==
         STATUS_CONST(SUCCESS));
}

static void TestFIGletTextAndPixel(void) {
  /* Build a minimal valid flf2a$ height=2 font with 95 glyphs (32..126) */
  char flfBuf[2048];
  size_t pos = 0U;
  int n = snprintf(flfBuf, sizeof(flfBuf), "flf2a$ 2 2 4 0 0\n");
  assert(n > 0);
  pos = (size_t)n;
  for (unsigned code = 32U; code <= 126U; ++code) {
    if (code == (unsigned)'A') {
      n = snprintf(flfBuf + pos, sizeof(flfBuf) - pos, "/\\@\n##@@\n");
    } else if (code == (unsigned)' ') {
      n = snprintf(flfBuf + pos, sizeof(flfBuf) - pos, "$$@\n$$@@\n");
    } else {
      n = snprintf(flfBuf + pos, sizeof(flfBuf) - pos, "**@\n**@@\n");
    }
    assert(n > 0 && pos + (size_t)n < sizeof(flfBuf));
    pos += (size_t)n;
  }

  MODULE_TYPE(Graphics, FIGletFont) fig = {0};
  assert(MODULE_CALL(Graphics, FIGlet, Parse, (flfBuf, pos, &fig)) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPED(Tuple, Dual, UInt32) size = {0};
  assert(MODULE_CALL(Graphics, FIGlet, Measure, (&fig, "A ", &size)) ==
         STATUS_CONST(SUCCESS));
  assert(size.col == 4U && size.row == 2U);

  MODULE_TYPE(Graphics, Canvas) textCv = {0};
  MODULE_TYPE(Graphics, Canvas) pixelCv = {0};
  MODULE_TYPE(Text, Attribute, Cell) style =
      MODULE_FUNC(Text, Attribute, Default)();

  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&textCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 8U,
                                                          .row = 4U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, FIGlet, Draw,
                     (&textCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 1U, .row = 1U},
                      &fig, "A ",
                      MODULE_CALL(Graphics, Raster, BrushCell,
                                  ((uint32_t)' ', style)))) ==
         STATUS_CONST(SUCCESS));

  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) attr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&textCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 1U, .row = 2U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'#');
  /* Hardblank '$' in ' ' glyph becomes ' ' */
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&textCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 3U, .row = 1U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)' ');

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&pixelCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 8U, .y = 4U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&pixelCv, UINT32_C(0xFF000000))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, FIGlet, Draw,
                     (&pixelCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 1U},
                      &fig, "A ",
                      MODULE_CALL(Graphics, Raster, BrushColor,
                                  (UINT32_C(0xFFFF00FF))))) ==
         STATUS_CONST(SUCCESS));

  uint32_t px = 0U;
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&pixelCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 2U},
                      &px)) == STATUS_CONST(SUCCESS));
  assert(px == UINT32_C(0xFFFF00FF));
  /* Hardblank/space does not overwrite background */
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&pixelCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 3U, .y = 1U},
                      &px)) == STATUS_CONST(SUCCESS));
  assert(px == UINT32_C(0xFF000000));

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&pixelCv)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&textCv)) ==
         STATUS_CONST(SUCCESS));
}

static void TestFontScaled(void) {
  MODULE_TYPED(Tuple, Dual, UInt32) size = {0};
  MODULE_TYPE(Graphics, Canvas) pixelCv = {0};
  MODULE_TYPE(Graphics, Canvas) textCv = {0};
  MODULE_TYPE(Text, Attribute, Cell) style =
      MODULE_FUNC(Text, Attribute, Default)();
  MODULE_TYPE(Graphics, Brush) pxBrush =
      MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFF00AAFF)));
  MODULE_TYPE(Graphics, Brush) txBrush =
      MODULE_CALL(Graphics, Raster, BrushCell, ((uint32_t)' ', style));

  assert(MODULE_CALL(Graphics, Font, MeasureScaled,
                     (&MODULE_NS(Graphics, Font, VGA8x8), "A", 0U, &size)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Graphics, Font, MeasureScaled,
                     (&MODULE_NS(Graphics, Font, VGA8x8), "A", 2U, &size)) ==
         STATUS_CONST(SUCCESS));
  assert(size.col == 16U && size.row == 16U);

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&pixelCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 20U,
                                                          .y = 20U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&pixelCv, UINT32_C(0xFF000000))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Font, DrawScaled,
                     (&pixelCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 1U},
                      &MODULE_NS(Graphics, Font, VGA8x8), "H", 2U, pxBrush)) ==
         STATUS_CONST(SUCCESS));

  /* 'H' in VGA8x8 has '#' at (1, 1) -> scaled 2x at (1 + 2, 1 + 2) = (3..4, 3..4) */
  uint32_t c = 0U;
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&pixelCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 3U, .y = 3U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF00AAFF));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&pixelCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 4U, .y = 4U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF00AAFF));

  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&textCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 12U,
                                                          .row = 8U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Font, DrawScaled,
                     (&textCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U, .row = 0U},
                      &MODULE_NS(Graphics, Font, Readable), "A", 2U, txBrush)) ==
         STATUS_CONST(SUCCESS));
  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) outAttr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&textCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 4U, .row = 0U},
                      &cp, &outAttr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'A');
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&textCv,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 5U, .row = 1U},
                      &cp, &outAttr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'A');

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&textCv)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&pixelCv)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  TestFontTextAndPixel();
  TestFIGletTextAndPixel();
  TestFontScaled();
  printf("Graphics/Typography tests passed!\n");
  return 0;
}
