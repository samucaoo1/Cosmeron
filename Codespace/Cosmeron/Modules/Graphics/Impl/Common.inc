#pragma once

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(GRAPHICS_DISABLE_FUNCTION_TABLE) &&                                \
    !defined(COSMERON_DISABLE_FT_Graphics)
#define COSMERON_DISABLE_FT_Graphics 1
#endif

#if defined(GRAPHICS_TERMINAL_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Graphics_Terminal)
#define COSMERON_DISABLE_FT_Graphics_Terminal 1
#endif

#if defined(GRAPHICS_CONSOLE_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Graphics_Console)
#define COSMERON_DISABLE_FT_Graphics_Console 1
#endif

#if defined(GRAPHICS_CANVAS_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Graphics_Canvas)
#define COSMERON_DISABLE_FT_Graphics_Canvas 1
#endif

#if defined(GRAPHICS_GEOMETRY_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Graphics_Geometry)
#define COSMERON_DISABLE_FT_Graphics_Geometry 1
#endif

#if defined(GRAPHICS_TRANSFORM_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Graphics_Transform)
#define COSMERON_DISABLE_FT_Graphics_Transform 1
#endif

#if defined(GRAPHICS_PALETTE_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Graphics_Palette)
#define COSMERON_DISABLE_FT_Graphics_Palette 1
#endif

#if defined(GRAPHICS_GRADIENT_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Graphics_Gradient)
#define COSMERON_DISABLE_FT_Graphics_Gradient 1
#endif

#if defined(GRAPHICS_RASTER_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Graphics_Raster)
#define COSMERON_DISABLE_FT_Graphics_Raster 1
#endif

#if defined(GRAPHICS_COMPOSITOR_DISABLE_FUNCTION_TABLE) &&                     \
    !defined(COSMERON_DISABLE_FT_Graphics_Compositor)
#define COSMERON_DISABLE_FT_Graphics_Compositor 1
#endif

#if defined(GRAPHICS_ANIMATION_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Graphics_Animation)
#define COSMERON_DISABLE_FT_Graphics_Animation 1
#endif

#if defined(GRAPHICS_EASING_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Graphics_Easing)
#define COSMERON_DISABLE_FT_Graphics_Easing 1
#endif

#if defined(GRAPHICS_FONT_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Graphics_Font)
#define COSMERON_DISABLE_FT_Graphics_Font 1
#endif

#if defined(GRAPHICS_FIGLET_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Graphics_FIGlet)
#define COSMERON_DISABLE_FT_Graphics_FIGlet 1
#endif

#if defined(GRAPHICS_WINDOW_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Graphics_Window)
#define COSMERON_DISABLE_FT_Graphics_Window 1
#endif

#if defined(GRAPHICS_SPRITE_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Graphics_Sprite)
#define COSMERON_DISABLE_FT_Graphics_Sprite 1
#endif

#if defined(GRAPHICS_RAYCAST_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Graphics_Raycast)
#define COSMERON_DISABLE_FT_Graphics_Raycast 1
#endif

#if defined(GRAPHICS_ROAD_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Graphics_Road)
#define COSMERON_DISABLE_FT_Graphics_Road 1
#endif

/* ========================================================================== */
/* Shared Terminal Limits & Canvas/Blend Enums (Row-Tuple Pattern)            */
/* ========================================================================== */

#define GRAPHICS_TERMINAL_LIMIT_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_TERMINAL_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_TERMINAL_LIMIT_GET(FIELD, ROW)                                \
  PP_OP_CAT2(GRAPHICS_TERMINAL_LIMIT_COL_, FIELD) ROW

#define GRAPHICS_TERMINAL_LIMIT_TABLE(X)                                       \
  X((DEFAULT_COLS, 80U))                                                       \
  X((DEFAULT_ROWS, 24U))                                                       \
  X((INPUT_QUEUE_CAPACITY, 256U))                                              \
  X((EVENT_QUEUE_CAPACITY, 64U))                                               \
  X((OUTPUT_INITIAL_CAPACITY, 4096U))                                          \
  X((ESCAPE_TIMEOUT_US, 30000U))                                               \
  X((DSR_TIMEOUT_US, 60000U))

#define GRAPHICS_CANVAS_MODE_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_CANVAS_MODE_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_CANVAS_MODE_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(GRAPHICS_CANVAS_MODE_COL_, FIELD) ROW

#define GRAPHICS_CANVAS_MODE_TABLE(X)                                          \
  X((TEXT, 0))                                                                 \
  X((PIXEL, 1))

#define GRAPHICS_BLEND_MODE_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_BLEND_MODE_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_BLEND_MODE_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(GRAPHICS_BLEND_MODE_COL_, FIELD) ROW

#define GRAPHICS_BLEND_MODE_TABLE(X)                                           \
  X((REPLACE, 0))                                                              \
  X((ALPHA, 1))                                                                \
  X((ADD, 2))

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    ENUM_EX(TerminalLimit, GRAPHICS_TERMINAL_LIMIT_TABLE, QUALIFIED),
    ENUM_EX(CanvasMode, GRAPHICS_CANVAS_MODE_TABLE, QUALIFIED),
    ENUM_EX(BlendMode, GRAPHICS_BLEND_MODE_TABLE, QUALIFIED)
));

/* ========================================================================== */
/* Shared ARGB32 Color, Palette Quantization & Zero-Link Float Math           */
/* ========================================================================== */

static inline uint32_t MODULE_IFUNC(Graphics, ColorPack)(uint8_t a, uint8_t r,
                                                         uint8_t g, uint8_t b) {
  return ((uint32_t)a << 24U) | ((uint32_t)r << 16U) | ((uint32_t)g << 8U) |
         (uint32_t)b;
}

static inline uint8_t MODULE_IFUNC(Graphics, ColorAlpha)(uint32_t argb) {
  return (uint8_t)((argb >> 24U) & 0xFFU);
}

static inline uint8_t MODULE_IFUNC(Graphics, ColorRed)(uint32_t argb) {
  return (uint8_t)((argb >> 16U) & 0xFFU);
}

static inline uint8_t MODULE_IFUNC(Graphics, ColorGreen)(uint32_t argb) {
  return (uint8_t)((argb >> 8U) & 0xFFU);
}

static inline uint8_t MODULE_IFUNC(Graphics, ColorBlue)(uint32_t argb) {
  return (uint8_t)(argb & 0xFFU);
}

static inline uint32_t MODULE_IFUNC(Graphics, ColorFromRGB)(uint32_t rgb24) {
  return UINT32_C(0xFF000000) | (rgb24 & UINT32_C(0x00FFFFFF));
}

static inline uint32_t MODULE_IFUNC(Graphics, ColorToRGB)(uint32_t argb) {
  return argb & UINT32_C(0x00FFFFFF);
}

static inline uint32_t MODULE_IFUNC(Graphics, ColorBlend)(
    uint32_t dst, uint32_t src, MODULE_ENUM(Graphics, BlendMode) mode) {
  if (mode == MODULE_CONST(Graphics, BlendMode, REPLACE)) {
    return src;
  }
  if (mode == MODULE_CONST(Graphics, BlendMode, ADD)) {
    uint32_t da = MODULE_IFUNC(Graphics, ColorAlpha)(dst);
    uint32_t dr = MODULE_IFUNC(Graphics, ColorRed)(dst);
    uint32_t dg = MODULE_IFUNC(Graphics, ColorGreen)(dst);
    uint32_t db = MODULE_IFUNC(Graphics, ColorBlue)(dst);
    uint32_t sa = MODULE_IFUNC(Graphics, ColorAlpha)(src);
    uint32_t sr = MODULE_IFUNC(Graphics, ColorRed)(src);
    uint32_t sg = MODULE_IFUNC(Graphics, ColorGreen)(src);
    uint32_t sb = MODULE_IFUNC(Graphics, ColorBlue)(src);
    uint32_t oa = da + sa;
    uint32_t or_ = dr + sr;
    uint32_t og = dg + sg;
    uint32_t ob = db + sb;
    if (oa > 255U) { oa = 255U; }
    if (or_ > 255U) { or_ = 255U; }
    if (og > 255U) { og = 255U; }
    if (ob > 255U) { ob = 255U; }
    return MODULE_IFUNC(Graphics, ColorPack)((uint8_t)oa, (uint8_t)or_,
                                             (uint8_t)og, (uint8_t)ob);
  }
  {
    /* Porter-Duff source-over alpha blending */
    uint32_t sa = MODULE_IFUNC(Graphics, ColorAlpha)(src);
    uint32_t inv;
    uint32_t oa;
    uint32_t or_;
    uint32_t og;
    uint32_t ob;
    if (sa == 255U) {
      return src;
    }
    if (sa == 0U) {
      return dst;
    }
    inv = 255U - sa;
    oa = sa + ((uint32_t)MODULE_IFUNC(Graphics, ColorAlpha)(dst) * inv + 127U) /
                  255U;
    or_ = ((uint32_t)MODULE_IFUNC(Graphics, ColorRed)(src) * sa +
           (uint32_t)MODULE_IFUNC(Graphics, ColorRed)(dst) * inv + 127U) /
          255U;
    og = ((uint32_t)MODULE_IFUNC(Graphics, ColorGreen)(src) * sa +
          (uint32_t)MODULE_IFUNC(Graphics, ColorGreen)(dst) * inv + 127U) /
         255U;
    ob = ((uint32_t)MODULE_IFUNC(Graphics, ColorBlue)(src) * sa +
          (uint32_t)MODULE_IFUNC(Graphics, ColorBlue)(dst) * inv + 127U) /
         255U;
    if (oa > 255U) { oa = 255U; }
    if (or_ > 255U) { or_ = 255U; }
    if (og > 255U) { og = 255U; }
    if (ob > 255U) { ob = 255U; }
    return MODULE_IFUNC(Graphics, ColorPack)((uint8_t)oa, (uint8_t)or_,
                                             (uint8_t)og, (uint8_t)ob);
  }
}

static inline uint32_t MODULE_IFUNC(Graphics, ColorLerp)(uint32_t c1,
                                                         uint32_t c2,
                                                         float t) {
  float a1;
  float r1;
  float g1;
  float b1;
  float a2;
  float r2;
  float g2;
  float b2;
  uint32_t a;
  uint32_t r;
  uint32_t g;
  uint32_t b;
  if (t <= 0.0f) {
    return c1;
  }
  if (t >= 1.0f) {
    return c2;
  }
  a1 = (float)MODULE_IFUNC(Graphics, ColorAlpha)(c1);
  r1 = (float)MODULE_IFUNC(Graphics, ColorRed)(c1);
  g1 = (float)MODULE_IFUNC(Graphics, ColorGreen)(c1);
  b1 = (float)MODULE_IFUNC(Graphics, ColorBlue)(c1);
  a2 = (float)MODULE_IFUNC(Graphics, ColorAlpha)(c2);
  r2 = (float)MODULE_IFUNC(Graphics, ColorRed)(c2);
  g2 = (float)MODULE_IFUNC(Graphics, ColorGreen)(c2);
  b2 = (float)MODULE_IFUNC(Graphics, ColorBlue)(c2);
  a = (uint32_t)(a1 + t * (a2 - a1) + 0.5f);
  r = (uint32_t)(r1 + t * (r2 - r1) + 0.5f);
  g = (uint32_t)(g1 + t * (g2 - g1) + 0.5f);
  b = (uint32_t)(b1 + t * (b2 - b1) + 0.5f);
  if (a > 255U) { a = 255U; }
  if (r > 255U) { r = 255U; }
  if (g > 255U) { g = 255U; }
  if (b > 255U) { b = 255U; }
  return MODULE_IFUNC(Graphics, ColorPack)((uint8_t)a, (uint8_t)r, (uint8_t)g,
                                           (uint8_t)b);
}

static inline const uint32_t *MODULE_IFUNC(Graphics, Ansi16Palette)(void) {
  static const uint32_t ansi16[16] = {
      UINT32_C(0xFF000000), UINT32_C(0xFF800000), UINT32_C(0xFF008000),
      UINT32_C(0xFF808000), UINT32_C(0xFF000080), UINT32_C(0xFF800080),
      UINT32_C(0xFF008080), UINT32_C(0xFFC0C0C0), UINT32_C(0xFF808080),
      UINT32_C(0xFFFF0000), UINT32_C(0xFF00FF00), UINT32_C(0xFFFFFF00),
      UINT32_C(0xFF0000FF), UINT32_C(0xFFFF00FF), UINT32_C(0xFF00FFFF),
      UINT32_C(0xFFFFFFFF),
  };
  return ansi16;
}

static inline uint32_t MODULE_IFUNC(Graphics, XTerm256Color)(uint8_t idx) {
  static const uint8_t cubeSteps[6] = {0U, 95U, 135U, 175U, 215U, 255U};
  if (idx < 16U) {
    return MODULE_IFUNC(Graphics, Ansi16Palette)()[idx];
  }
  if (idx < 232U) {
    uint8_t v = (uint8_t)(idx - 16U);
    uint8_t r = cubeSteps[v / 36U];
    uint8_t g = cubeSteps[(v / 6U) % 6U];
    uint8_t b = cubeSteps[v % 6U];
    return MODULE_IFUNC(Graphics, ColorPack)(0xFFU, r, g, b);
  }
  {
    uint8_t gray = (uint8_t)(8U + (idx - 232U) * 10U);
    return MODULE_IFUNC(Graphics, ColorPack)(0xFFU, gray, gray, gray);
  }
}

static inline uint8_t MODULE_IFUNC(Graphics, RgbToAnsi256)(uint8_t r, uint8_t g,
                                                          uint8_t b) {
  static const uint8_t cubeLevels[6] = {0U, 95U, 135U, 175U, 215U, 255U};
  uint8_t ri = (uint8_t)(r < 48U ? 0U : (r < 115U ? 1U : (r - 35U) / 40U));
  uint8_t gi = (uint8_t)(g < 48U ? 0U : (g < 115U ? 1U : (g - 35U) / 40U));
  uint8_t bi = (uint8_t)(b < 48U ? 0U : (b < 115U ? 1U : (b - 35U) / 40U));
  int32_t dr = (int32_t)r - (int32_t)cubeLevels[ri];
  int32_t dg = (int32_t)g - (int32_t)cubeLevels[gi];
  int32_t db = (int32_t)b - (int32_t)cubeLevels[bi];
  int32_t cubeDist = dr * dr + dg * dg + db * db;
  uint8_t cubeIdx = (uint8_t)(16U + 36U * ri + 6U * gi + bi);

  uint16_t avg = (uint16_t)(((uint16_t)r + (uint16_t)g + (uint16_t)b) / 3U);
  uint8_t grayIdx = (uint8_t)(avg > 238U ? 23U
                                         : (avg < 8U ? 0U : (avg - 3U) / 10U));
  uint8_t gv = (uint8_t)(8U + 10U * grayIdx);
  int32_t gdr = (int32_t)r - (int32_t)gv;
  int32_t gdg = (int32_t)g - (int32_t)gv;
  int32_t gdb = (int32_t)b - (int32_t)gv;
  int32_t grayDist = gdr * gdr + gdg * gdg + gdb * gdb;

  return grayDist < cubeDist ? (uint8_t)(232U + grayIdx) : cubeIdx;
}

static inline uint8_t MODULE_IFUNC(Graphics, RgbToAnsi16)(uint8_t r, uint8_t g,
                                                         uint8_t b) {
  const uint32_t *palette = MODULE_IFUNC(Graphics, Ansi16Palette)();
  uint8_t best = 0U;
  int32_t bestDist = INT32_MAX;
  for (uint8_t i = 0U; i < 16U; ++i) {
    int32_t pr = (int32_t)MODULE_IFUNC(Graphics, ColorRed)(palette[i]);
    int32_t pg = (int32_t)MODULE_IFUNC(Graphics, ColorGreen)(palette[i]);
    int32_t pb = (int32_t)MODULE_IFUNC(Graphics, ColorBlue)(palette[i]);
    int32_t dr = (int32_t)r - pr;
    int32_t dg = (int32_t)g - pg;
    int32_t db = (int32_t)b - pb;
    int32_t dist = dr * dr + dg * dg + db * db;
    if (dist < bestDist) {
      bestDist = dist;
      best = i;
    }
  }
  return best;
}

static inline float MODULE_IFUNC(Graphics, AbsF)(float x) {
  return x < 0.0f ? -x : x;
}

static inline float MODULE_IFUNC(Graphics, SqrtF)(float x) {
  float guess;
  if (x <= 0.0f) {
    return 0.0f;
  }
  guess = x > 1.0f ? x * 0.5f : 1.0f;
  for (unsigned i = 0U; i < 12U; ++i) {
    guess = 0.5f * (guess + x / guess);
  }
  return guess;
}

static inline float MODULE_IFUNC(Graphics, WrapAngleRad)(float x) {
  const float pi = 3.14159265358979323846f;
  const float twoPi = 6.28318530717958647692f;
  if (x > pi || x < -pi) {
    int32_t k = (int32_t)(x / twoPi + (x >= 0.0f ? 0.5f : -0.5f));
    x -= (float)k * twoPi;
  }
  if (x > pi) {
    x -= twoPi;
  } else if (x < -pi) {
    x += twoPi;
  }
  return x;
}

static inline float MODULE_IFUNC(Graphics, SinF)(float x) {
  const float pi = 3.14159265358979323846f;
  const float halfPi = 1.57079632679489661923f;
  float x2;
  x = MODULE_IFUNC(Graphics, WrapAngleRad)(x);
  if (x > halfPi) {
    x = pi - x;
  } else if (x < -halfPi) {
    x = -pi - x;
  }
  x2 = x * x;
  return x * (1.0f -
              x2 * (1.0f / 6.0f -
                    x2 * (1.0f / 120.0f -
                          x2 * (1.0f / 5040.0f - x2 / 362880.0f))));
}

static inline float MODULE_IFUNC(Graphics, CosF)(float x) {
  const float halfPi = 1.57079632679489661923f;
  return MODULE_IFUNC(Graphics, SinF)(halfPi - x);
}

static inline float MODULE_IFUNC(Graphics, FmodF)(float x, float y) {
  int64_t q;
  if (y == 0.0f) {
    return 0.0f;
  }
  q = (int64_t)(x / y);
  return x - (float)q * y;
}

static inline float MODULE_IFUNC(Graphics, Pow2F)(float x) {
  const float ln2 = 0.69314718055994530942f;
  int32_t k;
  float f;
  float u;
  float p;
  if (x <= -126.0f) {
    return 0.0f;
  }
  if (x >= 127.0f) {
    return 1.7014118e38f;
  }
  k = (int32_t)x;
  if ((float)k > x) {
    --k;
  }
  f = x - (float)k;
  u = f * ln2;
  p = 1.0f + u * (1.0f + u * (0.5f + u * (1.0f / 6.0f + u * (1.0f / 24.0f + u / 120.0f))));
  if (k > 0) {
    for (int32_t i = 0; i < k; ++i) {
      p *= 2.0f;
    }
  } else if (k < 0) {
    for (int32_t i = 0; i < -k; ++i) {
      p *= 0.5f;
    }
  }
  return p;
}

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    PACKAGE(Color,
        NO_FUNCTION_TABLE,
        FUNCTION_INLINE(uint32_t, Pack,
                        (uint8_t a, uint8_t r, uint8_t g, uint8_t b), {
          return MODULE_IFUNC(Graphics, ColorPack)(a, r, g, b);
        }),
        FUNCTION_INLINE(uint8_t, Alpha, (uint32_t argb), {
          return MODULE_IFUNC(Graphics, ColorAlpha)(argb);
        }),
        FUNCTION_INLINE(uint8_t, Red, (uint32_t argb), {
          return MODULE_IFUNC(Graphics, ColorRed)(argb);
        }),
        FUNCTION_INLINE(uint8_t, Green, (uint32_t argb), {
          return MODULE_IFUNC(Graphics, ColorGreen)(argb);
        }),
        FUNCTION_INLINE(uint8_t, Blue, (uint32_t argb), {
          return MODULE_IFUNC(Graphics, ColorBlue)(argb);
        }),
        FUNCTION_INLINE(uint32_t, FromRGB, (uint32_t rgb24), {
          return MODULE_IFUNC(Graphics, ColorFromRGB)(rgb24);
        }),
        FUNCTION_INLINE(uint32_t, ToRGB, (uint32_t argb), {
          return MODULE_IFUNC(Graphics, ColorToRGB)(argb);
        }),
        FUNCTION_INLINE(uint32_t, Blend,
                        (uint32_t dst, uint32_t src,
                         MODULE_ENUM(Graphics, BlendMode) mode), {
          return MODULE_IFUNC(Graphics, ColorBlend)(dst, src, mode);
        }),
        FUNCTION_INLINE(uint32_t, Lerp,
                        (uint32_t c1, uint32_t c2, float t), {
          return MODULE_IFUNC(Graphics, ColorLerp)(c1, c2, t);
        })
    )
));

/* EOF */
