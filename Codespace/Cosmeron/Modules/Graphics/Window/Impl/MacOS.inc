#pragma once

#if OS_MAC && !OS_IOS && !defined(GRAPHICS_WINDOW_DISABLE_MACOS)

#include <dlfcn.h>

typedef struct MODULE_ITYPE(Graphics, MacRect) {
  double x;
  double y;
  double w;
  double h;
} MODULE_ITYPE(Graphics, MacRect);

typedef struct MODULE_ITYPE(Graphics, MacPoint) {
  double x;
  double y;
} MODULE_ITYPE(Graphics, MacPoint);

typedef struct MODULE_ITYPE(Graphics, MacState) {
  void *objcLib;
  void *appkitLib;
  void *cgLib;
  void *(*getClass)(const char *);
  void *(*selReg)(const char *);
  void *(*msgSend)(void *, void *, ...);
  void *(*cgColorSpaceRGB)(void);
  void (*cgColorSpaceRel)(void *);
  void *(*cgProviderCreate)(void *, const void *, size_t, void (*)(void *, const void *, size_t));
  void (*cgProviderRel)(void *);
  void *(*cgImageCreate)(size_t, size_t, size_t, size_t, size_t, void *, uint32_t,
                         void *, const double *, bool, int);
  void (*cgImageRel)(void *);
  void *nsApp;
  void *nsWindow;
  void *nsView;
  void *nsLayer;
  void *defaultMode;
  void *distantPast;
  uint32_t *rgbaScratch;
  size_t rgbaCap;
} MODULE_ITYPE(Graphics, MacState);

static inline void MODULE_IFUNC(Graphics, Window, MacRelease)(
    MODULE_ITYPE(Graphics, MacState) *s) {
  void *ptr;
  if (!s) {
    return;
  }
  if (s->nsWindow && s->msgSend && s->selReg) {
    void (*sendVoid)(void *, void *) = NULL;
    memcpy(&sendVoid, &s->msgSend, sizeof(sendVoid));
    sendVoid(s->nsWindow, s->selReg("close"));
  }
  if (s->rgbaScratch) {
    void *rp = (void *)s->rgbaScratch;
    MODULE_FUNC(Memory, Alloc, Free)(&rp);
  }
  if (s->cgLib) { dlclose(s->cgLib); }
  if (s->appkitLib) { dlclose(s->appkitLib); }
  if (s->objcLib) { dlclose(s->objcLib); }
  ptr = (void *)s;
  MODULE_FUNC(Memory, Alloc, Free)(&ptr);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, MacOpen)(
    MODULE_TYPE(Graphics, Window) *w, const char *title,
    MODULE_TYPED(Tuple, Dual, UInt32) size) {
  MODULE_ITYPE(Graphics, MacState) *s;
  void *mem = NULL;
  OPSTATUS st = MODULE_FUNC(Memory, Alloc, Bytes)(&mem, sizeof(*s));
  void *sym;
  void *(*sendObj)(void *, void *) = NULL;
  void *(*sendRect)(void *, void *, MODULE_ITYPE(Graphics, MacRect),
                    unsigned long, unsigned long, signed char) = NULL;
  void (*sendObjArg)(void *, void *, void *) = NULL;
  void (*sendBoolArg)(void *, void *, signed char) = NULL;
  void *(*sendStr)(void *, void *, const char *) = NULL;
  void *pool;
  void *nsTitle;

  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }
  s = (MODULE_ITYPE(Graphics, MacState) *)mem;
  memset(s, 0, sizeof(*s));

  s->objcLib = dlopen("/usr/lib/libobjc.A.dylib", RTLD_LAZY | RTLD_LOCAL);
  s->appkitLib = dlopen(
      "/System/Library/Frameworks/AppKit.framework/AppKit",
      RTLD_LAZY | RTLD_LOCAL);
  s->cgLib = dlopen(
      "/System/Library/Frameworks/CoreGraphics.framework/CoreGraphics",
      RTLD_LAZY | RTLD_LOCAL);
  if (!s->objcLib || !s->appkitLib || !s->cgLib) {
    MODULE_IFUNC(Graphics, Window, MacRelease)(s);
    return STATUS_CONST(NOT_AVAILABLE);
  }

  sym = dlsym(s->objcLib, "objc_getClass");
  if (!sym) { MODULE_IFUNC(Graphics, Window, MacRelease)(s); return STATUS_CONST(NOT_AVAILABLE); }
  memcpy(&s->getClass, &sym, sizeof(sym));
  sym = dlsym(s->objcLib, "sel_registerName");
  if (!sym) { MODULE_IFUNC(Graphics, Window, MacRelease)(s); return STATUS_CONST(NOT_AVAILABLE); }
  memcpy(&s->selReg, &sym, sizeof(sym));
  sym = dlsym(s->objcLib, "objc_msgSend");
  if (!sym) { MODULE_IFUNC(Graphics, Window, MacRelease)(s); return STATUS_CONST(NOT_AVAILABLE); }
  memcpy(&s->msgSend, &sym, sizeof(sym));

  sym = dlsym(s->cgLib, "CGColorSpaceCreateDeviceRGB");
  if (sym) { memcpy(&s->cgColorSpaceRGB, &sym, sizeof(sym)); }
  sym = dlsym(s->cgLib, "CGColorSpaceRelease");
  if (sym) { memcpy(&s->cgColorSpaceRel, &sym, sizeof(sym)); }
  sym = dlsym(s->cgLib, "CGDataProviderCreateWithData");
  if (sym) { memcpy(&s->cgProviderCreate, &sym, sizeof(sym)); }
  sym = dlsym(s->cgLib, "CGDataProviderRelease");
  if (sym) { memcpy(&s->cgProviderRel, &sym, sizeof(sym)); }
  sym = dlsym(s->cgLib, "CGImageCreate");
  if (sym) { memcpy(&s->cgImageCreate, &sym, sizeof(sym)); }
  sym = dlsym(s->cgLib, "CGImageRelease");
  if (sym) { memcpy(&s->cgImageRel, &sym, sizeof(sym)); }

  if (!s->cgColorSpaceRGB || !s->cgProviderCreate || !s->cgImageCreate) {
    MODULE_IFUNC(Graphics, Window, MacRelease)(s);
    return STATUS_CONST(NOT_AVAILABLE);
  }

  memcpy(&sendObj, &s->msgSend, sizeof(sendObj));
  memcpy(&sendRect, &s->msgSend, sizeof(sendRect));
  memcpy(&sendObjArg, &s->msgSend, sizeof(sendObjArg));
  memcpy(&sendBoolArg, &s->msgSend, sizeof(sendBoolArg));
  memcpy(&sendStr, &s->msgSend, sizeof(sendStr));

  pool = sendObj(sendObj(s->getClass("NSAutoreleasePool"), s->selReg("alloc")),
                 s->selReg("init"));
  s->nsApp = sendObj(s->getClass("NSApplication"), s->selReg("sharedApplication"));
  if (!s->nsApp) {
    if (pool) { sendObj(pool, s->selReg("drain")); }
    MODULE_IFUNC(Graphics, Window, MacRelease)(s);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  {
    signed char (*sendLongBool)(void *, void *, long) = NULL;
    memcpy(&sendLongBool, &s->msgSend, sizeof(sendLongBool));
    (void)sendLongBool(s->nsApp, s->selReg("setActivationPolicy:"), 0L);
  }

  {
    MODULE_ITYPE(Graphics, MacRect) rect = {
        .x = 100.0, .y = 100.0, .w = (double)size.x, .h = (double)size.y};
    void *winAlloc = sendObj(s->getClass("NSWindow"), s->selReg("alloc"));
    /* styleMask: Titled(1) | Closable(2) | Miniaturizable(4) | Resizable(8) = 15 */
    s->nsWindow = sendRect(
        winAlloc,
        s->selReg("initWithContentRect:styleMask:backing:defer:"),
        rect, 15UL, 2UL, (signed char)0);
  }
  if (!s->nsWindow) {
    if (pool) { sendObj(pool, s->selReg("drain")); }
    MODULE_IFUNC(Graphics, Window, MacRelease)(s);
    return STATUS_CONST(GENERIC_ERROR);
  }

  nsTitle = sendStr(s->getClass("NSString"), s->selReg("stringWithUTF8String:"),
                    title);
  if (nsTitle) {
    sendObjArg(s->nsWindow, s->selReg("setTitle:"), nsTitle);
  }
  s->nsView = sendObj(s->nsWindow, s->selReg("contentView"));
  if (s->nsView) {
    sendBoolArg(s->nsView, s->selReg("setWantsLayer:"), (signed char)1);
    s->nsLayer = sendObj(s->nsView, s->selReg("layer"));
  }
  sendObjArg(s->nsWindow, s->selReg("makeKeyAndOrderFront:"), NULL);
  sendBoolArg(s->nsApp, s->selReg("activateIgnoringOtherApps:"), (signed char)1);

  s->defaultMode = sendStr(s->getClass("NSString"),
                           s->selReg("stringWithUTF8String:"),
                           "kCFRunLoopDefaultMode");
  s->distantPast = sendObj(s->getClass("NSDate"), s->selReg("distantPast"));

  if (pool) {
    sendObj(pool, s->selReg("drain"));
  }
  w->native = s;
  w->backend = MODULE_CONST(Graphics, WindowBackend, MACOS);
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, MacPoll)(
    MODULE_TYPE(Graphics, Window) *w,
    MODULE_TYPE(Graphics, WindowEvent) *out) {
  MODULE_ITYPE(Graphics, MacState) *s =
      (MODULE_ITYPE(Graphics, MacState) *)w->native;
  void *(*sendObj)(void *, void *) = NULL;
  void *(*sendNext)(void *, void *, unsigned long, void *, void *, signed char) =
      NULL;
  void (*sendObjArg)(void *, void *, void *) = NULL;
  signed char (*sendBoolRet)(void *, void *) = NULL;
  unsigned long (*sendUlongRet)(void *, void *) = NULL;
  void *ev;

  memcpy(&sendObj, &s->msgSend, sizeof(sendObj));
  memcpy(&sendNext, &s->msgSend, sizeof(sendNext));
  memcpy(&sendObjArg, &s->msgSend, sizeof(sendObjArg));
  memcpy(&sendBoolRet, &s->msgSend, sizeof(sendBoolRet));
  memcpy(&sendUlongRet, &s->msgSend, sizeof(sendUlongRet));

  if (!sendBoolRet(s->nsWindow, s->selReg("isVisible"))) {
    memset(out, 0, sizeof(*out));
    out->type = MODULE_CONST(Graphics, WindowEventType, CLOSE);
    return STATUS_CONST(SUCCESS);
  }

  ev = sendNext(s->nsApp,
                s->selReg("nextEventMatchingMask:untilDate:inMode:dequeue:"),
                ~0UL, s->distantPast, s->defaultMode, (signed char)1);
  if (!ev) {
    return STATUS_CONST(WOULD_BLOCK);
  }
  {
    unsigned long evType = sendUlongRet(ev, s->selReg("type"));
    sendObjArg(s->nsApp, s->selReg("sendEvent:"), ev);
    memset(out, 0, sizeof(*out));
    if (evType == 10UL || evType == 11UL) {
      unsigned short (*sendKeyCode)(void *, void *) = NULL;
      uint16_t kc;
      memcpy(&sendKeyCode, &s->msgSend, sizeof(sendKeyCode));
      kc = sendKeyCode(ev, s->selReg("keyCode"));
      out->type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      out->input.type = (evType == 10UL)
                            ? MODULE_NS(Input, EventType, KEY_PRESS)
                            : MODULE_NS(Input, EventType, KEY_RELEASE);
      out->input.data.key = (kc == 53U) ? MODULE_NS(Input, Key, ESCAPE)
                                        : MODULE_NS(Input, Key, UNKNOWN);
      return STATUS_CONST(SUCCESS);
    }
    if (evType == 1UL || evType == 2UL || evType == 3UL || evType == 4UL) {
      out->type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      out->input.type = (evType == 1UL || evType == 3UL)
                            ? MODULE_NS(Input, EventType, MOUSE_BUTTON_PRESS)
                            : MODULE_NS(Input, EventType, MOUSE_BUTTON_RELEASE);
      out->input.data.mouseButton =
          (evType == 1UL || evType == 2UL)
              ? MODULE_NS(Input, MouseButton, LEFT)
              : MODULE_NS(Input, MouseButton, RIGHT);
      return STATUS_CONST(SUCCESS);
    }
  }
  return STATUS_CONST(WOULD_BLOCK);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, MacPresent)(
    MODULE_TYPE(Graphics, Window) *w,
    const MODULE_TYPE(Graphics, Canvas) *canvas) {
  MODULE_ITYPE(Graphics, MacState) *s =
      (MODULE_ITYPE(Graphics, MacState) *)w->native;
  size_t count = (size_t)canvas->size.x * (size_t)canvas->size.y;
  void *cs;
  void *provider;
  void *img;
  void (*sendObjArg)(void *, void *, void *) = NULL;

  if (!s->nsLayer) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  if (count > s->rgbaCap) {
    void *buf = NULL;
    OPSTATUS st = MODULE_FUNC(Memory, Alloc, Bytes)(&buf, count * 4U);
    if (st != STATUS_CONST(SUCCESS)) {
      return st;
    }
    if (s->rgbaScratch) {
      void *old = (void *)s->rgbaScratch;
      MODULE_FUNC(Memory, Alloc, Free)(&old);
    }
    s->rgbaScratch = (uint32_t *)buf;
    s->rgbaCap = count;
  }
  for (uint32_t y = 0U; y < canvas->size.y; ++y) {
    memcpy(s->rgbaScratch + (size_t)y * (size_t)canvas->size.x,
           canvas->pixels + (size_t)y * canvas->stride,
           (size_t)canvas->size.x * sizeof(uint32_t));
  }
  cs = s->cgColorSpaceRGB();
  provider = s->cgProviderCreate(NULL, s->rgbaScratch, count * 4U, NULL);
  /* kCGBitmapByteOrder32Little(2<<12) | kCGImageAlphaFirst(4) = 0x2004 */
  img = s->cgImageCreate(canvas->size.x, canvas->size.y, 8U, 32U,
                         (size_t)canvas->size.x * 4U, cs, 0x2004U, provider,
                         NULL, false, 0);
  if (img) {
    memcpy(&sendObjArg, &s->msgSend, sizeof(sendObjArg));
    sendObjArg(s->nsLayer, s->selReg("setContents:"), img);
    s->cgImageRel(img);
  }
  if (provider) { s->cgProviderRel(provider); }
  if (cs) { s->cgColorSpaceRel(cs); }
  return img ? STATUS_CONST(SUCCESS) : STATUS_CONST(GENERIC_ERROR);
}

static inline void MODULE_IFUNC(Graphics, Window, MacClose)(
    MODULE_TYPE(Graphics, Window) *w) {
  MODULE_IFUNC(Graphics, Window, MacRelease)(
      (MODULE_ITYPE(Graphics, MacState) *)w->native);
}

#define COSMERON_MACRO_INTERNAL_WINDOW_HAS_MACOS 1

#endif /* OS_MAC && !OS_IOS */
