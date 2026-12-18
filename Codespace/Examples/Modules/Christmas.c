#include "../../Cosmeron/Modules/Graphics/Graphics.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if OS_WINDOWS
#include <windows.h>
#elif OS_POSIX
#include <time.h>
#endif

static void FrameSleepMs(unsigned int ms) {
#if OS_WINDOWS
  Sleep((DWORD)ms);
#elif OS_POSIX
  struct timespec req = {
      .tv_sec = (time_t)(ms / 1000U),
      .tv_nsec = (long)((ms % 1000U) * 1000000UL),
  };
  nanosleep(&req, NULL);
#else
  (void)ms;
#endif
}

static uint64_t NowMs(void) {
#if OS_WINDOWS
  return (uint64_t)GetTickCount64();
#elif OS_POSIX
  struct timespec ts = {0};
  if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)(ts.tv_nsec / 1000000L);
  }
  return 0ULL;
#else
  return 0ULL;
#endif
}

static uint32_t NextRng(uint32_t *state) {
  *state = (*state * 1664525U) + 1013904223U;
  return *state;
}

/* 16-entry integer sine table in [-100, 100] (no <math.h> / -lm required). */
static const int8_t SIN16[16] = {
    0, 38, 71, 92, 100, 92, 71, 38, 0, -38, -71, -92, -100, -92, -71, -38,
};

enum {
  MAX_SNOWFLAKES = 512,
  INITIAL_SNOWFLAKES = 80,
  MAX_SNOW_COLS = 512,
  MAX_PILE_UNITS = 24,
  MIN_TERM_COLS = 40,
  MIN_TERM_ROWS = 16,
  LIGHT_MODE_COUNT = 4
};

typedef enum LightMode {
  LIGHT_WAVE = 0,
  LIGHT_ALTERNATE = 1,
  LIGHT_SPARKLE = 2,
  LIGHT_STEADY = 3
} LightMode;

static const char *const LIGHT_MODE_NAMES[LIGHT_MODE_COUNT] = {
    "Wave",
    "Alternate",
    "Sparkle",
    "Steady",
};

typedef struct Snowflake {
  float x;
  float y;
  float vy;
  uint8_t phase;
  uint8_t layer;
} Snowflake;

typedef struct ChristmasState {
  Snowflake flakes[MAX_SNOWFLAKES];
  uint32_t activeSnow;
  uint32_t rng;
  uint32_t frame;
  int32_t wind;
  LightMode lightMode;
  bool blizzard;
  bool showDebug;
  bool running;
  MODULE_ENUM(Graphics, TerminalColorDepth) colorDepth;

  /* Debug & input telemetry */
  uint32_t fps;
  uint32_t fpsCounter;
  uint64_t fpsLastMs;
  uint32_t clickCount;
  uint16_t lastClickCol;
  uint16_t lastClickRow;
  uint32_t resizeCount;
  char lastKeyName[24];
  uint32_t lastLitCount;
  uint32_t lastTotalLights;

  /* Snow accumulation (8 units = 1 terminal row, rendered with U+2581..U+2588) */
  uint8_t snowPile[MAX_SNOW_COLS];
  uint32_t maxPileUnits;
  uint32_t totalLanded;

  MODULE_TYPE(Graphics, Terminal) *term;
} ChristmasState;

static MODULE_TYPE(Text, Attribute, Cell)
MakeStyle(uint8_t fgR, uint8_t fgG, uint8_t fgB, uint8_t bgR, uint8_t bgG,
          uint8_t bgB, uint16_t extraFlags) {
  MODULE_TYPE(Text, Attribute, Cell) cell =
      MODULE_FUNC(Text, Attribute, Default)();
  cell.foreground = MODULE_FUNC(Text, Attribute, Color, RGB)(fgR, fgG, fgB);
  cell.background = MODULE_FUNC(Text, Attribute, Color, RGB)(bgR, bgG, bgB);
  cell.flags &= (uint16_t)~(MODULE_NS(Text, Attribute, DEFAULT_FOREGROUND) |
                            MODULE_NS(Text, Attribute, DEFAULT_BACKGROUND));
  cell.flags |= extraFlags;
  return cell;
}

static const char *ColorDepthName(MODULE_ENUM(Graphics, TerminalColorDepth) d) {
  if (d == MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR)) {
    return "TrueColor";
  }
  if (d == MODULE_CONST(Graphics, TerminalColorDepth, ANSI256)) {
    return "ANSI256";
  }
  if (d == MODULE_CONST(Graphics, TerminalColorDepth, ANSI16)) {
    return "ANSI16";
  }
  return "Mono";
}

static void FormatKeyName(uint32_t key, char *buf, size_t cap) {
  if (key == MODULE_CONST(Graphics, TerminalKey, ESCAPE)) {
    snprintf(buf, cap, "ESC");
  } else if (key == MODULE_CONST(Graphics, TerminalKey, ENTER)) {
    snprintf(buf, cap, "ENTER");
  } else if (key == MODULE_CONST(Graphics, TerminalKey, TAB)) {
    snprintf(buf, cap, "TAB");
  } else if (key == MODULE_CONST(Graphics, TerminalKey, UP)) {
    snprintf(buf, cap, "UP");
  } else if (key == MODULE_CONST(Graphics, TerminalKey, DOWN)) {
    snprintf(buf, cap, "DOWN");
  } else if (key == MODULE_CONST(Graphics, TerminalKey, LEFT)) {
    snprintf(buf, cap, "LEFT");
  } else if (key == MODULE_CONST(Graphics, TerminalKey, RIGHT)) {
    snprintf(buf, cap, "RIGHT");
  } else if (key == MODULE_CONST(Graphics, TerminalKey, F1)) {
    snprintf(buf, cap, "F1");
  } else if (key == (uint32_t)' ') {
    snprintf(buf, cap, "SPACE");
  } else if (key >= 33U && key <= 126U) {
    snprintf(buf, cap, "'%c'", (char)key);
  } else {
    snprintf(buf, cap, "0x%X", (unsigned)key);
  }
}

static void InitSnowflake(Snowflake *f, uint32_t *rng, uint16_t cols,
                          uint16_t rows, bool randomY) {
  uint32_t r1 = NextRng(rng);
  uint32_t r2 = NextRng(rng);
  uint32_t r3 = NextRng(rng);
  f->x = (float)(r1 % (cols > 0U ? cols : 80U));
  f->y = randomY ? (float)(r2 % (rows > 2U ? (uint32_t)(rows - 2U) : 16U))
                 : 0.0F;
  f->layer = (uint8_t)(r3 % 3U);
  f->vy = 0.22F + (float)f->layer * 0.14F +
          (float)((r3 >> 8) & 7U) * 0.02F;
  f->phase = (uint8_t)((r2 >> 16) & 15U);
}

static void SpawnSnowBurst(ChristmasState *st, uint32_t count, int32_t originX,
                           int32_t originY, bool atOrigin, uint16_t cols,
                           uint16_t rows) {
  for (uint32_t i = 0U; i < count && st->activeSnow < MAX_SNOWFLAKES; ++i) {
    Snowflake *f = &st->flakes[st->activeSnow++];
    InitSnowflake(f, &st->rng, cols, rows, false);
    if (atOrigin) {
      int32_t jx = (int32_t)(NextRng(&st->rng) % 9U) - 4;
      int32_t jy = (int32_t)(NextRng(&st->rng) % 5U) - 2;
      int32_t px = originX + jx;
      int32_t py = originY + jy;
      if (px < 0) {
        px = 0;
      } else if (px >= (int32_t)cols) {
        px = (int32_t)cols - 1;
      }
      if (py < 0) {
        py = 0;
      } else if (py >= (int32_t)rows - 2) {
        py = (int32_t)rows - 3;
      }
      f->x = (float)px;
      f->y = (float)py;
    }
  }
}

static void AddSnow(ChristmasState *st, uint32_t delta) {
  uint16_t cols = 80U;
  uint16_t rows = 24U;
  if (st->term) {
    MODULE_TYPED(Tuple, Dual, UInt16) sz = {0};
    if (MODULE_FUNC(Graphics, Terminal, GetSize)(st->term, &sz) ==
            STATUS_CONST(SUCCESS) &&
        sz.col > 0U && sz.row > 0U) {
      cols = sz.col;
      rows = sz.row;
    }
  }
  SpawnSnowBurst(st, delta, 0, 0, false, cols, rows);
}

static void RemoveSnow(ChristmasState *st, uint32_t delta) {
  if (st->activeSnow > delta) {
    st->activeSnow -= delta;
  } else {
    st->activeSnow = 0U;
  }
}

static void OnChristmasEvent(const MODULE_TYPE(Graphics, TerminalEvent) *event,
                             void *ctx) {
  ChristmasState *st = (ChristmasState *)ctx;
  if (!event || !st) {
    return;
  }

  if (event->kind == MODULE_CONST(Graphics, TerminalEventKind, RESIZE)) {
    ++st->resizeCount;
    return;
  }

  if (event->kind == MODULE_CONST(Graphics, TerminalEventKind, POINTER_BUTTON) &&
      event->pressed) {
    uint16_t cols = 80U;
    uint16_t rows = 24U;
    if (st->term) {
      MODULE_TYPED(Tuple, Dual, UInt16) sz = {0};
      if (MODULE_FUNC(Graphics, Terminal, GetSize)(st->term, &sz) ==
              STATUS_CONST(SUCCESS) &&
          sz.col > 0U && sz.row > 0U) {
        cols = sz.col;
        rows = sz.row;
      }
    }
    ++st->clickCount;
    st->lastClickCol = event->position.col;
    st->lastClickRow = event->position.row;
    SpawnSnowBurst(st, 16U, (int32_t)event->position.col,
                   (int32_t)event->position.row, true, cols, rows);
    return;
  }

  if (event->kind == MODULE_CONST(Graphics, TerminalEventKind, SCROLL)) {
    if (event->scroll > 0) {
      AddSnow(st, 12U);
    } else if (event->scroll < 0) {
      RemoveSnow(st, 12U);
    }
    return;
  }

  if (event->kind != MODULE_CONST(Graphics, TerminalEventKind, KEY)) {
    return;
  }

  uint32_t key = event->key;
  FormatKeyName(key, st->lastKeyName, sizeof(st->lastKeyName));

  if (key == (uint32_t)'q' || key == (uint32_t)'Q' ||
      key == MODULE_CONST(Graphics, TerminalKey, ESCAPE)) {
    st->running = false;
  } else if (key == (uint32_t)' ' || key == (uint32_t)'+' ||
             key == (uint32_t)'=' ||
             key == MODULE_CONST(Graphics, TerminalKey, UP) ||
             key == (uint32_t)'w' || key == (uint32_t)'W') {
    AddSnow(st, 20U);
  } else if (key == (uint32_t)'-' || key == (uint32_t)'_' ||
             key == MODULE_CONST(Graphics, TerminalKey, DOWN) ||
             key == (uint32_t)'s' || key == (uint32_t)'S') {
    RemoveSnow(st, 20U);
  } else if (key == MODULE_CONST(Graphics, TerminalKey, LEFT) ||
             key == (uint32_t)'a' || key == (uint32_t)'A') {
    if (st->wind > -3) {
      --st->wind;
    }
  } else if (key == MODULE_CONST(Graphics, TerminalKey, RIGHT) ||
             key == (uint32_t)'d' || key == (uint32_t)'D') {
    if (st->wind < 3) {
      ++st->wind;
    }
  } else if (key == (uint32_t)'l' || key == (uint32_t)'L') {
    st->lightMode = (LightMode)(((int)st->lightMode + 1) % LIGHT_MODE_COUNT);
  } else if (key == (uint32_t)'b' || key == (uint32_t)'B') {
    st->blizzard = !st->blizzard;
    if (st->blizzard) {
      AddSnow(st, MAX_SNOWFLAKES);
      st->wind = 2;
    } else {
      st->activeSnow = INITIAL_SNOWFLAKES;
      st->wind = 0;
    }
  } else if (key == (uint32_t)'r' || key == (uint32_t)'R') {
    memset(st->snowPile, 0, sizeof(st->snowPile));
    st->maxPileUnits = 0U;
  } else if (key == (uint32_t)'h' || key == (uint32_t)'H' ||
             key == MODULE_CONST(Graphics, TerminalKey, F1)) {
    st->showDebug = !st->showDebug;
  } else if (key >= (uint32_t)'1' && key <= (uint32_t)'4') {
    MODULE_ENUM(Graphics, TerminalColorDepth) depth =
        MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR);
    if (key == (uint32_t)'2') {
      depth = MODULE_CONST(Graphics, TerminalColorDepth, ANSI256);
    } else if (key == (uint32_t)'3') {
      depth = MODULE_CONST(Graphics, TerminalColorDepth, ANSI16);
    } else if (key == (uint32_t)'4') {
      depth = MODULE_CONST(Graphics, TerminalColorDepth, NONE);
    }
    st->colorDepth = depth;
    if (st->term) {
      (void)MODULE_FUNC(Graphics, Terminal, SetColorDepth)(st->term, depth);
      MODULE_FUNC(Graphics, Terminal, Invalidate)(st->term);
    }
  }
}

static void DepositSnow(ChristmasState *st, uint16_t col, uint16_t cols,
                        uint8_t amount) {
  if (col >= cols || col >= MAX_SNOW_COLS) {
    return;
  }
  uint8_t maxUnits = MAX_PILE_UNITS;
  uint16_t nextVal = (uint16_t)st->snowPile[col] + (uint16_t)amount;
  st->snowPile[col] = nextVal > maxUnits ? maxUnits : (uint8_t)nextVal;
  ++st->totalLanded;

  /* Gentle drift smoothing so snow forms natural soft hills */
  if (col > 0U && st->snowPile[col] > st->snowPile[col - 1U] + 2U) {
    --st->snowPile[col];
    if (st->snowPile[col - 1U] < maxUnits) {
      ++st->snowPile[col - 1U];
    }
  }
  if ((uint16_t)(col + 1U) < cols && (uint16_t)(col + 1U) < MAX_SNOW_COLS &&
      st->snowPile[col] > st->snowPile[col + 1U] + 2U) {
    --st->snowPile[col];
    if (st->snowPile[col + 1U] < maxUnits) {
      ++st->snowPile[col + 1U];
    }
  }
}

static void StepChristmas(ChristmasState *st, uint16_t cols, uint16_t rows) {
  ++st->frame;

  uint64_t now = NowMs();
  ++st->fpsCounter;
  if (st->fpsLastMs == 0ULL) {
    st->fpsLastMs = now;
  } else if (now > st->fpsLastMs && (now - st->fpsLastMs) >= 500ULL) {
    uint64_t elapsed = now - st->fpsLastMs;
    st->fps = (uint32_t)((st->fpsCounter * 1000ULL) / elapsed);
    st->fpsCounter = 0U;
    st->fpsLastMs = now;
  }

  uint16_t groundTop = rows >= 4U ? (uint16_t)(rows - 3U) : (uint16_t)(rows - 1U);
  for (uint32_t i = 0U; i < st->activeSnow; ++i) {
    Snowflake *f = &st->flakes[i];
    uint8_t swayIdx = (uint8_t)((st->frame / 4U + f->phase) & 15U);
    float sway = (float)SIN16[swayIdx] * 0.0022F;
    f->x += (float)st->wind * (0.18F + 0.08F * (float)f->layer) + sway;
    f->y += f->vy + (st->blizzard ? 0.25F : 0.0F);

    if (f->x < 0.0F) {
      f->x += (float)cols;
    } else if (f->x >= (float)cols) {
      f->x -= (float)cols;
    }

    uint16_t cx = (uint16_t)f->x;
    uint8_t pileH = cx < MAX_SNOW_COLS ? st->snowPile[cx] : 0U;
    float surfaceY = (float)groundTop - (float)pileH / 8.0F;
    if (f->y >= surfaceY) {
      DepositSnow(st, cx, cols, f->layer == 2U ? 2U : 1U);
      InitSnowflake(f, &st->rng, cols, rows, false);
    }
  }

  uint32_t maxPile = 0U;
  uint16_t limitCols = cols < MAX_SNOW_COLS ? cols : MAX_SNOW_COLS;
  for (uint16_t c = 0U; c < limitCols; ++c) {
    if (st->snowPile[c] > maxPile) {
      maxPile = st->snowPile[c];
    }
  }
  st->maxPileUnits = maxPile;
}

static void SkyRGB(uint32_t row, uint32_t maxSkyRows, uint8_t *outR,
                   uint8_t *outG, uint8_t *outB) {
  uint32_t denom = maxSkyRows > 1U ? (maxSkyRows - 1U) : 1U;
  uint32_t t = (row * 255U) / denom;
  *outR = (uint8_t)(6U + (t * 10U) / 255U);
  *outG = (uint8_t)(10U + (t * 18U) / 255U);
  *outB = (uint8_t)(26U + (t * 34U) / 255U);
}

static void RenderChristmas(ChristmasState *st,
                            MODULE_TYPE(Graphics, Canvas) *canvas) {
  MODULE_TYPED(Tuple, Dual, UInt32) sz = {0};
  if (MODULE_FUNC(Graphics, Canvas, GetSize)(canvas, &sz) !=
          STATUS_CONST(SUCCESS) ||
      sz.col < 20U || sz.row < 10U) {
    return;
  }

  uint32_t cols = sz.col;
  uint32_t rows = sz.row;
  uint32_t hudRow = rows - 1U;
  uint32_t groundStart = rows >= 4U ? rows - 3U : rows - 1U;

  /* 1. Night Sky Gradient + Twinkling Stars */
  for (uint32_t r = 0U; r < groundStart; ++r) {
    uint8_t bgR = 0U;
    uint8_t bgG = 0U;
    uint8_t bgB = 0U;
    SkyRGB(r, groundStart, &bgR, &bgG, &bgB);
    for (uint32_t c = 0U; c < cols; ++c) {
      uint32_t h = (r * 73856093U) ^ (c * 19349663U) ^ 0x9E3779B9U;
      uint32_t glyph = (uint32_t)' ';
      uint8_t fgR = 200U;
      uint8_t fgG = 220U;
      uint8_t fgB = 255U;
      if ((h % 97U) == 0U) {
        uint32_t tw = (st->frame / 6U + (h >> 8)) % 8U;
        if (tw < 2U) {
          glyph = (uint32_t)'*';
          fgR = 255U;
          fgG = 250U;
          fgB = 210U;
        } else if (tw < 5U) {
          glyph = 0x00B7U; /* middle dot */
          fgR = 175U;
          fgG = 195U;
          fgB = 235U;
        } else {
          glyph = (uint32_t)'.';
          fgR = 110U;
          fgG = 130U;
          fgB = 180U;
        }
      }
      (void)MODULE_FUNC(Graphics, Canvas, Set)(
          canvas, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = c, .row = r},
          glyph, MakeStyle(fgR, fgG, fgB, bgR, bgG, bgB, 0U));
    }
  }

  /* 2. Snowy Ground */
  for (uint32_t r = groundStart; r < hudRow; ++r) {
    for (uint32_t c = 0U; c < cols; ++c) {
      uint8_t hill = (uint8_t)((SIN16[(c / 3U) & 15U] + 100) / 100);
      bool topEdge = (r == groundStart);
      uint8_t bgR = topEdge ? (uint8_t)(210U + hill * 15U) : 235U;
      uint8_t bgG = topEdge ? (uint8_t)(225U + hill * 12U) : 244U;
      uint8_t bgB = topEdge ? (uint8_t)(240U + hill * 7U) : 255U;
      uint32_t glyph = (uint32_t)' ';
      if (topEdge && ((c + (st->frame / 18U)) % 11U) == 0U) {
        glyph = 0x00B7U;
      }
      (void)MODULE_FUNC(Graphics, Canvas, Set)(
          canvas, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = c, .row = r},
          glyph, MakeStyle(190U, 215U, 245U, bgR, bgG, bgB, 0U));
    }
  }

  /* 3. Christmas Tree + Star + Twinkling Lights (Pisca-Pisca) + Gifts */
  uint32_t centerX = cols / 2U;
  uint32_t availH = groundStart > 6U ? groundStart - 4U : 6U;
  uint32_t treeH = availH > 22U ? 22U : availH;
  uint32_t trunkH = treeH >= 12U ? 2U : 1U;
  uint32_t foliageH = treeH > trunkH + 1U ? treeH - trunkH - 1U : 4U;
  uint32_t starRow = groundStart - trunkH - foliageH - 1U;

  /* Star at the top */
  uint8_t pulse = (uint8_t)((SIN16[(st->frame / 3U) & 15U] + 100) / 2);
  uint8_t starG = (uint8_t)(205U + (pulse * 50U) / 100U);
  uint8_t starB = (uint8_t)(40U + (pulse * 120U) / 100U);
  uint8_t skyR = 0U;
  uint8_t skyG = 0U;
  uint8_t skyB = 0U;
  SkyRGB(starRow, groundStart, &skyR, &skyG, &skyB);
  (void)MODULE_FUNC(Graphics, Canvas, Set)(
      canvas, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = centerX, .row = starRow},
      0x2605U, /* ★ */
      MakeStyle(255U, starG, starB, skyR, skyG, skyB,
                MODULE_NS(Text, Attribute, BOLD)));
  if (centerX > 1U && centerX + 1U < cols) {
    uint32_t ray = (st->frame / 6U) % 2U == 0U ? (uint32_t)'-' : (uint32_t)'~';
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        canvas,
        (MODULE_TYPED(Tuple, Dual, UInt32)){.col = centerX - 1U, .row = starRow},
        ray, MakeStyle(255U, 215U, 90U, skyR, skyG, skyB, 0U));
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        canvas,
        (MODULE_TYPED(Tuple, Dual, UInt32)){.col = centerX + 1U, .row = starRow},
        ray, MakeStyle(255U, 215U, 90U, skyR, skyG, skyB, 0U));
  }

  static const uint8_t LIGHT_RGB[6][3] = {
      {255, 55, 65},   /* Red */
      {255, 220, 60},  /* Gold */
      {70, 225, 255},  /* Cyan */
      {255, 95, 220},  /* Magenta */
      {120, 255, 110}, /* Lime */
      {255, 250, 230}, /* Warm White */
  };

  uint32_t totalLights = 0U;
  uint32_t litLights = 0U;

  for (uint32_t i = 0U; i < foliageH; ++i) {
    uint32_t r = starRow + 1U + i;
    if (r >= groundStart) {
      break;
    }
    /* Tiered pine silhouette */
    uint32_t tierOffset = (i / 4U) * 2U;
    uint32_t halfW = 1U + i - (tierOffset > i ? 0U : tierOffset / 2U);
    if (halfW > cols / 2U - 2U) {
      halfW = cols / 2U - 2U;
    }
    uint32_t leftX = centerX > halfW ? centerX - halfW : 0U;
    uint32_t rightX = centerX + halfW < cols ? centerX + halfW : cols - 1U;

    for (uint32_t c = leftX; c <= rightX; ++c) {
      bool isEdge = (c == leftX || c == rightX);
      uint32_t glyph = (uint32_t)'*';
      if (c == leftX) {
        glyph = (uint32_t)'/';
      } else if (c == rightX) {
        glyph = (uint32_t)'\\';
      } else if (((i + c) % 3U) == 0U) {
        glyph = (uint32_t)'^';
      } else if (((i * 3U + c) % 5U) == 0U) {
        glyph = (uint32_t)'#';
      }

      uint8_t bgR = isEdge ? 14U : 18U;
      uint8_t bgG = isEdge ? 68U : 92U;
      uint8_t bgB = isEdge ? 28U : 36U;
      uint8_t fgR = isEdge ? 42U : 68U;
      uint8_t fgG = isEdge ? 155U : 195U;
      uint8_t fgB = isEdge ? 62U : 85U;
      uint16_t flags = 0U;

      /* Deterministic light placement inside foliage */
      uint32_t lh = (i * 31U + (c - leftX) * 17U);
      if (!isEdge && (lh % 7U) == 0U) {
        uint32_t lightIdx = totalLights++;
        bool lit = true;
        uint32_t colorIdx = (lightIdx + st->frame / 10U) % 6U;
        if (st->lightMode == LIGHT_WAVE) {
          uint32_t band = (st->frame / 4U) % (foliageH + 2U);
          uint32_t dist = i > band ? i - band : band - i;
          lit = (dist <= 2U) || (((lightIdx + st->frame / 12U) % 3U) == 0U);
        } else if (st->lightMode == LIGHT_ALTERNATE) {
          lit = ((lightIdx + (st->frame / 8U)) % 2U) == 0U;
          colorIdx = lightIdx % 6U;
        } else if (st->lightMode == LIGHT_SPARKLE) {
          uint32_t sh = ((lightIdx + 1U) * 2654435761U) ^ (st->frame / 4U);
          lit = (sh % 3U) != 0U;
          colorIdx = (sh >> 3) % 6U;
        } else {
          lit = true;
          colorIdx = lightIdx % 6U;
        }

        if (lit) {
          ++litLights;
          glyph = 0x25CFU; /* ● */
          fgR = LIGHT_RGB[colorIdx][0];
          fgG = LIGHT_RGB[colorIdx][1];
          fgB = LIGHT_RGB[colorIdx][2];
          flags = MODULE_NS(Text, Attribute, BOLD);
        } else {
          glyph = (uint32_t)'o';
          fgR = 45U;
          fgG = 95U;
          fgB = 55U;
        }
      }

      (void)MODULE_FUNC(Graphics, Canvas, Set)(
          canvas, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = c, .row = r},
          glyph, MakeStyle(fgR, fgG, fgB, bgR, bgG, bgB, flags));
    }
  }

  st->lastLitCount = litLights;
  st->lastTotalLights = totalLights;

  /* Trunk */
  for (uint32_t t = 0U; t < trunkH; ++t) {
    uint32_t r = groundStart - trunkH + t;
    for (int32_t dx = -1; dx <= 1; ++dx) {
      int32_t cx = (int32_t)centerX + dx;
      if (cx >= 0 && cx < (int32_t)cols) {
        (void)MODULE_FUNC(Graphics, Canvas, Set)(
            canvas,
            (MODULE_TYPED(Tuple, Dual, UInt32)){.col = (uint32_t)cx, .row = r},
            (uint32_t)'|', MakeStyle(145U, 95U, 50U, 92U, 54U, 24U, 0U));
      }
    }
  }

  /* Gift boxes beside the trunk */
  if (centerX >= 6U && centerX + 6U < cols && groundStart >= 2U) {
    uint32_t gr = groundStart - 1U;
    (void)MODULE_FUNC(Graphics, Canvas, PrintStyledAt)(
        canvas,
        (MODULE_TYPED(Tuple, Dual, UInt32)){.col = centerX - 5U, .row = gr},
        MakeStyle(255U, 230U, 90U, 195U, 30U, 45U,
                  MODULE_NS(Text, Attribute, BOLD)),
        "[+]");
    (void)MODULE_FUNC(Graphics, Canvas, PrintStyledAt)(
        canvas,
        (MODULE_TYPED(Tuple, Dual, UInt32)){.col = centerX + 3U, .row = gr},
        MakeStyle(255U, 255U, 255U, 35U, 115U, 210U,
                  MODULE_NS(Text, Attribute, BOLD)),
        "[+]");
  }

  /* 3b. Accumulated Snowdrift (▁..█) */
  uint32_t pileCols = cols < MAX_SNOW_COLS ? cols : MAX_SNOW_COLS;
  for (uint32_t c = 0U; c < pileCols; ++c) {
    uint8_t units = st->snowPile[c];
    if (units == 0U) {
      continue;
    }
    uint32_t fullRows = (uint32_t)(units / 8U);
    uint32_t rem = (uint32_t)(units % 8U);
    for (uint32_t k = 0U; k < fullRows; ++k) {
      if (groundStart < k + 1U) {
        break;
      }
      uint32_t r = groundStart - 1U - k;
      if (r <= 3U) {
        break;
      }
      (void)MODULE_FUNC(Graphics, Canvas, Set)(
          canvas, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = c, .row = r},
          (uint32_t)' ', MakeStyle(232U, 242U, 255U, 232U, 242U, 255U, 0U));
    }
    if (rem > 0U && groundStart >= fullRows + 1U) {
      uint32_t r = groundStart - 1U - fullRows;
      if (r > 3U) {
        uint32_t existingCp = (uint32_t)' ';
        MODULE_TYPE(Text, Attribute, Cell) existingAttr = {0};
        (void)MODULE_FUNC(Graphics, Canvas, Get)(
            canvas, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = c, .row = r},
            &existingCp, &existingAttr);
        existingAttr.foreground =
            MODULE_FUNC(Text, Attribute, Color, RGB)(232U, 242U, 255U);
        existingAttr.flags &=
            (uint16_t)~MODULE_NS(Text, Attribute, DEFAULT_FOREGROUND);
        (void)MODULE_FUNC(Graphics, Canvas, Set)(
            canvas, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = c, .row = r},
            0x2580U + rem, existingAttr);
      }
    }
  }

  /* 4. Snowflakes */
  for (uint32_t i = 0U; i < st->activeSnow; ++i) {
    const Snowflake *f = &st->flakes[i];
    int32_t fx = (int32_t)f->x;
    int32_t fy = (int32_t)f->y;
    if (fx < 0 || fx >= (int32_t)cols || fy < 0 ||
        fy >= (int32_t)groundStart) {
      continue;
    }

    uint32_t existingCp = (uint32_t)' ';
    MODULE_TYPE(Text, Attribute, Cell) existingAttr = {0};
    (void)MODULE_FUNC(Graphics, Canvas, Get)(
        canvas,
        (MODULE_TYPED(Tuple, Dual, UInt32)){.col = (uint32_t)fx,
                                            .row = (uint32_t)fy},
        &existingCp, &existingAttr);

    uint32_t glyph = (uint32_t)'*';
    uint8_t bright = 255U;
    if (f->layer == 0U) {
      glyph = (uint32_t)'.';
      bright = 185U;
    } else if (f->layer == 1U) {
      glyph = 0x00B7U;
      bright = 225U;
    } else {
      glyph = 0x2744U; /* ❄ */
      bright = 255U;
    }

    existingAttr.foreground =
        MODULE_FUNC(Text, Attribute, Color, RGB)(bright, bright, 255U);
    existingAttr.flags &=
        (uint16_t)~MODULE_NS(Text, Attribute, DEFAULT_FOREGROUND);
    if (f->layer == 2U) {
      existingAttr.flags |= MODULE_NS(Text, Attribute, BOLD);
    }
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        canvas,
        (MODULE_TYPED(Tuple, Dual, UInt32)){.col = (uint32_t)fx,
                                            .row = (uint32_t)fy},
        glyph, existingAttr);
  }

  /* 5. Debug Overlay (top-left) */
  if (st->showDebug && cols >= 40U && rows >= 8U) {
    uint32_t boxW = cols > 74U ? 72U : cols - 2U;
    MODULE_TYPE(Text, Attribute, Cell) dbgBg = MakeStyle(
        220U, 238U, 255U, 10U, 16U, 34U, 0U);
    MODULE_TYPE(Text, Attribute, Cell) dbgHdr = MakeStyle(
        255U, 215U, 95U, 10U, 16U, 34U, MODULE_NS(Text, Attribute, BOLD));

    (void)MODULE_FUNC(Graphics, Canvas, FillRegion)(
        canvas,
        (MODULE_TYPED(Tuple, Quad, UInt32)){
            .left = 1U, .top = 0U, .right = boxW, .bottom = 2U},
        (uint32_t)' ', dbgBg);

    (void)MODULE_FUNC(Graphics, Canvas, PrintStyledAt)(
        canvas, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 2U, .row = 0U},
        dbgHdr, "CHRISTMAS DEBUG | Term:%ux%u | FPS:%u | Frame:%u | %s",
        (unsigned)cols, (unsigned)rows, (unsigned)st->fps, (unsigned)st->frame,
        ColorDepthName(st->colorDepth));

    (void)MODULE_FUNC(Graphics, Canvas, PrintStyledAt)(
        canvas, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 2U, .row = 1U},
        dbgBg,
        "Snow:%u/%u | Pile:%u/%u | Wind:%+d | Lights:%s (%u/%u) | Bliz:%s",
        (unsigned)st->activeSnow, (unsigned)MAX_SNOWFLAKES,
        (unsigned)st->maxPileUnits, (unsigned)MAX_PILE_UNITS, (int)st->wind,
        LIGHT_MODE_NAMES[(int)st->lightMode % LIGHT_MODE_COUNT],
        (unsigned)st->lastLitCount, (unsigned)st->lastTotalLights,
        st->blizzard ? "ON" : "OFF");

    (void)MODULE_FUNC(Graphics, Canvas, PrintStyledAt)(
        canvas, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 2U, .row = 2U},
        dbgBg, "Input: Key=%s | Clicks=%u @ (%u,%u) | Resizes=%u",
        st->lastKeyName, (unsigned)st->clickCount, (unsigned)st->lastClickCol,
        (unsigned)st->lastClickRow, (unsigned)st->resizeCount);
  }

  /* 6. Bottom Controls Bar */
  MODULE_TYPE(Text, Attribute, Cell) hudStyle = MakeStyle(
      245U, 248U, 255U, 18U, 24U, 42U, MODULE_NS(Text, Attribute, BOLD));
  (void)MODULE_FUNC(Graphics, Canvas, FillRegion)(
      canvas,
      (MODULE_TYPED(Tuple, Quad, UInt32)){
          .left = 0U, .top = hudRow, .right = cols - 1U, .bottom = hudRow},
      (uint32_t)' ', hudStyle);
  (void)MODULE_FUNC(Graphics, Canvas, PrintStyledAt)(
      canvas, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 1U, .row = hudRow},
      hudStyle,
      "[Click/Space/+: +Snow] [-: -Snow] [R: ClearPile] [Arrows/WASD: Wind] "
      "[L: Lights] [B: Blizzard] [H: Debug] [1-4: Color] [Q/Esc: Quit]");
}

static OPSTATUS DemoSinkCallback(const char *data, size_t length,
                                 void *context) {
  size_t *total = (size_t *)context;
  (void)data;
  *total += length;
  return STATUS_CONST(SUCCESS);
}

static int RunDemo(void) {
  size_t totalBytes = 0U;
  MODULE_DELEGATE(Text, WriterSink) sink =
      NS_JOIN(MODULE_DELEGATE_FUNC(Text, WriterSink), Bind)(DemoSinkCallback,
                                                            &totalBytes);
  MODULE_TYPE(Graphics, TerminalCapabilities) caps = {
      .interactive = true,
      .ansi = true,
      .unicode = true,
      .mouse = true,
      .colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR),
  };

  MODULE_TYPE(Graphics, Terminal) term = {0};
  if (MODULE_FUNC(Graphics, Terminal, CreateWithSink)(&term, sink, caps) !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }

  ChristmasState st = {
      .activeSnow = INITIAL_SNOWFLAKES,
      .rng = 0xC4157A5U,
      .wind = 0,
      .lightMode = LIGHT_WAVE,
      .blizzard = false,
      .showDebug = true,
      .running = true,
      .colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR),
      .term = &term,
  };
  snprintf(st.lastKeyName, sizeof(st.lastKeyName), "NONE");
  for (uint32_t i = 0U; i < st.activeSnow; ++i) {
    InitSnowflake(&st.flakes[i], &st.rng, 80U, 24U, true);
  }

  (void)MODULE_FUNC(Graphics, Terminal, OnEvent_Subscribe)(
      &term, DELEGATE_FUNC(Graphics_Terminal_OnEvent_Bind)(OnChristmasEvent, &st));

  MODULE_TYPE(Graphics, Canvas) canvas = {0};
  if (MODULE_FUNC(Graphics, Canvas, Create)(
          &canvas,
          (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 80U, .row = 24U}) !=
      STATUS_CONST(SUCCESS)) {
    (void)MODULE_FUNC(Graphics, Terminal, Destroy)(&term);
    return 1;
  }

  /* Feed space (+snow), 'l' (cycle lights), and SGR left-click at (40, 10) */
  const char inputSeq[] = " l\x1b[<0;40;10M";
  (void)MODULE_FUNC(Graphics, Terminal, Event_Feed)(&term, inputSeq,
                                                    sizeof(inputSeq) - 1U);

  for (int i = 0; i < 24 && st.running; ++i) {
    (void)MODULE_FUNC(Graphics, Terminal, Event_Dispatch)(&term);
    StepChristmas(&st, 80U, 24U);
    RenderChristmas(&st, &canvas);
    (void)MODULE_FUNC(Graphics, Terminal, PresentCanvas)(&term, &canvas);
  }

  (void)MODULE_FUNC(Graphics, Canvas, Destroy)(&canvas);
  (void)MODULE_FUNC(Graphics, Terminal, Destroy)(&term);

  printf("Christmas animation demo OK (bytes=%zu, snow=%u, pile=%u, clicks=%u, "
         "lights=%s)\n",
         totalBytes, (unsigned)st.activeSnow, (unsigned)st.maxPileUnits,
         (unsigned)st.clickCount,
         LIGHT_MODE_NAMES[(int)st.lightMode % LIGHT_MODE_COUNT]);

  return (totalBytes > 0U && st.activeSnow > INITIAL_SNOWFLAKES &&
          st.totalLanded > 0U && st.maxPileUnits > 0U &&
          st.clickCount > 0U && st.lightMode != LIGHT_WAVE)
             ? 0
             : 1;
}

int main(int argc, char **argv) {
  for (int i = 1; i < argc; ++i) {
    if (strcmp(argv[i], "--demo") == 0) {
      return RunDemo();
    }
  }

  MODULE_TYPE(Graphics, Terminal) *term =
      MODULE_FUNC(Graphics, Console, Standard)();
  MODULE_TYPE(Graphics, TerminalCapabilities) caps = {0};
  (void)MODULE_FUNC(Graphics, Terminal, GetCapabilities)(term, &caps);
  if (!caps.interactive) {
    return RunDemo();
  }

  ChristmasState st = {
      .activeSnow = INITIAL_SNOWFLAKES,
      .rng = 0xC4157A5U,
      .wind = 0,
      .lightMode = LIGHT_WAVE,
      .blizzard = false,
      .showDebug = true,
      .running = true,
      .colorDepth = caps.colorDepth,
      .term = term,
  };
  snprintf(st.lastKeyName, sizeof(st.lastKeyName), "NONE");

  (void)MODULE_FUNC(Graphics, Terminal, SetTitle)(
      term, "Cosmeron Christmas — Fullscreen Terminal Animation");
  (void)MODULE_FUNC(Graphics, Terminal, EnterAlternateScreen)(term);
  (void)MODULE_FUNC(Graphics, Terminal, EnterRawMode)(term);
  (void)MODULE_FUNC(Graphics, Terminal, Cursor_Hide)(term);
  (void)MODULE_FUNC(Graphics, Terminal, Event_EnableMouse)(term, true);
  (void)MODULE_FUNC(Graphics, Terminal, Event_EnableResizeSignal)(term, true);
  (void)MODULE_FUNC(Graphics, Terminal, OnEvent_Subscribe)(
      term, DELEGATE_FUNC(Graphics_Terminal_OnEvent_Bind)(OnChristmasEvent, &st));

  MODULE_TYPED(Tuple, Dual, UInt16) initSz = {0};
  (void)MODULE_FUNC(Graphics, Terminal, GetSize)(term, &initSz);
  if (initSz.col < MIN_TERM_COLS) {
    initSz.col = MIN_TERM_COLS;
  }
  if (initSz.row < MIN_TERM_ROWS) {
    initSz.row = MIN_TERM_ROWS;
  }
  for (uint32_t i = 0U; i < st.activeSnow; ++i) {
    InitSnowflake(&st.flakes[i], &st.rng, initSz.col, initSz.row, true);
  }

  MODULE_TYPE(Graphics, Canvas) canvas = {0};

  while (st.running) {
    (void)MODULE_FUNC(Graphics, Terminal, Event_Dispatch)(term);

    MODULE_TYPED(Tuple, Dual, UInt16) sz = {0};
    (void)MODULE_FUNC(Graphics, Terminal, GetSize)(term, &sz);
    if (sz.col < MIN_TERM_COLS) {
      sz.col = MIN_TERM_COLS;
    }
    if (sz.row < MIN_TERM_ROWS) {
      sz.row = MIN_TERM_ROWS;
    }

    if (!MODULE_FUNC(Graphics, Canvas, IsValid)(&canvas) ||
        canvas.size.col != sz.col || canvas.size.row != sz.row) {
      (void)MODULE_FUNC(Graphics, Canvas, Create)(
          &canvas,
          (MODULE_TYPED(Tuple, Dual, UInt32)){.col = sz.col, .row = sz.row});
    }

    StepChristmas(&st, sz.col, sz.row);
    RenderChristmas(&st, &canvas);
    (void)MODULE_FUNC(Graphics, Terminal, PresentCanvas)(term, &canvas);

    FrameSleepMs(33U);
  }

  (void)MODULE_FUNC(Graphics, Canvas, Destroy)(&canvas);
  (void)MODULE_FUNC(Graphics, Console, Restore)();
  return 0;
}
