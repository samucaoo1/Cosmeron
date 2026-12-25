#pragma once

#if (OS_LINUX || OS_BSD) && !OS_ANDROID && !OS_OHOS &&                         \
    !defined(AUDIO_DISABLE_PULSE) && defined(__has_include)
#if __has_include(<dlfcn.h>)

#include <dlfcn.h>

typedef struct MODULE_ITYPE(Audio, PulseSampleSpec) {
  int format;
  uint32_t rate;
  uint8_t channels;
} MODULE_ITYPE(Audio, PulseSampleSpec);

typedef void *(*MODULE_ITYPE(Audio, FnPulseNew))(
    const char *server, const char *name, int dir, const char *dev,
    const char *streamName, const MODULE_ITYPE(Audio, PulseSampleSpec) *ss,
    const void *map, const void *attr, int *error);
typedef int (*MODULE_ITYPE(Audio, FnPulseWrite))(void *s, const void *data,
                                                 size_t bytes, int *error);
typedef int (*MODULE_ITYPE(Audio, FnPulseDrain))(void *s, int *error);
typedef void (*MODULE_ITYPE(Audio, FnPulseFree))(void *s);

typedef struct MODULE_ITYPE(Audio, PulseState) {
  void *lib;
  void *handle;
  MODULE_ITYPE(Audio, FnPulseWrite) fnWrite;
  MODULE_ITYPE(Audio, FnPulseDrain) fnDrain;
  MODULE_ITYPE(Audio, FnPulseFree) fnFree;
  uint32_t channels;
} MODULE_ITYPE(Audio, PulseState);

static inline bool MODULE_IFUNC(Audio, Device, PulseLoadSym)(
    void *lib, const char *name, void *outFnPtr) {
  void *sym = dlsym(lib, name);
  if (!sym) {
    return false;
  }
  memcpy(outFnPtr, &sym, sizeof(sym));
  return true;
}

static inline OPSTATUS MODULE_IFUNC(Audio, Device, PulseOpen)(
    MODULE_TYPE(Audio, Device) *d, MODULE_TYPE(Audio, Spec) spec) {
  void *lib = dlopen("libpulse-simple.so.0", RTLD_LAZY);
  MODULE_ITYPE(Audio, FnPulseNew) fnNew = NULL;
  MODULE_ITYPE(Audio, FnPulseWrite) fnWrite = NULL;
  MODULE_ITYPE(Audio, FnPulseDrain) fnDrain = NULL;
  MODULE_ITYPE(Audio, FnPulseFree) fnFree = NULL;
  MODULE_ITYPE(Audio, PulseSampleSpec) ss;
  int err = 0;
  void *handle;
  void *mem = NULL;
  MODULE_ITYPE(Audio, PulseState) *st;
  OPSTATUS status;

  if (!lib) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  if (!MODULE_IFUNC(Audio, Device, PulseLoadSym)(lib, "pa_simple_new",
                                                 &fnNew) ||
      !MODULE_IFUNC(Audio, Device, PulseLoadSym)(lib, "pa_simple_write",
                                                 &fnWrite) ||
      !MODULE_IFUNC(Audio, Device, PulseLoadSym)(lib, "pa_simple_drain",
                                                 &fnDrain) ||
      !MODULE_IFUNC(Audio, Device, PulseLoadSym)(lib, "pa_simple_free",
                                                 &fnFree)) {
    dlclose(lib);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  ss.format = 3; /* PA_SAMPLE_S16LE */
  ss.rate = spec.sampleRate;
  ss.channels = (uint8_t)spec.channels;
  handle = fnNew(NULL, "Cosmeron", 1, NULL, "Audio", &ss, NULL, NULL, &err);
  if (!handle) {
    dlclose(lib);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  status = MODULE_FUNC(Memory, Alloc, Bytes)(&mem, sizeof(*st));
  if (status != STATUS_CONST(SUCCESS)) {
    fnFree(handle);
    dlclose(lib);
    return status;
  }
  st = (MODULE_ITYPE(Audio, PulseState) *)mem;
  st->lib = lib;
  st->handle = handle;
  st->fnWrite = fnWrite;
  st->fnDrain = fnDrain;
  st->fnFree = fnFree;
  st->channels = spec.channels;
  d->native = st;
  d->backend = MODULE_CONST(Audio, Backend, PULSE);
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Audio, Device, PulseWrite)(
    MODULE_TYPE(Audio, Device) *d, const int16_t *samples, size_t frameCount) {
  MODULE_ITYPE(Audio, PulseState) *st =
      (MODULE_ITYPE(Audio, PulseState) *)d->native;
  int err = 0;
  size_t bytes = frameCount * (size_t)st->channels * sizeof(int16_t);
  if (st->fnWrite(st->handle, samples, bytes, &err) < 0) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  return STATUS_CONST(SUCCESS);
}

static inline void MODULE_IFUNC(Audio, Device, PulseClose)(
    MODULE_TYPE(Audio, Device) *d) {
  MODULE_ITYPE(Audio, PulseState) *st =
      (MODULE_ITYPE(Audio, PulseState) *)d->native;
  void *ptr = st;
  int err = 0;
  if (!st) {
    return;
  }
  if (st->handle) {
    (void)st->fnDrain(st->handle, &err);
    st->fnFree(st->handle);
  }
  if (st->lib) {
    dlclose(st->lib);
  }
  MODULE_FUNC(Memory, Alloc, Free)(&ptr);
}

#define COSMERON_MACRO_INTERNAL_AUDIO_HAS_PULSE 1

#endif /* __has_include(<dlfcn.h>) */
#endif
