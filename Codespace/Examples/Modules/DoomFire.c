#include "../../Cosmeron/Modules/Graphics/Graphics.h"

#include <errno.h>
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

enum { FIRE_LEVELS = 37, PALETTE_COUNT = 4 };

typedef struct FirePalette {
  const char *name;
  uint8_t rgb[FIRE_LEVELS][3];
} FirePalette;

static const FirePalette FIRE_PALETTES[PALETTE_COUNT] = {
    {
        "DOOM Classic",
        {
            {7, 7, 7},     {31, 7, 7},    {47, 15, 7},   {71, 15, 7},
            {87, 23, 7},   {103, 31, 7},  {119, 31, 7},  {143, 39, 7},
            {159, 47, 7},  {175, 63, 7},  {191, 71, 7},  {199, 71, 7},
            {223, 79, 7},  {223, 87, 7},  {223, 87, 7},  {215, 95, 7},
            {215, 95, 7},  {215, 103, 15},{207, 111, 15},{207, 119, 15},
            {207, 127, 15},{207, 135, 23},{199, 135, 23},{199, 143, 23},
            {199, 151, 31},{191, 159, 31},{191, 159, 31},{191, 167, 39},
            {191, 167, 39},{191, 175, 47},{183, 175, 47},{183, 183, 47},
            {183, 183, 55},{207, 207, 111},{223, 223, 159},{239, 239, 199},
            {255, 255, 255},
        },
    },
    {
        "Plasma Blue",
        {
            {5, 7, 16},    {8, 14, 34},   {10, 22, 54},  {12, 32, 76},
            {14, 42, 98},  {16, 54, 120}, {18, 66, 140}, {20, 78, 162},
            {22, 92, 182}, {24, 106, 200},{26, 120, 215},{28, 134, 228},
            {30, 148, 238},{34, 162, 245},{40, 174, 250},{48, 184, 252},
            {58, 194, 254},{68, 204, 255},{80, 212, 255},{92, 220, 255},
            {106, 226, 255},{120, 232, 255},{134, 236, 255},{148, 240, 255},
            {162, 244, 255},{176, 247, 255},{190, 249, 255},{202, 251, 255},
            {214, 252, 255},{224, 253, 255},{232, 254, 255},{238, 254, 255},
            {242, 255, 255},{246, 255, 255},{250, 255, 255},{253, 255, 255},
            {255, 255, 255},
        },
    },
    {
        "Toxic Acid",
        {
            {6, 10, 6},    {10, 26, 10},  {14, 44, 12},  {18, 62, 14},
            {22, 80, 16},  {26, 98, 18},  {32, 118, 20}, {38, 136, 22},
            {46, 154, 24}, {56, 172, 26}, {68, 188, 28}, {82, 202, 30},
            {96, 214, 34}, {112, 224, 38},{128, 232, 42},{142, 238, 48},
            {156, 242, 54},{168, 246, 62},{180, 248, 72},{192, 250, 84},
            {202, 252, 96},{212, 253, 110},{220, 254, 124},{226, 254, 138},
            {232, 255, 152},{236, 255, 166},{240, 255, 180},{243, 255, 192},
            {246, 255, 204},{248, 255, 214},{250, 255, 224},{251, 255, 232},
            {252, 255, 238},{253, 255, 244},{254, 255, 248},{255, 255, 252},
            {255, 255, 255},
        },
    },
    {
        "Magnetar Violet",
        {
            {10, 6, 16},   {24, 10, 36},  {40, 14, 58},  {58, 18, 82},
            {76, 22, 106}, {96, 26, 130}, {116, 30, 152},{136, 34, 174},
            {156, 40, 194},{174, 48, 212},{190, 58, 226},{204, 70, 236},
            {216, 84, 244},{226, 98, 248},{234, 114, 252},{240, 130, 254},
            {244, 146, 255},{248, 162, 255},{250, 176, 255},{252, 190, 255},
            {253, 202, 255},{254, 212, 255},{254, 220, 255},{255, 228, 255},
            {255, 234, 255},{255, 238, 255},{255, 242, 255},{255, 245, 255},
            {255, 247, 255},{255, 249, 255},{255, 251, 255},{255, 252, 255},
            {255, 253, 255},{255, 254, 255},{255, 254, 255},{255, 255, 255},
            {255, 255, 255},
        },
    },
};

typedef struct DoomFireState {
  uint8_t *pixels;
  uint16_t width;
  uint16_t height;
  uint32_t rng;
  int32_t wind;
  uint8_t intensity;
  uint8_t paletteA;
  uint8_t paletteB;
  bool panoramic;
  bool running;
  bool dualTerminals;
  MODULE_TYPE(Graphics, Terminal) *term1;
  MODULE_TYPE(Graphics, Terminal) *term2;
} DoomFireState;

static OPSTATUS DemoSinkCallback(const char *data, size_t length,
                                 void *context) {
  size_t *total = (size_t *)context;
  (void)data;
  *total += length;
  return STATUS_CONST(SUCCESS);
}

static void SeedFireBottom(DoomFireState *st) {
  if (!st->pixels || st->width == 0U || st->height == 0U) {
    return;
  }
  size_t rowOff = (size_t)(st->height - 1U) * st->width;
  for (uint16_t x = 0U; x < st->width; ++x) {
    st->pixels[rowOff + x] = st->intensity;
  }
}

static bool ResizeFireBuffer(DoomFireState *st, uint16_t w, uint16_t h) {
  if (w == st->width && h == st->height && st->pixels != NULL) {
    return true;
  }
  if (st->pixels) {
    void *ptr = st->pixels;
    MODULE_FUNC(Memory, Alloc, Free)(&ptr);
    st->pixels = NULL;
  }
  if (w == 0U || h == 0U) {
    st->width = 0U;
    st->height = 0U;
    return false;
  }
  void *mem = NULL;
  if (MODULE_FUNC(Memory, Alloc, ZeroBytes)(&mem, (size_t)w * h) !=
      STATUS_CONST(SUCCESS)) {
    return false;
  }
  st->pixels = (uint8_t *)mem;
  st->width = w;
  st->height = h;
  SeedFireBottom(st);
  return true;
}

static void StepFire(DoomFireState *st) {
  if (!st->pixels || st->width == 0U || st->height < 2U) {
    return;
  }
  SeedFireBottom(st);
  for (uint16_t y = 1U; y < st->height; ++y) {
    for (uint16_t x = 0U; x < st->width; ++x) {
      uint8_t src = st->pixels[(size_t)y * st->width + x];
      if (src == 0U) {
        st->pixels[(size_t)(y - 1U) * st->width + x] = 0U;
        continue;
      }
      uint32_t r = NextRng(&st->rng);
      uint8_t decay = (uint8_t)(r & 3U);
      int32_t spread = (int32_t)((r >> 2) & 3U) - 1 + st->wind;
      int32_t dstX = (int32_t)x - spread;
      if (dstX < 0) {
        dstX += (int32_t)st->width;
      } else if (dstX >= (int32_t)st->width) {
        dstX -= (int32_t)st->width;
      }
      uint8_t nextVal = src > decay ? (uint8_t)(src - decay) : 0U;
      st->pixels[(size_t)(y - 1U) * st->width + (uint16_t)dstX] = nextVal;
    }
  }
}

static MODULE_TYPE(Text, Attribute, Cell)
HalfBlockStyle(const FirePalette *pal, uint8_t topIdx, uint8_t botIdx) {
  MODULE_TYPE(Text, Attribute, Cell) cell =
      MODULE_FUNC(Text, Attribute, Default)();
  if (topIdx >= FIRE_LEVELS) {
    topIdx = FIRE_LEVELS - 1U;
  }
  if (botIdx >= FIRE_LEVELS) {
    botIdx = FIRE_LEVELS - 1U;
  }
  cell.foreground = MODULE_FUNC(Text, Attribute, Color, RGB)(
      pal->rgb[topIdx][0], pal->rgb[topIdx][1], pal->rgb[topIdx][2]);
  cell.background = MODULE_FUNC(Text, Attribute, Color, RGB)(
      pal->rgb[botIdx][0], pal->rgb[botIdx][1], pal->rgb[botIdx][2]);
  cell.flags &= (uint16_t)~(MODULE_NS(Text, Attribute, DEFAULT_FOREGROUND) |
                            MODULE_NS(Text, Attribute, DEFAULT_BACKGROUND));
  return cell;
}

static void RenderFireSlice(const DoomFireState *st,
                            MODULE_TYPE(Graphics, Canvas) *canvas,
                            uint16_t fireOffsetX, uint8_t paletteIdx,
                            const char *title) {
  MODULE_TYPED(Tuple, Dual, UInt32) sz = {0};
  const FirePalette *pal = &FIRE_PALETTES[paletteIdx % PALETTE_COUNT];
  if (MODULE_FUNC(Graphics, Canvas, GetSize)(canvas, &sz) !=
          STATUS_CONST(SUCCESS) ||
      sz.row < 2U) {
    return;
  }

  uint32_t fireRows = sz.row - 1U;
  for (uint32_t r = 0U; r < fireRows; ++r) {
    uint32_t pyTop = r * 2U;
    uint32_t pyBot = r * 2U + 1U;
    for (uint32_t c = 0U; c < sz.col; ++c) {
      uint16_t fx = (uint16_t)((fireOffsetX + c) % st->width);
      uint8_t topVal =
          pyTop < st->height ? st->pixels[(size_t)pyTop * st->width + fx] : 0U;
      uint8_t botVal =
          pyBot < st->height ? st->pixels[(size_t)pyBot * st->width + fx] : 0U;
      MODULE_TYPE(Text, Attribute, Cell) attr =
          HalfBlockStyle(pal, topVal, botVal);
      (void)MODULE_FUNC(Graphics, Canvas, Set)(
          canvas, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = c, .row = r},
          0x2580U, attr);
    }
  }

  MODULE_TYPE(Text, Attribute, Cell) hudStyle =
      MODULE_FUNC(Text, Attribute, Default)();
  hudStyle.foreground =
      MODULE_FUNC(Text, Attribute, Color, RGB)(245U, 245U, 245U);
  hudStyle.background =
      MODULE_FUNC(Text, Attribute, Color, RGB)(18U, 18U, 24U);
  hudStyle.flags &= (uint16_t)~(MODULE_NS(Text, Attribute, DEFAULT_FOREGROUND) |
                                MODULE_NS(Text, Attribute, DEFAULT_BACKGROUND));
  hudStyle.flags |= MODULE_NS(Text, Attribute, BOLD);

  (void)MODULE_FUNC(Graphics, Canvas, FillRegion)(
      canvas,
      (MODULE_TYPED(Tuple, Quad, UInt32)){.left = 0U,
                                          .top = sz.row - 1U,
                                          .right = sz.col - 1U,
                                          .bottom = sz.row - 1U},
      (uint32_t)' ', hudStyle);
  (void)MODULE_FUNC(Graphics, Canvas, PrintStyledAt)(
      canvas,
      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 1U,
                                          .y = sz.row - 1U},
      hudStyle,
      "%s | %s | Wind:%+d | Heat:%u/%u | Mode:%s | [Arrows/WASD C M Space Q]",
      title, pal->name, st->wind, (unsigned)st->intensity,
      (unsigned)(FIRE_LEVELS - 1U), st->panoramic ? "Panoramic" : "Dual-Pal");
}

static void OnFireKey(uint32_t key, uint8_t modifiers, void *ctx) {
  DoomFireState *st = (DoomFireState *)ctx;
  (void)modifiers;

  if (key == (uint32_t)'q' || key == (uint32_t)'Q' ||
      key == MODULE_CONST(Graphics, TerminalKey, ESCAPE)) {
    st->running = false;
  } else if (key == MODULE_CONST(Graphics, TerminalKey, LEFT) ||
             key == (uint32_t)'a' || key == (uint32_t)'A') {
    if (st->wind > -2) {
      --st->wind;
    }
  } else if (key == MODULE_CONST(Graphics, TerminalKey, RIGHT) ||
             key == (uint32_t)'d' || key == (uint32_t)'D') {
    if (st->wind < 2) {
      ++st->wind;
    }
  } else if (key == MODULE_CONST(Graphics, TerminalKey, UP) ||
             key == (uint32_t)'w' || key == (uint32_t)'W') {
    if (st->intensity + 3U < FIRE_LEVELS) {
      st->intensity += 3U;
    } else {
      st->intensity = FIRE_LEVELS - 1U;
    }
  } else if (key == MODULE_CONST(Graphics, TerminalKey, DOWN) ||
             key == (uint32_t)'s' || key == (uint32_t)'S') {
    if (st->intensity >= 3U) {
      st->intensity -= 3U;
    } else {
      st->intensity = 0U;
    }
  } else if (key == (uint32_t)' ') {
    st->intensity = st->intensity > 0U ? 0U : (FIRE_LEVELS - 1U);
  } else if (key == (uint32_t)'c' || key == (uint32_t)'C') {
    st->paletteA = (uint8_t)((st->paletteA + 1U) % PALETTE_COUNT);
    st->paletteB = (uint8_t)((st->paletteA + 1U) % PALETTE_COUNT);
  } else if (key == (uint32_t)'m' || key == (uint32_t)'M') {
    st->panoramic = !st->panoramic;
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
    (void)MODULE_FUNC(Graphics, Terminal, SetColorDepth)(st->term1, depth);
    MODULE_FUNC(Graphics, Terminal, Invalidate)(st->term1);
    if (st->term2) {
      (void)MODULE_FUNC(Graphics, Terminal, SetColorDepth)(st->term2, depth);
      MODULE_FUNC(Graphics, Terminal, Invalidate)(st->term2);
    }
  }
}

static int RunDemoDualSinks(void) {
  size_t bytes1 = 0U;
  size_t bytes2 = 0U;
  MODULE_DELEGATE(Text, WriterSink) sink1 =
      NS_JOIN(MODULE_DELEGATE_FUNC(Text, WriterSink), Bind)(DemoSinkCallback,
                                                            &bytes1);
  MODULE_DELEGATE(Text, WriterSink) sink2 =
      NS_JOIN(MODULE_DELEGATE_FUNC(Text, WriterSink), Bind)(DemoSinkCallback,
                                                            &bytes2);
  MODULE_TYPE(Graphics, TerminalCapabilities) caps = {
      .interactive = true,
      .ansi = true,
      .unicode = true,
      .mouse = false,
      .colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR),
  };

  MODULE_TYPE(Graphics, Terminal) t1 = {0};
  MODULE_TYPE(Graphics, Terminal) t2 = {0};
  (void)MODULE_FUNC(Graphics, Terminal, CreateWithSink)(&t1, sink1, caps);
  (void)MODULE_FUNC(Graphics, Terminal, CreateWithSink)(&t2, sink2, caps);

  DoomFireState st = {
      .rng = 0xD00BF12EU,
      .wind = 1,
      .intensity = FIRE_LEVELS - 1U,
      .paletteA = 0U,
      .paletteB = 1U,
      .panoramic = true,
      .running = true,
      .dualTerminals = true,
      .term1 = &t1,
      .term2 = &t2,
  };

  (void)MODULE_FUNC(Graphics, Terminal, OnKey_Subscribe)(
      &t1, DELEGATE_FUNC(Graphics_Terminal_OnKey_Bind)(OnFireKey, &st));

  MODULE_TYPE(Graphics, Canvas) c1 = {0};
  MODULE_TYPE(Graphics, Canvas) c2 = {0};
  (void)MODULE_FUNC(Graphics, Canvas, Create)(
      &c1, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 40U, .row = 12U});
  (void)MODULE_FUNC(Graphics, Canvas, Create)(
      &c2, (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 40U, .row = 12U});

  ResizeFireBuffer(&st, 80U, 22U);

  const char cmds[] = "dc";
  (void)MODULE_FUNC(Graphics, Terminal, Event_Feed)(&t1, cmds,
                                                    sizeof(cmds) - 1U);
  for (int i = 0; i < 10 && st.running; ++i) {
    (void)MODULE_FUNC(Graphics, Terminal, Event_Dispatch)(&t1);
    StepFire(&st);
    RenderFireSlice(&st, &c1, 0U, st.paletteA, "TERM-1");
    RenderFireSlice(&st, &c2, st.panoramic ? 40U : 0U,
                    st.panoramic ? st.paletteA : st.paletteB, "TERM-2");
    (void)MODULE_FUNC(Graphics, Terminal, PresentCanvas)(&t1, &c1);
    (void)MODULE_FUNC(Graphics, Terminal, PresentCanvas)(&t2, &c2);
  }

  void *pix = st.pixels;
  MODULE_FUNC(Memory, Alloc, Free)(&pix);
  (void)MODULE_FUNC(Graphics, Canvas, Destroy)(&c1);
  (void)MODULE_FUNC(Graphics, Canvas, Destroy)(&c2);
  (void)MODULE_FUNC(Graphics, Terminal, Destroy)(&t1);
  (void)MODULE_FUNC(Graphics, Terminal, Destroy)(&t2);

  printf("DOOM Fire dual-terminal demo OK (T1: %zu B, T2: %zu B)\n", bytes1,
         bytes2);
  return (bytes1 > 0U && bytes2 > 0U) ? 0 : 1;
}

int main(int argc, char **argv) {
  const char *secondTtyPath = NULL;
  for (int i = 1; i < argc; ++i) {
    if (strcmp(argv[i], "--demo") == 0) {
      return RunDemoDualSinks();
    }
    secondTtyPath = argv[i];
  }

  MODULE_TYPE(Graphics, Terminal) *t1 =
      MODULE_FUNC(Graphics, Console, Standard)();
  MODULE_TYPE(Graphics, TerminalCapabilities) caps1 = {0};
  (void)MODULE_FUNC(Graphics, Terminal, GetCapabilities)(t1, &caps1);
  if (!caps1.interactive) {
    return RunDemoDualSinks();
  }

  FILE *tty2File = NULL;
  MODULE_TYPE(Graphics, Terminal) t2 = {0};
  bool hasTerm2 = false;
  if (secondTtyPath) {
    tty2File = fopen(secondTtyPath, "r+");
    if (!tty2File) {
      tty2File = fopen(secondTtyPath, "w");
    }
    if (!tty2File) {
      (void)MODULE_FUNC(Graphics, Terminal, PrintErr)(
          t1, "Could not open 2nd terminal '%s': %s (run `tty` in it first).\n",
          secondTtyPath, strerror(errno));
      return 1;
    }
    if (MODULE_FUNC(Graphics, Terminal, CreateFromStreams)(
            &t2, stdin, tty2File, tty2File) == STATUS_CONST(SUCCESS)) {
      hasTerm2 = true;
    }
  }

  DoomFireState st = {
      .rng = 0xD00BF12EU,
      .wind = 0,
      .intensity = FIRE_LEVELS - 1U,
      .paletteA = 0U,
      .paletteB = 1U,
      .panoramic = hasTerm2,
      .running = true,
      .dualTerminals = hasTerm2,
      .term1 = t1,
      .term2 = hasTerm2 ? &t2 : NULL,
  };

  (void)MODULE_FUNC(Graphics, Terminal, SetTitle)(t1, "DOOM Fire - Terminal 1");
  (void)MODULE_FUNC(Graphics, Terminal, EnterAlternateScreen)(t1);
  (void)MODULE_FUNC(Graphics, Terminal, EnterRawMode)(t1);
  (void)MODULE_FUNC(Graphics, Terminal, Cursor_Hide)(t1);
  (void)MODULE_FUNC(Graphics, Terminal, Event_EnableResizeSignal)(t1, true);
  (void)MODULE_FUNC(Graphics, Terminal, OnKey_Subscribe)(
      t1, DELEGATE_FUNC(Graphics_Terminal_OnKey_Bind)(OnFireKey, &st));

  if (hasTerm2) {
    (void)MODULE_FUNC(Graphics, Terminal, SetTitle)(&t2,
                                                    "DOOM Fire - Terminal 2");
    (void)MODULE_FUNC(Graphics, Terminal, EnterAlternateScreen)(&t2);
    (void)MODULE_FUNC(Graphics, Terminal, Cursor_Hide)(&t2);
  }

  MODULE_TYPE(Graphics, Canvas) c1 = {0};
  MODULE_TYPE(Graphics, Canvas) c2 = {0};
  MODULE_TYPE(Graphics, Canvas) viewL = {0};
  MODULE_TYPE(Graphics, Canvas) viewR = {0};

  while (st.running) {
    (void)MODULE_FUNC(Graphics, Terminal, Event_Dispatch)(t1);

    MODULE_TYPED(Tuple, Dual, UInt16) s1 = {0};
    (void)MODULE_FUNC(Graphics, Terminal, GetSize)(t1, &s1);
    if (s1.col < 16U) {
      s1.col = 16U;
    }
    if (s1.row < 4U) {
      s1.row = 4U;
    }

    if (hasTerm2) {
      MODULE_TYPED(Tuple, Dual, UInt16) s2 = {0};
      (void)MODULE_FUNC(Graphics, Terminal, GetSize)(&t2, &s2);
      if (s2.col < 16U) {
        s2.col = 16U;
      }
      if (s2.row < 4U) {
        s2.row = 4U;
      }
      uint16_t maxRows = s1.row > s2.row ? s1.row : s2.row;
      uint16_t fireW = st.panoramic ? (uint16_t)(s1.col + s2.col)
                                    : (s1.col > s2.col ? s1.col : s2.col);
      ResizeFireBuffer(&st, fireW, (uint16_t)((maxRows - 1U) * 2U));

      if (!MODULE_FUNC(Graphics, Canvas, IsValid)(&c1) ||
          c1.size.col != s1.col || c1.size.row != s1.row) {
        (void)MODULE_FUNC(Graphics, Canvas, Create)(
            &c1,
            (MODULE_TYPED(Tuple, Dual, UInt32)){.col = s1.col, .row = s1.row});
      }
      if (!MODULE_FUNC(Graphics, Canvas, IsValid)(&c2) ||
          c2.size.col != s2.col || c2.size.row != s2.row) {
        (void)MODULE_FUNC(Graphics, Canvas, Create)(
            &c2,
            (MODULE_TYPED(Tuple, Dual, UInt32)){.col = s2.col, .row = s2.row});
      }

      StepFire(&st);
      RenderFireSlice(&st, &c1, 0U, st.paletteA, "TERM-1");
      RenderFireSlice(&st, &c2, st.panoramic ? s1.col : 0U,
                      st.panoramic ? st.paletteA : st.paletteB, "TERM-2");
      (void)MODULE_FUNC(Graphics, Terminal, PresentCanvas)(t1, &c1);
      (void)MODULE_FUNC(Graphics, Terminal, PresentCanvas)(&t2, &c2);
    } else {
      /* Single-terminal dual-view fallback */
      uint16_t half = (uint16_t)(s1.col / 2U);
      if (!MODULE_FUNC(Graphics, Canvas, IsValid)(&c1) ||
          c1.size.col != s1.col || c1.size.row != s1.row) {
        (void)MODULE_FUNC(Graphics, Canvas, Create)(
            &c1,
            (MODULE_TYPED(Tuple, Dual, UInt32)){.col = s1.col, .row = s1.row});
        (void)MODULE_FUNC(Graphics, Canvas, View)(
            &c1,
            (MODULE_TYPED(Tuple, Quad, UInt32)){
                .left = 0U,
                .top = 0U,
                .right = (uint32_t)(half - 1U),
                .bottom = (uint32_t)(s1.row - 1U)},
            &viewL);
        (void)MODULE_FUNC(Graphics, Canvas, View)(
            &c1,
            (MODULE_TYPED(Tuple, Quad, UInt32)){
                .left = half,
                .top = 0U,
                .right = (uint32_t)(s1.col - 1U),
                .bottom = (uint32_t)(s1.row - 1U)},
            &viewR);
      }
      uint16_t fireW =
          st.panoramic ? s1.col : (uint16_t)(s1.col - half);
      ResizeFireBuffer(&st, fireW, (uint16_t)((s1.row - 1U) * 2U));

      StepFire(&st);
      RenderFireSlice(&st, &viewL, 0U, st.paletteA, "LEFT (pass /dev/pts/N)");
      RenderFireSlice(&st, &viewR, st.panoramic ? half : 0U,
                      st.panoramic ? st.paletteA : st.paletteB, "RIGHT");
      (void)MODULE_FUNC(Graphics, Terminal, PresentCanvas)(t1, &c1);
    }

    FrameSleepMs(33U);
  }

  if (st.pixels) {
    void *pix = st.pixels;
    MODULE_FUNC(Memory, Alloc, Free)(&pix);
  }
  (void)MODULE_FUNC(Graphics, Canvas, Destroy)(&c1);
  if (hasTerm2) {
    (void)MODULE_FUNC(Graphics, Canvas, Destroy)(&c2);
    (void)MODULE_FUNC(Graphics, Terminal, Destroy)(&t2);
    fclose(tty2File);
  }
  (void)MODULE_FUNC(Graphics, Console, Restore)();
  return 0;
}
