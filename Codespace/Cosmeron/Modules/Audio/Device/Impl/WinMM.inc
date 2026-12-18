#pragma once

#if OS_WINDOWS && !defined(AUDIO_DISABLE_WINMM)

#include <windows.h>

typedef struct MODULE_ITYPE(Audio, WinWaveFormatEx) {
  WORD wFormatTag;
  WORD nChannels;
  DWORD nSamplesPerSec;
  DWORD nAvgBytesPerSec;
  WORD nBlockAlign;
  WORD wBitsPerSample;
  WORD cbSize;
} MODULE_ITYPE(Audio, WinWaveFormatEx);

typedef struct MODULE_ITYPE(Audio, WinWaveHdr) {
  LPSTR lpData;
  DWORD dwBufferLength;
  DWORD dwBytesRecorded;
  DWORD_PTR dwUser;
  DWORD dwFlags;
  DWORD dwLoops;
  struct MODULE_ITYPE(Audio, WinWaveHdr) *lpNext;
  DWORD_PTR reserved;
} MODULE_ITYPE(Audio, WinWaveHdr);

typedef UINT(WINAPI *MODULE_ITYPE(Audio, FnWaveOutOpen))(
    void **phwo, UINT uDeviceID,
    const MODULE_ITYPE(Audio, WinWaveFormatEx) *pwfx, DWORD_PTR dwCallback,
    DWORD_PTR dwInstance, DWORD fdwOpen);
typedef UINT(WINAPI *MODULE_ITYPE(Audio, FnWaveOutPrepareHeader))(
    void *hwo, MODULE_ITYPE(Audio, WinWaveHdr) *pwh, UINT cbwh);
typedef UINT(WINAPI *MODULE_ITYPE(Audio, FnWaveOutWrite))(
    void *hwo, MODULE_ITYPE(Audio, WinWaveHdr) *pwh, UINT cbwh);
typedef UINT(WINAPI *MODULE_ITYPE(Audio, FnWaveOutUnprepareHeader))(
    void *hwo, MODULE_ITYPE(Audio, WinWaveHdr) *pwh, UINT cbwh);
typedef UINT(WINAPI *MODULE_ITYPE(Audio, FnWaveOutClose))(void *hwo);

typedef struct MODULE_ITYPE(Audio, WinMMState) {
  HMODULE dll;
  void *hWaveOut;
  MODULE_ITYPE(Audio, FnWaveOutPrepareHeader) fnPrep;
  MODULE_ITYPE(Audio, FnWaveOutWrite) fnWrite;
  MODULE_ITYPE(Audio, FnWaveOutUnprepareHeader) fnUnprep;
  MODULE_ITYPE(Audio, FnWaveOutClose) fnClose;
  uint32_t channels;
} MODULE_ITYPE(Audio, WinMMState);

static inline bool MODULE_IFUNC(Audio, Device, WinLoadSym)(
    HMODULE dll, const char *name, void *outFnPtr) {
  FARPROC sym = GetProcAddress(dll, name);
  if (!sym) {
    return false;
  }
  memcpy(outFnPtr, &sym, sizeof(sym));
  return true;
}

static inline OPSTATUS MODULE_IFUNC(Audio, Device, WinMMOpen)(
    MODULE_TYPE(Audio, Device) *d, MODULE_TYPE(Audio, Spec) spec) {
  HMODULE dll = LoadLibraryA("winmm.dll");
  MODULE_ITYPE(Audio, FnWaveOutOpen) fnOpen = NULL;
  MODULE_ITYPE(Audio, FnWaveOutPrepareHeader) fnPrep = NULL;
  MODULE_ITYPE(Audio, FnWaveOutWrite) fnWrite = NULL;
  MODULE_ITYPE(Audio, FnWaveOutUnprepareHeader) fnUnprep = NULL;
  MODULE_ITYPE(Audio, FnWaveOutClose) fnClose = NULL;
  MODULE_ITYPE(Audio, WinWaveFormatEx) wfx = {0};
  void *hwo = NULL;
  void *mem = NULL;
  MODULE_ITYPE(Audio, WinMMState) *st;
  OPSTATUS status;

  if (!dll) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  if (!MODULE_IFUNC(Audio, Device, WinLoadSym)(dll, "waveOutOpen", &fnOpen) ||
      !MODULE_IFUNC(Audio, Device, WinLoadSym)(dll, "waveOutPrepareHeader",
                                               &fnPrep) ||
      !MODULE_IFUNC(Audio, Device, WinLoadSym)(dll, "waveOutWrite",
                                               &fnWrite) ||
      !MODULE_IFUNC(Audio, Device, WinLoadSym)(dll, "waveOutUnprepareHeader",
                                               &fnUnprep) ||
      !MODULE_IFUNC(Audio, Device, WinLoadSym)(dll, "waveOutClose",
                                               &fnClose)) {
    FreeLibrary(dll);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  wfx.wFormatTag = 1U;
  wfx.nChannels = (WORD)spec.channels;
  wfx.nSamplesPerSec = spec.sampleRate;
  wfx.wBitsPerSample = 16U;
  wfx.nBlockAlign = (WORD)(wfx.nChannels * 2U);
  wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;
  if (fnOpen(&hwo, (UINT)-1, &wfx, 0U, 0U, 0U) != 0U || !hwo) {
    FreeLibrary(dll);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  status = MODULE_FUNC(Memory, Alloc, Bytes)(&mem, sizeof(*st));
  if (status != STATUS_CONST(SUCCESS)) {
    fnClose(hwo);
    FreeLibrary(dll);
    return status;
  }
  st = (MODULE_ITYPE(Audio, WinMMState) *)mem;
  st->dll = dll;
  st->hWaveOut = hwo;
  st->fnPrep = fnPrep;
  st->fnWrite = fnWrite;
  st->fnUnprep = fnUnprep;
  st->fnClose = fnClose;
  st->channels = spec.channels;
  d->native = st;
  d->backend = MODULE_CONST(Audio, Backend, WINMM);
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Audio, Device, WinMMWrite)(
    MODULE_TYPE(Audio, Device) *d, const int16_t *samples, size_t frameCount) {
  MODULE_ITYPE(Audio, WinMMState) *st =
      (MODULE_ITYPE(Audio, WinMMState) *)d->native;
  size_t bytes = frameCount * (size_t)st->channels * sizeof(int16_t);
  void *bufMem = NULL;
  MODULE_ITYPE(Audio, WinWaveHdr) hdr = {0};
  OPSTATUS status = MODULE_FUNC(Memory, Alloc, Bytes)(&bufMem, bytes);
  if (status != STATUS_CONST(SUCCESS)) {
    return status;
  }
  memcpy(bufMem, samples, bytes);
  hdr.lpData = (LPSTR)bufMem;
  hdr.dwBufferLength = (DWORD)bytes;
  (void)st->fnPrep(st->hWaveOut, &hdr, (UINT)sizeof(hdr));
  (void)st->fnWrite(st->hWaveOut, &hdr, (UINT)sizeof(hdr));
  while ((hdr.dwFlags & 0x00000001U) == 0U) {
    Sleep(1U);
  }
  (void)st->fnUnprep(st->hWaveOut, &hdr, (UINT)sizeof(hdr));
  MODULE_FUNC(Memory, Alloc, Free)(&bufMem);
  return STATUS_CONST(SUCCESS);
}

static inline void MODULE_IFUNC(Audio, Device, WinMMClose)(
    MODULE_TYPE(Audio, Device) *d) {
  MODULE_ITYPE(Audio, WinMMState) *st =
      (MODULE_ITYPE(Audio, WinMMState) *)d->native;
  void *ptr = st;
  if (!st) {
    return;
  }
  if (st->hWaveOut) {
    (void)st->fnClose(st->hWaveOut);
  }
  if (st->dll) {
    FreeLibrary(st->dll);
  }
  MODULE_FUNC(Memory, Alloc, Free)(&ptr);
}

#define COSMERON_MACRO_INTERNAL_AUDIO_HAS_WINMM 1

#endif /* OS_WINDOWS */
