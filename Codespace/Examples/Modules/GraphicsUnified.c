#include "../../Cosmeron/Modules/Graphics/Graphics.h"
#include "../../Cosmeron/Modules/Graphics/Font/Fonts/VGA8x8.asf"
#include "../../Cosmeron/Modules/Graphics/Terminal/InputBridge.h"

#include <stdio.h>
#include <string.h>

static OPSTATUS RenderUnifiedScene(MODULE_TYPE(Graphics, Canvas) *canvas) {
  MODULE_TYPE(Graphics, Brush) bgPanel =
      MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFF1A2238)));
  MODULE_TYPE(Graphics, Brush) accentLine =
      MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFFFF6A3D)));
  MODULE_TYPE(Graphics, Brush) cyanRing =
      MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFF4CC9F0)));
  MODULE_TYPE(Graphics, Brush) goldThick =
      MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFFF4D35E)));
  MODULE_TYPE(Graphics, Brush) textBrush =
      MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFFF8F9FA)));
  OPSTATUS st;

  st = MODULE_CALL(Graphics, Canvas, FillPixel, (canvas, UINT32_C(0xFF0D1321)));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }

  st = MODULE_CALL(Graphics, Raster, FillRoundedRectangle,
                   (canvas,
                    (MODULE_TYPED(Tuple, Quad, UInt32)){
                        .left = 8U, .top = 8U, .right = 151U, .bottom = 87U},
                    10U, bgPanel));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }

  st = MODULE_CALL(Graphics, Canvas, SetClip,
                   (canvas, (MODULE_TYPED(Tuple, Quad, UInt32)){
                                .left = 14U,
                                .top = 14U,
                                .right = 145U,
                                .bottom = 81U}));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }

  st = MODULE_CALL(Graphics, Raster, LineThick,
                   (canvas,
                    (MODULE_TYPED(Tuple, Dual, Int32)){.x = 16, .y = 74},
                    (MODULE_TYPED(Tuple, Dual, Int32)){.x = 142, .y = 22},
                    3U, goldThick));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }

  st = MODULE_CALL(Graphics, Raster, LineAA,
                   (canvas,
                    (MODULE_TYPED(Tuple, Dual, Int32)){.x = 16, .y = 22},
                    (MODULE_TYPED(Tuple, Dual, Int32)){.x = 142, .y = 74},
                    accentLine));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }

  st = MODULE_CALL(Graphics, Raster, CircleAA,
                   (canvas,
                    (MODULE_TYPED(Tuple, Dual, Int32)){.x = 80, .y = 48},
                    22U, cyanRing));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }

  st = MODULE_CALL(Graphics, Canvas, ResetClip, (canvas));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }

  return MODULE_CALL(Graphics, Font, Draw,
                     (canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 20U, .y = 14U},
                      &MODULE_NS(Graphics, Font, VGA8x8), "COSMERON",
                      textBrush));
}

static int RunDemo(void) {
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Canvas) decoded = {0};
  MODULE_TYPE(Graphics, Window) win = {0};
  uint8_t *qoiData = NULL;
  size_t qoiSize = 0U;
  uint32_t c0 = 0U;
  uint32_t c1 = 0U;

  if (MODULE_CALL(Graphics, Canvas, CreatePixel,
                  (&px, (MODULE_TYPED(Tuple, Dual, UInt32)){
                            .x = 160U, .y = 96U})) != STATUS_CONST(SUCCESS)) {
    return 1;
  }
  if (RenderUnifiedScene(&px) != STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    return 1;
  }
  if (MODULE_CALL(Graphics, Window, OpenBackend,
                  (&win, "Cosmeron Unified Demo",
                   (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 160U, .y = 96U},
                   MODULE_CONST(Graphics, WindowBackend, HEADLESS))) !=
      STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    return 1;
  }
  if (MODULE_CALL(Graphics, Window, PresentCanvas, (&win, &px)) !=
      STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Window, Close, (&win));
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    return 1;
  }
  if (MODULE_CALL(Graphics, Image, EncodeQOI, (&px, &qoiData, &qoiSize)) !=
      STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Window, Close, (&win));
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    return 1;
  }
  if (MODULE_CALL(Graphics, Image, DecodeQOI,
                  (qoiData, qoiSize, &decoded)) != STATUS_CONST(SUCCESS)) {
    MODULE_CALL(Graphics, Image, FreeBuffer, (&qoiData));
    (void)MODULE_CALL(Graphics, Window, Close, (&win));
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    return 1;
  }
  (void)MODULE_CALL(Graphics, Canvas, GetPixel,
                    (&px,
                     (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 80U, .y = 48U},
                     &c0));
  (void)MODULE_CALL(Graphics, Canvas, GetPixel,
                    (&decoded,
                     (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 80U, .y = 48U},
                     &c1));
  printf("GraphicsUnified demo OK: %ux%u, QOI=%zu bytes, match=%s\n",
         px.size.x, px.size.y, qoiSize, c0 == c1 ? "yes" : "no");

  MODULE_CALL(Graphics, Image, FreeBuffer, (&qoiData));
  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&decoded));
  (void)MODULE_CALL(Graphics, Window, Close, (&win));
  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
  return c0 == c1 ? 0 : 1;
}

static int RunTUI(void) {
  MODULE_TYPE(Graphics, Terminal) *term =
      MODULE_CALL(Graphics, Console, Standard, ());
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Canvas) text = {0};
  MODULE_TYPE(Input, EventQueue) queue = {0};
  bool running = true;

  if (!term) {
    return 1;
  }
  if (MODULE_CALL(Graphics, Canvas, CreatePixel,
                  (&px, (MODULE_TYPED(Tuple, Dual, UInt32)){
                            .x = 160U, .y = 96U})) != STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Console, Restore, ());
    return 1;
  }
  if (MODULE_CALL(Graphics, Canvas, Create,
                  (&text, (MODULE_TYPED(Tuple, Dual, UInt32)){
                              .col = 80U, .row = 24U})) !=
      STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    (void)MODULE_CALL(Graphics, Console, Restore, ());
    return 1;
  }
  (void)RenderUnifiedScene(&px);
  (void)MODULE_CALL(Graphics, Canvas, BlitHalfBlocks,
                    (&text,
                     (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U, .row = 0U},
                     &px));
  (void)MODULE_CALL(Graphics, Terminal, PresentCanvas, (term, &text));

  MODULE_CALL(Input, EventQueue, Reset, (&queue));
  while (running) {
    MODULE_TYPE(Input, Event) ev = {0};
    size_t drained = 0U;
    (void)MODULE_CALL(Graphics, TerminalInputBridge, DrainToQueue,
                      (term, &queue, &drained));
    while (MODULE_CALL(Input, EventQueue, Poll, (&queue, &ev))) {
      if (ev.type == MODULE_NS(Input, EventType, KEY_PRESS) &&
          (ev.data.key == MODULE_NS(Input, Key, ESCAPE) ||
           ev.data.key == (MODULE_ENUM(Input, Key))'q')) {
        running = false;
      }
    }
  }

  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&text));
  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
  (void)MODULE_CALL(Graphics, Console, Restore, ());
  return 0;
}

static int RunWindow(void) {
  MODULE_TYPE(Graphics, Window) win = {0};
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Input, EventQueue) queue = {0};

  if (MODULE_CALL(Graphics, Canvas, CreatePixel,
                  (&px, (MODULE_TYPED(Tuple, Dual, UInt32)){
                            .x = 160U, .y = 96U})) != STATUS_CONST(SUCCESS)) {
    return 1;
  }
  (void)RenderUnifiedScene(&px);
  if (MODULE_CALL(Graphics, Window, Open,
                  (&win, "Cosmeron Unified",
                   (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 160U, .y = 96U})) !=
      STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    return 1;
  }
  (void)MODULE_CALL(Graphics, Window, PresentCanvas, (&win, &px));

  MODULE_CALL(Input, EventQueue, Reset, (&queue));
  while (MODULE_CALL(Graphics, Window, IsOpen, (&win))) {
    MODULE_TYPE(Input, Event) ev = {0};
    size_t drained = 0U;
    (void)MODULE_CALL(Graphics, Window, DrainToInput,
                      (&win, &queue, &drained));
    while (MODULE_CALL(Input, EventQueue, Poll, (&queue, &ev))) {
      if (ev.type == MODULE_NS(Input, EventType, KEY_PRESS) &&
          ev.data.key == MODULE_NS(Input, Key, ESCAPE)) {
        (void)MODULE_CALL(Graphics, Window, Close, (&win));
      }
    }
  }
  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
  return 0;
}

int main(int argc, char **argv) {
  if (argc > 1 && strcmp(argv[1], "--tui") == 0) {
    return RunTUI();
  }
  if (argc > 1 && strcmp(argv[1], "--window") == 0) {
    return RunWindow();
  }
  return RunDemo();
}
