#include "../../Cosmeron/Modules/UI/UI.h"
#include "../../Cosmeron/Modules/Graphics/Terminal/InputBridge.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct AppState {
  char name[32];
  size_t nameLen;
  size_t selectedMode;
  uint32_t submitCount;
} AppState;

static void RenderUI(MODULE_TYPE(UI, Context) *ui,
                     MODULE_TYPE(Graphics, Canvas) *canvas,
                     MODULE_TYPE(Input, EventQueue) *input, AppState *state) {
  static const char *const items[3] = {"Dark", "Light", "Auto"};
  MODULE_TYPED(Tuple, Quad, UInt32) root = {
      .left = 0U,
      .top = 0U,
      .right = canvas->size.col - 1U,
      .bottom = canvas->size.row - 1U,
  };
  MODULE_TYPED(Tuple, Quad, UInt32) panelBounds = root;
  bool clicked = false;
  bool activated = false;

  if (canvas->mode == MODULE_CONST(Graphics, CanvasMode, PIXEL)) {
    (void)MODULE_CALL(Graphics, Canvas, FillPixel, (canvas, ui->theme.bg));
    (void)MODULE_CALL(UI, Layout, Inset, (root, 8U, &panelBounds));
  } else {
    (void)MODULE_CALL(Graphics, Canvas, Fill,
                      (canvas, (uint32_t)' ', ui->theme.cellPanel));
  }

  (void)MODULE_CALL(UI, Context, BeginFrame, (ui, canvas, input));
  (void)MODULE_CALL(UI, Context, Panel, (ui, "Cosmeron UI", panelBounds));
  (void)MODULE_CALL(UI, Context, BeginStack,
                    (ui, MODULE_CONST(UI, Direction, VERTICAL), panelBounds,
                     canvas->mode == MODULE_CONST(Graphics, CanvasMode, PIXEL)
                         ? 14U
                         : 2U,
                     canvas->mode == MODULE_CONST(Graphics, CanvasMode, PIXEL)
                         ? 6U
                         : 0U));
  (void)MODULE_CALL(UI, Context, Label, (ui, "Name:"));
  (void)MODULE_CALL(UI, Context, TextInput,
                    (ui, 1U, state->name, sizeof(state->name), &state->nameLen,
                     NULL));
  (void)MODULE_CALL(UI, Context, List,
                    (ui, 2U, items, 3U, &state->selectedMode, &activated));
  (void)MODULE_CALL(UI, Context, Button, (ui, 3U, "Apply", &clicked));
  if (clicked || activated) {
    ++state->submitCount;
  }
  (void)MODULE_CALL(UI, Context, EndStack, (ui));
  (void)MODULE_CALL(UI, Context, EndFrame, (ui));
}

static void PushKey(MODULE_TYPE(Input, EventQueue) *q,
                    MODULE_ENUM(Input, Key) key) {
  MODULE_TYPE(Input, Event) ev = {0};
  ev.type = MODULE_NS(Input, EventType, KEY_PRESS);
  ev.data.key = key;
  MODULE_CALL(Input, EventQueue, Push, (q, ev));
}

static void PushText(MODULE_TYPE(Input, EventQueue) *q, const char *s) {
  MODULE_TYPE(Input, Event) ev = {0};
  size_t len = strlen(s);
  ev.type = MODULE_NS(Input, EventType, TEXT_INPUT);
  if (len >= sizeof(ev.data.text.utf8)) {
    len = sizeof(ev.data.text.utf8) - 1U;
  }
  memcpy(ev.data.text.utf8, s, len);
  ev.data.text.length = len;
  MODULE_CALL(Input, EventQueue, Push, (q, ev));
}

static int RunDemo(void) {
  MODULE_TYPE(UI, Context) ui = {0};
  MODULE_TYPE(Graphics, Canvas) tx = {0};
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Canvas) decoded = {0};
  MODULE_TYPE(Input, EventQueue) queue = {0};
  AppState state = {0};
  uint8_t *pngBuf = NULL;
  size_t pngSize = 0U;

  assert(MODULE_CALL(UI, Context, Create,
                     (&ui, MODULE_CALL(UI, Theme, DefaultDark, ()))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&tx, (MODULE_TYPED(Tuple, Dual, UInt32)){
                               .col = 48U, .row = 18U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&px, (MODULE_TYPED(Tuple, Dual, UInt32)){
                               .x = 320U, .y = 200U})) ==
         STATUS_CONST(SUCCESS));
  MODULE_CALL(Input, EventQueue, Reset, (&queue));

  /* Frame 1: initialize focus order on TextInput (id=1) and type "UI" */
  RenderUI(&ui, &tx, NULL, &state);
  PushText(&queue, "UI");
  RenderUI(&ui, &tx, &queue, &state);
  assert(strcmp(state.name, "UI") == 0);

  /* Tab to List (id=2), press Down, Tab to Button (id=3), press Enter */
  PushKey(&queue, MODULE_NS(Input, Key, TAB));
  PushKey(&queue, MODULE_NS(Input, Key, DOWN));
  RenderUI(&ui, &px, &queue, &state);
  assert(state.selectedMode == 1U);

  PushKey(&queue, MODULE_NS(Input, Key, TAB));
  PushKey(&queue, MODULE_NS(Input, Key, ENTER));
  RenderUI(&ui, &px, &queue, &state);
  assert(state.submitCount == 1U);

  assert(MODULE_CALL(Graphics, Image, EncodePNG, (&px, &pngBuf, &pngSize)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Image, DecodeAuto,
                     (pngBuf, pngSize, &decoded)) == STATUS_CONST(SUCCESS));
  assert(decoded.size.x == 320U && decoded.size.y == 200U);

  printf("UIApp demo OK: name=\"%s\", mode=%zu, submits=%u, PNG=%zu bytes\n",
         state.name, state.selectedMode, state.submitCount, pngSize);

  MODULE_CALL(Graphics, Image, FreeBuffer, (&pngBuf));
  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&decoded));
  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&tx));
  return 0;
}

static int RunTUI(void) {
  MODULE_TYPE(Graphics, Terminal) *term =
      MODULE_CALL(Graphics, Console, Standard, ());
  MODULE_TYPE(UI, Context) ui = {0};
  MODULE_TYPE(Graphics, Canvas) tx = {0};
  MODULE_TYPE(Input, EventQueue) queue = {0};
  AppState state = {0};
  bool running = true;

  if (!term) {
    return 1;
  }
  (void)MODULE_CALL(UI, Context, Create,
                    (&ui, MODULE_CALL(UI, Theme, DefaultDark, ())));
  (void)MODULE_CALL(Graphics, Canvas, Create,
                    (&tx, (MODULE_TYPED(Tuple, Dual, UInt32)){
                              .col = 60U, .row = 20U}));
  MODULE_CALL(Input, EventQueue, Reset, (&queue));

  while (running) {
    size_t drained = 0U;
    RenderUI(&ui, &tx, &queue, &state);
    (void)MODULE_CALL(Graphics, Terminal, PresentCanvas, (term, &tx));
    (void)MODULE_CALL(Graphics, TerminalInputBridge, DrainToQueue,
                      (term, &queue, &drained));
    if (queue.count > 0U) {
      MODULE_TYPE(Input, Event) ev = queue.events[queue.head];
      if (ev.type == MODULE_NS(Input, EventType, KEY_PRESS) &&
          ev.data.key == MODULE_NS(Input, Key, ESCAPE)) {
        running = false;
      }
    }
  }
  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&tx));
  (void)MODULE_CALL(Graphics, Console, Restore, ());
  return 0;
}

static int RunWindow(void) {
  MODULE_TYPE(Graphics, Window) win = {0};
  MODULE_TYPE(UI, Context) ui = {0};
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Input, EventQueue) queue = {0};
  AppState state = {0};

  (void)MODULE_CALL(UI, Context, Create,
                    (&ui, MODULE_CALL(UI, Theme, DefaultDark, ())));
  (void)MODULE_CALL(Graphics, Canvas, CreatePixel,
                    (&px, (MODULE_TYPED(Tuple, Dual, UInt32)){
                              .x = 320U, .y = 200U}));
  if (MODULE_CALL(Graphics, Window, Open,
                  (&win, "Cosmeron UIApp",
                   (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 320U, .y = 200U})) !=
      STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    return 1;
  }
  MODULE_CALL(Input, EventQueue, Reset, (&queue));
  while (MODULE_CALL(Graphics, Window, IsOpen, (&win))) {
    size_t drained = 0U;
    RenderUI(&ui, &px, &queue, &state);
    (void)MODULE_CALL(Graphics, Window, PresentCanvas, (&win, &px));
    (void)MODULE_CALL(Graphics, Window, DrainToInput,
                      (&win, &queue, &drained));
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
