#pragma once

#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Module/Module.h"

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ========================================================================== */
/* Audio X-Macro Tables (Row-Tuple Pattern)                                   */
/* ========================================================================== */

#define AUDIO_SAMPLE_FORMAT_COL_NAME(NAME, VALUE) NAME
#define AUDIO_SAMPLE_FORMAT_COL_VALUE(NAME, VALUE) VALUE
#define AUDIO_SAMPLE_FORMAT_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(AUDIO_SAMPLE_FORMAT_COL_, FIELD) ROW

#define AUDIO_SAMPLE_FORMAT_TABLE(X)                                           \
  X((INT16, 0))                                                                \
  X((FLOAT32, 1))

#define AUDIO_WAVE_TYPE_COL_NAME(NAME, VALUE) NAME
#define AUDIO_WAVE_TYPE_COL_VALUE(NAME, VALUE) VALUE
#define AUDIO_WAVE_TYPE_GET(FIELD, ROW)                                        \
  PP_OP_CAT2(AUDIO_WAVE_TYPE_COL_, FIELD) ROW

#define AUDIO_WAVE_TYPE_TABLE(X)                                               \
  X((SINE, 0))                                                                 \
  X((SQUARE, 1))                                                               \
  X((TRIANGLE, 2))                                                             \
  X((SAWTOOTH, 3))                                                             \
  X((NOISE, 4))

#define AUDIO_BACKEND_COL_NAME(NAME, VALUE) NAME
#define AUDIO_BACKEND_COL_VALUE(NAME, VALUE) VALUE
#define AUDIO_BACKEND_GET(FIELD, ROW)                                          \
  PP_OP_CAT2(AUDIO_BACKEND_COL_, FIELD) ROW

#define AUDIO_BACKEND_TABLE(X)                                                 \
  X((AUTO, 0))                                                                 \
  X((HEADLESS, 1))                                                             \
  X((ALSA, 2))                                                                 \
  X((PULSE, 3))                                                                \
  X((OSS, 4))                                                                  \
  X((WINMM, 5))                                                                \
  X((COREAUDIO, 6))                                                            \
  X((WEBAUDIO, 7))                                                             \
  X((CUSTOM, 8))

#define AUDIO_LIMIT_COL_NAME(NAME, VALUE) NAME
#define AUDIO_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define AUDIO_LIMIT_GET(FIELD, ROW)                                            \
  PP_OP_CAT2(AUDIO_LIMIT_COL_, FIELD) ROW

#define AUDIO_LIMIT_TABLE(X)                                                   \
  X((MAX_VOICES, 32))                                                          \
  X((MAX_CHANNELS, 2))                                                         \
  X((DEFAULT_SAMPLE_RATE, 44100))

/* ========================================================================== */
/* Module Declaration: Audio Enums & Spec                                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(
    DOMAIN(Modules), Audio,
    ENUM_EX(SampleFormat, AUDIO_SAMPLE_FORMAT_TABLE, QUALIFIED),
    ENUM_EX(WaveType, AUDIO_WAVE_TYPE_TABLE, QUALIFIED),
    ENUM_EX(Backend, AUDIO_BACKEND_TABLE, QUALIFIED),
    ENUM_EX(Limit, AUDIO_LIMIT_TABLE, QUALIFIED),

    STRUCT(Spec,
        FIELDS(
            uint32_t sampleRate;
            uint32_t channels;
            MODULE_ENUM(Audio, SampleFormat) format;
        )
    )
));

/* ========================================================================== */
/* Internal Helpers: Math & Sample Conversion (Zero -lm)                      */
/* ========================================================================== */

static inline float MODULE_IFUNC(Audio, ClampFloat)(float v) {
  if (v < -1.0f) {
    return -1.0f;
  }
  if (v > 1.0f) {
    return 1.0f;
  }
  return v;
}

static inline int16_t MODULE_IFUNC(Audio, FloatToInt16)(float v) {
  float c = MODULE_IFUNC(Audio, ClampFloat)(v);
  float scaled = c >= 0.0f ? (c * 32767.0f + 0.5f) : (c * 32768.0f - 0.5f);
  if (scaled > 32767.0f) {
    return INT16_MAX;
  }
  if (scaled < -32768.0f) {
    return INT16_MIN;
  }
  return (int16_t)scaled;
}

static inline float MODULE_IFUNC(Audio, Int16ToFloat)(int16_t v) {
  return v >= 0 ? ((float)v / 32767.0f) : ((float)v / 32768.0f);
}

static inline float MODULE_IFUNC(Audio, SinTurns)(float phase01) {
  float p = phase01 - (float)(int32_t)phase01;
  float x;
  float ax;
  float y;
  float ay;
  if (p < 0.0f) {
    p += 1.0f;
  }
  /* Map [0, 1) -> [-1, 1) where sin(pi * x) = 4*x*(1-|x|) refined */
  x = p < 0.5f ? (p * 2.0f) : ((p - 1.0f) * 2.0f);
  ax = x < 0.0f ? -x : x;
  y = 4.0f * x * (1.0f - ax);
  ay = y < 0.0f ? -y : y;
  return 0.225f * (y * ay - y) + y;
}

/* EOF */
