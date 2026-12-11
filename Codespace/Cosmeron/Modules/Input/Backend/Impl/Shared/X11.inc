#pragma once

#include "Dynamic.inc"
#include <stdlib.h>

/* ========================================================================== */
/* X11 Runtime Pointer/Keymap Reader (Zero-Link, Context-Owned)               */
/* ========================================================================== */

typedef struct MODULE_ITYPE(Input, XDisplay) MODULE_ITYPE(Input, XDisplay);

typedef struct MODULE_ITYPE(Input, XState) {
  void *library;
  MODULE_ITYPE(Input, XDisplay) *display;
  MODULE_ITYPE(Input, XDisplay) *(*open)(const char *);
  int (*close)(MODULE_ITYPE(Input, XDisplay) *);
  unsigned long (*root)(MODULE_ITYPE(Input, XDisplay) *);
  int (*pointer)(MODULE_ITYPE(Input, XDisplay) *, unsigned long,
                 unsigned long *, unsigned long *, int *, int *, int *, int *,
                 unsigned *);
  int (*keymap)(MODULE_ITYPE(Input, XDisplay) *, char *);
  unsigned long (*keysym)(const char *);
  unsigned char (*keycode)(MODULE_ITYPE(Input, XDisplay) *, unsigned long);
  bool started;
} MODULE_ITYPE(Input, XState);

static inline void MODULE_IFUNC(Input, XCleanup)(
    MODULE_ITYPE(Input, XState) *s) {
  if (s == NULL) {
    return;
  }
  if (s->display != NULL && s->close != NULL) {
    (void)s->close(s->display);
  }
  if (s->library != NULL) {
    (void)dlclose(s->library);
  }
  memset(s, 0, sizeof(*s));
}

static inline bool MODULE_IFUNC(Input, XStart)(
    MODULE_ITYPE(Input, XState) *s) {
  if (s->started) {
    return s->display != NULL;
  }
  /* Never mistake XWayland coordinates for the compositor's global pointer. */
  if (getenv("WAYLAND_DISPLAY") != NULL || getenv("DISPLAY") == NULL) {
    return false;
  }
  s->library = dlopen("libX11.so.6", RTLD_LOCAL | RTLD_LAZY);
  if (s->library == NULL) {
    s->library = dlopen("libX11.so", RTLD_LOCAL | RTLD_LAZY);
  }
  if (s->library == NULL) {
    return false;
  }
  COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->library, s->open, "XOpenDisplay");
  COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->library, s->close, "XCloseDisplay");
  COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->library, s->root, "XDefaultRootWindow");
  COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->library, s->pointer, "XQueryPointer");
  COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->library, s->keymap, "XQueryKeymap");
  COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->library, s->keysym,
                                      "XStringToKeysym");
  COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->library, s->keycode,
                                      "XKeysymToKeycode");
  if (!s->open || !s->close || !s->root || !s->pointer || !s->keymap ||
      !s->keysym || !s->keycode) {
    MODULE_IFUNC(Input, XCleanup)(s);
    return false;
  }
  s->display = s->open(NULL);
  if (s->display == NULL) {
    MODULE_IFUNC(Input, XCleanup)(s);
    return false;
  }
  s->started = true;
  return true;
}

static inline bool MODULE_IFUNC(Input, XUpdate)(
    MODULE_ITYPE(Input, BackendSink) *sink, MODULE_ITYPE(Input, XState) *s,
    bool keyboard, bool mouse) {
  unsigned long root;
  unsigned long child;
  int rx;
  int ry;
  int wx;
  int wy;
  unsigned mask;
  if (sink->captureMode == MODULE_CONST(Input, CaptureMode, APPLICATION) ||
      !MODULE_IFUNC(Input, XStart)(s)) {
    return false;
  }
  if (keyboard) {
    char keys[32] = {0};
    if (s->keymap(s->display, keys)) {
#define COSMERON_MACRO_INTERNAL_INPUT_XKEY_EMIT(NAME, XNAME)                   \
  do {                                                                         \
    const char *xname_ = (XNAME);                                              \
    unsigned char code_ =                                                      \
        (xname_[0] != '\0') ? s->keycode(s->display, s->keysym(xname_)) : 0U;  \
    if (code_ != 0U) {                                                         \
      MODULE_FUNC(Input, Keyboard, SetKey)(                                    \
          sink->keyboard, MODULE_CONST(Input, Key, NAME),                      \
          (keys[code_ / 8U] & (1U << (code_ % 8U))) != 0, false, 0U,           \
          MODULE_CONST(Input, Key, UNKNOWN), sink->events);                    \
    }                                                                          \
  } while (0);
#define COSMERON_MACRO_INTERNAL_INPUT_XKEY(ROW)                                \
  COSMERON_MACRO_INTERNAL_INPUT_XKEY_EMIT(INPUT_PHYSICAL_KEY_GET(NAME, ROW),   \
                                          INPUT_PHYSICAL_KEY_GET(XNAME, ROW))
      INPUT_PHYSICAL_KEY_TABLE(COSMERON_MACRO_INTERNAL_INPUT_XKEY)
#undef COSMERON_MACRO_INTERNAL_INPUT_XKEY
#undef COSMERON_MACRO_INTERNAL_INPUT_XKEY_EMIT
      *sink->capabilities |= MODULE_CONST(Input, Capability, KEYBOARD) |
                             MODULE_CONST(Input, Capability, LOGICAL_KEYS);
    }
  }
  if (s->pointer(s->display, s->root(s->display), &root, &child, &rx, &ry, &wx,
                 &wy, &mask)) {
    MODULE_FUNC(Input, Mouse, SetPosition)(sink->mouse, (float)rx, (float)ry);
    *sink->capabilities |= MODULE_CONST(Input, Capability, POINTER_POSITION);
    if (mouse) {
      MODULE_FUNC(Input, Mouse, SetButton)(
          sink->mouse, MODULE_CONST(Input, MouseButton, LEFT),
          (mask & (1U << 8U)) != 0U, sink->events);
      MODULE_FUNC(Input, Mouse, SetButton)(
          sink->mouse, MODULE_CONST(Input, MouseButton, MIDDLE),
          (mask & (1U << 9U)) != 0U, sink->events);
      MODULE_FUNC(Input, Mouse, SetButton)(
          sink->mouse, MODULE_CONST(Input, MouseButton, RIGHT),
          (mask & (1U << 10U)) != 0U, sink->events);
      *sink->capabilities |= MODULE_CONST(Input, Capability, MOUSE_BUTTONS);
    }
  }
  return true;
}

/* EOF */
