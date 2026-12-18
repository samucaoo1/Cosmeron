#pragma once

#if OS_WASM

#if OS_EMSCRIPTEN
#include <emscripten.h>

EM_JS(int, cosmeron_wasm_window_open, (const char *title, uint32_t w, uint32_t h), {
  var canvas = document.getElementById('cosmeron-canvas') || document.querySelector('canvas');
  if (!canvas) {
    canvas = document.createElement('canvas');
    canvas.id = 'cosmeron-canvas';
    document.body.appendChild(canvas);
  }
  canvas.width = w;
  canvas.height = h;
  if (title) {
    document.title = UTF8ToString(title);
  }
  window.__cosmeronCanvas = canvas;
  window.__cosmeronCtx = canvas.getContext('2d');
  window.__cosmeronEvents = window.__cosmeronEvents || [];
  if (!window.__cosmeronBound) {
    window.__cosmeronBound = true;
    window.addEventListener('keydown', function(e) {
      window.__cosmeronEvents.push({kind: 1, key: e.keyCode || 0});
    });
    window.addEventListener('keyup', function(e) {
      window.__cosmeronEvents.push({kind: 2, key: e.keyCode || 0});
    });
  }
  return window.__cosmeronCtx ? 1 : 0;
});

EM_JS(void, cosmeron_wasm_window_present, (const uint32_t *argb, uint32_t w, uint32_t h, uint32_t stride), {
  var ctx = window.__cosmeronCtx;
  if (!ctx) return;
  var img = ctx.createImageData(w, h);
  var dst = img.data;
  for (var y = 0; y < h; y++) {
    for (var x = 0; x < w; x++) {
      var p = HEAPU32[(argb >> 2) + y * stride + x];
      var i = (y * w + x) * 4;
      dst[i + 0] = (p >>> 16) & 255;
      dst[i + 1] = (p >>> 8) & 255;
      dst[i + 2] = p & 255;
      dst[i + 3] = (p >>> 24) & 255;
    }
  }
  ctx.putImageData(img, 0, 0);
});

EM_JS(int, cosmeron_wasm_window_poll, (uint32_t *outKind, uint32_t *outKey), {
  var q = window.__cosmeronEvents;
  if (!q || q.length === 0) return 0;
  var ev = q.shift();
  HEAPU32[outKind >> 2] = ev.kind;
  HEAPU32[outKey >> 2] = ev.key;
  return 1;
});
#endif

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WasmOpen)(
    MODULE_TYPE(Graphics, Window) *w, const char *title,
    MODULE_TYPED(Tuple, Dual, UInt32) size) {
#if OS_EMSCRIPTEN
  if (!cosmeron_wasm_window_open(title, size.x, size.y)) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  w->native = (void *)(uintptr_t)1U;
  w->backend = MODULE_CONST(Graphics, WindowBackend, WASM);
  return STATUS_CONST(SUCCESS);
#else
  (void)w;
  (void)title;
  (void)size;
  return STATUS_CONST(NOT_SUPPORTED);
#endif
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WasmPoll)(
    MODULE_TYPE(Graphics, Window) *w,
    MODULE_TYPE(Graphics, WindowEvent) *out) {
#if OS_EMSCRIPTEN
  uint32_t kind = 0U;
  uint32_t key = 0U;
  (void)w;
  if (!cosmeron_wasm_window_poll(&kind, &key)) {
    return STATUS_CONST(WOULD_BLOCK);
  }
  memset(out, 0, sizeof(*out));
  out->type = MODULE_CONST(Graphics, WindowEventType, INPUT);
  out->input.type = (kind == 1U) ? MODULE_NS(Input, EventType, KEY_PRESS)
                                 : MODULE_NS(Input, EventType, KEY_RELEASE);
  out->input.data.key = (key == 27U) ? MODULE_NS(Input, Key, ESCAPE)
                                     : MODULE_NS(Input, Key, UNKNOWN);
  return STATUS_CONST(SUCCESS);
#else
  (void)w;
  (void)out;
  return STATUS_CONST(NOT_SUPPORTED);
#endif
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WasmPresent)(
    MODULE_TYPE(Graphics, Window) *w,
    const MODULE_TYPE(Graphics, Canvas) *canvas) {
#if OS_EMSCRIPTEN
  (void)w;
  cosmeron_wasm_window_present(canvas->pixels, canvas->size.x, canvas->size.y,
                               (uint32_t)canvas->stride);
  return STATUS_CONST(SUCCESS);
#else
  (void)w;
  (void)canvas;
  return STATUS_CONST(NOT_SUPPORTED);
#endif
}

static inline void MODULE_IFUNC(Graphics, Window, WasmClose)(
    MODULE_TYPE(Graphics, Window) *w) {
  (void)w;
}

#define COSMERON_MACRO_INTERNAL_WINDOW_HAS_WASM 1

#endif /* OS_WASM */
