#pragma once

#if (OS_LINUX || OS_BSD) && !OS_ANDROID && !OS_OHOS &&                         \
    !defined(AUDIO_DISABLE_ALSA) && defined(__has_include)
#if __has_include(<dlfcn.h>)

#include <dlfcn.h>

typedef int (*MODULE_ITYPE(Audio, FnAlsaOpen))(void **pcm, const char *name,
                                               int stream, int mode);
typedef int (*MODULE_ITYPE(Audio, FnAlsaSetParams))(
    void *pcm, int format, int access, unsigned int channels, unsigned int rate,
    int softResample, unsigned int latencyUs);
typedef long (*MODULE_ITYPE(Audio, FnAlsaWritei))(void *pcm, const void *buf,
                                                  unsigned long size);
typedef int (*MODULE_ITYPE(Audio, FnAlsaPrepare))(void *pcm);
typedef int (*MODULE_ITYPE(Audio, FnAlsaDrain))(void *pcm);
typedef int (*MODULE_ITYPE(Audio, FnAlsaClose))(void *pcm);

typedef struct MODULE_ITYPE(Audio, AlsaState) {
  void *lib;
  void *pcm;
  MODULE_ITYPE(Audio, FnAlsaWritei) fnWritei;
  MODULE_ITYPE(Audio, FnAlsaPrepare) fnPrepare;
  MODULE_ITYPE(Audio, FnAlsaDrain) fnDrain;
  MODULE_ITYPE(Audio, FnAlsaClose) fnClose;
  uint32_t channels;
} MODULE_ITYPE(Audio, AlsaState);

static inline bool MODULE_IFUNC(Audio, Device, AlsaLoadSym)(
    void *lib, const char *name, void *outFnPtr) {
  void *sym = dlsym(lib, name);
  if (!sym) {
    return false;
  }
  memcpy(outFnPtr, &sym, sizeof(sym));
  return true;
}

static inline OPSTATUS MODULE_IFUNC(Audio, Device, AlsaOpen)(
    MODULE_TYPE(Audio, Device) *d, MODULE_TYPE(Audio, Spec) spec) {
  void *lib = dlopen("libasound.so.2", RTLD_LAZY);
  MODULE_ITYPE(Audio, FnAlsaOpen) fnOpen = NULL;
  MODULE_ITYPE(Audio, FnAlsaSetParams) fnSetParams = NULL;
  MODULE_ITYPE(Audio, FnAlsaWritei) fnWritei = NULL;
  MODULE_ITYPE(Audio, FnAlsaPrepare) fnPrepare = NULL;
  MODULE_ITYPE(Audio, FnAlsaDrain) fnDrain = NULL;
  MODULE_ITYPE(Audio, FnAlsaClose) fnClose = NULL;
  void *pcm = NULL;
  void *mem = NULL;
  MODULE_ITYPE(Audio, AlsaState) *st;
  OPSTATUS status;

  if (!lib) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  if (!MODULE_IFUNC(Audio, Device, AlsaLoadSym)(lib, "snd_pcm_open",
                                                &fnOpen) ||
      !MODULE_IFUNC(Audio, Device, AlsaLoadSym)(lib, "snd_pcm_set_params",
                                                &fnSetParams) ||
      !MODULE_IFUNC(Audio, Device, AlsaLoadSym)(lib, "snd_pcm_writei",
                                                &fnWritei) ||
      !MODULE_IFUNC(Audio, Device, AlsaLoadSym)(lib, "snd_pcm_prepare",
                                                &fnPrepare) ||
      !MODULE_IFUNC(Audio, Device, AlsaLoadSym)(lib, "snd_pcm_drain",
                                                &fnDrain) ||
      !MODULE_IFUNC(Audio, Device, AlsaLoadSym)(lib, "snd_pcm_close",
                                                &fnClose)) {
    dlclose(lib);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  /* SND_PCM_STREAM_PLAYBACK = 0, SND_PCM_FORMAT_S16_LE = 2,
     SND_PCM_ACCESS_RW_INTERLEAVED = 3 */
  if (fnOpen(&pcm, "default", 0, 0) < 0 || !pcm) {
    dlclose(lib);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  if (fnSetParams(pcm, 2, 3, spec.channels, spec.sampleRate, 1, 50000U) < 0) {
    fnClose(pcm);
    dlclose(lib);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  status = MODULE_FUNC(Memory, Alloc, Bytes)(&mem, sizeof(*st));
  if (status != STATUS_CONST(SUCCESS)) {
    fnClose(pcm);
    dlclose(lib);
    return status;
  }
  st = (MODULE_ITYPE(Audio, AlsaState) *)mem;
  st->lib = lib;
  st->pcm = pcm;
  st->fnWritei = fnWritei;
  st->fnPrepare = fnPrepare;
  st->fnDrain = fnDrain;
  st->fnClose = fnClose;
  st->channels = spec.channels;
  d->native = st;
  d->backend = MODULE_CONST(Audio, Backend, ALSA);
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Audio, Device, AlsaWrite)(
    MODULE_TYPE(Audio, Device) *d, const int16_t *samples, size_t frameCount) {
  MODULE_ITYPE(Audio, AlsaState) *st =
      (MODULE_ITYPE(Audio, AlsaState) *)d->native;
  size_t offset = 0U;
  while (offset < frameCount) {
    long written = st->fnWritei(st->pcm,
                                samples + offset * (size_t)st->channels,
                                (unsigned long)(frameCount - offset));
    if (written < 0) {
      (void)st->fnPrepare(st->pcm);
      written = st->fnWritei(st->pcm,
                             samples + offset * (size_t)st->channels,
                             (unsigned long)(frameCount - offset));
      if (written <= 0) {
        return STATUS_CONST(GENERIC_ERROR);
      }
    } else if (written == 0) {
      return STATUS_CONST(GENERIC_ERROR);
    }
    offset += (size_t)written;
  }
  return STATUS_CONST(SUCCESS);
}

static inline void MODULE_IFUNC(Audio, Device, AlsaClose)(
    MODULE_TYPE(Audio, Device) *d) {
  MODULE_ITYPE(Audio, AlsaState) *st =
      (MODULE_ITYPE(Audio, AlsaState) *)d->native;
  void *ptr = st;
  if (!st) {
    return;
  }
  if (st->pcm) {
    (void)st->fnDrain(st->pcm);
    (void)st->fnClose(st->pcm);
  }
  if (st->lib) {
    dlclose(st->lib);
  }
  MODULE_FUNC(Memory, Alloc, Free)(&ptr);
}

#define COSMERON_MACRO_INTERNAL_AUDIO_HAS_ALSA 1

#endif /* __has_include(<dlfcn.h>) */
#endif
