#pragma once

#if (OS_LINUX || OS_BSD) && !OS_ANDROID && !OS_OHOS &&                         \
    !defined(AUDIO_DISABLE_OSS) && defined(__has_include)
#if __has_include(<sys/soundcard.h>)

#include <errno.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/soundcard.h>
#include <unistd.h>

typedef struct MODULE_ITYPE(Audio, OssState) {
  int fd;
  uint32_t channels;
} MODULE_ITYPE(Audio, OssState);

static inline OPSTATUS MODULE_IFUNC(Audio, Device, OssOpen)(
    MODULE_TYPE(Audio, Device) *d, MODULE_TYPE(Audio, Spec) spec) {
  int fd = open("/dev/dsp", O_WRONLY | O_CLOEXEC);
  int fmt = AFMT_S16_LE;
  int ch = (int)spec.channels;
  int rate = (int)spec.sampleRate;
  void *mem = NULL;
  MODULE_ITYPE(Audio, OssState) *st;
  OPSTATUS status;

  if (fd < 0) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  if (ioctl(fd, SNDCTL_DSP_SETFMT, &fmt) < 0 ||
      ioctl(fd, SNDCTL_DSP_CHANNELS, &ch) < 0 ||
      ioctl(fd, SNDCTL_DSP_SPEED, &rate) < 0) {
    close(fd);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  status = MODULE_FUNC(Memory, Alloc, Bytes)(&mem, sizeof(*st));
  if (status != STATUS_CONST(SUCCESS)) {
    close(fd);
    return status;
  }
  st = (MODULE_ITYPE(Audio, OssState) *)mem;
  st->fd = fd;
  st->channels = spec.channels;
  d->native = st;
  d->backend = MODULE_CONST(Audio, Backend, OSS);
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Audio, Device, OssWrite)(
    MODULE_TYPE(Audio, Device) *d, const int16_t *samples, size_t frameCount) {
  MODULE_ITYPE(Audio, OssState) *st =
      (MODULE_ITYPE(Audio, OssState) *)d->native;
  size_t bytes = frameCount * (size_t)st->channels * sizeof(int16_t);
  const uint8_t *p = (const uint8_t *)samples;
  size_t sent = 0U;
  while (sent < bytes) {
    ssize_t w = write(st->fd, p + sent, bytes - sent);
    if (w < 0) {
      if (errno == EINTR) {
        continue;
      }
      return STATUS_CONST(GENERIC_ERROR);
    }
    if (w == 0) {
      return STATUS_CONST(GENERIC_ERROR);
    }
    sent += (size_t)w;
  }
  return STATUS_CONST(SUCCESS);
}

static inline void MODULE_IFUNC(Audio, Device, OssClose)(
    MODULE_TYPE(Audio, Device) *d) {
  MODULE_ITYPE(Audio, OssState) *st =
      (MODULE_ITYPE(Audio, OssState) *)d->native;
  void *ptr = st;
  if (!st) {
    return;
  }
  if (st->fd >= 0) {
    close(st->fd);
  }
  MODULE_FUNC(Memory, Alloc, Free)(&ptr);
}

#define COSMERON_MACRO_INTERNAL_AUDIO_HAS_OSS 1

#endif /* __has_include(<sys/soundcard.h>) */
#endif
