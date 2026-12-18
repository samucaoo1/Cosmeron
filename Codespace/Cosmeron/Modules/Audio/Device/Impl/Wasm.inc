#pragma once

#if OS_EMSCRIPTEN && !defined(AUDIO_DISABLE_WEBAUDIO)

#include <emscripten.h>

static inline OPSTATUS MODULE_IFUNC(Audio, Device, WasmOpen)(
    MODULE_TYPE(Audio, Device) *d, MODULE_TYPE(Audio, Spec) spec) {
  EM_ASM(
      {
        var Ctx = window.AudioContext || window.webkitAudioContext;
        if (!Ctx) {
          Module._cosmeronAudioReady = 0;
          return;
        }
        Module._cosmeronAudioCtx = Module._cosmeronAudioCtx || new Ctx();
        Module._cosmeronAudioRate = $0;
        Module._cosmeronAudioCh = $1;
        Module._cosmeronAudioTime = 0;
        Module._cosmeronAudioReady = 1;
      },
      (int)spec.sampleRate, (int)spec.channels);
  d->native = (void *)(uintptr_t)1U;
  d->backend = MODULE_CONST(Audio, Backend, WEBAUDIO);
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Audio, Device, WasmWrite)(
    MODULE_TYPE(Audio, Device) *d, const int16_t *samples, size_t frameCount) {
  EM_ASM(
      {
        var ctx = Module._cosmeronAudioCtx;
        if (!ctx) return;
        var frames = $1;
        var ch = Module._cosmeronAudioCh || 2;
        var rate = Module._cosmeronAudioRate || 44100;
        var buf = ctx.createBuffer(ch, frames, rate);
        for (var c = 0; c < ch; ++c) {
          var dst = buf.getChannelData(c);
          for (var f = 0; f < frames; ++f) {
            dst[f] = HEAP16[($0 >> 1) + f * ch + c] / 32768.0;
          }
        }
        var src = ctx.createBufferSource();
        src.buffer = buf;
        src.connect(ctx.destination);
        var now = ctx.currentTime;
        if (Module._cosmeronAudioTime < now) Module._cosmeronAudioTime = now;
        src.start(Module._cosmeronAudioTime);
        Module._cosmeronAudioTime += frames / rate;
      },
      samples, (int)frameCount);
  (void)d;
  return STATUS_CONST(SUCCESS);
}

static inline void MODULE_IFUNC(Audio, Device, WasmClose)(
    MODULE_TYPE(Audio, Device) *d) {
  d->native = NULL;
}

#define COSMERON_MACRO_INTERNAL_AUDIO_HAS_WEBAUDIO 1

#endif /* OS_EMSCRIPTEN */
