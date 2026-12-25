#include "../../Cosmeron/Modules/UI/UI.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void PushKey(MODULE_TYPE(Input, EventQueue) *q,
                    MODULE_ENUM(Input, Key) key, uint32_t mods) {
  MODULE_TYPE(Input, Event) ev = {0};
  ev.type = MODULE_NS(Input, EventType, KEY_PRESS);
  ev.data.key = key;
  ev.modifiers = mods;
  MODULE_CALL(Input, EventQueue, Push, (q, ev));
}

static void PushMouseClick(MODULE_TYPE(Input, EventQueue) *q, uint32_t x,
                           uint32_t y) {
  MODULE_TYPE(Input, Event) move = {0};
  MODULE_TYPE(Input, Event) press = {0};
  move.type = MODULE_NS(Input, EventType, MOUSE_POSITION);
  move.data.motion.x = (float)x;
  move.data.motion.y = (float)y;
  press.type = MODULE_NS(Input, EventType, MOUSE_BUTTON_PRESS);
  press.data.mouseButton = MODULE_NS(Input, MouseButton, LEFT);
  MODULE_CALL(Input, EventQueue, Push, (q, move));
  MODULE_CALL(Input, EventQueue, Push, (q, press));
}

static void PushText(MODULE_TYPE(Input, EventQueue) *q, const char *s) {
  MODULE_TYPE(Input, Event) ev = {0};
  size_t len = strlen(s);
  ev.type = MODULE_NS(Input, EventType, TEXT_INPUT);
  memcpy(ev.data.text.utf8, s, len);
  ev.data.text.length = len;
  MODULE_CALL(Input, EventQueue, Push, (q, ev));
}

static void TestLayoutHelpers(void) {
  MODULE_TYPED(Tuple, Quad, UInt32) bounds = {
      .left = 0U, .top = 0U, .right = 99U, .bottom = 49U};
  MODULE_TYPED(Tuple, Quad, UInt32) a = {0};
  MODULE_TYPED(Tuple, Quad, UInt32) b = {0};
  MODULE_TYPED(Tuple, Quad, UInt32) inner = {0};
  MODULE_TYPED(Tuple, Quad, UInt32) cell = {0};

  assert(MODULE_CALL(UI, Layout, SplitHorizontal,
                     (bounds, 30U, 4U, &a, &b)) == STATUS_CONST(SUCCESS));
  assert(a.left == 0U && a.right == 29U);
  assert(b.left == 34U && b.right == 99U);

  assert(MODULE_CALL(UI, Layout, SplitVertical, (bounds, 10U, 2U, &a, &b)) ==
         STATUS_CONST(SUCCESS));
  assert(a.top == 0U && a.bottom == 9U);
  assert(b.top == 12U && b.bottom == 49U);

  assert(MODULE_CALL(UI, Layout, Inset, (bounds, 5U, &inner)) ==
         STATUS_CONST(SUCCESS));
  assert(inner.left == 5U && inner.top == 5U && inner.right == 94U &&
         inner.bottom == 44U);

  assert(MODULE_CALL(UI, Layout, GridCell,
                     (bounds, 2U, 2U, 1U, 1U, 4U, &cell)) ==
         STATUS_CONST(SUCCESS));
  assert(cell.left == 52U && cell.top == 27U);

  assert(MODULE_CALL(UI, Layout, Contains, (inner, 50U, 25U)));
  assert(!MODULE_CALL(UI, Layout, Contains, (inner, 2U, 2U)));
}

static void TestContextDualModeAndWidgets(void) {
  MODULE_TYPE(UI, Context) ui = {0};
  MODULE_TYPE(Graphics, Canvas) tx = {0};
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Input, EventQueue) queue = {0};
  static const char *const listItems[3] = {"Alpha", "Beta", "Gamma"};

  char text[32] = "Hi";
  size_t textLen = 2U;
  size_t listSel = 0U;
  bool clicked = false;
  bool activated = false;
  bool changed = false;

  assert(MODULE_CALL(UI, Context, Create,
                     (&ui, MODULE_CALL(UI, Theme, DefaultLight, ()))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&tx, (MODULE_TYPED(Tuple, Dual, UInt32)){
                               .col = 40U, .row = 16U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&px, (MODULE_TYPED(Tuple, Dual, UInt32)){
                               .x = 240U, .y = 180U})) ==
         STATUS_CONST(SUCCESS));
  MODULE_CALL(Input, EventQueue, Reset, (&queue));

  /* Frame 1 on TEXT canvas: establishes focus order [10, 20, 30] */
  assert(MODULE_CALL(UI, Context, BeginFrame, (&ui, &tx, NULL)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, Panel,
                     (&ui, "Test",
                      (MODULE_TYPED(Tuple, Quad, UInt32)){
                          .left = 0U, .top = 0U, .right = 39U, .bottom = 15U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, Label, (&ui, "Title")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, TextInput,
                     (&ui, 10U, text, sizeof(text), &textLen, &changed)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, List,
                     (&ui, 20U, listItems, 3U, &listSel, &activated)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, Button, (&ui, 30U, "OK", &clicked)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, EndFrame, (&ui)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, GetFocus, (&ui)) == 10U);

  /* Verify TEXT canvas actually received panel border '+' at (0,0) */
  {
    uint32_t cp = 0U;
    MODULE_TYPE(Text, Attribute, Cell) attr = {0};
    assert(MODULE_CALL(Graphics, Canvas, Get,
                       (&tx,
                        (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U,
                                                            .row = 0U},
                        &cp, &attr)) == STATUS_CONST(SUCCESS));
    assert(cp == (uint32_t)'+');
  }

  /* Frame 2: Backspace + type "!" + space dedup in TextInput (id=10) */
  PushKey(&queue, MODULE_NS(Input, Key, BACKSPACE), 0U);
  PushKey(&queue, MODULE_NS(Input, Key, SPACE), 0U);
  PushText(&queue, " !");
  assert(MODULE_CALL(UI, Context, BeginFrame, (&ui, &px, &queue)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, TextInput,
                     (&ui, 10U, text, sizeof(text), &textLen, &changed)) ==
         STATUS_CONST(SUCCESS));
  assert(changed);
  assert(strcmp(text, "H !") == 0);
  assert(MODULE_CALL(UI, Context, List,
                     (&ui, 20U, listItems, 3U, &listSel, &activated)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, Button, (&ui, 30U, "OK", &clicked)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, EndFrame, (&ui)) == STATUS_CONST(SUCCESS));

  /* Frame 3: Tab -> id=20 (List), Down -> sel=1 */
  PushKey(&queue, MODULE_NS(Input, Key, TAB), 0U);
  PushKey(&queue, MODULE_NS(Input, Key, DOWN), 0U);
  assert(MODULE_CALL(UI, Context, BeginFrame, (&ui, &px, &queue)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, GetFocus, (&ui)) == 20U);
  assert(MODULE_CALL(UI, Context, TextInput,
                     (&ui, 10U, text, sizeof(text), &textLen, &changed)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, List,
                     (&ui, 20U, listItems, 3U, &listSel, &activated)) ==
         STATUS_CONST(SUCCESS));
  assert(listSel == 1U);
  assert(MODULE_CALL(UI, Context, Button, (&ui, 30U, "OK", &clicked)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, EndFrame, (&ui)) == STATUS_CONST(SUCCESS));

  /* Frame 4: Shift+Tab -> id=10, MouseClick inside Button rect -> clicked */
  PushKey(&queue, MODULE_NS(Input, Key, TAB),
          MODULE_CONST(Input, Modifier, SHIFT));
  assert(MODULE_CALL(UI, Context, BeginFrame, (&ui, &px, &queue)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, GetFocus, (&ui)) == 10U);
  assert(MODULE_CALL(UI, Context, EndFrame, (&ui)) == STATUS_CONST(SUCCESS));

  /* Frame 5: Nested BeginRow/EndStack + Button mouse click */
  PushMouseClick(&queue, 20U, 10U);
  assert(MODULE_CALL(UI, Context, BeginFrame, (&ui, &px, &queue)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, BeginRow, (&ui, 24U, 4U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, Button, (&ui, 40U, "Click", &clicked)) ==
         STATUS_CONST(SUCCESS));
  assert(clicked);
  assert(MODULE_CALL(UI, Context, GetFocus, (&ui)) == 40U);
  assert(MODULE_CALL(UI, Context, EndStack, (&ui)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(UI, Context, EndFrame, (&ui)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&px)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&tx)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  TestLayoutHelpers();
  TestContextDualModeAndWidgets();
  printf("UI tests passed!\n");
  return 0;
}
