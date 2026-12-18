#include "../../Cosmeron/Modules/Graphics/Graphics.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct MockWindowHost {
  bool opened;
  bool closed;
  uint32_t presentCalls;
  uint32_t lastCenterPixel;
  MODULE_TYPED(Tuple, Dual, UInt32) size;
  MODULE_TYPE(Graphics, WindowEvent) queue[8];
  size_t qHead;
  size_t qCount;
  size_t eventCallbacks;
  size_t resizeCallbacks;
  size_t closeCallbacks;
} MockWindowHost;

static OPSTATUS MockOpen(void *user, const char *title,
                         MODULE_TYPED(Tuple, Dual, UInt32) size) {
  MockWindowHost *h = (MockWindowHost *)user;
  (void)title;
  h->opened = true;
  h->size = size;
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS MockPoll(void *user,
                         MODULE_TYPE(Graphics, WindowEvent) *outEvent) {
  MockWindowHost *h = (MockWindowHost *)user;
  if (h->qCount == 0U) {
    return STATUS_CONST(WOULD_BLOCK);
  }
  *outEvent = h->queue[h->qHead];
  h->qHead = (h->qHead + 1U) % 8U;
  --h->qCount;
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS MockPresent(void *user,
                            const MODULE_TYPE(Graphics, Canvas) *canvas) {
  MockWindowHost *h = (MockWindowHost *)user;
  uint32_t c = 0U;
  OPSTATUS st = MODULE_FUNC(Graphics, Canvas, GetPixel)(
      canvas,
      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = canvas->size.x / 2U,
                                          .y = canvas->size.y / 2U},
      &c);
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }
  h->lastCenterPixel = c;
  ++h->presentCalls;
  return STATUS_CONST(SUCCESS);
}

static void MockClose(void *user) {
  MockWindowHost *h = (MockWindowHost *)user;
  h->closed = true;
}

static void OnMockEvent(const MODULE_TYPE(Graphics, WindowEvent) *ev,
                        void *ctx) {
  MockWindowHost *h = (MockWindowHost *)ctx;
  (void)ev;
  ++h->eventCallbacks;
}

static void OnMockResize(MODULE_TYPED(Tuple, Dual, UInt32) size, void *ctx) {
  MockWindowHost *h = (MockWindowHost *)ctx;
  h->size = size;
  ++h->resizeCallbacks;
}

static void OnMockClose(void *ctx) {
  MockWindowHost *h = (MockWindowHost *)ctx;
  ++h->closeCallbacks;
}

static void TestWindowAdapterAndCanvas(void) {
  MockWindowHost host = {0};
  MODULE_TYPE(Graphics, WindowAdapter) adapter = {
      .user = &host,
      .open = MockOpen,
      .poll = MockPoll,
      .present = MockPresent,
      .close = MockClose,
  };
  MODULE_TYPE(Graphics, Window) win = {0};
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Canvas) wrongSize = {0};
  MODULE_TYPE(Graphics, Canvas) textCanvas = {0};

  /* Invalid arguments & invalid UTF-8 title */
  assert(MODULE_CALL(Graphics, Window, OpenWith,
                     (&win, "Bad",
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 0U, .y = 10U},
                      &adapter)) == STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Graphics, Window, OpenWith,
                     (&win, "\xFF\xFE",
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 64U, .y = 48U},
                      &adapter)) == STATUS_CONST(INVALID_SEQUENCE));

  assert(MODULE_CALL(Graphics, Window, OpenWith,
                     (&win, "Cosmeron Window",
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 64U, .y = 48U},
                      &adapter)) == STATUS_CONST(SUCCESS));
  assert(host.opened);
  assert(MODULE_CALL(Graphics, Window, IsOpen, (&win)));
  assert(MODULE_CALL(Graphics, Window, Backend, (&win)) ==
         MODULE_CONST(Graphics, WindowBackend, ADAPTER));

  MODULE_TYPED(Tuple, Dual, UInt32) sz = {0};
  assert(MODULE_CALL(Graphics, Window, GetSize, (&win, &sz)) ==
         STATUS_CONST(SUCCESS));
  assert(sz.x == 64U && sz.y == 48U);

  /* PresentCanvas: PIXEL succeeds, TEXT returns NOT_SUPPORTED, wrong size returns OUT_OF_RANGE */
  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 64U, .y = 48U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&px, UINT32_C(0xFF123456))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Window, PresentCanvas, (&win, &px)) ==
         STATUS_CONST(SUCCESS));
  assert(host.presentCalls == 1U);
  assert(host.lastCenterPixel == UINT32_C(0xFF123456));

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&wrongSize,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 32U, .y = 24U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Window, PresentCanvas, (&win, &wrongSize)) ==
         STATUS_CONST(OUT_OF_RANGE));

  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&textCanvas,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 64U,
                                                          .row = 48U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Window, PresentCanvas, (&win, &textCanvas)) ==
         STATUS_CONST(NOT_SUPPORTED));

  /* Reactive events + DrainToInput */
  assert(MODULE_CALL(Graphics, Window, OnEvent_Subscribe,
                     (&win, DELEGATE_FUNC(Graphics_Window_OnEvent_Bind)(
                                OnMockEvent, &host))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Window, OnResize_Subscribe,
                     (&win, DELEGATE_FUNC(Graphics_Window_OnResize_Bind)(
                                OnMockResize, &host))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Window, OnClose_Subscribe,
                     (&win, DELEGATE_FUNC(Graphics_Window_OnClose_Bind)(
                                OnMockClose, &host))) == STATUS_CONST(SUCCESS));

  host.queue[0] = (MODULE_TYPE(Graphics, WindowEvent)){
      .type = MODULE_CONST(Graphics, WindowEventType, INPUT),
      .input = {.type = MODULE_NS(Input, EventType, KEY_PRESS),
                .data = {.key = MODULE_NS(Input, Key, ESCAPE)}},
  };
  host.queue[1] = (MODULE_TYPE(Graphics, WindowEvent)){
      .type = MODULE_CONST(Graphics, WindowEventType, RESIZE),
      .size = {.x = 80U, .y = 60U},
  };
  host.queue[2] = (MODULE_TYPE(Graphics, WindowEvent)){
      .type = MODULE_CONST(Graphics, WindowEventType, CLOSE),
  };
  host.qHead = 0U;
  host.qCount = 3U;

  MODULE_TYPE(Input, EventQueue) inQueue = {0};
  MODULE_CALL(Input, EventQueue, Reset, (&inQueue));
  size_t forwarded = 0U;
  assert(MODULE_CALL(Graphics, Window, DrainToInput,
                     (&win, &inQueue, &forwarded)) == STATUS_CONST(SUCCESS));
  assert(forwarded == 1U);
  assert(host.eventCallbacks == 3U);
  assert(host.resizeCallbacks == 1U);
  assert(host.closeCallbacks == 1U);
  assert(!MODULE_CALL(Graphics, Window, IsOpen, (&win)));
  assert(MODULE_CALL(Graphics, Window, GetSize, (&win, &sz)) ==
         STATUS_CONST(SUCCESS));
  assert(sz.x == 80U && sz.y == 60U);

  MODULE_TYPE(Input, Event) polledIn = {0};
  assert(MODULE_CALL(Input, EventQueue, Poll, (&inQueue, &polledIn)));
  assert(polledIn.type == MODULE_NS(Input, EventType, KEY_PRESS));
  assert(polledIn.data.key == MODULE_NS(Input, Key, ESCAPE));

  assert(MODULE_CALL(Graphics, Window, Close, (&win)) == STATUS_CONST(SUCCESS));
  assert(host.closed);

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&textCanvas)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&wrongSize)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&px)) ==
         STATUS_CONST(SUCCESS));
}

static void TestHeadlessAndNativeBoundaries(void) {
  MODULE_TYPE(Graphics, Window) win = {0};
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, WindowEvent) ev = {0};

  assert(MODULE_CALL(Graphics, Window, OpenBackend,
                     (&win, "Headless",
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 32U, .y = 32U},
                      MODULE_CONST(Graphics, WindowBackend, HEADLESS))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Window, Backend, (&win)) ==
         MODULE_CONST(Graphics, WindowBackend, HEADLESS));
  assert(MODULE_CALL(Graphics, Window, Poll, (&win, &ev)) ==
         STATUS_CONST(WOULD_BLOCK));

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 32U, .y = 32U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Window, PresentCanvas, (&win, &px)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Window, Close, (&win)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&px)) ==
         STATUS_CONST(SUCCESS));

  /* AttachNative rejects NULL handle */
  assert(MODULE_CALL(Graphics, Window, AttachNative,
                     (&win, NULL,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 16U, .y = 16U})) ==
         STATUS_CONST(INVALID_ARGUMENT));

#if defined(COSMERON_MACRO_INTERNAL_WINDOW_HAS_WAYLAND)
  {
    uint32_t hdr[2] = {0};
    MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(hdr, 7U, 3U, 16U);
    assert(hdr[0] == 7U);
    assert((hdr[1] >> 16U) == 16U);
    assert((hdr[1] & 0xFFFFU) == 3U);
  }
#endif
}

int main(void) {
  TestWindowAdapterAndCanvas();
  TestHeadlessAndNativeBoundaries();
  printf("Graphics/Window tests passed!\n");
  return 0;
}
