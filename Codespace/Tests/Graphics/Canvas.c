#include "../../Cosmeron/Modules/Graphics/Graphics.h"
#include "../../Cosmeron/Modules/Text/Format/Format.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct CanvasSinkBuffer {
  char data[8192];
  size_t len;
  size_t calls;
} CanvasSinkBuffer;

static OPSTATUS CanvasSinkCallback(const char *data, size_t length,
                                   void *context) {
  CanvasSinkBuffer *buf = (CanvasSinkBuffer *)context;
  if (buf->len + length >= sizeof(buf->data)) {
    return STATUS_CONST(INSUFFICIENT_SPACE);
  }
  memcpy(buf->data + buf->len, data, length);
  buf->len += length;
  buf->data[buf->len] = '\0';
  ++buf->calls;
  return STATUS_CONST(SUCCESS);
}

static void ResetCanvasSink(CanvasSinkBuffer *buf) {
  buf->len = 0U;
  buf->calls = 0U;
  buf->data[0] = '\0';
}

static void TestLifecycleAndCells(void) {
  MODULE_TYPE(Graphics, Canvas) canvas = {0};
  MODULE_TYPE(Text, Attribute, Cell) defStyle =
      MODULE_FUNC(Text, Attribute, Default)();

  assert(!MODULE_CALL(Graphics, Canvas, IsValid, (&canvas)));
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U,
                                                          .row = 4U})) ==
         STATUS_CONST(INVALID_ARGUMENT));

  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 8U,
                                                          .row = 4U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, IsValid, (&canvas)));
  assert(!MODULE_CALL(Graphics, Canvas, IsView, (&canvas)));
  assert(MODULE_CALL(Graphics, Canvas, Mode, (&canvas)) ==
         MODULE_CONST(Graphics, CanvasMode, TEXT));

  MODULE_TYPED(Tuple, Dual, UInt32) sz = {0};
  assert(MODULE_CALL(Graphics, Canvas, GetSize, (&canvas, &sz)) ==
         STATUS_CONST(SUCCESS));
  assert(sz.col == 8U && sz.row == 4U);

  assert(MODULE_CALL(Graphics, Canvas, FillRegion,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 1U, .top = 1U, .right = 3U, .bottom = 2U},
                      (uint32_t)'#', defStyle)) == STATUS_CONST(SUCCESS));

  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) attr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 2U, .row = 2U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'#');

  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 8U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(OUT_OF_RANGE));

  uint32_t dummyPixel = 0U;
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 0U, .y = 0U},
                      &dummyPixel)) == STATUS_CONST(NOT_SUPPORTED));

  assert(MODULE_CALL(Graphics, Canvas, Clear, (&canvas)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 2U, .row = 2U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == 0U);

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&canvas)) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Graphics, Canvas, IsValid, (&canvas)));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&canvas)) ==
         STATUS_CONST(SUCCESS));
}

static void TestTextWideCharsAndWriter(void) {
  MODULE_TYPE(Graphics, Canvas) canvas = {0};
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 6U,
                                                          .row = 3U})) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Canvas, Write, (&canvas, "\xE4\xB8\xAD" "A", 4U)) ==
         STATUS_CONST(SUCCESS));

  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) attr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == 0x4E2DU);

  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 1U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert((attr.flags & MODULE_NS(Text, Attribute, CODE_UNIT_CONTINUATION)) != 0U);

  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 2U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'A');

  MODULE_TYPED(Tuple, Dual, UInt32) cur = {0};
  assert(MODULE_CALL(Graphics, Canvas, Cursor_GetPosition, (&canvas, &cur)) ==
         STATUS_CONST(SUCCESS));
  assert(cur.x == 3U && cur.y == 0U);

  assert(MODULE_CALL(Graphics, Canvas, PrintAt,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 1U},
                      "HP:%d", 9)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Cursor_GetPosition, (&canvas, &cur)) ==
         STATUS_CONST(SUCCESS));
  assert(cur.x == 3U && cur.y == 0U);

  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 4U, .row = 1U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'9');

  assert(MODULE_CALL(Graphics, Canvas, Cursor_SetPosition,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 0U, .y = 2U})) ==
         STATUS_CONST(SUCCESS));
  MODULE_TYPE(Text, Writer) writer =
      MODULE_CALL(Graphics, Canvas, AsWriter, (&canvas));
  assert(MODULE_CALL(Text, Format, To, (&writer, "OK%d", 7)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 2U, .row = 2U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'7');

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&canvas)) ==
         STATUS_CONST(SUCCESS));
}

static void TestViewsGenerationAndComposition(void) {
  MODULE_TYPE(Graphics, Canvas) parent = {0};
  MODULE_TYPE(Graphics, Canvas) view1 = {0};
  MODULE_TYPE(Graphics, Canvas) view2 = {0};
  MODULE_TYPE(Graphics, Canvas) copy = {0};
  MODULE_TYPE(Graphics, Canvas) crop = {0};
  MODULE_TYPE(Text, Attribute, Cell) defStyle =
      MODULE_FUNC(Text, Attribute, Default)();

  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&parent,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 10U,
                                                          .row = 8U})) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Canvas, View,
                     (&parent,
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 2U, .top = 1U, .right = 7U, .bottom = 5U},
                      &view1)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, IsView, (&view1)));

  assert(MODULE_CALL(Graphics, Canvas, View,
                     (&view1,
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 1U, .top = 1U, .right = 3U, .bottom = 2U},
                      &view2)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Print, (&view2, "HI")) ==
         STATUS_CONST(SUCCESS));

  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) attr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&parent,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 3U, .row = 2U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'H');
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&parent,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 4U, .row = 2U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'I');

  assert(MODULE_CALL(Graphics, Canvas, Copy, (&view2, &copy)) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Graphics, Canvas, IsView, (&copy)));
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&copy,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'H');

  assert(MODULE_CALL(Graphics, Canvas, Set,
                     (&view1,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U, .row = 0U},
                      (uint32_t)'*', defStyle)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Blit,
                     (&parent,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 2U, .row = 1U},
                      &view2)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&parent,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 2U, .row = 1U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'H');

  assert(MODULE_CALL(Graphics, Canvas, Crop,
                     (&parent,
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 2U, .top = 1U, .right = 3U, .bottom = 2U},
                      &crop)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&crop,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'H');

  assert(MODULE_CALL(Graphics, Canvas, Resize,
                     (&parent,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 12U,
                                                          .row = 10U})) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Graphics, Canvas, IsValid, (&view1)));
  assert(!MODULE_CALL(Graphics, Canvas, IsValid, (&view2)));
  assert(MODULE_CALL(Graphics, Canvas, Print, (&view1, "X")) ==
         STATUS_CONST(INVALID_ARGUMENT));

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&view1)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, IsValid, (&parent)));

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&copy)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&crop)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&parent)) ==
         STATUS_CONST(SUCCESS));
}

static void TestPixelModeBorrowViewsAndHalfBlocks(void) {
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Canvas) pxView = {0};
  MODULE_TYPE(Graphics, Canvas) pxCopy = {0};
  MODULE_TYPE(Graphics, Canvas) textCanvas = {0};
  uint32_t externalBuf[12] = {0};
  MODULE_TYPE(Graphics, Canvas) borrowed = {0};
  uint32_t color = 0U;

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 6U, .y = 4U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Mode, (&px)) ==
         MODULE_CONST(Graphics, CanvasMode, PIXEL));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&px, UINT32_C(0xFF102030))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 5U, .y = 3U},
                      &color)) == STATUS_CONST(SUCCESS));
  assert(color == UINT32_C(0xFF102030));

  /* Alpha blend over 0xFF102030 */
  assert(MODULE_CALL(Graphics, Canvas, SetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 0U},
                      UINT32_C(0xFF000000))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, BlendPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 0U},
                      UINT32_C(0x80FF0000),
                      MODULE_CONST(Graphics, BlendMode, ALPHA))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 0U},
                      &color)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Color, Red, (color)) >= 127U);

  /* View on pixel canvas */
  assert(MODULE_CALL(Graphics, Canvas, View,
                     (&px,
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 2U, .top = 1U, .right = 4U, .bottom = 2U},
                      &pxView)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, IsView, (&pxView)));
  assert(MODULE_CALL(Graphics, Canvas, Overlaps, (&px, &pxView)));
  assert(MODULE_CALL(Graphics, Canvas, SetPixel,
                     (&pxView,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 0U, .y = 0U},
                      UINT32_C(0xFFAABBCC))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 2U, .y = 1U},
                      &color)) == STATUS_CONST(SUCCESS));
  assert(color == UINT32_C(0xFFAABBCC));

  assert(MODULE_CALL(Graphics, Canvas, Copy, (&pxView, &pxCopy)) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Graphics, Canvas, Overlaps, (&px, &pxCopy)));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&pxCopy,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 0U, .y = 0U},
                      &color)) == STATUS_CONST(SUCCESS));
  assert(color == UINT32_C(0xFFAABBCC));

  /* BorrowPixels with stride 4 on 3x3 region */
  assert(MODULE_CALL(Graphics, Canvas, BorrowPixels,
                     (&borrowed, externalBuf,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 3U, .y = 3U},
                      4U, 12U)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, IsView, (&borrowed)));
  assert(MODULE_CALL(Graphics, Canvas, SetPixel,
                     (&borrowed,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 1U},
                      UINT32_C(0xFFDEAD01))) == STATUS_CONST(SUCCESS));
  assert(externalBuf[1U * 4U + 1U] == UINT32_C(0xFFDEAD01));

  /* BlitHalfBlocks from pixel canvas to text canvas */
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&textCanvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 6U,
                                                          .row = 2U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, SetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 2U, .y = 0U},
                      UINT32_C(0xFF112233))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, SetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 2U, .y = 1U},
                      UINT32_C(0xFFAABBCC))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, BlitHalfBlocks,
                     (&textCanvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U, .row = 0U},
                      &px)) == STATUS_CONST(SUCCESS));
  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) attr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&textCanvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 2U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == 0x2580U);
  assert(attr.foreground == UINT32_C(0x00112233));
  assert(attr.background == UINT32_C(0x00AABBCC));

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&borrowed)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&textCanvas)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&pxCopy)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&px)) ==
         STATUS_CONST(SUCCESS));
}

static void TestPresentCanvasToTerminal(void) {
  CanvasSinkBuffer sink = {0};
  MODULE_DELEGATE(Text, WriterSink) delegate =
      NS_JOIN(MODULE_DELEGATE_FUNC(Text, WriterSink), Bind)(CanvasSinkCallback,
                                                            &sink);
  MODULE_TYPE(Graphics, TerminalCapabilities) caps = {
      .interactive = true,
      .ansi = true,
      .unicode = true,
      .mouse = false,
      .colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR),
  };

  MODULE_TYPE(Graphics, Terminal) term = {0};
  assert(MODULE_CALL(Graphics, Terminal, CreateWithSink,
                     (&term, delegate, caps)) == STATUS_CONST(SUCCESS));

  MODULE_TYPE(Graphics, Canvas) canvas = {0};
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 4U,
                                                          .row = 2U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Print, (&canvas, "COSM")) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Terminal, PresentCanvas, (&term, &canvas)) ==
         STATUS_CONST(SUCCESS));
  assert(sink.calls == 1U);
  assert(strstr(sink.data, "COSM") != NULL);

  ResetCanvasSink(&sink);
  assert(MODULE_CALL(Graphics, Terminal, PresentCanvas, (&term, &canvas)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(sink.data, "\x1b[?2026h\x1b[?2026l") == 0);

  ResetCanvasSink(&sink);
  assert(MODULE_CALL(Graphics, Terminal, PresentCanvasAt,
                     (&term, &canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 5U,
                                                          .row = 3U})) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(sink.data, "\x1b[4;6H") != NULL);
  assert(strstr(sink.data, "COSM") != NULL);

  /* Present PIXEL canvas via Terminal_PresentCanvas */
  MODULE_TYPE(Graphics, Canvas) px = {0};
  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 2U, .y = 2U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&px, UINT32_C(0xFF010203))) == STATUS_CONST(SUCCESS));
  ResetCanvasSink(&sink);
  assert(MODULE_CALL(Graphics, Terminal, PresentCanvas, (&term, &px)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(sink.data, "38;2;1;2;3") != NULL);
  assert(strstr(sink.data, "48;2;1;2;3") != NULL);

#if !defined(GRAPHICS_DISABLE_FUNCTION_TABLE) &&                               \
    !defined(GRAPHICS_CANVAS_DISABLE_FUNCTION_TABLE)
  assert(OBJECT_CALL_0(&canvas, IsValid));
  assert(OBJECT_CALL(&term, PresentCanvas, &canvas) == STATUS_CONST(SUCCESS));
#endif

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&px)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&canvas)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, Destroy, (&term)) ==
         STATUS_CONST(SUCCESS));
}

static void TestClipRect(void) {
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Canvas) tx = {0};
  MODULE_TYPED(Tuple, Quad, UInt32) clip = {0};
  uint32_t c = 0U;
  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) attr = {0};

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 10U, .y = 10U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&px, UINT32_C(0xFF000000))) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Canvas, GetClip, (&px, &clip)) ==
         STATUS_CONST(SUCCESS));
  assert(clip.left == 0U && clip.top == 0U && clip.right == 9U &&
         clip.bottom == 9U);

  assert(MODULE_CALL(Graphics, Canvas, SetClip,
                     (&px,
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 2U, .top = 2U, .right = 5U, .bottom = 5U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, SetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 1U},
                      UINT32_C(0xFFFFFFFF))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 1U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF000000));

  assert(MODULE_CALL(Graphics, Canvas, BlendPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 3U, .y = 3U},
                      UINT32_C(0xFFFFFFFF),
                      MODULE_CONST(Graphics, BlendMode, REPLACE))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 3U, .y = 3U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFFFFFFFF));

  assert(MODULE_CALL(Graphics, Canvas, ResetClip, (&px)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, SetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 1U},
                      UINT32_C(0xFF112233))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U, .y = 1U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF112233));

  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&tx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 8U,
                                                          .row = 4U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Fill,
                     (&tx, (uint32_t)'.',
                      MODULE_FUNC(Text, Attribute, Default)())) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, SetClip,
                     (&tx,
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 2U, .top = 1U, .right = 4U, .bottom = 2U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Set,
                     (&tx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U, .row = 0U},
                      (uint32_t)'X',
                      MODULE_FUNC(Text, Attribute, Default)())) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&tx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'.');

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&tx)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&px)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  TestLifecycleAndCells();
  TestTextWideCharsAndWriter();
  TestViewsGenerationAndComposition();
  TestPixelModeBorrowViewsAndHalfBlocks();
  TestPresentCanvasToTerminal();
  TestClipRect();
  printf("Graphics/Canvas tests passed!\n");
  return 0;
}
