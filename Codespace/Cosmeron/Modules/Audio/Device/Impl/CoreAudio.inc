#pragma once

#if OS_MAC && !defined(AUDIO_DISABLE_COREAUDIO) && defined(__has_include)
#if __has_include(<dlfcn.h>)

#include <dlfcn.h>

typedef struct MODULE_ITYPE(Audio, CAStreamBasicDescription) {
  double mSampleRate;
  uint32_t mFormatID;
  uint32_t mFormatFlags;
  uint32_t mBytesPerPacket;
  uint32_t mFramesPerPacket;
  uint32_t mBytesPerFrame;
  uint32_t mChannelsPerFrame;
  uint32_t mBitsPerChannel;
  uint32_t mReserved;
} MODULE_ITYPE(Audio, CAStreamBasicDescription);

typedef struct MODULE_ITYPE(Audio, CABuffer) {
  uint32_t mAudioDataBytesCapacity;
  void *mAudioData;
  uint32_t mAudioDataByteSize;
  void *mUserData;
  uint32_t mPacketDescriptionCapacity;
  void *mPacketDescriptions;
  uint32_t mPacketDescriptionCount;
} MODULE_ITYPE(Audio, CABuffer);

typedef void (*MODULE_ITYPE(Audio, FnCAOutputCb))(void *user, void *queue,
                                                  MODULE_ITYPE(Audio, CABuffer) *buf);
typedef int32_t (*MODULE_ITYPE(Audio, FnCAQueueNewOutput))(
    const MODULE_ITYPE(Audio, CAStreamBasicDescription) *fmt,
    MODULE_ITYPE(Audio, FnCAOutputCb) cb, void *user, void *runLoop,
    void *runLoopMode, uint32_t flags, void **outQueue);
typedef int32_t (*MODULE_ITYPE(Audio, FnCAQueueAllocateBuffer))(
    void *queue, uint32_t byteSize, MODULE_ITYPE(Audio, CABuffer) **outBuf);
typedef int32_t (*MODULE_ITYPE(Audio, FnCAQueueFreeBuffer))(
    void *queue, MODULE_ITYPE(Audio, CABuffer) *buf);
typedef int32_t (*MODULE_ITYPE(Audio, FnCAQueueEnqueueBuffer))(
    void *queue, MODULE_ITYPE(Audio, CABuffer) *buf, uint32_t numPkts,
    const void *pktDescs);
typedef int32_t (*MODULE_ITYPE(Audio, FnCAQueueStart))(void *queue,
                                                       const void *startTime);
typedef int32_t (*MODULE_ITYPE(Audio, FnCAQueueDispose))(void *queue,
                                                         uint8_t immediate);

typedef struct MODULE_ITYPE(Audio, CoreAudioState) {
  void *lib;
  void *queue;
  MODULE_ITYPE(Audio, FnCAQueueAllocateBuffer) fnAlloc;
  MODULE_ITYPE(Audio, FnCAQueueFreeBuffer) fnFree;
  MODULE_ITYPE(Audio, FnCAQueueEnqueueBuffer) fnEnqueue;
  MODULE_ITYPE(Audio, FnCAQueueDispose) fnDispose;
  uint32_t channels;
} MODULE_ITYPE(Audio, CoreAudioState);

static inline bool MODULE_IFUNC(Audio, Device, CALoadSym)(
    void *lib, const char *name, void *outFnPtr) {
  void *sym = dlsym(lib, name);
  if (!sym) {
    return false;
  }
  memcpy(outFnPtr, &sym, sizeof(sym));
  return true;
}

static void MODULE_IFUNC(Audio, Device, CAOutputCallback)(
    void *user, void *queue, MODULE_ITYPE(Audio, CABuffer) *buf) {
  MODULE_ITYPE(Audio, CoreAudioState) *st =
      (MODULE_ITYPE(Audio, CoreAudioState) *)user;
  if (st && st->fnFree && queue && buf) {
    (void)st->fnFree(queue, buf);
  }
}

static inline OPSTATUS MODULE_IFUNC(Audio, Device, CoreAudioOpen)(
    MODULE_TYPE(Audio, Device) *d, MODULE_TYPE(Audio, Spec) spec) {
  void *lib = dlopen(
      "/System/Library/Frameworks/AudioToolbox.framework/AudioToolbox",
      RTLD_LAZY);
  MODULE_ITYPE(Audio, FnCAQueueNewOutput) fnNew = NULL;
  MODULE_ITYPE(Audio, FnCAQueueAllocateBuffer) fnAlloc = NULL;
  MODULE_ITYPE(Audio, FnCAQueueFreeBuffer) fnFree = NULL;
  MODULE_ITYPE(Audio, FnCAQueueEnqueueBuffer) fnEnqueue = NULL;
  MODULE_ITYPE(Audio, FnCAQueueStart) fnStart = NULL;
  MODULE_ITYPE(Audio, FnCAQueueDispose) fnDispose = NULL;
  MODULE_ITYPE(Audio, CAStreamBasicDescription) fmt = {0};
  void *queue = NULL;
  void *mem = NULL;
  MODULE_ITYPE(Audio, CoreAudioState) *st;
  OPSTATUS status;

  if (!lib) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  if (!MODULE_IFUNC(Audio, Device, CALoadSym)(lib, "AudioQueueNewOutput",
                                              &fnNew) ||
      !MODULE_IFUNC(Audio, Device, CALoadSym)(lib, "AudioQueueAllocateBuffer",
                                              &fnAlloc) ||
      !MODULE_IFUNC(Audio, Device, CALoadSym)(lib, "AudioQueueFreeBuffer",
                                              &fnFree) ||
      !MODULE_IFUNC(Audio, Device, CALoadSym)(lib, "AudioQueueEnqueueBuffer",
                                              &fnEnqueue) ||
      !MODULE_IFUNC(Audio, Device, CALoadSym)(lib, "AudioQueueStart",
                                              &fnStart) ||
      !MODULE_IFUNC(Audio, Device, CALoadSym)(lib, "AudioQueueDispose",
                                              &fnDispose)) {
    dlclose(lib);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  status = MODULE_FUNC(Memory, Alloc, Bytes)(&mem, sizeof(*st));
  if (status != STATUS_CONST(SUCCESS)) {
    dlclose(lib);
    return status;
  }
  st = (MODULE_ITYPE(Audio, CoreAudioState) *)mem;
  memset(st, 0, sizeof(*st));
  st->lib = lib;
  st->fnAlloc = fnAlloc;
  st->fnFree = fnFree;
  st->fnEnqueue = fnEnqueue;
  st->fnDispose = fnDispose;
  st->channels = spec.channels;

  fmt.mSampleRate = (double)spec.sampleRate;
  fmt.mFormatID = 0x6C70636DU; /* 'lpcm' */
  fmt.mFormatFlags = 12U;       /* kLinearPCMFormatFlagIsSignedInteger | Packed */
  fmt.mChannelsPerFrame = spec.channels;
  fmt.mBitsPerChannel = 16U;
  fmt.mFramesPerPacket = 1U;
  fmt.mBytesPerFrame = spec.channels * 2U;
  fmt.mBytesPerPacket = fmt.mBytesPerFrame;
  if (fnNew(&fmt, MODULE_IFUNC(Audio, Device, CAOutputCallback), st, NULL,
            NULL, 0U, &queue) != 0 ||
      !queue) {
    MODULE_FUNC(Memory, Alloc, Free)(&mem);
    dlclose(lib);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  st->queue = queue;
  (void)fnStart(queue, NULL);
  d->native = st;
  d->backend = MODULE_CONST(Audio, Backend, COREAUDIO);
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Audio, Device, CoreAudioWrite)(
    MODULE_TYPE(Audio, Device) *d, const int16_t *samples, size_t frameCount) {
  MODULE_ITYPE(Audio, CoreAudioState) *st =
      (MODULE_ITYPE(Audio, CoreAudioState) *)d->native;
  uint32_t bytes = (uint32_t)(frameCount * (size_t)st->channels * sizeof(int16_t));
  MODULE_ITYPE(Audio, CABuffer) *buf = NULL;
  if (st->fnAlloc(st->queue, bytes, &buf) != 0 || !buf) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  memcpy(buf->mAudioData, samples, (size_t)bytes);
  buf->mAudioDataByteSize = bytes;
  return st->fnEnqueue(st->queue, buf, 0U, NULL) == 0
             ? STATUS_CONST(SUCCESS)
             : STATUS_CONST(GENERIC_ERROR);
}

static inline void MODULE_IFUNC(Audio, Device, CoreAudioClose)(
    MODULE_TYPE(Audio, Device) *d) {
  MODULE_ITYPE(Audio, CoreAudioState) *st =
      (MODULE_ITYPE(Audio, CoreAudioState) *)d->native;
  void *ptr = st;
  if (!st) {
    return;
  }
  if (st->queue) {
    (void)st->fnDispose(st->queue, 0U);
  }
  if (st->lib) {
    dlclose(st->lib);
  }
  MODULE_FUNC(Memory, Alloc, Free)(&ptr);
}

#define COSMERON_MACRO_INTERNAL_AUDIO_HAS_COREAUDIO 1

#endif /* __has_include(<dlfcn.h>) */
#endif /* OS_MACOS */
