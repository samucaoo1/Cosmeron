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
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 0U,
                                                          .row = 4U})) ==
         STATUS_CONST(INVALID_ARGUMENT));

  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 8U,
                                                          .row = 4U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, IsValid, (&canvas)));
  assert(!MODULE_CALL(Graphics, Canvas, IsView, (&canvas)));

  MODULE_TYPED(Tuple, Dual, UInt16) sz = {0};
  assert(MODULE_CALL(Graphics, Canvas, GetSize, (&canvas, &sz)) ==
         STATUS_CONST(SUCCESS));
  assert(sz.col == 8U && sz.row == 4U);

  assert(MODULE_CALL(Graphics, Canvas, FillRegion,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Quad, UInt16)){
                          .left = 1U, .top = 1U, .right = 3U, .bottom = 2U},
                      (uint32_t)'#', defStyle)) == STATUS_CONST(SUCCESS));

  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) attr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 2U, .row = 2U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'#');

  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 8U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(OUT_OF_RANGE));

  assert(MODULE_CALL(Graphics, Canvas, Clear, (&canvas)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 2U, .row = 2U},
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
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 6U,
                                                          .row = 3U})) ==
         STATUS_CONST(SUCCESS));

  /* Wide char (0x4E2D, width 2) + ASCII + border clipping */
  assert(MODULE_CALL(Graphics, Canvas, Write, (&canvas, "\xE4\xB8\xAD" "A", 4U)) ==
         STATUS_CONST(SUCCESS));

  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) attr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 0U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == 0x4E2DU);

  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 1U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert((attr.flags & MODULE_NS(Text, Attribute, CODE_UNIT_CONTINUATION)) != 0U);

  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 2U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'A');

  /* One-shot PrintAt preserves cursor */
  MODULE_TYPED(Tuple, Dual, UInt16) cur = {0};
  assert(MODULE_CALL(Graphics, Canvas, Cursor_GetPosition, (&canvas, &cur)) ==
         STATUS_CONST(SUCCESS));
  assert(cur.x == 3U && cur.y == 0U);

  assert(MODULE_CALL(Graphics, Canvas, PrintAt,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.x = 1U, .y = 1U},
                      "HP:%d", 9)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Cursor_GetPosition, (&canvas, &cur)) ==
         STATUS_CONST(SUCCESS));
  assert(cur.x == 3U && cur.y == 0U);

  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 4U, .row = 1U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'9');

  /* AsWriter + Text_Format_To */
  assert(MODULE_CALL(Graphics, Canvas, Cursor_SetPosition,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.x = 0U, .y = 2U})) ==
         STATUS_CONST(SUCCESS));
  MODULE_TYPE(Text, Writer) writer =
      MODULE_CALL(Graphics, Canvas, AsWriter, (&canvas));
  assert(MODULE_CALL(Text, Format, To, (&writer, "OK%d", 7)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&canvas,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 2U, .row = 2U},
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
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 10U,
                                                          .row = 8U})) ==
         STATUS_CONST(SUCCESS));

  /* View1: (2,1)..(7,5) -> size 6x5 */
  assert(MODULE_CALL(Graphics, Canvas, View,
                     (&parent,
                      (MODULE_TYPED(Tuple, Quad, UInt16)){
                          .left = 2U, .top = 1U, .right = 7U, .bottom = 5U},
                      &view1)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, IsView, (&view1)));

  /* Nested View2 inside View1: (1,1)..(3,2) -> parent (3,2)..(5,3) */
  assert(MODULE_CALL(Graphics, Canvas, View,
                     (&view1,
                      (MODULE_TYPED(Tuple, Quad, UInt16)){
                          .left = 1U, .top = 1U, .right = 3U, .bottom = 2U},
                      &view2)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Print, (&view2, "HI")) ==
         STATUS_CONST(SUCCESS));

  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) attr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&parent,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 3U, .row = 2U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'H');
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&parent,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 4U, .row = 2U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'I');

  /* Copy before overlapping blit mutates view2's region */
  assert(MODULE_CALL(Graphics, Canvas, Copy, (&view2, &copy)) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Graphics, Canvas, IsView, (&copy)));
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&copy,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 0U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'H');

  /* Overlapping self-blit on same backing grid */
  assert(MODULE_CALL(Graphics, Canvas, Set,
                     (&view1,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 0U, .row = 0U},
                      (uint32_t)'*', defStyle)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Blit,
                     (&parent,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 2U, .row = 1U},
                      &view2)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&parent,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 2U, .row = 1U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'H');

  assert(MODULE_CALL(Graphics, Canvas, Crop,
                     (&parent,
                      (MODULE_TYPED(Tuple, Quad, UInt16)){
                          .left = 2U, .top = 1U, .right = 3U, .bottom = 2U},
                      &crop)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&crop,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 0U, .row = 0U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'H');

  /* Generation invalidation: resizing parent invalidates view1 & view2 */
  assert(MODULE_CALL(Graphics, Canvas, Resize,
                     (&parent,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 12U,
                                                          .row = 10U})) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Graphics, Canvas, IsValid, (&view1)));
  assert(!MODULE_CALL(Graphics, Canvas, IsValid, (&view2)));
  assert(MODULE_CALL(Graphics, Canvas, Print, (&view1, "X")) ==
         STATUS_CONST(INVALID_ARGUMENT));

  /* Destroy on invalidated view is safe and does not touch parent */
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

static void TestPresentToTerminal(void) {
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
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 4U,
                                                          .row = 2U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Print, (&canvas, "COSM")) ==
         STATUS_CONST(SUCCESS));

  /* First PresentTo delegates to Terminal_PresentGrid */
  assert(MODULE_CALL(Graphics, Canvas, PresentTo, (&canvas, &term)) ==
         STATUS_CONST(SUCCESS));
  assert(sink.calls == 1U);
  assert(strstr(sink.data, "COSM") != NULL);

  /* Second identical PresentTo emits zero cell changes */
  ResetCanvasSink(&sink);
  assert(MODULE_CALL(Graphics, Canvas, PresentTo, (&canvas, &term)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(sink.data, "\x1b[?2026h\x1b[?2026l") == 0);

  /* PresentAtTo offsets cursor properly */
  ResetCanvasSink(&sink);
  assert(MODULE_CALL(Graphics, Canvas, PresentAtTo,
                     (&canvas, &term,
                      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 5U,
                                                          .row = 3U})) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(sink.data, "\x1b[4;6H") != NULL);
  assert(strstr(sink.data, "COSM") != NULL);

#if !defined(GRAPHICS_DISABLE_FUNCTION_TABLE) &&                               \
    !defined(GRAPHICS_CANVAS_DISABLE_FUNCTION_TABLE)
  assert(OBJECT_CALL_0(&canvas, IsValid));
  assert(OBJECT_CALL(&canvas, PresentTo, &term) == STATUS_CONST(SUCCESS));
#endif

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&canvas)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, Destroy, (&term)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  TestLifecycleAndCells();
  TestTextWideCharsAndWriter();
  TestViewsGenerationAndComposition();
  TestPresentToTerminal();
  printf("Graphics/Canvas tests passed!\n");
  return 0;
}
