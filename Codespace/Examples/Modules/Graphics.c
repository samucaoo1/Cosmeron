#include "../../Cosmeron/Modules/Graphics/Graphics.h"
#include "../../Cosmeron/Modules/Graphics/Terminal/InputBridge.h"
#include "../../Cosmeron/Modules/Text/Format/Format.h"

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

static uint32_t NextRng(uint32_t *state) {
  *state = (*state * 1664525U) + 1013904223U;
  return *state;
}

static MODULE_TYPE(Text, Attribute, Cell)
MakeStyle(uint8_t fgR, uint8_t fgG, uint8_t fgB, uint8_t bgR, uint8_t bgG,
          uint8_t bgB, uint16_t flags, bool defaultBg) {
  MODULE_TYPE(Text, Attribute, Cell) s = MODULE_FUNC(Text, Attribute, Default)();
  s.foreground = MODULE_FUNC(Text, Attribute, Color, RGB)(fgR, fgG, fgB);
  s.flags &= (uint16_t)~MODULE_NS(Text, Attribute, DEFAULT_FOREGROUND);
  if (!defaultBg) {
    s.background = MODULE_FUNC(Text, Attribute, Color, RGB)(bgR, bgG, bgB);
    s.flags &= (uint16_t)~MODULE_NS(Text, Attribute, DEFAULT_BACKGROUND);
  }
  s.flags |= flags;
  return s;
}

enum {
  STAR_COUNT = 40,
  BULLET_COUNT = 16,
  METEOR_COUNT = 16,
  SPARK_COUNT = 24
};

typedef struct Star {
  uint16_t x;
  uint16_t y;
  uint8_t layer;
} Star;

typedef struct Bullet {
  bool active;
  uint16_t x;
  uint16_t y;
} Bullet;

typedef struct Meteor {
  bool active;
  uint16_t x;
  uint16_t y;
  uint8_t speed;
  uint8_t kind;
} Meteor;

typedef struct Spark {
  bool active;
  uint16_t x;
  uint16_t y;
  uint8_t ttl;
} Spark;

typedef struct ArcadeState {
  MODULE_TYPE(Graphics, Terminal) *term;
  MODULE_TYPE(Input, EventQueue) inputQueue;
  char pilot[32];
  uint32_t rng;
  uint32_t tick;
  uint32_t score;
  uint32_t wave;
  uint8_t lives;
  bool running;
  bool paused;
  bool focused;
  bool resized;
  MODULE_TYPED(Tuple, Dual, UInt16) termSize;
  uint16_t arenaW;
  uint16_t arenaH;
  uint16_t shipX;
  uint16_t shipY;
  uint32_t fireCooldown;
  MODULE_ENUM(Graphics, TerminalColorDepth) colorDepth;
  char lastEventLabel[48];
  Star stars[STAR_COUNT];
  Bullet bullets[BULLET_COUNT];
  Meteor meteors[METEOR_COUNT];
  Spark sparks[SPARK_COUNT];
} ArcadeState;

static OPSTATUS DemoSinkCallback(const char *data, size_t length,
                                 void *context) {
  size_t *totalBytes = (size_t *)context;
  (void)data;
  *totalBytes += length;
  return STATUS_CONST(SUCCESS);
}

static void SpawnSpark(ArcadeState *st, uint16_t x, uint16_t y) {
  for (size_t i = 0U; i < SPARK_COUNT; ++i) {
    if (!st->sparks[i].active) {
      st->sparks[i].active = true;
      st->sparks[i].x = x;
      st->sparks[i].y = y;
      st->sparks[i].ttl = 6U;
      break;
    }
  }
}

static void FireBullet(ArcadeState *st) {
  if (st->fireCooldown > 0U || st->shipY <= 1U) {
    return;
  }
  for (size_t i = 0U; i < BULLET_COUNT; ++i) {
    if (!st->bullets[i].active) {
      st->bullets[i].active = true;
      st->bullets[i].x = st->shipX;
      st->bullets[i].y = (uint16_t)(st->shipY - 1U);
      st->fireCooldown = 2U;
      break;
    }
  }
}

static void OnArcadeEvent(const MODULE_TYPE(Graphics, TerminalEvent) *ev,
                          void *ctx) {
  ArcadeState *st = (ArcadeState *)ctx;
  (void)MODULE_FUNC(Graphics, TerminalInputBridge, ForwardEvent)(
      ev, &st->inputQueue);

  if (ev->kind == MODULE_CONST(Graphics, TerminalEventKind, FOCUS_LOST)) {
    st->focused = false;
    st->paused = true;
    snprintf(st->lastEventLabel, sizeof(st->lastEventLabel), "FOCUS_LOST");
  } else if (ev->kind ==
             MODULE_CONST(Graphics, TerminalEventKind, FOCUS_GAINED)) {
    st->focused = true;
    st->paused = false;
    snprintf(st->lastEventLabel, sizeof(st->lastEventLabel), "FOCUS_GAINED");
  } else if (ev->kind ==
             MODULE_CONST(Graphics, TerminalEventKind, POINTER_MOVE)) {
    if (ev->position.y >= 3U && ev->position.y < 3U + st->arenaH - 1U &&
        ev->position.x >= 2U && ev->position.x + 2U < st->arenaW) {
      st->shipX = ev->position.x;
      snprintf(st->lastEventLabel, sizeof(st->lastEventLabel),
               "MOUSE_MOVE (%u,%u)", ev->position.x, ev->position.y);
    }
  } else if (ev->kind ==
                 MODULE_CONST(Graphics, TerminalEventKind, POINTER_BUTTON) &&
             ev->pressed) {
    if (ev->position.x >= 2U && ev->position.x + 2U < st->arenaW) {
      st->shipX = ev->position.x;
    }
    FireBullet(st);
    snprintf(st->lastEventLabel, sizeof(st->lastEventLabel),
             "MOUSE_CLICK (%u,%u)", ev->position.x, ev->position.y);
  }
}

static void OnArcadeKey(uint32_t key, uint8_t modifiers, void *ctx) {
  ArcadeState *st = (ArcadeState *)ctx;
  MODULE_ENUM(Input, Key) mapped =
      MODULE_FUNC(Graphics, TerminalInputBridge, MapKey)(key);
  (void)modifiers;

  snprintf(st->lastEventLabel, sizeof(st->lastEventLabel),
           "KEY 0x%X -> Input(%u)", (unsigned)key, (unsigned)mapped);

  if (key == (uint32_t)'q' || key == (uint32_t)'Q' ||
      key == MODULE_CONST(Graphics, TerminalKey, ESCAPE)) {
    st->running = false;
    return;
  }
  if (key == (uint32_t)'p' || key == (uint32_t)'P') {
    st->paused = !st->paused;
    return;
  }
  if (key == (uint32_t)'1') {
    st->colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR);
    (void)MODULE_FUNC(Graphics, Terminal, SetColorDepth)(st->term,
                                                         st->colorDepth);
    MODULE_FUNC(Graphics, Terminal, Invalidate)(st->term);
    return;
  }
  if (key == (uint32_t)'2') {
    st->colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, ANSI256);
    (void)MODULE_FUNC(Graphics, Terminal, SetColorDepth)(st->term,
                                                         st->colorDepth);
    MODULE_FUNC(Graphics, Terminal, Invalidate)(st->term);
    return;
  }
  if (key == (uint32_t)'3') {
    st->colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, ANSI16);
    (void)MODULE_FUNC(Graphics, Terminal, SetColorDepth)(st->term,
                                                         st->colorDepth);
    MODULE_FUNC(Graphics, Terminal, Invalidate)(st->term);
    return;
  }
  if (key == (uint32_t)'4') {
    st->colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, NONE);
    (void)MODULE_FUNC(Graphics, Terminal, SetColorDepth)(st->term,
                                                         st->colorDepth);
    MODULE_FUNC(Graphics, Terminal, Invalidate)(st->term);
    return;
  }

  if (st->paused) {
    return;
  }

  if (key == MODULE_CONST(Graphics, TerminalKey, LEFT) || key == (uint32_t)'a' ||
      key == (uint32_t)'A') {
    if (st->shipX > 2U) {
      --st->shipX;
    }
  } else if (key == MODULE_CONST(Graphics, TerminalKey, RIGHT) ||
             key == (uint32_t)'d' || key == (uint32_t)'D') {
    if (st->shipX + 3U < st->arenaW) {
      ++st->shipX;
    }
  } else if (key == MODULE_CONST(Graphics, TerminalKey, UP) ||
             key == (uint32_t)'w' || key == (uint32_t)'W') {
    if (st->shipY > 2U) {
      --st->shipY;
    }
  } else if (key == MODULE_CONST(Graphics, TerminalKey, DOWN) ||
             key == (uint32_t)'s' || key == (uint32_t)'S') {
    if (st->shipY + 2U < st->arenaH) {
      ++st->shipY;
    }
  } else if (key == (uint32_t)' ' ||
             key == MODULE_CONST(Graphics, TerminalKey, ENTER)) {
    FireBullet(st);
  }
}

static void OnArcadeResize(MODULE_TYPED(Tuple, Dual, UInt16) size, void *ctx) {
  ArcadeState *st = (ArcadeState *)ctx;
  st->termSize = size;
  st->resized = true;
  snprintf(st->lastEventLabel, sizeof(st->lastEventLabel), "RESIZE %ux%u",
           size.col, size.row);
}

static void InitStars(ArcadeState *st) {
  for (size_t i = 0U; i < STAR_COUNT; ++i) {
    st->stars[i].x =
        (uint16_t)(1U + (NextRng(&st->rng) % (st->arenaW - 2U)));
    st->stars[i].y =
        (uint16_t)(1U + (NextRng(&st->rng) % (st->arenaH - 2U)));
    st->stars[i].layer = (uint8_t)(NextRng(&st->rng) % 3U);
  }
}

static void StepSimulation(ArcadeState *st) {
  if (st->paused) {
    return;
  }
  ++st->tick;
  if (st->fireCooldown > 0U) {
    --st->fireCooldown;
  }
  st->wave = 1U + (st->score / 150U);

  /* Parallax stars */
  for (size_t i = 0U; i < STAR_COUNT; ++i) {
    if ((st->tick % (uint32_t)(st->stars[i].layer + 1U)) == 0U) {
      ++st->stars[i].y;
      if (st->stars[i].y + 1U >= st->arenaH) {
        st->stars[i].y = 1U;
        st->stars[i].x =
            (uint16_t)(1U + (NextRng(&st->rng) % (st->arenaW - 2U)));
      }
    }
  }

  /* Bullets */
  for (size_t i = 0U; i < BULLET_COUNT; ++i) {
    if (!st->bullets[i].active) {
      continue;
    }
    if (st->bullets[i].y <= 1U) {
      st->bullets[i].active = false;
    } else {
      --st->bullets[i].y;
    }
  }

  /* Spawn meteors */
  if ((st->tick % (st->wave > 4U ? 3U : 6U - st->wave)) == 0U) {
    for (size_t i = 0U; i < METEOR_COUNT; ++i) {
      if (!st->meteors[i].active) {
        st->meteors[i].active = true;
        st->meteors[i].x =
            (uint16_t)(2U + (NextRng(&st->rng) % (st->arenaW - 4U)));
        st->meteors[i].y = 1U;
        st->meteors[i].speed = (uint8_t)(1U + (NextRng(&st->rng) % 2U));
        st->meteors[i].kind = (uint8_t)(NextRng(&st->rng) % 3U);
        break;
      }
    }
  }

  /* Update meteors + collisions */
  for (size_t i = 0U; i < METEOR_COUNT; ++i) {
    if (!st->meteors[i].active) {
      continue;
    }
    if ((st->tick % st->meteors[i].speed) == 0U) {
      ++st->meteors[i].y;
    }
    if (st->meteors[i].y + 1U >= st->arenaH) {
      st->meteors[i].active = false;
      continue;
    }

    for (size_t b = 0U; b < BULLET_COUNT; ++b) {
      if (!st->bullets[b].active) {
        continue;
      }
      if (st->bullets[b].x == st->meteors[i].x &&
          (st->bullets[b].y == st->meteors[i].y ||
           st->bullets[b].y + 1U == st->meteors[i].y)) {
        st->bullets[b].active = false;
        st->meteors[i].active = false;
        st->score += 25U;
        SpawnSpark(st, st->meteors[i].x, st->meteors[i].y);
        break;
      }
    }

    if (st->meteors[i].active && st->meteors[i].y == st->shipY &&
        st->meteors[i].x + 1U >= st->shipX &&
        st->meteors[i].x <= st->shipX + 1U) {
      st->meteors[i].active = false;
      SpawnSpark(st, st->shipX, st->shipY);
      if (st->lives > 1U) {
        --st->lives;
      } else {
        st->lives = 3U;
        st->score = 0U;
        st->wave = 1U;
      }
    }
  }

  /* Sparks */
  for (size_t i = 0U; i < SPARK_COUNT; ++i) {
    if (st->sparks[i].active) {
      if (st->sparks[i].ttl > 1U) {
        --st->sparks[i].ttl;
      } else {
        st->sparks[i].active = false;
      }
    }
  }
}

static const char *ColorDepthLabel(MODULE_ENUM(Graphics, TerminalColorDepth) d) {
  switch (d) {
  case MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR):
    return "TrueColor";
  case MODULE_CONST(Graphics, TerminalColorDepth, ANSI256):
    return "ANSI-256";
  case MODULE_CONST(Graphics, TerminalColorDepth, ANSI16):
    return "ANSI-16";
  default:
    return "Mono";
  }
}

static void DrawBox(MODULE_TYPE(Graphics, Canvas) *cv,
                    MODULE_TYPE(Text, Attribute, Cell) borderStyle) {
  MODULE_TYPED(Tuple, Dual, UInt16) sz = {0};
  (void)MODULE_FUNC(Graphics, Canvas, GetSize)(cv, &sz);
  if (sz.col < 2U || sz.row < 2U) {
    return;
  }
  for (uint16_t x = 1U; x + 1U < sz.col; ++x) {
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        cv, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = x, .row = 0U}, 0x2500U,
        borderStyle);
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        cv,
        (MODULE_TYPED(Tuple, Dual, UInt16)){.col = x,
                                            .row = (uint16_t)(sz.row - 1U)},
        0x2500U, borderStyle);
  }
  for (uint16_t y = 1U; y + 1U < sz.row; ++y) {
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        cv, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 0U, .row = y}, 0x2502U,
        borderStyle);
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        cv,
        (MODULE_TYPED(Tuple, Dual, UInt16)){.col = (uint16_t)(sz.col - 1U),
                                            .row = y},
        0x2502U, borderStyle);
  }
  (void)MODULE_FUNC(Graphics, Canvas, Set)(
      cv, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 0U, .row = 0U}, 0x256DU,
      borderStyle);
  (void)MODULE_FUNC(Graphics, Canvas, Set)(
      cv,
      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = (uint16_t)(sz.col - 1U),
                                          .row = 0U},
      0x256EU, borderStyle);
  (void)MODULE_FUNC(Graphics, Canvas, Set)(
      cv,
      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 0U,
                                          .row = (uint16_t)(sz.row - 1U)},
      0x2570U, borderStyle);
  (void)MODULE_FUNC(Graphics, Canvas, Set)(
      cv,
      (MODULE_TYPED(Tuple, Dual, UInt16)){.col = (uint16_t)(sz.col - 1U),
                                          .row = (uint16_t)(sz.row - 1U)},
      0x256FU, borderStyle);
}

static void RenderFrame(ArcadeState *st, MODULE_TYPE(Graphics, Canvas) *root,
                        MODULE_TYPE(Graphics, Canvas) *hudView,
                        MODULE_TYPE(Graphics, Canvas) *arenaView,
                        MODULE_TYPE(Graphics, Canvas) *statusView,
                        MODULE_TYPE(Graphics, Canvas) *shipSprite) {
  MODULE_TYPE(Text, Attribute, Cell) bgStyle =
      MakeStyle(220U, 230U, 245U, 10U, 14U, 26U, 0U, false);
  MODULE_TYPE(Text, Attribute, Cell) hudBg =
      MakeStyle(240U, 245U, 255U, 22U, 30U, 58U,
                MODULE_NS(Text, Attribute, BOLD), false);
  MODULE_TYPE(Text, Attribute, Cell) borderStyle =
      MakeStyle(80U, 190U, 255U, 10U, 14U, 26U, 0U, false);
  MODULE_TYPE(Text, Attribute, Cell) statusBg =
      MakeStyle(170U, 185U, 210U, 16U, 20U, 36U, 0U, false);

  (void)MODULE_FUNC(Graphics, Canvas, Fill)(root, (uint32_t)' ', bgStyle);

  /* 1. HUD View (formatted via Text_Format_To + Canvas_AsWriter) */
  (void)MODULE_FUNC(Graphics, Canvas, Fill)(hudView, (uint32_t)' ', hudBg);
  (void)MODULE_FUNC(Graphics, Canvas, Style_Set)(hudView, hudBg);
  (void)MODULE_FUNC(Graphics, Canvas, Cursor_SetPosition)(
      hudView, (MODULE_TYPED(Tuple, Dual, UInt16)){.x = 2U, .y = 1U});
  {
    MODULE_TYPE(Text, Writer) w =
        MODULE_FUNC(Graphics, Canvas, AsWriter)(hudView);
    (void)MODULE_FUNC(Text, Format, To)(
        &w,
        "COSMERON MAGNETAR | Pilot: %s | Score: %u | Wave: %u | Lives: %u | "
        "Color: %s%s",
        st->pilot, st->score, st->wave, (unsigned)st->lives,
        ColorDepthLabel(st->colorDepth), st->paused ? " [PAUSED]" : "");
  }

  /* 2. Arena View */
  DrawBox(arenaView, borderStyle);
  for (size_t i = 0U; i < STAR_COUNT; ++i) {
    uint8_t shade = (uint8_t)(210U - st->stars[i].layer * 55U);
    uint32_t glyph = st->stars[i].layer == 0U ? (uint32_t)'.'
                     : (st->stars[i].layer == 1U ? 0x00B7U : 0x2219U);
    MODULE_TYPE(Text, Attribute, Cell) starStyle =
        MakeStyle(shade, shade, 255U, 10U, 14U, 26U, 0U, false);
    if (st->stars[i].x > 0U && st->stars[i].x + 1U < st->arenaW &&
        st->stars[i].y > 0U && st->stars[i].y + 1U < st->arenaH) {
      (void)MODULE_FUNC(Graphics, Canvas, Set)(
          arenaView,
          (MODULE_TYPED(Tuple, Dual, UInt16)){.col = st->stars[i].x,
                                              .row = st->stars[i].y},
          glyph, starStyle);
    }
  }

  for (size_t i = 0U; i < BULLET_COUNT; ++i) {
    if (st->bullets[i].active && st->bullets[i].x > 0U &&
        st->bullets[i].x + 1U < st->arenaW && st->bullets[i].y > 0U &&
        st->bullets[i].y + 1U < st->arenaH) {
      MODULE_TYPE(Text, Attribute, Cell) bStyle =
          MakeStyle(110U, 255U, 180U, 10U, 14U, 26U,
                    MODULE_NS(Text, Attribute, BOLD), false);
      (void)MODULE_FUNC(Graphics, Canvas, Set)(
          arenaView,
          (MODULE_TYPED(Tuple, Dual, UInt16)){.col = st->bullets[i].x,
                                              .row = st->bullets[i].y},
          0x2503U, bStyle);
    }
  }

  for (size_t i = 0U; i < METEOR_COUNT; ++i) {
    if (st->meteors[i].active && st->meteors[i].x > 0U &&
        st->meteors[i].x + 1U < st->arenaW && st->meteors[i].y > 0U &&
        st->meteors[i].y + 1U < st->arenaH) {
      uint32_t mGlyph = st->meteors[i].kind == 0U
                            ? 0x25C6U
                            : (st->meteors[i].kind == 1U ? 0x2736U : (uint32_t)'*');
      MODULE_TYPE(Text, Attribute, Cell) mStyle =
          MakeStyle(255U, (uint8_t)(110U + st->meteors[i].kind * 45U), 60U,
                    10U, 14U, 26U, MODULE_NS(Text, Attribute, BOLD), false);
      (void)MODULE_FUNC(Graphics, Canvas, Set)(
          arenaView,
          (MODULE_TYPED(Tuple, Dual, UInt16)){.col = st->meteors[i].x,
                                              .row = st->meteors[i].y},
          mGlyph, mStyle);
    }
  }

  for (size_t i = 0U; i < SPARK_COUNT; ++i) {
    if (st->sparks[i].active && st->sparks[i].x > 0U &&
        st->sparks[i].x + 1U < st->arenaW && st->sparks[i].y > 0U &&
        st->sparks[i].y + 1U < st->arenaH) {
      MODULE_TYPE(Text, Attribute, Cell) sStyle =
          MakeStyle(255U, 230U, 90U, 10U, 14U, 26U,
                    MODULE_NS(Text, Attribute, BOLD), false);
      (void)MODULE_FUNC(Graphics, Canvas, Set)(
          arenaView,
          (MODULE_TYPED(Tuple, Dual, UInt16)){.col = st->sparks[i].x,
                                              .row = st->sparks[i].y},
          0x2726U, sStyle);
    }
  }

  /* Blit 3x1 ship sprite into arenaView */
  if (st->shipX >= 1U && st->shipX + 2U < st->arenaW && st->shipY >= 1U &&
      st->shipY + 1U < st->arenaH) {
    (void)MODULE_FUNC(Graphics, Canvas, Blit)(
        arenaView,
        (MODULE_TYPED(Tuple, Dual, UInt16)){.col = (uint16_t)(st->shipX - 1U),
                                            .row = st->shipY},
        shipSprite);
  }

  /* 3. Status View */
  (void)MODULE_FUNC(Graphics, Canvas, Fill)(statusView, (uint32_t)' ',
                                            statusBg);
  (void)MODULE_FUNC(Graphics, Canvas, PrintStyledAt)(
      statusView, (MODULE_TYPED(Tuple, Dual, UInt16)){.x = 2U, .y = 0U},
      statusBg,
      "Move: WASD/Arrows/Mouse | Fire: Space/Click | Color: 1-4 | Pause: P | "
      "Quit: Q/Esc");
  (void)MODULE_FUNC(Graphics, Canvas, PrintStyledAt)(
      statusView, (MODULE_TYPED(Tuple, Dual, UInt16)){.x = 2U, .y = 1U},
      statusBg, "Last Event: %-36s | Focus: %s", st->lastEventLabel,
      st->focused ? "ON" : "OFF");

  /* Present full root canvas via Terminal_PresentGrid (DEC 2026 batched diff) */
  (void)MODULE_FUNC(Graphics, Canvas, PresentTo)(root, st->term);
}

static void CreateLayoutViews(ArcadeState *st,
                              MODULE_TYPE(Graphics, Canvas) *root,
                              MODULE_TYPE(Graphics, Canvas) *hudView,
                              MODULE_TYPE(Graphics, Canvas) *arenaView,
                              MODULE_TYPE(Graphics, Canvas) *statusView) {
  uint16_t w = st->termSize.col < 40U ? 40U : st->termSize.col;
  uint16_t h = st->termSize.row < 12U ? 12U : st->termSize.row;
  st->arenaW = w;
  st->arenaH = (uint16_t)(h - 5U);

  if (!MODULE_FUNC(Graphics, Canvas, IsValid)(root)) {
    (void)MODULE_FUNC(Graphics, Canvas, Create)(
        root, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = w, .row = h});
  } else {
    (void)MODULE_FUNC(Graphics, Canvas, Resize)(
        root, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = w, .row = h});
  }

  (void)MODULE_FUNC(Graphics, Canvas, View)(
      root,
      (MODULE_TYPED(Tuple, Quad, UInt16)){
          .left = 0U, .top = 0U, .right = (uint16_t)(w - 1U), .bottom = 2U},
      hudView);
  (void)MODULE_FUNC(Graphics, Canvas, View)(
      root,
      (MODULE_TYPED(Tuple, Quad, UInt16)){.left = 0U,
                                          .top = 3U,
                                          .right = (uint16_t)(w - 1U),
                                          .bottom = (uint16_t)(h - 3U)},
      arenaView);
  (void)MODULE_FUNC(Graphics, Canvas, View)(
      root,
      (MODULE_TYPED(Tuple, Quad, UInt16)){.left = 0U,
                                          .top = (uint16_t)(h - 2U),
                                          .right = (uint16_t)(w - 1U),
                                          .bottom = (uint16_t)(h - 1U)},
      statusView);

  if (st->shipX >= (uint16_t)(st->arenaW - 2U)) {
    st->shipX = (uint16_t)(st->arenaW / 2U);
  }
  if (st->shipY >= (uint16_t)(st->arenaH - 1U)) {
    st->shipY = (uint16_t)(st->arenaH - 2U);
  }
}

static int RunDemoHeadless(void) {
  size_t sinkBytes = 0U;
  MODULE_DELEGATE(Text, WriterSink) delegate =
      NS_JOIN(MODULE_DELEGATE_FUNC(Text, WriterSink), Bind)(DemoSinkCallback,
                                                            &sinkBytes);
  MODULE_TYPE(Graphics, TerminalCapabilities) caps = {
      .interactive = true,
      .ansi = true,
      .unicode = true,
      .mouse = true,
      .colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR),
  };
  MODULE_TYPE(Graphics, Terminal) term = {0};
  if (MODULE_FUNC(Graphics, Terminal, CreateWithSink)(&term, delegate, caps) !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }

  ArcadeState st = {0};
  st.term = &term;
  MODULE_FUNC(Input, EventQueue, Reset)(&st.inputQueue);
  snprintf(st.pilot, sizeof(st.pilot), "Commander");
  st.rng = 0xC053E204U;
  st.lives = 3U;
  st.wave = 1U;
  st.running = true;
  st.focused = true;
  st.colorDepth = caps.colorDepth;
  st.termSize = (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 80U, .row = 24U};
  snprintf(st.lastEventLabel, sizeof(st.lastEventLabel), "Ready");

  (void)MODULE_FUNC(Graphics, Terminal, OnEvent_Subscribe)(
      &term, DELEGATE_FUNC(Graphics_Terminal_OnEvent_Bind)(OnArcadeEvent, &st));
  (void)MODULE_FUNC(Graphics, Terminal, OnKey_Subscribe)(
      &term, DELEGATE_FUNC(Graphics_Terminal_OnKey_Bind)(OnArcadeKey, &st));
  (void)MODULE_FUNC(Graphics, Terminal, OnResize_Subscribe)(
      &term,
      DELEGATE_FUNC(Graphics_Terminal_OnResize_Bind)(OnArcadeResize, &st));

  MODULE_TYPE(Graphics, Canvas) root = {0};
  MODULE_TYPE(Graphics, Canvas) hudView = {0};
  MODULE_TYPE(Graphics, Canvas) arenaView = {0};
  MODULE_TYPE(Graphics, Canvas) statusView = {0};
  MODULE_TYPE(Graphics, Canvas) shipSprite = {0};

  CreateLayoutViews(&st, &root, &hudView, &arenaView, &statusView);
  st.shipX = (uint16_t)(st.arenaW / 2U);
  st.shipY = (uint16_t)(st.arenaH - 2U);
  InitStars(&st);

  (void)MODULE_FUNC(Graphics, Canvas, Create)(
      &shipSprite, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 3U, .row = 1U});
  {
    MODULE_TYPE(Text, Attribute, Cell) wingStyle =
        MakeStyle(90U, 210U, 255U, 10U, 14U, 26U,
                  MODULE_NS(Text, Attribute, BOLD), false);
    MODULE_TYPE(Text, Attribute, Cell) coreStyle =
        MakeStyle(255U, 255U, 255U, 10U, 14U, 26U,
                  MODULE_NS(Text, Attribute, BOLD), false);
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        &shipSprite, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 0U, .row = 0U},
        (uint32_t)'<', wingStyle);
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        &shipSprite, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 1U, .row = 0U},
        0x25B2U, coreStyle);
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        &shipSprite, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 2U, .row = 0U},
        (uint32_t)'>', wingStyle);
  }

  const char scripted[] = "dd \x1b[C 21";
  (void)MODULE_FUNC(Graphics, Terminal, Event_Feed)(&term, scripted,
                                                    sizeof(scripted) - 1U);

  for (int frame = 0; frame < 10 && st.running; ++frame) {
    (void)MODULE_FUNC(Graphics, Terminal, Event_Dispatch)(&term);
    StepSimulation(&st);
    RenderFrame(&st, &root, &hudView, &arenaView, &statusView, &shipSprite);
  }

  (void)MODULE_FUNC(Graphics, Canvas, Destroy)(&shipSprite);
  (void)MODULE_FUNC(Graphics, Canvas, Destroy)(&root);
  (void)MODULE_FUNC(Graphics, Terminal, Destroy)(&term);
  printf("Cosmeron Magnetar Arcade demo OK (%zu ANSI bytes rendered)\n",
         sinkBytes);
  return sinkBytes > 0U ? 0 : 1;
}

int main(int argc, char **argv) {
  for (int i = 1; i < argc; ++i) {
    if (strcmp(argv[i], "--demo") == 0) {
      return RunDemoHeadless();
    }
  }

  MODULE_TYPE(Graphics, Terminal) *term =
      MODULE_FUNC(Graphics, Console, Standard)();
  MODULE_TYPE(Graphics, TerminalCapabilities) caps = {0};
  (void)MODULE_FUNC(Graphics, Terminal, GetCapabilities)(term, &caps);
  if (!caps.interactive) {
    return RunDemoHeadless();
  }

  ArcadeState st = {0};
  st.term = term;
  MODULE_FUNC(Input, EventQueue, Reset)(&st.inputQueue);
  st.rng = 0xC053E204U;
  st.lives = 3U;
  st.wave = 1U;
  st.running = true;
  st.focused = true;
  st.colorDepth = caps.colorDepth;
  snprintf(st.lastEventLabel, sizeof(st.lastEventLabel), "Launched");

  /* Intro screen using stdio-like + styled + OSC 8 hyperlink API */
  (void)MODULE_FUNC(Graphics, Terminal, Clear)(term);
  (void)MODULE_FUNC(Graphics, Terminal, PrintStyledLn)(
      term,
      MakeStyle(110U, 210U, 255U, 0U, 0U, 0U, MODULE_NS(Text, Attribute, BOLD),
                true),
      "=== COSMERON MAGNETAR ARCADE (Terminal + Canvas + InputBridge) ===");
  (void)MODULE_FUNC(Graphics, Terminal, Print)(term, "Docs: ");
  (void)MODULE_FUNC(Graphics, Terminal, PrintLink)(
      term, "https://github.com/cosmeron", "Cosmeron Repository");
  (void)MODULE_FUNC(Graphics, Terminal, PrintLn)(term, "");

  size_t nameLen = 0U;
  if (MODULE_FUNC(Graphics, Terminal, Input)(
          term, "Pilot callsign (Enter for Commander): ", st.pilot,
          sizeof(st.pilot), &nameLen) != STATUS_CONST(SUCCESS) ||
      nameLen == 0U) {
    snprintf(st.pilot, sizeof(st.pilot), "Commander");
  }

  (void)MODULE_FUNC(Graphics, Terminal, PrintLn)(
      term, "Welcome, %s! Press any key to launch...", st.pilot);
  (void)MODULE_FUNC(Graphics, Terminal, Flush)(term);
  {
    uint32_t anyKey = 0U;
    (void)MODULE_FUNC(Graphics, Terminal, Key_Get)(term, &anyKey);
  }

  (void)MODULE_FUNC(Graphics, Terminal, SetTitle)(term,
                                                  "Cosmeron Magnetar Arcade");
  (void)MODULE_FUNC(Graphics, Terminal, EnterAlternateScreen)(term);
  (void)MODULE_FUNC(Graphics, Terminal, EnterRawMode)(term);
  (void)MODULE_FUNC(Graphics, Terminal, Cursor_Hide)(term);
  (void)MODULE_FUNC(Graphics, Terminal, Event_EnableMouse)(term, true);
  (void)MODULE_FUNC(Graphics, Terminal, Event_EnableFocus)(term, true);
  (void)MODULE_FUNC(Graphics, Terminal, Event_EnableResizeSignal)(term, true);

  (void)MODULE_FUNC(Graphics, Terminal, OnEvent_Subscribe)(
      term, DELEGATE_FUNC(Graphics_Terminal_OnEvent_Bind)(OnArcadeEvent, &st));
  (void)MODULE_FUNC(Graphics, Terminal, OnKey_Subscribe)(
      term, DELEGATE_FUNC(Graphics_Terminal_OnKey_Bind)(OnArcadeKey, &st));
  (void)MODULE_FUNC(Graphics, Terminal, OnResize_Subscribe)(
      term,
      DELEGATE_FUNC(Graphics_Terminal_OnResize_Bind)(OnArcadeResize, &st));

  (void)MODULE_FUNC(Graphics, Terminal, GetSize)(term, &st.termSize);

  MODULE_TYPE(Graphics, Canvas) root = {0};
  MODULE_TYPE(Graphics, Canvas) hudView = {0};
  MODULE_TYPE(Graphics, Canvas) arenaView = {0};
  MODULE_TYPE(Graphics, Canvas) statusView = {0};
  MODULE_TYPE(Graphics, Canvas) shipSprite = {0};

  CreateLayoutViews(&st, &root, &hudView, &arenaView, &statusView);
  st.shipX = (uint16_t)(st.arenaW / 2U);
  st.shipY = (uint16_t)(st.arenaH - 2U);
  InitStars(&st);

  (void)MODULE_FUNC(Graphics, Canvas, Create)(
      &shipSprite, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 3U, .row = 1U});
  {
    MODULE_TYPE(Text, Attribute, Cell) wingStyle =
        MakeStyle(90U, 210U, 255U, 10U, 14U, 26U,
                  MODULE_NS(Text, Attribute, BOLD), false);
    MODULE_TYPE(Text, Attribute, Cell) coreStyle =
        MakeStyle(255U, 255U, 255U, 10U, 14U, 26U,
                  MODULE_NS(Text, Attribute, BOLD), false);
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        &shipSprite, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 0U, .row = 0U},
        (uint32_t)'<', wingStyle);
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        &shipSprite, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 1U, .row = 0U},
        0x25B2U, coreStyle);
    (void)MODULE_FUNC(Graphics, Canvas, Set)(
        &shipSprite, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 2U, .row = 0U},
        (uint32_t)'>', wingStyle);
  }

  while (st.running) {
    (void)MODULE_FUNC(Graphics, Terminal, Event_Dispatch)(term);
    if (st.resized) {
      st.resized = false;
      CreateLayoutViews(&st, &root, &hudView, &arenaView, &statusView);
      MODULE_FUNC(Graphics, Terminal, Invalidate)(term);
    }
    StepSimulation(&st);
    RenderFrame(&st, &root, &hudView, &arenaView, &statusView, &shipSprite);
    FrameSleepMs(50U);
  }

  (void)MODULE_FUNC(Graphics, Canvas, Destroy)(&shipSprite);
  (void)MODULE_FUNC(Graphics, Canvas, Destroy)(&root);
  (void)MODULE_FUNC(Graphics, Console, Restore)();
  return 0;
}
