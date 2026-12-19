/* ========================================================================== */
/* Cosmeron Universe & Solar System Simulator (TUI + Native GUI)              */
/* ========================================================================== */
/* Zero direct C standard library I/O/memory/math/time headers used:          */
/*   No <stdio.h>, <stdlib.h>, <string.h>, <math.h>, <time.h>.                */
/* Built with Cosmeron Core & Modules:                                        */
/*   Core/Module, Core/Condition, Core/Memory (Arena & Operations),           */
/*   Modules/Tuple (Dual, Quad), Modules/Math (Clamp),                        */
/*   Modules/Random (Xoshiro + Source + Distribution),                        */
/*   Modules/Chrono (Clock Limiter/Delta + Calendar Gregorian dates),         */
/*   Modules/Text (Format, CString, Attribute),                               */
/*   Modules/CLI (Command, Help),                                             */
/*   Modules/File (Content SaveAtomic/Load),                                  */
/*   Modules/Input (EventQueue),                                              */
/*   Modules/UI (Immediate-mode TUI Launcher Context & Widgets),              */
/*   Modules/Graphics (Canvas TEXT+PIXEL, Raster, Gradient, Font, FIGlet,     */
/*                     Image PNG, Terminal, Console, TerminalInputBridge,     */
/*                     Window).                                               */
/* ========================================================================== */

#include "../../Cosmeron/Core/Memory/Memory.h"
#include "../../Cosmeron/Modules/CLI/CLI.h"
#include "../../Cosmeron/Modules/Chrono/Chrono.h"
#include "../../Cosmeron/Modules/File/File.h"
#include "../../Cosmeron/Modules/Math/Math.h"
#include "../../Cosmeron/Modules/Random/Random.h"
#include "../../Cosmeron/Modules/Text/Text.h"
#include "../../Cosmeron/Modules/Tuple/Dual.h"
#include "../../Cosmeron/Modules/Tuple/Quad.h"
#include "../../Cosmeron/Modules/Graphics/Font/Fonts/VGA8x8.asf"
#include "../../Cosmeron/Modules/Graphics/Graphics.h"
#include "../../Cosmeron/Modules/Graphics/Terminal/InputBridge.h"
#include "../../Cosmeron/Modules/UI/UI.h"

/* ========================================================================== */
/* Declarative X-Macro Tables (Row-Tuple Pattern)                             */
/* ========================================================================== */

#define UNIVERSE_LIMIT_COL_NAME(NAME, VALUE) NAME
#define UNIVERSE_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define UNIVERSE_LIMIT_GET(FIELD, ROW)                                         \
  PP_OP_CAT2(UNIVERSE_LIMIT_COL_, FIELD) ROW

#define UNIVERSE_LIMIT_TABLE(X)                                                \
  X((MAX_BODIES, 48U))                                                         \
  X((MAX_ASTEROIDS, 180U))                                                     \
  X((MAX_STARS, 260U))                                                         \
  X((TRAIL_CAPACITY, 96U))                                                     \
  X((ARENA_BYTES, 262144U))                                                    \
  X((GUI_WIDTH, 960U))                                                         \
  X((GUI_HEIGHT, 600U))                                                        \
  X((MIN_TERM_COLS, 48U))                                                      \
  X((MIN_TERM_ROWS, 18U))                                                      \
  X((GUI_TARGET_HZ, 60U))                                                      \
  X((TUI_TARGET_HZ, 30U))                                                      \
  X((SUBSTEPS_BASE, 6U))

#define UNIVERSE_MODE_COL_NAME(NAME, VALUE) NAME
#define UNIVERSE_MODE_COL_VALUE(NAME, VALUE) VALUE
#define UNIVERSE_MODE_GET(FIELD, ROW) PP_OP_CAT2(UNIVERSE_MODE_COL_, FIELD) ROW

#define UNIVERSE_MODE_TABLE(X)                                                 \
  X((LAUNCHER, 0))                                                             \
  X((TUI, 1))                                                                  \
  X((GUI, 2))                                                                  \
  X((DEMO, 3))

#define UNIVERSE_SCENARIO_COL_NAME(NAME, VALUE) NAME
#define UNIVERSE_SCENARIO_COL_VALUE(NAME, VALUE) VALUE
#define UNIVERSE_SCENARIO_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(UNIVERSE_SCENARIO_COL_, FIELD) ROW

#define UNIVERSE_SCENARIO_TABLE(X)                                             \
  X((SOLAR_SYSTEM, 0))                                                         \
  X((BINARY_SYSTEM, 1))                                                        \
  X((PROTO_DISK, 2))                                                           \
  X((COUNT, 3))

#define UNIVERSE_BODY_KIND_COL_NAME(NAME, VALUE) NAME
#define UNIVERSE_BODY_KIND_COL_VALUE(NAME, VALUE) VALUE
#define UNIVERSE_BODY_KIND_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(UNIVERSE_BODY_KIND_COL_, FIELD) ROW

#define UNIVERSE_BODY_KIND_TABLE(X)                                            \
  X((STAR, 0))                                                                 \
  X((PLANET, 1))                                                               \
  X((MOON, 2))                                                                 \
  X((DWARF, 3))                                                                \
  X((COMET, 4))                                                                \
  X((ROGUE, 5))

/* ========================================================================== */
/* Declarative Module: Examples_Universe                                      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(
    DOMAIN(Examples), Universe,
    ENUM_EX(Limit, UNIVERSE_LIMIT_TABLE, QUALIFIED),
    ENUM_EX(RunMode, UNIVERSE_MODE_TABLE, QUALIFIED),
    ENUM_EX(Scenario, UNIVERSE_SCENARIO_TABLE, QUALIFIED),
    ENUM_EX(BodyKind, UNIVERSE_BODY_KIND_TABLE, QUALIFIED),

    STRUCT(Body,
        FIELDS(
            char name[24];
            MODULE_ENUM(Universe, BodyKind) kind;
            MODULE_TYPED(Tuple, Dual, Float64) pos;
            MODULE_TYPED(Tuple, Dual, Float64) vel;
            MODULE_TYPED(Tuple, Dual, Float64) acc;
            double mass;
            double visualRadius;
            double orbitRefAu;
            uint32_t color;
            uint32_t ringColor;
            bool hasRings;
            bool isStaticGlow;
            int32_t parentIndex;
            MODULE_TYPED(Tuple, Dual, Float64) *trail;
            uint32_t trailHead;
            uint32_t trailCount;
        )
    ),

    STRUCT(Asteroid,
        FIELDS(
            MODULE_TYPED(Tuple, Dual, Float64) pos;
            MODULE_TYPED(Tuple, Dual, Float64) vel;
            uint32_t color;
            uint8_t size;
        )
    ),

    STRUCT(BackgroundStar,
        FIELDS(
            double nx;
            double ny;
            double brightness;
            double twinklePhase;
            uint32_t color;
        )
    ),

    STRUCT(Camera,
        FIELDS(
            MODULE_TYPED(Tuple, Dual, Float64) center;
            double pixelsPerAu;
            int32_t focusBody;
            bool compressedScale;
        )
    ),

    STRUCT(SimState,
        FIELDS(
            MODULE_TYPE(Memory, Arena) arena;
            uint8_t *arenaStorage;
            MODULE_TYPE(Random, XoshiroState) rngState;
            MODULE_TYPE(Random, Source) rng;
            MODULE_TYPE(Graphics, Gradient) starSpectrum;
            MODULE_TYPE(Graphics, Gradient) coronaGradient;
            MODULE_TYPE(Graphics, Gradient) cometGradient;
            MODULE_TYPE(Chrono, CalendarPolicy) calendarPolicy;
            MODULE_TYPE(Chrono, Date) epochDate;

            MODULE_TYPE(Universe, Body) *bodies;
            uint32_t bodyCount;
            MODULE_TYPE(Universe, Asteroid) *asteroids;
            uint32_t asteroidCount;
            MODULE_TYPE(Universe, BackgroundStar) *stars;
            uint32_t starCount;

            MODULE_ENUM(Universe, Scenario) scenario;
            MODULE_TYPE(Universe, Camera) cam;

            double simDays;
            double daysPerSec;
            double totalEnergy;
            double initialEnergy;
            uint64_t frameCount;
            uint32_t fps;
            uint32_t fpsFrames;
            double fpsAccumSec;
            double lastFrameSec;
            double trailAccumDays;
            bool paused;
            bool running;
            bool showOrbits;
            bool showLabels;
            bool showVectors;
            bool showHud;
            bool screenshotRequested;
            uint32_t rogueCounter;
            char statusBanner[80];
            double statusBannerTimer;
            MODULE_TYPED(Tuple, Dual, Int32) lastPointerPos;
        )
    ),

    STRUCT(LauncherState,
        FIELDS(
            size_t modeIndex;
            size_t scenarioIndex;
            bool done;
            bool quit;
            MODULE_ENUM(Universe, RunMode) chosenMode;
            MODULE_ENUM(Universe, Scenario) chosenScenario;
            MODULE_TYPE(Graphics, FIGletFont) figFont;
            bool hasFigFont;
            uint8_t *figBytes;
            size_t figSize;
            uint64_t tick;
        )
    ),

    INTERNAL(
        FUNCTION_INLINE(double, Abs64, (double x), {
          return x < 0.0 ? -x : x;
        }),

        FUNCTION_INLINE(double, Sqrt64, (double x), {
          double guess;
          if (x <= 0.0) {
            return 0.0;
          }
          guess = x > 1.0 ? x * 0.5 : 1.0;
          for (uint32_t i = 0U; i < 20U; ++i) {
            guess = 0.5 * (guess + x / guess);
          }
          return guess;
        }),

        FUNCTION_INLINE(double, WrapRad64, (double x), {
          const double pi = 3.14159265358979323846;
          const double twoPi = 6.28318530717958647692;
          if (x > pi || x < -pi) {
            int64_t k = (int64_t)(x / twoPi + (x >= 0.0 ? 0.5 : -0.5));
            x -= (double)k * twoPi;
          }
          if (x > pi) {
            x -= twoPi;
          } else if (x < -pi) {
            x += twoPi;
          }
          return x;
        }),

        FUNCTION_INLINE(double, Sin64, (double x), {
          const double pi = 3.14159265358979323846;
          const double halfPi = 1.57079632679489661923;
          double x2;
          x = MODULE_IFUNC(Universe, WrapRad64)(x);
          if (x > halfPi) {
            x = pi - x;
          } else if (x < -halfPi) {
            x = -pi - x;
          }
          x2 = x * x;
          return x * (1.0 -
                      x2 * (1.0 / 6.0 -
                            x2 * (1.0 / 120.0 -
                                  x2 * (1.0 / 5040.0 -
                                        x2 * (1.0 / 362880.0 -
                                              x2 / 39916800.0)))));
        }),

        FUNCTION_INLINE(double, Cos64, (double x), {
          const double halfPi = 1.57079632679489661923;
          return MODULE_IFUNC(Universe, Sin64)(halfPi - x);
        })
    )
));

/* ========================================================================== */
/* Shared Constants & Formatting Helpers                                      */
/* ========================================================================== */

static const double UNIVERSE_G_AU = 2.959122082855911e-4;
static const double UNIVERSE_SOFTENING_AU = 0.015;
static const double UNIVERSE_TWO_PI = 6.28318530717958647692;
static const uint32_t UNIVERSE_ARENA_CAPACITY =
    MODULE_CONST(Universe, Limit, ARENA_BYTES);

static uint8_t gArenaBuffer[MODULE_CONST(Universe, Limit, ARENA_BYTES)];

static const char *ScenarioName(MODULE_ENUM(Universe, Scenario) sc) {
  switch (sc) {
  case MODULE_CONST(Universe, Scenario, SOLAR_SYSTEM):
    return "Solar System";
  case MODULE_CONST(Universe, Scenario, BINARY_SYSTEM):
    return "Binary Star System";
  case MODULE_CONST(Universe, Scenario, PROTO_DISK):
    return "Proto-Planetary Disk";
  default:
    return "Unknown";
  }
}

static void WriteStdOut(const char *text, size_t len) {
  MODULE_TYPE(Graphics, Terminal) *term =
      MODULE_CALL(Graphics, Console, Standard, ());
  if (term && text && len > 0U) {
    (void)MODULE_CALL(Graphics, Terminal, Write, (term, text, len));
    (void)MODULE_CALL(Graphics, Terminal, Flush, (term));
  }
}

static void WriteStdOutCStr(const char *text) {
  if (text) {
    WriteStdOut(text, MODULE_CALL(Text, CString, Length, (text)));
  }
}

static void CopyLabel(char *dst, size_t cap, const char *src) {
  size_t outLen = 0U;
  if (!dst || cap == 0U) {
    return;
  }
  dst[0] = '\0';
  if (src) {
    (void)MODULE_CALL(Text, CString, Copy, (dst, cap, src, &outLen));
  }
}

static void SetStatusBanner(MODULE_TYPE(Universe, SimState) *sim,
                            const char *message) {
  CopyLabel(sim->statusBanner, sizeof(sim->statusBanner), message);
  sim->statusBannerTimer = 2.8;
}

static MODULE_TYPE(Text, Attribute, Cell)
MakeTextCellStyle(uint8_t fgR, uint8_t fgG, uint8_t fgB, uint8_t bgR,
                  uint8_t bgG, uint8_t bgB, uint16_t extraFlags) {
  MODULE_TYPE(Text, Attribute, Cell) cell =
      MODULE_CALL(Text, Attribute, Default, ());
  cell.foreground = MODULE_CALL(Text, Attribute, Color, RGB, (fgR, fgG, fgB));
  cell.background = MODULE_CALL(Text, Attribute, Color, RGB, (bgR, bgG, bgB));
  cell.flags &= (uint16_t)~(MODULE_NS(Text, Attribute, DEFAULT_FOREGROUND) |
                            MODULE_NS(Text, Attribute, DEFAULT_BACKGROUND));
  cell.flags |= extraFlags;
  return cell;
}

/* ========================================================================== */
/* Coordinate Projection (Visual-Compressed vs True-Linear AU)                */
/* ========================================================================== */

static double CompressDistance(double distAu) {
  /* Smooth monotonic compression: keeps inner planets separable from outer */
  const double innerScale = 2.15;
  double s = MODULE_IFUNC(Universe, Sqrt64)(distAu);
  return s * innerScale;
}

static MODULE_TYPED(Tuple, Dual, Int32)
WorldToScreen(const MODULE_TYPE(Universe, Camera) *cam,
              MODULE_TYPED(Tuple, Dual, Float64) world, uint32_t width,
              uint32_t height) {
  double dx = world.x - cam->center.x;
  double dy = world.y - cam->center.y;
  double sx;
  double sy;

  if (cam->compressedScale) {
    double r = MODULE_IFUNC(Universe, Sqrt64)(dx * dx + dy * dy);
    if (r > 1e-9) {
      double cr = CompressDistance(r);
      double factor = cr / r;
      dx *= factor;
      dy *= factor;
    }
  }

  sx = (double)width * 0.5 + dx * cam->pixelsPerAu;
  sy = (double)height * 0.5 + dy * cam->pixelsPerAu;
  sx = MODULE_CALL(Math, Clamp, Float64, Apply, (sx, -4096.0, 4096.0));
  sy = MODULE_CALL(Math, Clamp, Float64, Apply, (sy, -4096.0, 4096.0));

  return (MODULE_TYPED(Tuple, Dual, Int32)){.x = (int32_t)sx, .y = (int32_t)sy};
}

static MODULE_TYPED(Tuple, Dual, Float64)
ScreenToWorld(const MODULE_TYPE(Universe, Camera) *cam, int32_t screenX,
              int32_t screenY, uint32_t width, uint32_t height) {
  double dx = ((double)screenX - (double)width * 0.5) / cam->pixelsPerAu;
  double dy = ((double)screenY - (double)height * 0.5) / cam->pixelsPerAu;

  if (cam->compressedScale) {
    double cr = MODULE_IFUNC(Universe, Sqrt64)(dx * dx + dy * dy);
    if (cr > 1e-9) {
      const double innerScale = 2.15;
      double r = (cr / innerScale) * (cr / innerScale);
      double factor = r / cr;
      dx *= factor;
      dy *= factor;
    }
  }

  return (MODULE_TYPED(Tuple, Dual, Float64)){
      .x = cam->center.x + dx,
      .y = cam->center.y + dy,
  };
}

/* ========================================================================== */
/* Body Helpers & Scenario Builders                                           */
/* ========================================================================== */

static void ClearTrails(MODULE_TYPE(Universe, SimState) *sim) {
  for (uint32_t i = 0U; i < sim->bodyCount; ++i) {
    sim->bodies[i].trailHead = 0U;
    sim->bodies[i].trailCount = 0U;
  }
}

static void RecordTrails(MODULE_TYPE(Universe, SimState) *sim) {
  const uint32_t cap = MODULE_CONST(Universe, Limit, TRAIL_CAPACITY);
  for (uint32_t i = 0U; i < sim->bodyCount; ++i) {
    MODULE_TYPE(Universe, Body) *b = &sim->bodies[i];
    if (!b->trail) {
      continue;
    }
    b->trail[b->trailHead] = b->pos;
    b->trailHead = (b->trailHead + 1U) % cap;
    if (b->trailCount < cap) {
      ++b->trailCount;
    }
  }
}

static int32_t AddBody(MODULE_TYPE(Universe, SimState) *sim, const char *name,
                       MODULE_ENUM(Universe, BodyKind) kind,
                       MODULE_TYPED(Tuple, Dual, Float64) pos,
                       MODULE_TYPED(Tuple, Dual, Float64) vel, double mass,
                       double visualRadius, double orbitRefAu, uint32_t color,
                       bool hasRings, uint32_t ringColor, int32_t parentIndex) {
  MODULE_TYPE(Universe, Body) *b;
  MODULE_TYPED(Tuple, Dual, Float64) *savedTrail;
  uint32_t idx;

  if (sim->bodyCount >= MODULE_CONST(Universe, Limit, MAX_BODIES)) {
    return -1;
  }
  idx = sim->bodyCount++;
  b = &sim->bodies[idx];
  savedTrail = b->trail;
  (void)MODULE_CALL(Memory, Operations, Zero, (b, sizeof(*b)));
  b->trail = savedTrail;
  CopyLabel(b->name, sizeof(b->name), name);
  b->kind = kind;
  b->pos = pos;
  b->vel = vel;
  b->mass = mass;
  b->visualRadius = visualRadius;
  b->orbitRefAu = orbitRefAu;
  b->color = color;
  b->hasRings = hasRings;
  b->ringColor = ringColor;
  b->parentIndex = parentIndex;
  b->isStaticGlow = (kind == MODULE_CONST(Universe, BodyKind, STAR));
  return (int32_t)idx;
}

static void ComputeAccelerations(MODULE_TYPE(Universe, SimState) *sim) {
  const double eps2 = UNIVERSE_SOFTENING_AU * UNIVERSE_SOFTENING_AU;
  for (uint32_t i = 0U; i < sim->bodyCount; ++i) {
    sim->bodies[i].acc.x = 0.0;
    sim->bodies[i].acc.y = 0.0;
  }
  for (uint32_t i = 0U; i < sim->bodyCount; ++i) {
    for (uint32_t j = i + 1U; j < sim->bodyCount; ++j) {
      double dx = sim->bodies[j].pos.x - sim->bodies[i].pos.x;
      double dy = sim->bodies[j].pos.y - sim->bodies[i].pos.y;
      double dist2 = dx * dx + dy * dy + eps2;
      double dist = MODULE_IFUNC(Universe, Sqrt64)(dist2);
      double invDist3 = 1.0 / (dist2 * dist);
      double forceI = UNIVERSE_G_AU * sim->bodies[j].mass * invDist3;
      double forceJ = UNIVERSE_G_AU * sim->bodies[i].mass * invDist3;
      sim->bodies[i].acc.x += dx * forceI;
      sim->bodies[i].acc.y += dy * forceI;
      sim->bodies[j].acc.x -= dx * forceJ;
      sim->bodies[j].acc.y -= dy * forceJ;
    }
  }
}

static double ComputeTotalEnergy(const MODULE_TYPE(Universe, SimState) *sim) {
  const double eps2 = UNIVERSE_SOFTENING_AU * UNIVERSE_SOFTENING_AU;
  double kinetic = 0.0;
  double potential = 0.0;

  for (uint32_t i = 0U; i < sim->bodyCount; ++i) {
    const MODULE_TYPE(Universe, Body) *b = &sim->bodies[i];
    double v2 = b->vel.x * b->vel.x + b->vel.y * b->vel.y;
    kinetic += 0.5 * b->mass * v2;
    for (uint32_t j = i + 1U; j < sim->bodyCount; ++j) {
      double dx = sim->bodies[j].pos.x - b->pos.x;
      double dy = sim->bodies[j].pos.y - b->pos.y;
      double dist = MODULE_IFUNC(Universe, Sqrt64)(dx * dx + dy * dy + eps2);
      potential -= (UNIVERSE_G_AU * b->mass * sim->bodies[j].mass) / dist;
    }
  }
  return kinetic + potential;
}

static void StepAsteroids(MODULE_TYPE(Universe, SimState) *sim, double dt) {
  /* Asteroids respond to massive star(s) & gas giants for high FPS */
  const double eps2 = 0.0025;
  for (uint32_t a = 0U; a < sim->asteroidCount; ++a) {
    MODULE_TYPE(Universe, Asteroid) *ast = &sim->asteroids[a];
    double ax = 0.0;
    double ay = 0.0;
    for (uint32_t b = 0U; b < sim->bodyCount; ++b) {
      const MODULE_TYPE(Universe, Body) *body = &sim->bodies[b];
      if (body->mass < 5e-4) {
        continue;
      }
      double dx = body->pos.x - ast->pos.x;
      double dy = body->pos.y - ast->pos.y;
      double dist2 = dx * dx + dy * dy + eps2;
      double dist = MODULE_IFUNC(Universe, Sqrt64)(dist2);
      double invDist3 = 1.0 / (dist2 * dist);
      double f = UNIVERSE_G_AU * body->mass * invDist3;
      ax += dx * f;
      ay += dy * f;
    }
    ast->vel.x += ax * dt;
    ast->vel.y += ay * dt;
    ast->pos.x += ast->vel.x * dt;
    ast->pos.y += ast->vel.y * dt;
  }
}

static void StepPhysics(MODULE_TYPE(Universe, SimState) *sim, double days) {
  uint32_t substeps = MODULE_CONST(Universe, Limit, SUBSTEPS_BASE);
  double dt;

  if (days <= 0.0) {
    return;
  }
  if (days > 4.0) {
    substeps = 12U;
  }
  dt = days / (double)substeps;

  for (uint32_t s = 0U; s < substeps; ++s) {
    for (uint32_t i = 0U; i < sim->bodyCount; ++i) {
      MODULE_TYPE(Universe, Body) *b = &sim->bodies[i];
      b->vel.x += 0.5 * b->acc.x * dt;
      b->vel.y += 0.5 * b->acc.y * dt;
      b->pos.x += b->vel.x * dt;
      b->pos.y += b->vel.y * dt;
    }
    ComputeAccelerations(sim);
    for (uint32_t i = 0U; i < sim->bodyCount; ++i) {
      MODULE_TYPE(Universe, Body) *b = &sim->bodies[i];
      b->vel.x += 0.5 * b->acc.x * dt;
      b->vel.y += 0.5 * b->acc.y * dt;
    }
    StepAsteroids(sim, dt);
  }

  sim->simDays += days;
  sim->trailAccumDays += days;
  if (sim->trailAccumDays >= 1.25) {
    RecordTrails(sim);
    sim->trailAccumDays = 0.0;
  }

  if (sim->cam.focusBody >= 0 &&
      (uint32_t)sim->cam.focusBody < sim->bodyCount) {
    sim->cam.center = sim->bodies[sim->cam.focusBody].pos;
  }
  sim->totalEnergy = ComputeTotalEnergy(sim);
}

static void GenerateStarfield(MODULE_TYPE(Universe, SimState) *sim) {
  const uint32_t count = MODULE_CONST(Universe, Limit, MAX_STARS);
  sim->starCount = count;
  for (uint32_t i = 0U; i < count; ++i) {
    double nx = 0.0;
    double ny = 0.0;
    double bright = 0.5;
    double phase = 0.0;
    double temp = 0.5;
    (void)MODULE_CALL(Random, Distribution, F64Range,
                      (&sim->rng, 0.0, 1.0, &nx));
    (void)MODULE_CALL(Random, Distribution, F64Range,
                      (&sim->rng, 0.0, 1.0, &ny));
    (void)MODULE_CALL(Random, Distribution, F64Range,
                      (&sim->rng, 0.25, 1.0, &bright));
    (void)MODULE_CALL(Random, Distribution, F64Range,
                      (&sim->rng, 0.0, UNIVERSE_TWO_PI, &phase));
    (void)MODULE_CALL(Random, Distribution, F64Range,
                      (&sim->rng, 0.0, 1.0, &temp));
    sim->stars[i].nx = nx;
    sim->stars[i].ny = ny;
    sim->stars[i].brightness = bright;
    sim->stars[i].twinklePhase = phase;
    sim->stars[i].color =
        MODULE_CALL(Graphics, Gradient, Sample, (&sim->starSpectrum, (float)temp));
  }
}

static void PopulateOrbitPlanet(MODULE_TYPE(Universe, SimState) *sim,
                                const char *name,
                                MODULE_ENUM(Universe, BodyKind) kind,
                                double centralMass, double distanceAu,
                                double phaseRad, double mass, double radius,
                                uint32_t color, bool hasRings,
                                uint32_t ringColor, int32_t parentIdx) {
  double speed =
      MODULE_IFUNC(Universe, Sqrt64)((UNIVERSE_G_AU * centralMass) / distanceAu);
  double c = MODULE_IFUNC(Universe, Cos64)(phaseRad);
  double s = MODULE_IFUNC(Universe, Sin64)(phaseRad);
  MODULE_TYPED(Tuple, Dual, Float64) pos = {.x = distanceAu * c,
                                             .y = distanceAu * s};
  MODULE_TYPED(Tuple, Dual, Float64) vel = {.x = -speed * s, .y = speed * c};
  (void)AddBody(sim, name, kind, pos, vel, mass, radius, distanceAu, color,
                hasRings, ringColor, parentIdx);
}

static void LoadScenario(MODULE_TYPE(Universe, SimState) *sim,
                         MODULE_ENUM(Universe, Scenario) scenario) {
  sim->scenario = scenario;
  sim->bodyCount = 0U;
  sim->asteroidCount = 0U;
  sim->simDays = 0.0;
  sim->trailAccumDays = 0.0;
  sim->rogueCounter = 0U;
  sim->cam.center = (MODULE_TYPED(Tuple, Dual, Float64)){.x = 0.0, .y = 0.0};
  sim->cam.focusBody = -1;
  sim->cam.compressedScale = true;
  sim->cam.pixelsPerAu = 24.0;

  ClearTrails(sim);

  if (scenario == MODULE_CONST(Universe, Scenario, SOLAR_SYSTEM)) {
    int32_t sunIdx;
    int32_t earthIdx;
    int32_t jupIdx;
    double cometR = 0.68;
    double cometV = MODULE_IFUNC(Universe, Sqrt64)(
        UNIVERSE_G_AU * 1.0 * (2.0 / cometR - 1.0 / 6.5));

    sunIdx = AddBody(sim, "Sun", MODULE_CONST(Universe, BodyKind, STAR),
                     (MODULE_TYPED(Tuple, Dual, Float64)){.x = 0.0, .y = 0.0},
                     (MODULE_TYPED(Tuple, Dual, Float64)){.x = 0.0, .y = 0.0},
                     1.0, 14.0, 0.0, UINT32_C(0xFFFFD166), false, 0U, -1);

    PopulateOrbitPlanet(sim, "Mercury",
                        MODULE_CONST(Universe, BodyKind, PLANET), 1.0, 0.39,
                        0.4, 1.66e-7, 2.5, UINT32_C(0xFFB5ABA0), false, 0U,
                        sunIdx);
    PopulateOrbitPlanet(sim, "Venus", MODULE_CONST(Universe, BodyKind, PLANET),
                        1.0, 0.72, 2.1, 2.45e-6, 4.0, UINT32_C(0xFFE8C07D),
                        false, 0U, sunIdx);
    PopulateOrbitPlanet(sim, "Earth", MODULE_CONST(Universe, BodyKind, PLANET),
                        1.0, 1.00, 3.8, 3.00e-6, 4.4, UINT32_C(0xFF4EA8DE),
                        false, 0U, sunIdx);
    earthIdx = (int32_t)sim->bodyCount - 1;
    {
      /* Moon orbiting Earth (slightly exaggerated orbit for visual clarity) */
      const MODULE_TYPE(Universe, Body) *earth = &sim->bodies[earthIdx];
      double mr = 0.11;
      double mv =
          MODULE_IFUNC(Universe, Sqrt64)((UNIVERSE_G_AU * earth->mass) / mr);
      (void)AddBody(sim, "Moon", MODULE_CONST(Universe, BodyKind, MOON),
                    (MODULE_TYPED(Tuple, Dual, Float64)){.x = earth->pos.x + mr,
                                                         .y = earth->pos.y},
                    (MODULE_TYPED(Tuple, Dual, Float64)){.x = earth->vel.x,
                                                         .y = earth->vel.y + mv},
                    3.7e-8, 1.8, mr, UINT32_C(0xFFCBD5E1), false, 0U, earthIdx);
    }

    PopulateOrbitPlanet(sim, "Mars", MODULE_CONST(Universe, BodyKind, PLANET),
                        1.0, 1.52, 5.2, 3.23e-7, 3.4, UINT32_C(0xFFE76F51),
                        false, 0U, sunIdx);
    PopulateOrbitPlanet(sim, "Jupiter",
                        MODULE_CONST(Universe, BodyKind, PLANET), 1.0, 5.20,
                        1.05, 9.54e-4, 9.0, UINT32_C(0xFFDDA15E), false, 0U,
                        sunIdx);
    jupIdx = (int32_t)sim->bodyCount - 1;
    {
      /* Europa orbiting Jupiter */
      const MODULE_TYPE(Universe, Body) *jup = &sim->bodies[jupIdx];
      double er = 0.24;
      double ev =
          MODULE_IFUNC(Universe, Sqrt64)((UNIVERSE_G_AU * jup->mass) / er);
      (void)AddBody(sim, "Europa", MODULE_CONST(Universe, BodyKind, MOON),
                    (MODULE_TYPED(Tuple, Dual, Float64)){.x = jup->pos.x,
                                                         .y = jup->pos.y + er},
                    (MODULE_TYPED(Tuple, Dual, Float64)){.x = jup->vel.x - ev,
                                                         .y = jup->vel.y},
                    2.4e-8, 2.0, er, UINT32_C(0xFFF1FAEE), false, 0U, jupIdx);
    }

    PopulateOrbitPlanet(sim, "Saturn", MODULE_CONST(Universe, BodyKind, PLANET),
                        1.0, 9.58, 2.75, 2.86e-4, 7.6, UINT32_C(0xFFE9D8A6),
                        true, UINT32_C(0xFFCBB682), sunIdx);
    PopulateOrbitPlanet(sim, "Uranus", MODULE_CONST(Universe, BodyKind, PLANET),
                        1.0, 19.20, 4.45, 4.37e-5, 5.6, UINT32_C(0xFF90E0EF),
                        false, 0U, sunIdx);
    PopulateOrbitPlanet(sim, "Neptune",
                        MODULE_CONST(Universe, BodyKind, PLANET), 1.0, 30.05,
                        0.15, 5.15e-5, 5.4, UINT32_C(0xFF4361EE), false, 0U,
                        sunIdx);
    PopulateOrbitPlanet(sim, "Pluto", MODULE_CONST(Universe, BodyKind, DWARF),
                        1.0, 39.48, 3.10, 6.5e-9, 2.4, UINT32_C(0xFFC9ADA7),
                        false, 0U, sunIdx);

    /* Halley-like eccentric comet */
    (void)AddBody(sim, "Comet", MODULE_CONST(Universe, BodyKind, COMET),
                  (MODULE_TYPED(Tuple, Dual, Float64)){.x = cometR, .y = 0.0},
                  (MODULE_TYPED(Tuple, Dual, Float64)){.x = 0.0, .y = cometV},
                  1.0e-11, 2.5, 6.5, UINT32_C(0xFF72EFDD), false, 0U, sunIdx);

    /* Main Asteroid Belt (2.2 - 3.3 AU) */
    sim->asteroidCount = 140U;
    for (uint32_t i = 0U; i < sim->asteroidCount; ++i) {
      double r = 2.6;
      double angle = 0.0;
      double speed;
      double c;
      double s;
      double shade = 0.5;
      uint8_t g;
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 2.2, 3.3, &r));
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 0.0, UNIVERSE_TWO_PI, &angle));
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 0.45, 0.85, &shade));
      speed = MODULE_IFUNC(Universe, Sqrt64)(UNIVERSE_G_AU / r);
      c = MODULE_IFUNC(Universe, Cos64)(angle);
      s = MODULE_IFUNC(Universe, Sin64)(angle);
      g = (uint8_t)(shade * 220.0);
      sim->asteroids[i].pos =
          (MODULE_TYPED(Tuple, Dual, Float64)){.x = r * c, .y = r * s};
      sim->asteroids[i].vel =
          (MODULE_TYPED(Tuple, Dual, Float64)){.x = -speed * s, .y = speed * c};
      sim->asteroids[i].color =
          MODULE_CALL(Graphics, Color, Pack, (0xFFU, g, g, (uint8_t)(g + 12U)));
      sim->asteroids[i].size = (i % 7U == 0U) ? 2U : 1U;
    }

    sim->daysPerSec = 42.0;
    SetStatusBanner(sim, "Loaded: Solar System (J2000-style Keplerian + N-Body)");
  } else if (scenario == MODULE_CONST(Universe, Scenario, BINARY_SYSTEM)) {
    double sep = 0.9;
    double m1 = 0.85;
    double m2 = 0.65;
    double mTot = m1 + m2;
    double r1 = sep * (m2 / mTot);
    double r2 = sep * (m1 / mTot);
    double vOrb = MODULE_IFUNC(Universe, Sqrt64)(UNIVERSE_G_AU * mTot / sep);
    double v1 = vOrb * (m2 / mTot);
    double v2 = vOrb * (m1 / mTot);

    (void)AddBody(sim, "Sol-A", MODULE_CONST(Universe, BodyKind, STAR),
                  (MODULE_TYPED(Tuple, Dual, Float64)){.x = -r1, .y = 0.0},
                  (MODULE_TYPED(Tuple, Dual, Float64)){.x = 0.0, .y = -v1}, m1,
                  11.5, 0.0, UINT32_C(0xFFFFB703), false, 0U, -1);
    (void)AddBody(sim, "Sol-B", MODULE_CONST(Universe, BodyKind, STAR),
                  (MODULE_TYPED(Tuple, Dual, Float64)){.x = r2, .y = 0.0},
                  (MODULE_TYPED(Tuple, Dual, Float64)){.x = 0.0, .y = v2}, m2,
                  10.0, 0.0, UINT32_C(0xFF7BDFF2), false, 0U, -1);

    PopulateOrbitPlanet(sim, "Aether", MODULE_CONST(Universe, BodyKind, PLANET),
                        mTot, 2.8, 0.7, 2.0e-5, 4.5, UINT32_C(0xFF90BE6D),
                        false, 0U, -1);
    PopulateOrbitPlanet(sim, "Boreas", MODULE_CONST(Universe, BodyKind, PLANET),
                        mTot, 4.6, 2.4, 8.0e-5, 6.2, UINT32_C(0xFFF9844A),
                        true, UINT32_C(0xFFF3C583), -1);
    PopulateOrbitPlanet(sim, "Cygnus", MODULE_CONST(Universe, BodyKind, PLANET),
                        mTot, 7.5, 4.0, 1.5e-4, 7.5, UINT32_C(0xFF4CC9F0),
                        false, 0U, -1);
    PopulateOrbitPlanet(sim, "Dione", MODULE_CONST(Universe, BodyKind, PLANET),
                        mTot, 11.4, 5.1, 4.0e-5, 5.2, UINT32_C(0xFFB5179E),
                        false, 0U, -1);
    PopulateOrbitPlanet(sim, "Erebus", MODULE_CONST(Universe, BodyKind, DWARF),
                        mTot, 16.5, 1.3, 1.0e-5, 3.6, UINT32_C(0xFF94A3B8),
                        false, 0U, -1);

    sim->asteroidCount = 120U;
    for (uint32_t i = 0U; i < sim->asteroidCount; ++i) {
      double r = 6.0;
      double angle = 0.0;
      double speed;
      double c;
      double s;
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 5.4, 6.5, &r));
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 0.0, UNIVERSE_TWO_PI, &angle));
      speed = MODULE_IFUNC(Universe, Sqrt64)(UNIVERSE_G_AU * mTot / r);
      c = MODULE_IFUNC(Universe, Cos64)(angle);
      s = MODULE_IFUNC(Universe, Sin64)(angle);
      sim->asteroids[i].pos =
          (MODULE_TYPED(Tuple, Dual, Float64)){.x = r * c, .y = r * s};
      sim->asteroids[i].vel =
          (MODULE_TYPED(Tuple, Dual, Float64)){.x = -speed * s, .y = speed * c};
      sim->asteroids[i].color = UINT32_C(0xFF9EC5E8);
      sim->asteroids[i].size = (i % 6U == 0U) ? 2U : 1U;
    }

    sim->cam.pixelsPerAu = 28.0;
    sim->daysPerSec = 36.0;
    SetStatusBanner(sim, "Loaded: Binary Star System (Circumbinary Orbits)");
  } else {
    /* Proto-Planetary Disk */
    double starMass = 1.6;
    (void)AddBody(sim, "Rigel-0", MODULE_CONST(Universe, BodyKind, STAR),
                  (MODULE_TYPED(Tuple, Dual, Float64)){.x = 0.0, .y = 0.0},
                  (MODULE_TYPED(Tuple, Dual, Float64)){.x = 0.0, .y = 0.0},
                  starMass, 13.0, 0.0, UINT32_C(0xFFA8DADC), false, 0U, -1);

    for (uint32_t i = 0U; i < 14U; ++i) {
      char name[24] = {0};
      size_t written = 0U;
      double r = 0.9 + (double)i * 1.15;
      double angle = 0.0;
      double mass = 1e-5;
      double temp = 0.5;
      uint32_t col;
      (void)MODULE_CALL(Text, Format, Buffer,
                        (name, sizeof(name), &written, "Proto-%u", i + 1U));
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 0.0, UNIVERSE_TWO_PI, &angle));
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 5e-6, 4e-4, &mass));
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 0.1, 0.95, &temp));
      col = MODULE_CALL(Graphics, Gradient, Sample,
                        (&sim->starSpectrum, (float)temp));
      PopulateOrbitPlanet(sim, name, MODULE_CONST(Universe, BodyKind, PLANET),
                          starMass, r, angle, mass, 2.4 + (double)(i % 5U) * 0.9,
                          col, (i == 7U || i == 11U), UINT32_C(0xFF94A3B8), 0);
    }

    sim->asteroidCount = MODULE_CONST(Universe, Limit, MAX_ASTEROIDS);
    for (uint32_t i = 0U; i < sim->asteroidCount; ++i) {
      double r = 4.0;
      double angle = 0.0;
      double speed;
      double c;
      double s;
      double t = 0.0;
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 1.2, 16.0, &r));
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 0.0, UNIVERSE_TWO_PI, &angle));
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 0.0, 1.0, &t));
      speed = MODULE_IFUNC(Universe, Sqrt64)(UNIVERSE_G_AU * starMass / r);
      c = MODULE_IFUNC(Universe, Cos64)(angle);
      s = MODULE_IFUNC(Universe, Sin64)(angle);
      sim->asteroids[i].pos =
          (MODULE_TYPED(Tuple, Dual, Float64)){.x = r * c, .y = r * s};
      sim->asteroids[i].vel =
          (MODULE_TYPED(Tuple, Dual, Float64)){.x = -speed * s, .y = speed * c};
      sim->asteroids[i].color =
          MODULE_CALL(Graphics, Gradient, Sample, (&sim->cometGradient, (float)t));
      sim->asteroids[i].size = (i % 8U == 0U) ? 2U : 1U;
    }

    sim->cam.pixelsPerAu = 26.0;
    sim->daysPerSec = 48.0;
    SetStatusBanner(sim, "Loaded: Proto-Planetary Disk (Procedural Xoshiro)");
  }

  ComputeAccelerations(sim);
  RecordTrails(sim);
  sim->totalEnergy = ComputeTotalEnergy(sim);
  sim->initialEnergy = sim->totalEnergy;
}

static void SpawnRogueBody(MODULE_TYPE(Universe, SimState) *sim,
                           MODULE_TYPED(Tuple, Dual, Float64) worldPos) {
  char name[24] = {0};
  size_t written = 0U;
  double dist = MODULE_IFUNC(Universe, Sqrt64)(
      worldPos.x * worldPos.x + worldPos.y * worldPos.y);
  double speed = dist > 0.25
                     ? MODULE_IFUNC(Universe, Sqrt64)(UNIVERSE_G_AU / dist) * 0.92
                     : 0.015;
  double vx = dist > 1e-6 ? -worldPos.y / dist * speed : speed;
  double vy = dist > 1e-6 ? worldPos.x / dist * speed : 0.0;
  double colorT = 0.5;
  uint32_t color;

  (void)MODULE_CALL(Random, Distribution, F64Range,
                    (&sim->rng, 0.0, 1.0, &colorT));
  color =
      MODULE_CALL(Graphics, Gradient, Sample, (&sim->starSpectrum, (float)colorT));
  ++sim->rogueCounter;
  (void)MODULE_CALL(Text, Format, Buffer,
                    (name, sizeof(name), &written, "Rogue-%u",
                     sim->rogueCounter));
  if (AddBody(sim, name, MODULE_CONST(Universe, BodyKind, ROGUE), worldPos,
              (MODULE_TYPED(Tuple, Dual, Float64)){.x = vx, .y = vy}, 4.5e-4,
              4.2, dist, color, false, 0U, -1) >= 0) {
    char msg[64] = {0};
    (void)MODULE_CALL(Text, Format, Buffer,
                      (msg, sizeof(msg), &written, "Spawned %s", name));
    SetStatusBanner(sim, msg);
  } else {
    SetStatusBanner(sim, "Body limit reached (48)");
  }
}

/* ========================================================================== */
/* Simulation Lifecycle                                                       */
/* ========================================================================== */

static OPSTATUS InitSimulation(MODULE_TYPE(Universe, SimState) *sim,
                               MODULE_ENUM(Universe, Scenario) scenario) {
  OPSTATUS st;
  const uint32_t maxBodies = MODULE_CONST(Universe, Limit, MAX_BODIES);
  const uint32_t maxAsteroids = MODULE_CONST(Universe, Limit, MAX_ASTEROIDS);
  const uint32_t maxStars = MODULE_CONST(Universe, Limit, MAX_STARS);
  const uint32_t trailCap = MODULE_CONST(Universe, Limit, TRAIL_CAPACITY);

  (void)MODULE_CALL(Memory, Operations, Zero, (sim, sizeof(*sim)));
  sim->arenaStorage = gArenaBuffer;
  st = MODULE_CALL(Memory, Arena, CreateBuffer,
                   (&sim->arena, gArenaBuffer, UNIVERSE_ARENA_CAPACITY));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }

  st = MODULE_CALL(Memory, Arena, AllocArray,
                   (&sim->arena, &sim->bodies, maxBodies, sizeof(*sim->bodies)));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }
  for (uint32_t i = 0U; i < maxBodies; ++i) {
    st = MODULE_CALL(Memory, Arena, AllocArray,
                     (&sim->arena, &sim->bodies[i].trail, trailCap,
                      sizeof(MODULE_TYPED(Tuple, Dual, Float64))));
    if (st != STATUS_CONST(SUCCESS)) {
      return st;
    }
  }
  st = MODULE_CALL(Memory, Arena, AllocArray,
                   (&sim->arena, &sim->asteroids, maxAsteroids,
                    sizeof(*sim->asteroids)));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }
  st = MODULE_CALL(Memory, Arena, AllocArray,
                   (&sim->arena, &sim->stars, maxStars, sizeof(*sim->stars)));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }

  st = MODULE_CALL(Random, Source, InitWithState,
                   (&sim->rng, MODULE_CALL(Random, Xoshiro, Descriptor, ()),
                    &sim->rngState, sizeof(sim->rngState),
                    UINT64_C(0xC053E4012026), CALLABLE_EMPTY));
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }

  /* Gradients: O/B/A/F/G/K/M star colors, solar corona, and comet tail */
  (void)MODULE_CALL(Graphics, Gradient, Create, (&sim->starSpectrum, 5U));
  (void)MODULE_CALL(Graphics, Gradient, AddStop,
                    (&sim->starSpectrum, 0.0f, UINT32_C(0xFF8FB8FF)));
  (void)MODULE_CALL(Graphics, Gradient, AddStop,
                    (&sim->starSpectrum, 0.28f, UINT32_C(0xFFEAF2FF)));
  (void)MODULE_CALL(Graphics, Gradient, AddStop,
                    (&sim->starSpectrum, 0.55f, UINT32_C(0xFFFFF0A8)));
  (void)MODULE_CALL(Graphics, Gradient, AddStop,
                    (&sim->starSpectrum, 0.80f, UINT32_C(0xFFFFB070)));
  (void)MODULE_CALL(Graphics, Gradient, AddStop,
                    (&sim->starSpectrum, 1.0f, UINT32_C(0xFFFF7A66)));

  (void)MODULE_CALL(Graphics, Gradient, Create, (&sim->coronaGradient, 4U));
  (void)MODULE_CALL(Graphics, Gradient, AddStop,
                    (&sim->coronaGradient, 0.0f, UINT32_C(0xC0FFF3B0)));
  (void)MODULE_CALL(Graphics, Gradient, AddStop,
                    (&sim->coronaGradient, 0.35f, UINT32_C(0x66FFB703)));
  (void)MODULE_CALL(Graphics, Gradient, AddStop,
                    (&sim->coronaGradient, 0.72f, UINT32_C(0x28FB8500)));
  (void)MODULE_CALL(Graphics, Gradient, AddStop,
                    (&sim->coronaGradient, 1.0f, UINT32_C(0x00FF5500)));

  (void)MODULE_CALL(Graphics, Gradient, Create, (&sim->cometGradient, 3U));
  (void)MODULE_CALL(Graphics, Gradient, AddStop,
                    (&sim->cometGradient, 0.0f, UINT32_C(0xFFCAF0F8)));
  (void)MODULE_CALL(Graphics, Gradient, AddStop,
                    (&sim->cometGradient, 0.5f, UINT32_C(0xFF48CAE4)));
  (void)MODULE_CALL(Graphics, Gradient, AddStop,
                    (&sim->cometGradient, 1.0f, UINT32_C(0xFF3A506B)));

  sim->calendarPolicy = MODULE_CALL(Chrono, Calendar, GregorianPolicy, ());
  sim->epochDate.year = 2026;
  sim->epochDate.month = 1U;
  sim->epochDate.day = 1U;

  sim->running = true;
  sim->paused = false;
  sim->showOrbits = true;
  sim->showLabels = true;
  sim->showVectors = false;
  sim->showHud = true;

  GenerateStarfield(sim);
  LoadScenario(sim, scenario);
  return STATUS_CONST(SUCCESS);
}

static void DestroySimulation(MODULE_TYPE(Universe, SimState) *sim) {
  (void)MODULE_CALL(Graphics, Gradient, Destroy, (&sim->cometGradient));
  (void)MODULE_CALL(Graphics, Gradient, Destroy, (&sim->coronaGradient));
  (void)MODULE_CALL(Graphics, Gradient, Destroy, (&sim->starSpectrum));
  MODULE_CALL(Random, Source, Destroy, (&sim->rng));
  (void)MODULE_CALL(Memory, Arena, Destroy, (&sim->arena));
}

/* ========================================================================== */
/* Shared Pixel Renderer (Used by BOTH GUI Window & TUI Half-Blocks)          */
/* ========================================================================== */

static uint32_t ScaleColorRGB(uint32_t argb, double factor) {
  uint8_t a = MODULE_CALL(Graphics, Color, Alpha, (argb));
  uint32_t r = (uint32_t)((double)MODULE_CALL(Graphics, Color, Red, (argb)) * factor);
  uint32_t g = (uint32_t)((double)MODULE_CALL(Graphics, Color, Green, (argb)) * factor);
  uint32_t b = (uint32_t)((double)MODULE_CALL(Graphics, Color, Blue, (argb)) * factor);
  if (r > 255U) { r = 255U; }
  if (g > 255U) { g = 255U; }
  if (b > 255U) { b = 255U; }
  return MODULE_CALL(Graphics, Color, Pack, (a, (uint8_t)r, (uint8_t)g, (uint8_t)b));
}

static void RenderUniversePixels(const MODULE_TYPE(Universe, SimState) *sim,
                                 MODULE_TYPE(Graphics, Canvas) *canvas,
                                 bool drawTextOverlay) {
  uint32_t width = canvas->size.x;
  uint32_t height = canvas->size.y;
  const uint32_t trailCap = MODULE_CONST(Universe, Limit, TRAIL_CAPACITY);
  const MODULE_TYPE(Graphics, FontData) *font =
      &MODULE_NS(Graphics, Font, VGA8x8);

  /* 1. Deep space background */
  (void)MODULE_CALL(Graphics, Canvas, FillPixel, (canvas, UINT32_C(0xFF040712)));

  /* 2. Twinkling spectral starfield */
  for (uint32_t i = 0U; i < sim->starCount; ++i) {
    const MODULE_TYPE(Universe, BackgroundStar) *st = &sim->stars[i];
    uint32_t sx = (uint32_t)(st->nx * (double)(width > 1U ? width - 1U : 1U));
    uint32_t sy = (uint32_t)(st->ny * (double)(height > 1U ? height - 1U : 1U));
    double twinkle =
        0.62 + 0.38 * MODULE_IFUNC(Universe, Sin64)(
                          (double)sim->frameCount * 0.045 + st->twinklePhase);
    uint32_t col = ScaleColorRGB(st->color, st->brightness * twinkle);
    (void)MODULE_CALL(Graphics, Canvas, SetPixel,
                      (canvas,
                       (MODULE_TYPED(Tuple, Dual, UInt32)){.x = sx, .y = sy},
                       col));
  }

  /* 3. Reference circular orbit ellipses (when origin-centered) */
  if (sim->showOrbits && sim->cam.focusBody < 0 &&
      sim->scenario == MODULE_CONST(Universe, Scenario, SOLAR_SYSTEM)) {
    MODULE_TYPED(Tuple, Dual, Int32) origin = WorldToScreen(
        &sim->cam, (MODULE_TYPED(Tuple, Dual, Float64)){.x = 0.0, .y = 0.0},
        width, height);
    for (uint32_t i = 0U; i < sim->bodyCount; ++i) {
      const MODULE_TYPE(Universe, Body) *b = &sim->bodies[i];
      if (b->kind != MODULE_CONST(Universe, BodyKind, PLANET) &&
          b->kind != MODULE_CONST(Universe, BodyKind, DWARF)) {
        continue;
      }
      double pr = sim->cam.compressedScale
                      ? CompressDistance(b->orbitRefAu) * sim->cam.pixelsPerAu
                      : b->orbitRefAu * sim->cam.pixelsPerAu;
      if (pr >= 4.0 && pr < (double)(width * 2U)) {
        MODULE_TYPE(Graphics, Brush) orbitBrush =
            MODULE_CALL(Graphics, Raster, BrushColorBlended,
                        (UINT32_C(0x36475E82),
                         MODULE_CONST(Graphics, BlendMode, ALPHA)));
        (void)MODULE_CALL(Graphics, Raster, CircleAA,
                          (canvas, origin, (uint32_t)pr, orbitBrush));
      }
    }
  }

  /* 4. Main-belt asteroids / proto-planetary dust */
  for (uint32_t i = 0U; i < sim->asteroidCount; ++i) {
    const MODULE_TYPE(Universe, Asteroid) *ast = &sim->asteroids[i];
    MODULE_TYPED(Tuple, Dual, Int32) pt =
        WorldToScreen(&sim->cam, ast->pos, width, height);
    if (pt.x >= 0 && pt.x < (int32_t)width && pt.y >= 0 &&
        pt.y < (int32_t)height) {
      (void)MODULE_CALL(Graphics, Canvas, SetPixel,
                        (canvas,
                         (MODULE_TYPED(Tuple, Dual, UInt32)){
                             .x = (uint32_t)pt.x, .y = (uint32_t)pt.y},
                         ast->color));
      if (ast->size > 1U && pt.x + 1 < (int32_t)width) {
        (void)MODULE_CALL(Graphics, Canvas, SetPixel,
                          (canvas,
                           (MODULE_TYPED(Tuple, Dual, UInt32)){
                               .x = (uint32_t)(pt.x + 1), .y = (uint32_t)pt.y},
                           ScaleColorRGB(ast->color, 0.7)));
      }
    }
  }

  /* 5. Orbital trails (fading LineAA) */
  if (sim->showOrbits) {
    for (uint32_t i = 0U; i < sim->bodyCount; ++i) {
      const MODULE_TYPE(Universe, Body) *b = &sim->bodies[i];
      if (!b->trail || b->trailCount < 2U) {
        continue;
      }
      uint32_t start =
          (b->trailHead + trailCap - b->trailCount) % trailCap;
      for (uint32_t k = 1U; k < b->trailCount; ++k) {
        uint32_t i0 = (start + k - 1U) % trailCap;
        uint32_t i1 = (start + k) % trailCap;
        MODULE_TYPED(Tuple, Dual, Int32) p0 =
            WorldToScreen(&sim->cam, b->trail[i0], width, height);
        MODULE_TYPED(Tuple, Dual, Int32) p1 =
            WorldToScreen(&sim->cam, b->trail[i1], width, height);
        double fade = (double)k / (double)b->trailCount;
        uint8_t alpha = (uint8_t)(fade * fade * 190.0);
        uint32_t col = (b->color & UINT32_C(0x00FFFFFF)) |
                       ((uint32_t)alpha << 24U);
        MODULE_TYPE(Graphics, Brush) trailBrush =
            MODULE_CALL(Graphics, Raster, BrushColorBlended,
                        (col, MODULE_CONST(Graphics, BlendMode, ALPHA)));
        (void)MODULE_CALL(Graphics, Raster, LineAA,
                          (canvas, p0, p1, trailBrush));
      }
    }
  }

  /* 6. Celestial bodies (corona glow, comet tail, rings, planet body, vectors) */
  {
    uint32_t minDim = width < height ? width : height;
    double viewportScale = MODULE_CALL(Math, Clamp, Float64, Apply,
                                       ((double)minDim / 600.0, 0.14, 1.5));
    double zoomScale = MODULE_IFUNC(Universe, Sqrt64)(
        MODULE_CALL(Math, Clamp, Float64, Apply,
                    (sim->cam.pixelsPerAu / 24.0, 0.12, 8.0)));
    double bodyScale = viewportScale * zoomScale;
    double maxStarRad = (double)minDim * 0.16;
    if (maxStarRad < 3.0) {
      maxStarRad = 3.0;
    }

    for (uint32_t i = 0U; i < sim->bodyCount; ++i) {
      const MODULE_TYPE(Universe, Body) *b = &sim->bodies[i];
      MODULE_TYPED(Tuple, Dual, Int32) sc =
          WorldToScreen(&sim->cam, b->pos, width, height);
      double maxRad = b->isStaticGlow ? maxStarRad : 22.0;
      double scaledR = MODULE_CALL(Math, Clamp, Float64, Apply,
                                   (b->visualRadius * bodyScale, 1.0, maxRad));
      uint32_t rad = (uint32_t)(scaledR + 0.5);
      MODULE_TYPE(Graphics, Brush) bodyBrush =
          MODULE_CALL(Graphics, Raster, BrushColor, (b->color));

      if (b->isStaticGlow && minDim >= 60U && rad < 2U) {
        rad = 2U;
      } else if (rad < 1U) {
        rad = 1U;
      }

      if (sc.x < -64 || sc.x > (int32_t)width + 64 || sc.y < -64 ||
          sc.y > (int32_t)height + 64) {
        continue;
      }

      /* Star corona glow with additive blending */
      if (b->isStaticGlow) {
        uint32_t glowLayers = rad >= 6U ? 5U : (rad >= 3U ? 3U : 2U);
        double glowStep =
            MODULE_CALL(Math, Clamp, Float64, Apply, (4.0 * bodyScale, 1.0, 6.0));
        for (uint32_t g = glowLayers; g >= 1U; --g) {
          float t = (float)g / (float)(glowLayers + 1U);
          uint32_t glowCol =
              MODULE_CALL(Graphics, Gradient, Sample, (&sim->coronaGradient, t));
          if (b->color != UINT32_C(0xFFFFD166)) {
            glowCol = MODULE_CALL(Graphics, Color, Lerp,
                                  (glowCol, b->color, 0.45f));
          }
          MODULE_TYPE(Graphics, Brush) glowBrush =
              MODULE_CALL(Graphics, Raster, BrushColorBlended,
                          (glowCol, MODULE_CONST(Graphics, BlendMode, ADD)));
          uint32_t glowRad = rad + (uint32_t)((double)g * glowStep + 0.5);
          (void)MODULE_CALL(Graphics, Raster, FillCircle,
                            (canvas, sc, glowRad, glowBrush));
        }
      }

      /* Comet ion tail pointing away from origin */
      if (b->kind == MODULE_CONST(Universe, BodyKind, COMET)) {
        double dist = MODULE_IFUNC(Universe, Sqrt64)(
            b->pos.x * b->pos.x + b->pos.y * b->pos.y);
        if (dist > 0.05) {
          double ux = b->pos.x / dist;
          double uy = b->pos.y / dist;
          double baseTail =
              MODULE_CALL(Math, Clamp, Float64, Apply,
                          (46.0 / (0.6 + dist * 0.4), 10.0, 48.0));
          int32_t tailLen =
              (int32_t)MODULE_CALL(Math, Clamp, Float64, Apply,
                                   (baseTail * viewportScale, 4.0, 48.0));
          MODULE_TYPED(Tuple, Dual, Int32) tailEnd = {
              .x = sc.x + (int32_t)(ux * (double)tailLen),
              .y = sc.y + (int32_t)(uy * (double)tailLen),
          };
          MODULE_TYPE(Graphics, Brush) tailBrush =
              MODULE_CALL(Graphics, Raster, BrushColorBlended,
                          (UINT32_C(0xAA48CAE4),
                           MODULE_CONST(Graphics, BlendMode, ALPHA)));
          (void)MODULE_CALL(Graphics, Raster, LineAA,
                            (canvas, sc, tailEnd, tailBrush));
        }
      }

      /* Planetary rings (Saturn, ringed proto-planets) */
      if (b->hasRings) {
        uint32_t ringPad = rad >= 4U ? 4U : 1U;
        MODULE_TYPE(Graphics, Brush) ringBrush =
            MODULE_CALL(Graphics, Raster, BrushColorBlended,
                        ((b->ringColor & UINT32_C(0x00FFFFFF)) |
                             UINT32_C(0xCC000000),
                         MODULE_CONST(Graphics, BlendMode, ALPHA)));
        (void)MODULE_CALL(Graphics, Raster, Ellipse,
                          (canvas, sc,
                           (MODULE_TYPED(Tuple, Dual, UInt32)){
                               .x = rad * 2U + ringPad,
                               .y = rad / 2U + (rad >= 4U ? 2U : 1U)},
                           ringBrush));
        if (rad >= 3U) {
          (void)MODULE_CALL(Graphics, Raster, Ellipse,
                            (canvas, sc,
                             (MODULE_TYPED(Tuple, Dual, UInt32)){
                                 .x = rad * 2U + 1U, .y = rad / 2U + 1U},
                             ringBrush));
        }
      }

      /* Body sphere + bright specular rim */
      (void)MODULE_CALL(Graphics, Raster, FillCircle,
                        (canvas, sc, rad, bodyBrush));
      if (rad >= 4U) {
        MODULE_TYPED(Tuple, Dual, Int32) spec = {
            .x = sc.x - (int32_t)(rad / 3U),
            .y = sc.y - (int32_t)(rad / 3U),
        };
        uint32_t hiCol =
            MODULE_CALL(Graphics, Color, Lerp,
                        (b->color, UINT32_C(0xFFFFFFFF), 0.45f));
        (void)MODULE_CALL(Graphics, Raster, FillCircle,
                          (canvas, spec, rad / 3U,
                           MODULE_CALL(Graphics, Raster, BrushColor, (hiCol))));
      }

      /* Selection ring for followed body */
      if (sim->cam.focusBody == (int32_t)i) {
        uint32_t selPad = rad >= 4U ? 5U : 2U;
        MODULE_TYPE(Graphics, Brush) selBrush =
            MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFF00F5D4)));
        (void)MODULE_CALL(Graphics, Raster, CircleAA,
                          (canvas, sc, rad + selPad, selBrush));
      }

      /* Velocity vectors */
      if (sim->showVectors && !b->isStaticGlow) {
        MODULE_TYPED(Tuple, Dual, Int32) vEnd = {
            .x = sc.x + (int32_t)(b->vel.x * 1600.0 * viewportScale),
            .y = sc.y + (int32_t)(b->vel.y * 1600.0 * viewportScale),
        };
        MODULE_TYPE(Graphics, Brush) vBrush =
            MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFF52B788)));
        (void)MODULE_CALL(Graphics, Raster, LineAA, (canvas, sc, vEnd, vBrush));
      }

      /* GUI planet labels */
      if (drawTextOverlay && sim->showLabels &&
          b->kind != MODULE_CONST(Universe, BodyKind, MOON) && sc.x >= 0 &&
          sc.y >= 10 && sc.x + 8 < (int32_t)width &&
          sc.y + (int32_t)rad + 12 < (int32_t)height) {
        MODULE_TYPE(Graphics, Brush) labelBrush =
            MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFFE2E8F0)));
        (void)MODULE_CALL(
            Graphics, Font, Draw,
            (canvas,
             (MODULE_TYPED(Tuple, Dual, UInt32)){
                 .x = (uint32_t)(sc.x + (int32_t)rad + 3),
                 .y = (uint32_t)(sc.y - 4)},
             font, b->name, labelBrush));
      }
    }
  }

  /* 7. GUI translucent HUD overlay */
  if (drawTextOverlay && sim->showHud && width >= 420U && height >= 200U) {
    char line1[128] = {0};
    char line2[128] = {0};
    char line3[128] = {0};
    size_t written = 0U;
    MODULE_TYPE(Chrono, Date) curDate = sim->epochDate;
    MODULE_TYPE(Graphics, Brush) panelBg =
        MODULE_CALL(Graphics, Raster, BrushColorBlended,
                    (UINT32_C(0xB80B132B),
                     MODULE_CONST(Graphics, BlendMode, ALPHA)));
    MODULE_TYPE(Graphics, Brush) panelBorder =
        MODULE_CALL(Graphics, Raster, BrushColorBlended,
                    (UINT32_C(0xCC3A506B),
                     MODULE_CONST(Graphics, BlendMode, ALPHA)));
    MODULE_TYPE(Graphics, Brush) textMain =
        MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFFF8F9FA)));
    MODULE_TYPE(Graphics, Brush) textAccent =
        MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFF4CC9F0)));
    MODULE_TYPED(Tuple, Quad, UInt32) hudBox = {
        .left = 10U, .top = 10U, .right = 470U, .bottom = 52U};
    MODULE_TYPED(Tuple, Quad, UInt32) bottomBar = {
        .left = 10U,
        .top = height - 28U,
        .right = width - 10U,
        .bottom = height - 8U};

    (void)MODULE_CALL(Chrono, Calendar, Date, AddDays,
                      (&sim->calendarPolicy, sim->epochDate,
                       (int64_t)sim->simDays, &curDate));

    (void)MODULE_CALL(Graphics, Raster, FillRoundedRectangle,
                      (canvas, hudBox, 6U, panelBg));
    (void)MODULE_CALL(Graphics, Raster, Rectangle,
                      (canvas, hudBox, panelBorder));

    (void)MODULE_CALL(
        Text, Format, Buffer,
        (line1, sizeof(line1), &written,
         "COSMERON UNIVERSE | %s | %04d-%02u-%02u",
         ScenarioName(sim->scenario), (int)curDate.year,
         (unsigned)curDate.month, (unsigned)curDate.day));
    (void)MODULE_CALL(
        Text, Format, Buffer,
        (line2, sizeof(line2), &written,
         "FPS:%u | Warp:%.0fd/s | Scale:%s | Bodies:%u+%u | %s",
         (unsigned)sim->fps, sim->daysPerSec,
         sim->cam.compressedScale ? "Compressed" : "Linear",
         (unsigned)sim->bodyCount, (unsigned)sim->asteroidCount,
         sim->paused ? "PAUSED" : "RUNNING"));

    (void)MODULE_CALL(Graphics, Font, Draw,
                      (canvas,
                       (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 18U, .y = 18U},
                       font, line1, textAccent));
    (void)MODULE_CALL(Graphics, Font, Draw,
                      (canvas,
                       (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 18U, .y = 32U},
                       font, line2, textMain));

    (void)MODULE_CALL(Graphics, Raster, FillRoundedRectangle,
                      (canvas, bottomBar, 4U, panelBg));
    (void)MODULE_CALL(
        Text, Format, Buffer,
        (line3, sizeof(line3), &written,
         "WASD:Pan  Scroll/+/-:Zoom  [/]:Warp  Space:Pause  Click/B:Spawn  "
         "V:Scale  O/L/G/H  M:Scenario  K:PNG  Esc:Quit"));
    (void)MODULE_CALL(
        Graphics, Font, Draw,
        (canvas,
         (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 18U, .y = height - 22U}, font,
         line3, textMain));

    if (sim->statusBannerTimer > 0.0) {
      MODULE_TYPED(Tuple, Quad, UInt32) bannerBox = {
          .left = 10U, .top = 58U, .right = 380U, .bottom = 78U};
      (void)MODULE_CALL(Graphics, Raster, FillRoundedRectangle,
                        (canvas, bannerBox, 4U, panelBg));
      (void)MODULE_CALL(Graphics, Font, Draw,
                        (canvas,
                         (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 18U, .y = 64U},
                         font, sim->statusBanner, textAccent));
    }
  }
}

/* ========================================================================== */
/* Shared Input Handling (Identical across TUI & GUI via Input_EventQueue)    */
/* ========================================================================== */

static void ProcessInputQueue(MODULE_TYPE(Universe, SimState) *sim,
                              MODULE_TYPE(Input, EventQueue) *queue,
                              uint32_t pixelW, uint32_t pixelH, bool isTui) {
  MODULE_TYPE(Input, Event) ev = {0};
  double panStep = 24.0 / (sim->cam.pixelsPerAu > 0.1 ? sim->cam.pixelsPerAu : 1.0);

  while (MODULE_CALL(Input, EventQueue, Poll, (queue, &ev))) {
    if (ev.type == MODULE_NS(Input, EventType, MOUSE_POSITION) ||
        ev.type == MODULE_NS(Input, EventType, MOUSE_MOVE)) {
      sim->lastPointerPos.x = (int32_t)ev.data.motion.x;
      sim->lastPointerPos.y = (int32_t)ev.data.motion.y;
      continue;
    }

    if (ev.type == MODULE_NS(Input, EventType, MOUSE_SCROLL)) {
      if (ev.data.motion.y > 0.0f) {
        sim->cam.pixelsPerAu =
            MODULE_CALL(Math, Clamp, Float64, Apply,
                        (sim->cam.pixelsPerAu * 1.18, 1.0, 260.0));
      } else if (ev.data.motion.y < 0.0f) {
        sim->cam.pixelsPerAu =
            MODULE_CALL(Math, Clamp, Float64, Apply,
                        (sim->cam.pixelsPerAu * 0.85, 1.0, 260.0));
      }
      continue;
    }

    if (ev.type == MODULE_NS(Input, EventType, MOUSE_BUTTON_PRESS) &&
        ev.data.mouseButton == MODULE_CONST(Input, MouseButton, LEFT)) {
      int32_t px = sim->lastPointerPos.x;
      int32_t py = sim->lastPointerPos.y;
      if (px == 0 && py == 0) {
        px = (int32_t)(pixelW / 2U) + 40;
        py = (int32_t)(pixelH / 2U);
      } else if (isTui) {
        py *= 2;
      }
      SpawnRogueBody(sim, ScreenToWorld(&sim->cam, px, py, pixelW, pixelH));
      continue;
    }

    if (ev.type != MODULE_NS(Input, EventType, KEY_PRESS)) {
      continue;
    }

    switch (ev.data.key) {
    case MODULE_CONST(Input, Key, ESCAPE):
    case MODULE_CONST(Input, Key, Q):
      sim->running = false;
      break;
    case MODULE_CONST(Input, Key, SPACE):
      sim->paused = !sim->paused;
      SetStatusBanner(sim, sim->paused ? "Paused" : "Resumed");
      break;
    case MODULE_CONST(Input, Key, W):
    case MODULE_CONST(Input, Key, UP):
      sim->cam.focusBody = -1;
      sim->cam.center.y -= panStep;
      break;
    case MODULE_CONST(Input, Key, S):
    case MODULE_CONST(Input, Key, DOWN):
      sim->cam.focusBody = -1;
      sim->cam.center.y += panStep;
      break;
    case MODULE_CONST(Input, Key, A):
    case MODULE_CONST(Input, Key, LEFT):
      sim->cam.focusBody = -1;
      sim->cam.center.x -= panStep;
      break;
    case MODULE_CONST(Input, Key, D):
    case MODULE_CONST(Input, Key, RIGHT):
      sim->cam.focusBody = -1;
      sim->cam.center.x += panStep;
      break;
    case MODULE_CONST(Input, Key, EQUAL):
      sim->cam.pixelsPerAu =
          MODULE_CALL(Math, Clamp, Float64, Apply,
                      (sim->cam.pixelsPerAu * 1.18, 1.0, 260.0));
      break;
    case MODULE_CONST(Input, Key, MINUS):
      sim->cam.pixelsPerAu =
          MODULE_CALL(Math, Clamp, Float64, Apply,
                      (sim->cam.pixelsPerAu * 0.85, 1.0, 260.0));
      break;
    case MODULE_CONST(Input, Key, RIGHT_BRACKET):
      sim->daysPerSec =
          MODULE_CALL(Math, Clamp, Float64, Apply,
                      (sim->daysPerSec * 1.5, 1.0, 600.0));
      break;
    case MODULE_CONST(Input, Key, LEFT_BRACKET):
      sim->daysPerSec =
          MODULE_CALL(Math, Clamp, Float64, Apply,
                      (sim->daysPerSec * 0.67, 1.0, 600.0));
      break;
    case MODULE_CONST(Input, Key, O):
      sim->showOrbits = !sim->showOrbits;
      break;
    case MODULE_CONST(Input, Key, L):
      sim->showLabels = !sim->showLabels;
      break;
    case MODULE_CONST(Input, Key, G):
      sim->showVectors = !sim->showVectors;
      break;
    case MODULE_CONST(Input, Key, H):
      sim->showHud = !sim->showHud;
      break;
    case MODULE_CONST(Input, Key, V):
      sim->cam.compressedScale = !sim->cam.compressedScale;
      SetStatusBanner(sim, sim->cam.compressedScale
                               ? "Scale: Visual-Compressed"
                               : "Scale: True Linear AU");
      break;
    case MODULE_CONST(Input, Key, B): {
      double angle = 0.0;
      double r = 2.0;
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 0.0, UNIVERSE_TWO_PI, &angle));
      (void)MODULE_CALL(Random, Distribution, F64Range,
                        (&sim->rng, 1.4, 7.5, &r));
      SpawnRogueBody(sim,
                     (MODULE_TYPED(Tuple, Dual, Float64)){
                         .x = r * MODULE_IFUNC(Universe, Cos64)(angle),
                         .y = r * MODULE_IFUNC(Universe, Sin64)(angle)});
      break;
    }
    case MODULE_CONST(Input, Key, TAB):
      if (sim->bodyCount > 0U) {
        sim->cam.focusBody =
            (sim->cam.focusBody + 1) % (int32_t)sim->bodyCount;
        SetStatusBanner(sim, sim->bodies[sim->cam.focusBody].name);
      }
      break;
    case MODULE_CONST(Input, Key, F):
      sim->cam.focusBody = -1;
      sim->cam.center =
          (MODULE_TYPED(Tuple, Dual, Float64)){.x = 0.0, .y = 0.0};
      break;
    case MODULE_CONST(Input, Key, M):
      LoadScenario(sim,
                   (MODULE_ENUM(Universe, Scenario))(
                       ((int)sim->scenario + 1) %
                       (int)MODULE_CONST(Universe, Scenario, COUNT)));
      break;
    case MODULE_CONST(Input, Key, F1):
      LoadScenario(sim, MODULE_CONST(Universe, Scenario, SOLAR_SYSTEM));
      break;
    case MODULE_CONST(Input, Key, F2):
      LoadScenario(sim, MODULE_CONST(Universe, Scenario, BINARY_SYSTEM));
      break;
    case MODULE_CONST(Input, Key, F3):
      LoadScenario(sim, MODULE_CONST(Universe, Scenario, PROTO_DISK));
      break;
    case MODULE_CONST(Input, Key, R):
      LoadScenario(sim, sim->scenario);
      break;
    case MODULE_CONST(Input, Key, K):
      sim->screenshotRequested = true;
      break;
    default:
      break;
    }
  }
}

static void SaveScreenshot(MODULE_TYPE(Universe, SimState) *sim,
                           const MODULE_TYPE(Graphics, Canvas) *pixelCanvas) {
  uint8_t *png = NULL;
  size_t pngSize = 0U;
  if (MODULE_CALL(Graphics, Image, EncodePNG, (pixelCanvas, &png, &pngSize)) ==
      STATUS_CONST(SUCCESS)) {
    if (MODULE_CALL(File, Content, SaveAtomic,
                    ("cosmeron_universe.png", png, pngSize)) ==
        STATUS_CONST(SUCCESS)) {
      SetStatusBanner(sim, "Saved cosmeron_universe.png");
    } else {
      SetStatusBanner(sim, "Failed to write PNG");
    }
    MODULE_CALL(Graphics, Image, FreeBuffer, (&png));
  } else {
    SetStatusBanner(sim, "PNG encode failed");
  }
}

static void UpdateFrameTiming(MODULE_TYPE(Universe, SimState) *sim,
                              MODULE_TYPE(Chrono, TimerDelta) *delta) {
  MODULE_TYPE(Chrono, Span) elapsed = {0};
  double dtSec = 1.0 / 60.0;
  if (MODULE_CALL(Chrono, Clock, Delta, Update, (delta, &elapsed)) ==
      STATUS_CONST(SUCCESS)) {
    dtSec = (double)elapsed.nanoseconds / 1e9;
    dtSec = MODULE_CALL(Math, Clamp, Float64, Apply, (dtSec, 0.001, 0.1));
  }
  sim->lastFrameSec = dtSec;
  ++sim->frameCount;
  ++sim->fpsFrames;
  sim->fpsAccumSec += dtSec;
  if (sim->fpsAccumSec >= 0.5) {
    sim->fps = (uint32_t)((double)sim->fpsFrames / sim->fpsAccumSec);
    sim->fpsFrames = 0U;
    sim->fpsAccumSec = 0.0;
  }
  if (sim->statusBannerTimer > 0.0) {
    sim->statusBannerTimer -= dtSec;
    if (sim->statusBannerTimer < 0.0) {
      sim->statusBannerTimer = 0.0;
    }
  }
}

/* ========================================================================== */
/* Terminal (TUI) HUD Overlay & Runner                                        */
/* ========================================================================== */

static void RenderTuiOverlay(const MODULE_TYPE(Universe, SimState) *sim,
                             MODULE_TYPE(Graphics, Canvas) *textCanvas) {
  uint32_t cols = textCanvas->size.col;
  uint32_t rows = textCanvas->size.row;
  MODULE_TYPE(Text, Attribute, Cell) hudBar =
      MakeTextCellStyle(240U, 248U, 255U, 11U, 19U, 43U,
                        MODULE_NS(Text, Attribute, BOLD));
  MODULE_TYPE(Text, Attribute, Cell) accent =
      MakeTextCellStyle(76U, 201U, 240U, 11U, 19U, 43U,
                        MODULE_NS(Text, Attribute, BOLD));
  MODULE_TYPE(Chrono, Date) curDate = sim->epochDate;
  char topBuf[160] = {0};
  size_t written = 0U;

  if (sim->showLabels) {
    for (uint32_t i = 0U; i < sim->bodyCount; ++i) {
      const MODULE_TYPE(Universe, Body) *b = &sim->bodies[i];
      if (b->kind == MODULE_CONST(Universe, BodyKind, MOON)) {
        continue;
      }
      MODULE_TYPED(Tuple, Dual, Int32) pt =
          WorldToScreen(&sim->cam, b->pos, cols, rows * 2U);
      int32_t tc = pt.x + 1;
      int32_t tr = pt.y / 2;
      if (tc >= 0 && tr > 1 && tr < (int32_t)(rows - 1U) &&
          tc + 4 < (int32_t)cols) {
        MODULE_TYPE(Text, Attribute, Cell) lblStyle = {0};
        uint32_t cp = (uint32_t)' ';
        (void)MODULE_CALL(Graphics, Canvas, Get,
                          (textCanvas,
                           (MODULE_TYPED(Tuple, Dual, UInt32)){
                               .col = (uint32_t)tc, .row = (uint32_t)tr},
                           &cp, &lblStyle));
        lblStyle.foreground =
            MODULE_CALL(Text, Attribute, Color, RGB,
                        (MODULE_CALL(Graphics, Color, Red, (b->color)),
                         MODULE_CALL(Graphics, Color, Green, (b->color)),
                         MODULE_CALL(Graphics, Color, Blue, (b->color))));
        lblStyle.flags &=
            (uint16_t)~MODULE_NS(Text, Attribute, DEFAULT_FOREGROUND);
        (void)MODULE_CALL(Graphics, Canvas, PrintStyledAt,
                          (textCanvas,
                           (MODULE_TYPED(Tuple, Dual, UInt32)){
                               .col = (uint32_t)tc, .row = (uint32_t)tr},
                           lblStyle, "%s", b->name));
      }
    }
  }

  if (!sim->showHud || rows < 6U || cols < 30U) {
    return;
  }

  (void)MODULE_CALL(Chrono, Calendar, Date, AddDays,
                    (&sim->calendarPolicy, sim->epochDate,
                     (int64_t)sim->simDays, &curDate));
  (void)MODULE_CALL(Graphics, Canvas, FillRegion,
                    (textCanvas,
                     (MODULE_TYPED(Tuple, Quad, UInt32)){
                         .left = 0U, .top = 0U, .right = cols - 1U, .bottom = 0U},
                     (uint32_t)' ', hudBar));
  (void)MODULE_CALL(
      Text, Format, Buffer,
      (topBuf, sizeof(topBuf), &written,
       " COSMERON UNIVERSE | %s | %04d-%02u-%02u | FPS:%u | %.0fd/s | %s",
       ScenarioName(sim->scenario), (int)curDate.year, (unsigned)curDate.month,
       (unsigned)curDate.day, (unsigned)sim->fps, sim->daysPerSec,
       sim->paused ? "PAUSED" : (sim->cam.compressedScale ? "COMP" : "LIN")));
  (void)MODULE_CALL(Graphics, Canvas, PrintStyledAt,
                    (textCanvas,
                     (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U, .row = 0U},
                     accent, "%s", topBuf));

  (void)MODULE_CALL(
      Graphics, Canvas, FillRegion,
      (textCanvas,
       (MODULE_TYPED(Tuple, Quad, UInt32)){
           .left = 0U, .top = rows - 1U, .right = cols - 1U, .bottom = rows - 1U},
       (uint32_t)' ', hudBar));
  (void)MODULE_CALL(
      Graphics, Canvas, PrintStyledAt,
      (textCanvas,
       (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 1U, .row = rows - 1U}, hudBar,
       "[WASD:Pan] [+/-:Zoom] [[/]:Warp] [Space:Pause] [Click/B:Spawn] "
       "[V:Scale] [M:Scenario] [K:PNG] [Q/Esc:Quit]"));
}

static int RunTUI(MODULE_ENUM(Universe, Scenario) scenario) {
  MODULE_TYPE(Graphics, Terminal) *term =
      MODULE_CALL(Graphics, Console, Standard, ());
  MODULE_TYPE(Universe, SimState) sim;
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Canvas) text = {0};
  MODULE_TYPE(Input, EventQueue) queue = {0};
  MODULE_TYPE(Chrono, TimerDelta) delta = {0};
  MODULE_TYPE(Chrono, TimerLimiter) limiter = {0};
  uint32_t minCols = MODULE_CONST(Universe, Limit, MIN_TERM_COLS);
  uint32_t minRows = MODULE_CONST(Universe, Limit, MIN_TERM_ROWS);

  if (!term) {
    return 1;
  }
  if (InitSimulation(&sim, scenario) != STATUS_CONST(SUCCESS)) {
    return 1;
  }

  {
    MODULE_TYPED(Tuple, Dual, UInt16) initSz = {0};
    uint32_t initCols;
    uint32_t initRows;
    uint32_t initMinDim;
    (void)MODULE_CALL(Graphics, Terminal, GetSize, (term, &initSz));
    initCols = initSz.col < minCols ? minCols : (uint32_t)initSz.col;
    initRows = initSz.row < minRows ? minRows : (uint32_t)initSz.row;
    initMinDim = initCols < (initRows * 2U) ? initCols : (initRows * 2U);
    sim.cam.pixelsPerAu = MODULE_CALL(
        Math, Clamp, Float64, Apply,
        (sim.cam.pixelsPerAu * ((double)initMinDim / 420.0), 4.5, 24.0));
  }

  (void)MODULE_CALL(Graphics, Terminal, SetTitle,
                    (term, "Cosmeron Universe Simulator (TUI)"));
  (void)MODULE_CALL(Graphics, Terminal, EnterAlternateScreen, (term));
  (void)MODULE_CALL(Graphics, Terminal, EnterRawMode, (term));
  (void)MODULE_CALL(Graphics, Terminal, Cursor, Hide, (term));
  (void)MODULE_CALL(Graphics, Terminal, Event, EnableMouse, (term, true));
  (void)MODULE_CALL(Graphics, Terminal, Event, EnableResizeSignal, (term, true));

  MODULE_CALL(Input, EventQueue, Reset, (&queue));
  (void)MODULE_CALL(Chrono, Clock, Delta, Start, (&delta));
  (void)MODULE_CALL(Chrono, Clock, Limiter, FromHz,
                    (MODULE_CONST(Universe, Limit, TUI_TARGET_HZ), &limiter));

  while (sim.running) {
    MODULE_TYPED(Tuple, Dual, UInt16) termSz = {0};
    size_t drained = 0U;
    uint32_t cols;
    uint32_t rows;

    (void)MODULE_CALL(Chrono, Clock, Limiter, Begin, (&limiter));
    (void)MODULE_CALL(Graphics, Terminal, GetSize, (term, &termSz));
    cols = termSz.col < minCols ? minCols : (uint32_t)termSz.col;
    rows = termSz.row < minRows ? minRows : (uint32_t)termSz.row;

    if (!MODULE_CALL(Graphics, Canvas, IsValid, (&text)) ||
        text.size.col != cols || text.size.row != rows) {
      (void)MODULE_CALL(Graphics, Canvas, Create,
                        (&text, (MODULE_TYPED(Tuple, Dual, UInt32)){
                                    .col = cols, .row = rows}));
      (void)MODULE_CALL(Graphics, Canvas, CreatePixel,
                        (&px, (MODULE_TYPED(Tuple, Dual, UInt32)){
                                  .x = cols, .y = rows * 2U}));
    }

    (void)MODULE_CALL(Graphics, TerminalInputBridge, DrainToQueue,
                      (term, &queue, &drained));
    ProcessInputQueue(&sim, &queue, px.size.x, px.size.y, true);

    UpdateFrameTiming(&sim, &delta);
    if (!sim.paused) {
      StepPhysics(&sim, sim.daysPerSec * sim.lastFrameSec);
    }

    RenderUniversePixels(&sim, &px, false);
    if (sim.screenshotRequested) {
      SaveScreenshot(&sim, &px);
      sim.screenshotRequested = false;
    }

    (void)MODULE_CALL(Graphics, Canvas, BlitHalfBlocks,
                      (&text,
                       (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U, .row = 0U},
                       &px));
    RenderTuiOverlay(&sim, &text);
    (void)MODULE_CALL(Graphics, Terminal, PresentCanvas, (term, &text));

    (void)MODULE_CALL(Chrono, Clock, Limiter, Wait, (&limiter));
  }

  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&text));
  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
  DestroySimulation(&sim);
  (void)MODULE_CALL(Graphics, Console, Restore, ());
  return 0;
}

/* ========================================================================== */
/* Native Window (GUI) Runner with Graceful Fallback to TUI                   */
/* ========================================================================== */

static int RunGUI(MODULE_ENUM(Universe, Scenario) scenario) {
  MODULE_TYPE(Universe, SimState) sim;
  MODULE_TYPE(Graphics, Window) win = {0};
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Input, EventQueue) queue = {0};
  MODULE_TYPE(Chrono, TimerDelta) delta = {0};
  MODULE_TYPE(Chrono, TimerLimiter) limiter = {0};
  MODULE_TYPED(Tuple, Dual, UInt32) winSize = {
      .x = MODULE_CONST(Universe, Limit, GUI_WIDTH),
      .y = MODULE_CONST(Universe, Limit, GUI_HEIGHT),
  };

  if (MODULE_CALL(Graphics, Canvas, CreatePixel, (&px, winSize)) !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }

  if (MODULE_CALL(Graphics, Window, Open,
                  (&win, "Cosmeron Universe Simulator", winSize)) !=
      STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    WriteStdOutCStr(
        "GUI window unavailable; falling back to Terminal (TUI) mode.\n");
    return RunTUI(scenario);
  }

  if (InitSimulation(&sim, scenario) != STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Window, Close, (&win));
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    return 1;
  }

  MODULE_CALL(Input, EventQueue, Reset, (&queue));
  (void)MODULE_CALL(Chrono, Clock, Delta, Start, (&delta));
  (void)MODULE_CALL(Chrono, Clock, Limiter, FromHz,
                    (MODULE_CONST(Universe, Limit, GUI_TARGET_HZ), &limiter));

  while (sim.running && MODULE_CALL(Graphics, Window, IsOpen, (&win))) {
    size_t drained = 0U;
    (void)MODULE_CALL(Chrono, Clock, Limiter, Begin, (&limiter));

    (void)MODULE_CALL(Graphics, Window, DrainToInput,
                      (&win, &queue, &drained));
    ProcessInputQueue(&sim, &queue, px.size.x, px.size.y, false);

    UpdateFrameTiming(&sim, &delta);
    if (!sim.paused) {
      StepPhysics(&sim, sim.daysPerSec * sim.lastFrameSec);
    }

    RenderUniversePixels(&sim, &px, true);
    if (sim.screenshotRequested) {
      SaveScreenshot(&sim, &px);
      sim.screenshotRequested = false;
    }
    (void)MODULE_CALL(Graphics, Window, PresentCanvas, (&win, &px));

    (void)MODULE_CALL(Chrono, Clock, Limiter, Wait, (&limiter));
  }

  DestroySimulation(&sim);
  (void)MODULE_CALL(Graphics, Window, Close, (&win));
  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
  return 0;
}

/* ========================================================================== */
/* Startup TUI Launcher (Asks User: Terminal vs GUI + Scenario)               */
/* ========================================================================== */

static void TryLoadLauncherFiglet(MODULE_TYPE(Universe, LauncherState) *ls) {
  static const char *const candidates[] = {
      "Codespace/Cosmeron/Asset/FIGlet/Cosmeron-ASCII.flf",
      "../Cosmeron/Asset/FIGlet/Cosmeron-ASCII.flf",
      "../../Cosmeron/Asset/FIGlet/Cosmeron-ASCII.flf",
  };
  for (size_t i = 0U; i < 3U; ++i) {
    void *data = NULL;
    size_t size = 0U;
    if (MODULE_CALL(File, Content, Load, (candidates[i], &data, &size)) ==
        STATUS_CONST(SUCCESS)) {
      if (MODULE_CALL(Graphics, FIGlet, Parse,
                      ((const char *)data, size, &ls->figFont)) ==
          STATUS_CONST(SUCCESS)) {
        ls->figBytes = (uint8_t *)data;
        ls->figSize = size;
        ls->hasFigFont = true;
        return;
      }
      (void)MODULE_CALL(Memory, Alloc, Free, (&data));
    }
  }
}

static void FreeLauncherFiglet(MODULE_TYPE(Universe, LauncherState) *ls) {
  if (ls->figBytes) {
    (void)MODULE_CALL(Memory, Alloc, Free, (&ls->figBytes));
    ls->figBytes = NULL;
    ls->figSize = 0U;
    ls->hasFigFont = false;
  }
}

static int RunLauncher(MODULE_ENUM(Universe, RunMode) *outMode,
                       MODULE_ENUM(Universe, Scenario) *outScenario) {
  static const char *const modeItems[2] = {
      "Terminal (TUI - TrueColor Half-Blocks)",
      "Window (GUI - Native Graphics 960x600)",
  };
  static const char *const scenarioItems[3] = {
      "Solar System (Sun, 8 Planets, Pluto, Comet, Belt)",
      "Binary Star System (Twin Stars + Circumbinary)",
      "Proto-Planetary Disk (Procedural Xoshiro)",
  };

  MODULE_TYPE(Graphics, Terminal) *term =
      MODULE_CALL(Graphics, Console, Standard, ());
  MODULE_TYPE(UI, Context) ui = {0};
  MODULE_TYPE(Graphics, Canvas) tx = {0};
  MODULE_TYPE(Input, EventQueue) queue = {0};
  MODULE_TYPE(Chrono, TimerLimiter) limiter = {0};
  MODULE_TYPE(Universe, LauncherState) ls;

  (void)MODULE_CALL(Memory, Operations, Zero, (&ls, sizeof(ls)));
  ls.modeIndex = 0U;
  ls.scenarioIndex = 0U;
  ls.chosenMode = MODULE_CONST(Universe, RunMode, TUI);
  ls.chosenScenario = MODULE_CONST(Universe, Scenario, SOLAR_SYSTEM);
  TryLoadLauncherFiglet(&ls);

  if (!term) {
    FreeLauncherFiglet(&ls);
    return 1;
  }

  (void)MODULE_CALL(UI, Context, Create,
                    (&ui, MODULE_CALL(UI, Theme, DefaultDark, ())));
  (void)MODULE_CALL(Graphics, Terminal, SetTitle,
                    (term, "Cosmeron Universe — Launcher"));
  (void)MODULE_CALL(Graphics, Terminal, EnterAlternateScreen, (term));
  (void)MODULE_CALL(Graphics, Terminal, EnterRawMode, (term));
  (void)MODULE_CALL(Graphics, Terminal, Cursor, Hide, (term));
  (void)MODULE_CALL(Graphics, Terminal, Event, EnableMouse, (term, true));
  MODULE_CALL(Input, EventQueue, Reset, (&queue));
  (void)MODULE_CALL(Chrono, Clock, Limiter, FromHz, (20U, &limiter));

  while (!ls.done) {
    MODULE_TYPED(Tuple, Dual, UInt16) termSz = {0};
    MODULE_TYPE(Input, Event) ev = {0};
    size_t drained = 0U;
    uint32_t cols;
    uint32_t rows;
    bool modeActivated = false;
    bool scenarioActivated = false;
    bool launchClicked = false;
    bool quitClicked = false;

    (void)MODULE_CALL(Chrono, Clock, Limiter, Begin, (&limiter));
    ++ls.tick;

    (void)MODULE_CALL(Graphics, Terminal, GetSize, (term, &termSz));
    cols = termSz.col < 60U ? 60U : (uint32_t)termSz.col;
    rows = termSz.row < 20U ? 20U : (uint32_t)termSz.row;

    if (!MODULE_CALL(Graphics, Canvas, IsValid, (&tx)) ||
        tx.size.col != cols || tx.size.row != rows) {
      (void)MODULE_CALL(Graphics, Canvas, Create,
                        (&tx, (MODULE_TYPED(Tuple, Dual, UInt32)){
                                  .col = cols, .row = rows}));
    }

    /* Animated deep-space starfield behind the launcher panel */
    (void)MODULE_CALL(Graphics, Canvas, Fill,
                      (&tx, (uint32_t)' ',
                       MakeTextCellStyle(180U, 200U, 255U, 5U, 9U, 22U, 0U)));
    for (uint32_t r = 0U; r < rows; ++r) {
      for (uint32_t c = 0U; c < cols; ++c) {
        uint32_t h = (r * 73856093U) ^ (c * 19349663U) ^ 0x9E3779B9U;
        if ((h % 79U) == 0U) {
          uint32_t tw = (uint32_t)((ls.tick / 5U + (h >> 8)) % 6U);
          uint32_t glyph = tw < 2U ? (uint32_t)'*' : (tw < 4U ? 0x00B7U : (uint32_t)'.');
          uint8_t br = tw < 2U ? 255U : 150U;
          (void)MODULE_CALL(Graphics, Canvas, Set,
                            (&tx,
                             (MODULE_TYPED(Tuple, Dual, UInt32)){.col = c, .row = r},
                             glyph,
                             MakeTextCellStyle(br, br, 255U, 5U, 9U, 22U, 0U)));
        }
      }
    }

    /* Optional FIGlet banner header */
    uint32_t panelTop = 2U;
    if (ls.hasFigFont && rows >= 28U && cols >= 70U) {
      MODULE_TYPE(Text, Attribute, Cell) figStyle =
          MakeTextCellStyle(76U, 201U, 240U, 5U, 9U, 22U,
                            MODULE_NS(Text, Attribute, BOLD));
      MODULE_TYPE(Graphics, Brush) figBrush =
          MODULE_CALL(Graphics, Raster, BrushCell, ((uint32_t)' ', figStyle));
      (void)MODULE_CALL(Graphics, FIGlet, Draw,
                        (&tx,
                         (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 4U, .row = 1U},
                         &ls.figFont, "COSMERON", figBrush));
      panelTop = (uint32_t)ls.figFont.height + 2U;
    }

    /* Drain input and handle quick-launch shortcuts before UI frame */
    (void)MODULE_CALL(Graphics, TerminalInputBridge, DrainToQueue,
                      (term, &queue, &drained));
    while (queue.count > 0U &&
           queue.events[queue.head].type ==
               MODULE_NS(Input, EventType, KEY_PRESS)) {
      MODULE_ENUM(Input, Key) k = queue.events[queue.head].data.key;
      if (k == MODULE_CONST(Input, Key, ESCAPE) ||
          k == MODULE_CONST(Input, Key, Q)) {
        (void)MODULE_CALL(Input, EventQueue, Poll, (&queue, &ev));
        ls.quit = true;
        ls.done = true;
        break;
      } else if (k == MODULE_CONST(Input, Key, DIGIT_1)) {
        (void)MODULE_CALL(Input, EventQueue, Poll, (&queue, &ev));
        ls.modeIndex = 0U;
        ls.done = true;
        break;
      } else if (k == MODULE_CONST(Input, Key, DIGIT_2)) {
        (void)MODULE_CALL(Input, EventQueue, Poll, (&queue, &ev));
        ls.modeIndex = 1U;
        ls.done = true;
        break;
      } else {
        break;
      }
    }

    if (ls.done) {
      break;
    }

    uint32_t panelW = cols > 66U ? 62U : cols - 4U;
    uint32_t panelH = 17U;
    uint32_t panelLeft = (cols > panelW) ? (cols - panelW) / 2U : 1U;
    if (panelTop + panelH >= rows) {
      panelTop = rows > panelH ? (rows - panelH) / 2U : 0U;
    }
    MODULE_TYPED(Tuple, Quad, UInt32) panelBounds = {
        .left = panelLeft,
        .top = panelTop,
        .right = panelLeft + panelW - 1U,
        .bottom = panelTop + panelH - 1U,
    };

    (void)MODULE_CALL(UI, Context, BeginFrame, (&ui, &tx, &queue));
    (void)MODULE_CALL(UI, Context, Panel,
                      (&ui, "Cosmeron Universe Simulator", panelBounds));
    (void)MODULE_CALL(UI, Context, BeginStack,
                      (&ui, MODULE_CONST(UI, Direction, VERTICAL), panelBounds,
                       2U, 0U));
    (void)MODULE_CALL(UI, Context, Label,
                      (&ui, "Choose display mode (Tab/Arrows/Enter or 1/2):"));
    (void)MODULE_CALL(UI, Context, List,
                      (&ui, 1U, modeItems, 2U, &ls.modeIndex, &modeActivated));
    (void)MODULE_CALL(UI, Context, Label, (&ui, "Choose initial scenario:"));
    (void)MODULE_CALL(UI, Context, List,
                      (&ui, 2U, scenarioItems, 3U, &ls.scenarioIndex,
                       &scenarioActivated));
    (void)MODULE_CALL(UI, Context, Button, (&ui, 3U, "Launch Simulation", &launchClicked));
    (void)MODULE_CALL(UI, Context, Button, (&ui, 4U, "Quit", &quitClicked));
    (void)MODULE_CALL(UI, Context, EndStack, (&ui));
    (void)MODULE_CALL(UI, Context, EndFrame, (&ui));

    if (launchClicked || modeActivated || scenarioActivated) {
      ls.done = true;
    } else if (quitClicked) {
      ls.quit = true;
      ls.done = true;
    }

    (void)MODULE_CALL(Graphics, Terminal, PresentCanvas, (term, &tx));
    (void)MODULE_CALL(Chrono, Clock, Limiter, Wait, (&limiter));
  }

  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&tx));
  (void)MODULE_CALL(Graphics, Console, Restore, ());
  FreeLauncherFiglet(&ls);

  if (ls.quit) {
    return 1;
  }
  *outMode = ls.modeIndex == 1U ? MODULE_CONST(Universe, RunMode, GUI)
                                : MODULE_CONST(Universe, RunMode, TUI);
  *outScenario = (MODULE_ENUM(Universe, Scenario))ls.scenarioIndex;
  return 0;
}

/* ========================================================================== */
/* Non-Interactive Verification Demo (--demo)                                 */
/* ========================================================================== */

static int RunDemo(MODULE_ENUM(Universe, Scenario) scenario) {
  MODULE_TYPE(Universe, SimState) sim;
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Canvas) tx = {0};
  MODULE_TYPE(Graphics, Window) win = {0};
  uint8_t *png = NULL;
  size_t pngSize = 0U;
  char summary[256] = {0};
  size_t written = 0U;
  double earthStartX;
  double earthStartY;
  double earthMoved;

  if (InitSimulation(&sim, scenario) != STATUS_CONST(SUCCESS)) {
    return 1;
  }
  earthStartX = sim.bodies[3].pos.x;
  earthStartY = sim.bodies[3].pos.y;

  for (int i = 0; i < 60; ++i) {
    StepPhysics(&sim, 1.5);
  }
  earthMoved = MODULE_IFUNC(Universe, Sqrt64)(
      (sim.bodies[3].pos.x - earthStartX) *
          (sim.bodies[3].pos.x - earthStartX) +
      (sim.bodies[3].pos.y - earthStartY) *
          (sim.bodies[3].pos.y - earthStartY));

  if (MODULE_CALL(Graphics, Canvas, CreatePixel,
                  (&px, (MODULE_TYPED(Tuple, Dual, UInt32)){
                            .x = 640U, .y = 360U})) != STATUS_CONST(SUCCESS)) {
    DestroySimulation(&sim);
    return 1;
  }
  if (MODULE_CALL(Graphics, Canvas, Create,
                  (&tx, (MODULE_TYPED(Tuple, Dual, UInt32)){
                            .col = 80U, .row = 24U})) !=
      STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    DestroySimulation(&sim);
    return 1;
  }

  RenderUniversePixels(&sim, &px, true);
  (void)MODULE_CALL(Graphics, Canvas, BlitHalfBlocks,
                    (&tx,
                     (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 0U, .row = 0U},
                     &px));
  RenderTuiOverlay(&sim, &tx);

  if (MODULE_CALL(Graphics, Window, OpenBackend,
                  (&win, "Cosmeron Universe Demo",
                   (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 640U, .y = 360U},
                   MODULE_CONST(Graphics, WindowBackend, HEADLESS))) !=
      STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&tx));
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    DestroySimulation(&sim);
    return 1;
  }
  (void)MODULE_CALL(Graphics, Window, PresentCanvas, (&win, &px));

  if (MODULE_CALL(Graphics, Image, EncodePNG, (&px, &png, &pngSize)) !=
      STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(Graphics, Window, Close, (&win));
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&tx));
    (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
    DestroySimulation(&sim);
    return 1;
  }

  (void)MODULE_CALL(
      Text, Format, Buffer,
      (summary, sizeof(summary), &written,
       "Universe demo OK: scenario=%s bodies=%u asteroids=%u stars=%u "
       "simDays=%.1f body3Disp=%.3fAU PNG=%zu bytes\n",
       ScenarioName(sim.scenario), (unsigned)sim.bodyCount,
       (unsigned)sim.asteroidCount, (unsigned)sim.starCount, sim.simDays,
       earthMoved, pngSize));
  WriteStdOut(summary, written);

  MODULE_CALL(Graphics, Image, FreeBuffer, (&png));
  (void)MODULE_CALL(Graphics, Window, Close, (&win));
  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&tx));
  (void)MODULE_CALL(Graphics, Canvas, Destroy, (&px));
  DestroySimulation(&sim);
  return (pngSize > 0U && earthMoved > 0.05) ? 0 : 1;
}

/* ========================================================================== */
/* CLI Entry Point                                                            */
/* ========================================================================== */

int main(int argc, char **argv) {
  static const MODULE_TYPE(CLI, Option) options[] = {
      {.shortName = 'h',
       .longName = "help",
       .kind = MODULE_CONST(CLI, OptionKind, FLAG),
       .help = "Show this help message"},
      {.longName = "tui",
       .kind = MODULE_CONST(CLI, OptionKind, FLAG),
       .help = "Launch directly in Terminal (TUI) mode"},
      {.longName = "gui",
       .kind = MODULE_CONST(CLI, OptionKind, FLAG),
       .help = "Launch directly in native Window (GUI) mode"},
      {.longName = "demo",
       .kind = MODULE_CONST(CLI, OptionKind, FLAG),
       .help = "Run non-interactive verification demo"},
      {.shortName = 's',
       .longName = "scenario",
       .kind = MODULE_CONST(CLI, OptionKind, VALUE),
       .valueName = "solar|binary|disk",
       .help = "Initial simulation scenario"},
  };
  static const MODULE_TYPE(CLI, Command) command = {
      .name = "universe",
      .description = "Cosmeron Solar System & Universe Simulator (TUI + GUI)",
      .options = options,
      .optionCount = sizeof(options) / sizeof(options[0]),
  };

  MODULE_TYPE(CLI, Match) matches[16];
  MODULE_TYPE(CLI, Diagnostic) diagnostic = {0};
  size_t matchCount = 0U;
  MODULE_ENUM(Universe, RunMode) mode =
      MODULE_CONST(Universe, RunMode, LAUNCHER);
  MODULE_ENUM(Universe, Scenario) scenario =
      MODULE_CONST(Universe, Scenario, SOLAR_SYSTEM);
  OPSTATUS st;

  st = MODULE_CALL(CLI, Command, Parse,
                   (&command, argc, argv, matches, 16U, &matchCount,
                    &diagnostic));
  if (st != STATUS_CONST(SUCCESS)) {
    char errBuf[128] = {0};
    size_t errLen = 0U;
    (void)MODULE_CALL(Text, Format, Buffer,
                      (errBuf, sizeof(errBuf), &errLen,
                       "Invalid CLI argument (%s) at index %zu\n",
                       MODULE_CALL(CLI, Diagnostic, CodeName, (diagnostic.code)),
                       diagnostic.argumentIndex));
    WriteStdOut(errBuf, errLen);
    return 1;
  }

  for (size_t i = 0U; i < matchCount; ++i) {
    if (matches[i].option == &options[0]) {
      char helpBuf[1024] = {0};
      size_t helpLen = 0U;
      if (MODULE_CALL(CLI, Help, Write,
                      (&command, helpBuf, sizeof(helpBuf), &helpLen)) ==
          STATUS_CONST(SUCCESS)) {
        WriteStdOut(helpBuf, helpLen);
      }
      return 0;
    } else if (matches[i].option == &options[1]) {
      mode = MODULE_CONST(Universe, RunMode, TUI);
    } else if (matches[i].option == &options[2]) {
      mode = MODULE_CONST(Universe, RunMode, GUI);
    } else if (matches[i].option == &options[3]) {
      mode = MODULE_CONST(Universe, RunMode, DEMO);
    } else if (matches[i].option == &options[4] && matches[i].value) {
      if (MODULE_CALL(Text, CString, Equal, (matches[i].value, "solar"))) {
        scenario = MODULE_CONST(Universe, Scenario, SOLAR_SYSTEM);
      } else if (MODULE_CALL(Text, CString, Equal,
                             (matches[i].value, "binary"))) {
        scenario = MODULE_CONST(Universe, Scenario, BINARY_SYSTEM);
      } else if (MODULE_CALL(Text, CString, Equal,
                             (matches[i].value, "disk"))) {
        scenario = MODULE_CONST(Universe, Scenario, PROTO_DISK);
      } else {
        WriteStdOutCStr(
            "Unknown scenario. Use: --scenario=solar|binary|disk\n");
        return 1;
      }
    }
  }

  if (mode == MODULE_CONST(Universe, RunMode, DEMO)) {
    return RunDemo(scenario);
  }

  if (mode == MODULE_CONST(Universe, RunMode, LAUNCHER)) {
    MODULE_TYPE(Graphics, Terminal) *term =
        MODULE_CALL(Graphics, Console, Standard, ());
    MODULE_TYPE(Graphics, TerminalCapabilities) caps = {0};
    (void)MODULE_CALL(Graphics, Terminal, GetCapabilities, (term, &caps));
    if (!caps.interactive) {
      return RunDemo(scenario);
    }
    if (RunLauncher(&mode, &scenario) != 0) {
      return 0;
    }
  }

  if (mode == MODULE_CONST(Universe, RunMode, GUI)) {
    return RunGUI(scenario);
  }
  return RunTUI(scenario);
}
