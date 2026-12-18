#pragma once

#if OS_ANDROID || OS_OHOS || OS_IOS || OS_HAIKU || OS_REDOX || OS_QNX

#if OS_ANDROID || OS_OHOS
#include <dlfcn.h>
#endif

typedef struct MODULE_ITYPE(Graphics, ExperimentalState) {
  void *nativeHandle;
  void *library;
  int32_t (*androidLock)(void *, void *, void *);
  int32_t (*androidUnlock)(void *);
  int32_t (*androidSetGeom)(void *, int32_t, int32_t, int32_t);
} MODULE_ITYPE(Graphics, ExperimentalState);

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, ExperimentalAttach)(
    MODULE_TYPE(Graphics, Window) *w, void *nativeHandle,
    MODULE_TYPED(Tuple, Dual, UInt32) size) {
  MODULE_ITYPE(Graphics, ExperimentalState) *s;
  void *mem = NULL;
  OPSTATUS st = MODULE_FUNC(Memory, Alloc, Bytes)(&mem, sizeof(*s));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }
  s = (MODULE_ITYPE(Graphics, ExperimentalState) *)mem;
  memset(s, 0, sizeof(*s));
  s->nativeHandle = nativeHandle;

#if OS_ANDROID
  s->library = dlopen("libandroid.so", RTLD_LAZY | RTLD_LOCAL);
  if (s->library) {
    void *symLock = dlsym(s->library, "ANativeWindow_lock");
    void *symUnlock = dlsym(s->library, "ANativeWindow_unlockAndPost");
    void *symGeom = dlsym(s->library, "ANativeWindow_setBuffersGeometry");
    if (symLock) { memcpy(&s->androidLock, &symLock, sizeof(symLock)); }
    if (symUnlock) { memcpy(&s->androidUnlock, &symUnlock, sizeof(symUnlock)); }
    if (symGeom) { memcpy(&s->androidSetGeom, &symGeom, sizeof(symGeom)); }
    if (s->androidSetGeom) {
      /* WINDOW_FORMAT_RGBA_8888 = 1 */
      (void)s->androidSetGeom(nativeHandle, (int32_t)size.x, (int32_t)size.y,
                              1);
    }
  }
  w->backend = MODULE_CONST(Graphics, WindowBackend, ANDROID);
#elif OS_OHOS
  s->library = dlopen("libnative_window.so", RTLD_LAZY | RTLD_LOCAL);
  w->backend = MODULE_CONST(Graphics, WindowBackend, OHOS);
#elif OS_IOS
  (void)size;
  w->backend = MODULE_CONST(Graphics, WindowBackend, IOS);
#else
  (void)size;
  w->backend = MODULE_CONST(Graphics, WindowBackend, HEADLESS);
#endif

  w->native = s;
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, ExperimentalPresent)(
    MODULE_TYPE(Graphics, Window) *w,
    const MODULE_TYPE(Graphics, Canvas) *canvas) {
  MODULE_ITYPE(Graphics, ExperimentalState) *s =
      (MODULE_ITYPE(Graphics, ExperimentalState) *)w->native;
#if OS_ANDROID
  struct {
    int32_t width;
    int32_t height;
    int32_t stride;
    int32_t format;
    void *bits;
    uint32_t reserved[6];
  } buf = {0};
  if (!s || !s->androidLock || !s->androidUnlock) {
    return STATUS_CONST(NOT_SUPPORTED);
  }
  if (s->androidLock(s->nativeHandle, &buf, NULL) != 0 || !buf.bits) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  for (uint32_t y = 0U; y < canvas->size.y && y < (uint32_t)buf.height; ++y) {
    memcpy((uint32_t *)buf.bits + (size_t)y * (size_t)buf.stride,
           canvas->pixels + (size_t)y * canvas->stride,
           (size_t)canvas->size.x * sizeof(uint32_t));
  }
  return s->androidUnlock(s->nativeHandle) == 0 ? STATUS_CONST(SUCCESS)
                                               : STATUS_CONST(GENERIC_ERROR);
#else
  (void)s;
  (void)canvas;
  return STATUS_CONST(NOT_SUPPORTED);
#endif
}

static inline void MODULE_IFUNC(Graphics, Window, ExperimentalClose)(
    MODULE_TYPE(Graphics, Window) *w) {
  MODULE_ITYPE(Graphics, ExperimentalState) *s =
      (MODULE_ITYPE(Graphics, ExperimentalState) *)w->native;
  void *ptr;
  if (!s) {
    return;
  }
#if OS_ANDROID || OS_OHOS
  if (s->library) {
    dlclose(s->library);
  }
#endif
  ptr = (void *)s;
  MODULE_FUNC(Memory, Alloc, Free)(&ptr);
}

#define COSMERON_MACRO_INTERNAL_WINDOW_HAS_EXPERIMENTAL 1

#endif /* OS_ANDROID || OS_OHOS || OS_IOS || OS_HAIKU || OS_REDOX || OS_QNX */
