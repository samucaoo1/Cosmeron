#pragma once

#if (OS_LINUX || OS_BSD || OS_SOLARIS || OS_HURD) && !OS_ANDROID &&          \
    !OS_OHOS && !defined(GRAPHICS_WINDOW_DISABLE_X11) && defined(__has_include)
#if __has_include(<X11/Xlib.h>) && __has_include(<X11/Xutil.h>)

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <dlfcn.h>
/* Xlib defines Status as a macro; do not leak it into Cosmeron namespaces. */
#undef Status

#define COSMERON_MACRO_INTERNAL_WINDOW_X_FUNCTIONS(X)                         \
  X(Display *, OpenDisplay, (const char *))                                    \
  X(int, CloseDisplay, (Display *))                                            \
  X(int, DefaultScreen, (Display *))                                           \
  X(Window, RootWindow, (Display *, int))                                      \
  X(Visual *, DefaultVisual, (Display *, int))                                 \
  X(int, DefaultDepth, (Display *, int))                                       \
  X(unsigned long, BlackPixel, (Display *, int))                               \
  X(Window, CreateSimpleWindow,                                                \
    (Display *, Window, int, int, unsigned, unsigned, unsigned, unsigned long, \
     unsigned long))                                                           \
  X(int, DestroyWindow, (Display *, Window))                                   \
  X(int, StoreName, (Display *, Window, const char *))                         \
  X(int, SelectInput, (Display *, Window, long))                               \
  X(int, MapWindow, (Display *, Window))                                       \
  X(Atom, InternAtom, (Display *, const char *, Bool))                         \
  X(int, SetWMProtocols, (Display *, Window, Atom *, int))                     \
  X(GC, CreateGC, (Display *, Drawable, unsigned long, XGCValues *))           \
  X(int, FreeGC, (Display *, GC))                                              \
  X(int, Pending, (Display *))                                                 \
  X(int, NextEvent, (Display *, XEvent *))                                     \
  X(XImage *, CreateImage,                                                     \
    (Display *, Visual *, unsigned, int, int, char *, unsigned, unsigned, int, \
     int))                                                                     \
  X(int, PutImage,                                                             \
    (Display *, Drawable, GC, XImage *, int, int, int, int, unsigned,          \
     unsigned))                                                                \
  X(int, Flush, (Display *))                                                   \
  X(int, LookupString,                                                         \
    (XKeyEvent *, char *, int, KeySym *, XComposeStatus *))                    \
  X(Bool, FilterEvent, (XEvent *, Window))                                     \
  X(XIM, OpenIM, (Display *, struct _XrmHashBucketRec *, char *, char *))      \
  X(int, CloseIM, (XIM))                                                       \
  X(XIC, CreateIC, (XIM, ...))                                                 \
  X(void, DestroyIC, (XIC))                                                    \
  X(void, SetICFocus, (XIC))                                                   \
  X(void, UnsetICFocus, (XIC))                                                 \
  X(int, utf8LookupString,                                                     \
    (XIC, XKeyPressedEvent *, char *, int, KeySym *, int *))

typedef struct MODULE_ITYPE(Graphics, XState) {
  void *library;
  Display *display;
  Window window;
  GC gc;
  XImage *image;
  void *imagePixels;
  Visual *visual;
  int depth;
  Atom closeAtom;
  XIM im;
  XIC ic;
  MODULE_TYPE(Graphics, WindowEvent)
      events[MODULE_CONST(Graphics, WindowLimit, EVENT_CAPACITY)];
  size_t head;
  size_t count;
#define COSMERON_MACRO_INTERNAL_WINDOW_X_FIELD(RET, NAME, ARGS)                \
  RET(*PP_OP_CAT2(x, NAME)) ARGS;
  COSMERON_MACRO_INTERNAL_WINDOW_X_FUNCTIONS(
      COSMERON_MACRO_INTERNAL_WINDOW_X_FIELD)
#undef COSMERON_MACRO_INTERNAL_WINDOW_X_FIELD
} MODULE_ITYPE(Graphics, XState);

static inline void MODULE_IFUNC(Graphics, Window, XReleaseImage)(
    MODULE_ITYPE(Graphics, XState) *s) {
  if (s->image) {
    s->image->data = NULL;
    XDestroyImage(s->image);
    s->image = NULL;
  }
  if (s->imagePixels) {
    MODULE_FUNC(Memory, Alloc, Free)(&s->imagePixels);
  }
}

static inline void MODULE_IFUNC(Graphics, Window, XRelease)(
    MODULE_ITYPE(Graphics, XState) *s) {
  void *ptr;
  if (!s) {
    return;
  }
  MODULE_IFUNC(Graphics, Window, XReleaseImage)(s);
  if (s->ic) {
    s->xDestroyIC(s->ic);
  }
  if (s->im) {
    s->xCloseIM(s->im);
  }
  if (s->gc) {
    s->xFreeGC(s->display, s->gc);
  }
  if (s->window) {
    s->xDestroyWindow(s->display, s->window);
  }
  if (s->display) {
    s->xCloseDisplay(s->display);
  }
  if (s->library) {
    dlclose(s->library);
  }
  ptr = (void *)s;
  MODULE_FUNC(Memory, Alloc, Free)(&ptr);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, X11Open)(
    MODULE_TYPE(Graphics, Window) *w, const char *title,
    MODULE_TYPED(Tuple, Dual, UInt32) size) {
  MODULE_ITYPE(Graphics, XState) *s;
  void *memory = NULL;
  int screen;
  OPSTATUS status;
  status = MODULE_FUNC(Memory, Alloc, Bytes)(&memory, sizeof(*s));
  if (status != STATUS_CONST(SUCCESS)) {
    return status;
  }
  s = (MODULE_ITYPE(Graphics, XState) *)memory;
  memset(s, 0, sizeof(*s));
  s->library = dlopen("libX11.so.6", RTLD_LOCAL | RTLD_LAZY);
  if (!s->library) {
    s->library = dlopen("libX11.so", RTLD_LOCAL | RTLD_LAZY);
  }
  if (!s->library) {
    MODULE_IFUNC(Graphics, Window, XRelease)(s);
    return STATUS_CONST(NOT_AVAILABLE);
  }
#define COSMERON_MACRO_INTERNAL_WINDOW_X_LOAD(RET, NAME, ARGS)                 \
  do {                                                                         \
    void *symbol = dlsym(s->library, "X" PP_OP_STRING(NAME));                  \
    if (sizeof(symbol) != sizeof(s->PP_OP_CAT2(x, NAME)) || !symbol) {         \
      MODULE_IFUNC(Graphics, Window, XRelease)(s);                             \
      return STATUS_CONST(NOT_AVAILABLE);                                      \
    }                                                                          \
    memcpy(&s->PP_OP_CAT2(x, NAME), &symbol, sizeof(symbol));                  \
  } while (0);
  COSMERON_MACRO_INTERNAL_WINDOW_X_FUNCTIONS(
      COSMERON_MACRO_INTERNAL_WINDOW_X_LOAD)
#undef COSMERON_MACRO_INTERNAL_WINDOW_X_LOAD
  s->display = s->xOpenDisplay(NULL);
  if (!s->display) {
    MODULE_IFUNC(Graphics, Window, XRelease)(s);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  screen = s->xDefaultScreen(s->display);
  s->visual = s->xDefaultVisual(s->display, screen);
  s->depth = s->xDefaultDepth(s->display, screen);
  if (s->visual->class != TrueColor) {
    MODULE_IFUNC(Graphics, Window, XRelease)(s);
    return STATUS_CONST(NOT_SUPPORTED);
  }
  s->window = s->xCreateSimpleWindow(
      s->display, s->xRootWindow(s->display, screen), 0, 0, size.x, size.y, 0,
      0, s->xBlackPixel(s->display, screen));
  if (!s->window) {
    MODULE_IFUNC(Graphics, Window, XRelease)(s);
    return STATUS_CONST(GENERIC_ERROR);
  }
  s->gc = s->xCreateGC(s->display, s->window, 0, NULL);
  if (!s->gc) {
    MODULE_IFUNC(Graphics, Window, XRelease)(s);
    return STATUS_CONST(GENERIC_ERROR);
  }
  s->xStoreName(s->display, s->window, title);
  s->xSelectInput(s->display, s->window,
                  KeyPressMask | KeyReleaseMask | ButtonPressMask |
                      ButtonReleaseMask | PointerMotionMask |
                      StructureNotifyMask | FocusChangeMask | ExposureMask);
  s->closeAtom = s->xInternAtom(s->display, "WM_DELETE_WINDOW", False);
  s->xSetWMProtocols(s->display, s->window, &s->closeAtom, 1);
  s->im = s->xOpenIM(s->display, NULL, NULL, NULL);
  if (s->im) {
    s->ic = s->xCreateIC(s->im, XNInputStyle,
                         XIMPreeditNothing | XIMStatusNothing, XNClientWindow,
                         s->window, XNFocusWindow, s->window, NULL);
  }
  s->xMapWindow(s->display, s->window);
  s->xFlush(s->display);
  w->native = s;
  w->backend = MODULE_CONST(Graphics, WindowBackend, X11);
  return STATUS_CONST(SUCCESS);
}

static inline uint32_t MODULE_IFUNC(Graphics, Window, XModifiers)(
    unsigned state) {
  uint32_t m = 0U;
  if (state & ShiftMask) {
    m |= MODULE_CONST(Input, Modifier, SHIFT);
  }
  if (state & ControlMask) {
    m |= MODULE_CONST(Input, Modifier, CONTROL);
  }
  if (state & Mod1Mask) {
    m |= MODULE_CONST(Input, Modifier, ALT);
  }
  if (state & Mod4Mask) {
    m |= MODULE_CONST(Input, Modifier, SUPER);
  }
  return m;
}

static inline MODULE_ENUM(Input, Key)
MODULE_IFUNC(Graphics, Window, XKey)(KeySym key) {
  if (key >= XK_a && key <= XK_z) {
    return (MODULE_ENUM(Input, Key))(MODULE_NS(Input, Key, A) + (key - XK_a));
  }
  if (key >= XK_A && key <= XK_Z) {
    return (MODULE_ENUM(Input, Key))(MODULE_NS(Input, Key, A) + (key - XK_A));
  }
  if (key >= XK_0 && key <= XK_9) {
    return (MODULE_ENUM(Input, Key))(MODULE_NS(Input, Key, DIGIT_0) +
                                     (key - XK_0));
  }
  if (key >= XK_F1 && key <= XK_F12) {
    return (MODULE_ENUM(Input, Key))(MODULE_NS(Input, Key, F1) +
                                     (key - XK_F1));
  }
  switch (key) {
    case XK_Return: return MODULE_NS(Input, Key, ENTER);
    case XK_Tab:
    case XK_ISO_Left_Tab: return MODULE_NS(Input, Key, TAB);
    case XK_Escape: return MODULE_NS(Input, Key, ESCAPE);
    case XK_space: return MODULE_NS(Input, Key, SPACE);
    case XK_BackSpace: return MODULE_NS(Input, Key, BACKSPACE);
    case XK_Delete: return MODULE_NS(Input, Key, DELETE);
    case XK_Left: return MODULE_NS(Input, Key, LEFT);
    case XK_Right: return MODULE_NS(Input, Key, RIGHT);
    case XK_Up: return MODULE_NS(Input, Key, UP);
    case XK_Down: return MODULE_NS(Input, Key, DOWN);
    case XK_Home: return MODULE_NS(Input, Key, HOME);
    case XK_End: return MODULE_NS(Input, Key, END);
    case XK_Page_Up: return MODULE_NS(Input, Key, PAGE_UP);
    case XK_Page_Down: return MODULE_NS(Input, Key, PAGE_DOWN);
    default: return MODULE_NS(Input, Key, UNKNOWN);
  }
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, XPush)(
    MODULE_ITYPE(Graphics, XState) *s,
    MODULE_TYPE(Graphics, WindowEvent) e) {
  size_t cap = (size_t)MODULE_CONST(Graphics, WindowLimit, EVENT_CAPACITY);
  if (s->count == cap) {
    return STATUS_CONST(INSUFFICIENT_SPACE);
  }
  s->events[(s->head + s->count++) % cap] = e;
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, X11Poll)(
    MODULE_TYPE(Graphics, Window) *w,
    MODULE_TYPE(Graphics, WindowEvent) *out) {
  MODULE_ITYPE(Graphics, XState) *s =
      (MODULE_ITYPE(Graphics, XState) *)w->native;
  size_t cap = (size_t)MODULE_CONST(Graphics, WindowLimit, EVENT_CAPACITY);
  while (!s->count && s->xPending(s->display)) {
    XEvent x;
    MODULE_TYPE(Graphics, WindowEvent) e = {0};
    OPSTATUS status = STATUS_CONST(SUCCESS);
    s->xNextEvent(s->display, &x);
    if (s->xFilterEvent(&x, s->window)) {
      continue;
    }
    if (x.type == ClientMessage && (Atom)x.xclient.data.l[0] == s->closeAtom) {
      e.type = MODULE_CONST(Graphics, WindowEventType, CLOSE);
      status = MODULE_IFUNC(Graphics, Window, XPush)(s, e);
    } else if (x.type == ConfigureNotify && x.xconfigure.width > 0 &&
               x.xconfigure.height > 0) {
      e.type = MODULE_CONST(Graphics, WindowEventType, RESIZE);
      e.size.x = (uint32_t)x.xconfigure.width;
      e.size.y = (uint32_t)x.xconfigure.height;
      if (e.size.x != w->size.x || e.size.y != w->size.y) {
        status = MODULE_IFUNC(Graphics, Window, XPush)(s, e);
      }
    } else if (x.type == FocusIn || x.type == FocusOut) {
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.type = x.type == FocusIn
                         ? MODULE_NS(Input, EventType, FOCUS_GAINED)
                         : MODULE_NS(Input, EventType, FOCUS_LOST);
      if (s->ic) {
        if (x.type == FocusIn) {
          s->xSetICFocus(s->ic);
        } else {
          s->xUnsetICFocus(s->ic);
        }
      }
      status = MODULE_IFUNC(Graphics, Window, XPush)(s, e);
    } else if (x.type == MotionNotify) {
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.type = MODULE_NS(Input, EventType, MOUSE_POSITION);
      e.input.data.motion.x = (float)x.xmotion.x;
      e.input.data.motion.y = (float)x.xmotion.y;
      status = MODULE_IFUNC(Graphics, Window, XPush)(s, e);
    } else if (x.type == ButtonPress || x.type == ButtonRelease) {
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.type = MODULE_NS(Input, EventType, MOUSE_POSITION);
      e.input.data.motion.x = (float)x.xbutton.x;
      e.input.data.motion.y = (float)x.xbutton.y;
      status = MODULE_IFUNC(Graphics, Window, XPush)(s, e);
      memset(&e, 0, sizeof(e));
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.modifiers =
          MODULE_IFUNC(Graphics, Window, XModifiers)(x.xbutton.state);
      if (x.xbutton.button == 4 || x.xbutton.button == 5) {
        if (x.type == ButtonRelease) {
          continue;
        }
        e.input.type = MODULE_NS(Input, EventType, MOUSE_SCROLL);
        e.input.data.motion.y = x.xbutton.button == 4 ? 1.0f : -1.0f;
      } else {
        e.input.type =
            x.type == ButtonPress
                ? MODULE_NS(Input, EventType, MOUSE_BUTTON_PRESS)
                : MODULE_NS(Input, EventType, MOUSE_BUTTON_RELEASE);
        if (x.xbutton.button == 1) {
          e.input.data.mouseButton = MODULE_NS(Input, MouseButton, LEFT);
        } else if (x.xbutton.button == 2) {
          e.input.data.mouseButton = MODULE_NS(Input, MouseButton, MIDDLE);
        } else if (x.xbutton.button == 3) {
          e.input.data.mouseButton = MODULE_NS(Input, MouseButton, RIGHT);
        } else {
          continue;
        }
      }
      if (status == STATUS_CONST(SUCCESS)) {
        status = MODULE_IFUNC(Graphics, Window, XPush)(s, e);
      }
    } else if (x.type == KeyPress || x.type == KeyRelease) {
      char text[256];
      KeySym key = 0;
      int length;
      int lookup = 0;
      if (x.type == KeyPress && s->ic) {
        length = s->xutf8LookupString(s->ic, &x.xkey, text, (int)sizeof(text),
                                      &key, &lookup);
      } else {
        length =
            s->xLookupString(&x.xkey, text, (int)sizeof(text), &key, NULL);
      }
      if (lookup == XBufferOverflow || length >= (int)sizeof(text)) {
        return STATUS_CONST(INSUFFICIENT_SPACE);
      }
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.type = x.type == KeyPress
                         ? MODULE_NS(Input, EventType, KEY_PRESS)
                         : MODULE_NS(Input, EventType, KEY_RELEASE);
      e.input.data.key = MODULE_IFUNC(Graphics, Window, XKey)(key);
      e.input.modifiers =
          MODULE_IFUNC(Graphics, Window, XModifiers)(x.xkey.state);
      status = MODULE_IFUNC(Graphics, Window, XPush)(s, e);
      if (x.type == KeyPress && length > 0 &&
          !(x.xkey.state & (ControlMask | Mod1Mask))) {
        size_t offset = 0U;
        while (offset < (size_t)length) {
          size_t used = 0U;
          memset(&e, 0, sizeof(e));
          e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
          e.input.type = MODULE_NS(Input, EventType, TEXT_INPUT);
          while (offset < (size_t)length) {
            MODULE_TYPE(Text, Char32) cp = 0U;
            size_t n = 0U;
            OPSTATUS decoded;
            if (s->ic) {
              decoded = MODULE_FUNC(Text, UTF8, Decode)(
                  (const unsigned char *)text + offset,
                  (size_t)length - offset, &cp, &n);
              if (decoded != STATUS_CONST(SUCCESS)) {
                return decoded;
              }
            } else {
              cp = (unsigned char)text[offset];
              n = 1U;
            }
            if (cp < 32U && cp != '\n' && cp != '\r') {
              offset += n;
              continue;
            }
            if (cp == '\r') {
              cp = '\n';
            }
            {
              unsigned char encoded[4];
              size_t bytes = 0U;
              decoded = MODULE_FUNC(Text, UTF8, Encode)(cp, encoded,
                                                        sizeof(encoded), &bytes);
              if (decoded != STATUS_CONST(SUCCESS)) {
                return decoded;
              }
              if (used + bytes >= sizeof(e.input.data.text.utf8)) {
                break;
              }
              memcpy(e.input.data.text.utf8 + used, encoded, bytes);
              used += bytes;
              offset += n;
            }
          }
          e.input.data.text.length = used;
          e.input.data.text.utf8[used] = '\0';
          if (used) {
            status = MODULE_IFUNC(Graphics, Window, XPush)(s, e);
            if (status != STATUS_CONST(SUCCESS)) {
              return status;
            }
          }
        }
      }
    }
    if (status != STATUS_CONST(SUCCESS)) {
      return status;
    }
  }
  if (!s->count) {
    return STATUS_CONST(WOULD_BLOCK);
  }
  *out = s->events[s->head];
  s->head = (s->head + 1U) % cap;
  --s->count;
  return STATUS_CONST(SUCCESS);
}

static inline unsigned long MODULE_IFUNC(Graphics, Window, XChannel)(
    uint32_t value, unsigned long mask) {
  unsigned shift = 0U;
  unsigned long max;
  if (!mask) {
    return 0UL;
  }
  while (!(mask & (1UL << shift))) {
    ++shift;
  }
  max = mask >> shift;
  return (((unsigned long)value * max + 127UL) / 255UL) << shift;
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, X11Present)(
    MODULE_TYPE(Graphics, Window) *w,
    const MODULE_TYPE(Graphics, Canvas) *canvas) {
  MODULE_ITYPE(Graphics, XState) *s =
      (MODULE_ITYPE(Graphics, XState) *)w->native;
  if (s->image && ((uint32_t)s->image->width != canvas->size.x ||
                   (uint32_t)s->image->height != canvas->size.y)) {
    MODULE_IFUNC(Graphics, Window, XReleaseImage)(s);
  }
  if (!s->image) {
    OPSTATUS status;
    s->image = s->xCreateImage(s->display, s->visual, (unsigned)s->depth,
                               ZPixmap, 0, NULL, canvas->size.x,
                               canvas->size.y, 32, 0);
    if (!s->image) {
      return STATUS_CONST(OUT_OF_MEMORY);
    }
    if (s->image->bytes_per_line <= 0 ||
        (size_t)s->image->height >
            SIZE_MAX / (size_t)s->image->bytes_per_line) {
      MODULE_IFUNC(Graphics, Window, XReleaseImage)(s);
      return STATUS_CONST(ARITHMETIC_OVERFLOW);
    }
    status = MODULE_FUNC(Memory, Alloc, Bytes)(
        &s->imagePixels,
        (size_t)s->image->height * (size_t)s->image->bytes_per_line);
    if (status != STATUS_CONST(SUCCESS)) {
      MODULE_IFUNC(Graphics, Window, XReleaseImage)(s);
      return status;
    }
    s->image->data = (char *)s->imagePixels;
  }
  for (uint32_t y = 0U; y < canvas->size.y; ++y) {
    for (uint32_t x = 0U; x < canvas->size.x; ++x) {
      uint32_t p = canvas->pixels[(size_t)y * canvas->stride + (size_t)x];
      unsigned long native =
          MODULE_IFUNC(Graphics, Window, XChannel)((p >> 16U) & 255U,
                                                   s->visual->red_mask) |
          MODULE_IFUNC(Graphics, Window, XChannel)((p >> 8U) & 255U,
                                                   s->visual->green_mask) |
          MODULE_IFUNC(Graphics, Window, XChannel)(p & 255U,
                                                   s->visual->blue_mask);
      XPutPixel(s->image, (int)x, (int)y, native);
    }
  }
  s->xPutImage(s->display, s->window, s->gc, s->image, 0, 0, 0, 0,
               canvas->size.x, canvas->size.y);
  s->xFlush(s->display);
  return STATUS_CONST(SUCCESS);
}

static inline void MODULE_IFUNC(Graphics, Window, X11Close)(
    MODULE_TYPE(Graphics, Window) *w) {
  MODULE_IFUNC(Graphics, Window, XRelease)(
      (MODULE_ITYPE(Graphics, XState) *)w->native);
}

#define COSMERON_MACRO_INTERNAL_WINDOW_HAS_X11 1

#endif /* __has_include(<X11/Xlib.h>) */
#endif /* OS_LINUX || OS_BSD || OS_SOLARIS || OS_HURD */
