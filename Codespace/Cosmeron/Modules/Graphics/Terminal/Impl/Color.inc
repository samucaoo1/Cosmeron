#pragma once

/* ========================================================================== */
/* Internal Output Buffer & Color Degradation Helpers: Graphics_Terminal       */
/* ========================================================================== */

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, OutReserve)(
    MODULE_TYPE(Graphics, Terminal) *self, size_t extra) {
  size_t needed;
  size_t newCap;
  void *newBuf = NULL;
  OPSTATUS st;
  if (extra > SIZE_MAX - self->outLen) {
    return STATUS_CONST(ARITHMETIC_OVERFLOW);
  }
  needed = self->outLen + extra;
  if (needed <= self->outCap) {
    return STATUS_CONST(SUCCESS);
  }
  newCap = self->outCap ? self->outCap
                        : (size_t)MODULE_CONST(Graphics, TerminalLimit,
                                               OUTPUT_INITIAL_CAPACITY);
  while (newCap < needed) {
    if (newCap > SIZE_MAX / 2U) {
      newCap = needed;
      break;
    }
    newCap *= 2U;
  }
  if (self->outBuf == NULL) {
    st = MODULE_FUNC(Memory, Alloc, Bytes)(&newBuf, newCap);
  } else {
    newBuf = self->outBuf;
    st = MODULE_FUNC(Memory, Alloc, ReallocBytes)(&newBuf, newCap);
  }
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }
  self->outBuf = (uint8_t *)newBuf;
  self->outCap = newCap;
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, EmitBytes)(
    MODULE_TYPE(Graphics, Terminal) *self, const void *data, size_t size) {
  if (!self || (!data && size > 0U)) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  if (size == 0U) {
    return STATUS_CONST(SUCCESS);
  }
  if (self->batchDepth > 0U) {
    OPSTATUS st = MODULE_IFUNC(Graphics, Terminal, OutReserve)(self, size);
    if (st != STATUS_CONST(SUCCESS)) {
      return st;
    }
    memcpy(self->outBuf + self->outLen, data, size);
    self->outLen += size;
    return STATUS_CONST(SUCCESS);
  }
  if (self->useCustomSink) {
    if (!DELEGATE_IS_VALID(self->customSink)) {
      return STATUS_CONST(INVALID_ARGUMENT);
    }
    return DELEGATE_CALL(self->customSink, (const char *)data, size);
  }
  if (!self->output) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  return fwrite(data, 1U, size, self->output) == size
             ? STATUS_CONST(SUCCESS)
             : STATUS_CONST(GENERIC_ERROR);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, EmitCStr)(
    MODULE_TYPE(Graphics, Terminal) *self, const char *str) {
  if (!str) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  return MODULE_IFUNC(Graphics, Terminal, EmitBytes)(self, str, strlen(str));
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, EmitVFormat)(
    MODULE_TYPE(Graphics, Terminal) *self, const char *format, va_list args) {
  char stackBuf[512];
  va_list copy;
  int len;
  if (!self || !format) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  va_copy(copy, args);
  len = vsnprintf(stackBuf, sizeof(stackBuf), format, copy);
  va_end(copy);
  if (len < 0) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  if ((size_t)len < sizeof(stackBuf)) {
    return MODULE_IFUNC(Graphics, Terminal, EmitBytes)(self, stackBuf,
                                                       (size_t)len);
  }
  {
    void *heapBuf = NULL;
    OPSTATUS st =
        MODULE_FUNC(Memory, Alloc, Bytes)(&heapBuf, (size_t)len + 1U);
    if (st != STATUS_CONST(SUCCESS)) {
      return st;
    }
    len = vsnprintf((char *)heapBuf, (size_t)len + 1U, format, args);
    if (len < 0) {
      MODULE_FUNC(Memory, Alloc, Free)(&heapBuf);
      return STATUS_CONST(GENERIC_ERROR);
    }
    st = MODULE_IFUNC(Graphics, Terminal, EmitBytes)(self, heapBuf,
                                                     (size_t)len);
    MODULE_FUNC(Memory, Alloc, Free)(&heapBuf);
    return st;
  }
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, EmitFormat)(
    MODULE_TYPE(Graphics, Terminal) *self, const char *format, ...) {
  va_list args;
  OPSTATUS st;
  va_start(args, format);
  st = MODULE_IFUNC(Graphics, Terminal, EmitVFormat)(self, format, args);
  va_end(args);
  return st;
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, FlushOutput)(
    MODULE_TYPE(Graphics, Terminal) *self) {
  OPSTATUS st = STATUS_CONST(SUCCESS);
  if (!self) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  if (self->outLen > 0U) {
    if (self->useCustomSink) {
      if (!DELEGATE_IS_VALID(self->customSink)) {
        return STATUS_CONST(INVALID_ARGUMENT);
      }
      st = DELEGATE_CALL(self->customSink, (const char *)self->outBuf,
                         self->outLen);
    } else if (self->output) {
      if (fwrite(self->outBuf, 1U, self->outLen, self->output) !=
          self->outLen) {
        st = STATUS_CONST(GENERIC_ERROR);
      }
    }
    self->outLen = 0U;
  }
  if (!self->useCustomSink && self->output) {
    if (fflush(self->output) != 0 && st == STATUS_CONST(SUCCESS)) {
      st = STATUS_CONST(GENERIC_ERROR);
    }
  }
  return st;
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, EmitControl)(
    MODULE_TYPE(Graphics, Terminal) *self, const char *sequence) {
  if (!self || !self->capabilities.ansi) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  return MODULE_IFUNC(Graphics, Terminal, EmitCStr)(self, sequence);
}

static inline uint8_t MODULE_IFUNC(Graphics, Terminal, RgbToAnsi256)(
    uint8_t r, uint8_t g, uint8_t b) {
  static const uint8_t cubeLevels[6] = {0U, 95U, 135U, 175U, 215U, 255U};
  uint8_t ri = (uint8_t)(r < 48U ? 0U : (r < 115U ? 1U : (r - 35U) / 40U));
  uint8_t gi = (uint8_t)(g < 48U ? 0U : (g < 115U ? 1U : (g - 35U) / 40U));
  uint8_t bi = (uint8_t)(b < 48U ? 0U : (b < 115U ? 1U : (b - 35U) / 40U));
  uint8_t cr = cubeLevels[ri];
  uint8_t cg = cubeLevels[gi];
  uint8_t cb = cubeLevels[bi];
  int32_t dr = (int32_t)r - (int32_t)cr;
  int32_t dg = (int32_t)g - (int32_t)cg;
  int32_t db = (int32_t)b - (int32_t)cb;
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

static inline uint8_t MODULE_IFUNC(Graphics, Terminal, RgbToAnsi16)(
    uint8_t r, uint8_t g, uint8_t b) {
  static const uint8_t palette[16][3] = {
      {0U, 0U, 0U},       {128U, 0U, 0U},   {0U, 128U, 0U},
      {128U, 128U, 0U},   {0U, 0U, 128U},   {128U, 0U, 128U},
      {0U, 128U, 128U},   {192U, 192U, 192U}, {128U, 128U, 128U},
      {255U, 0U, 0U},     {0U, 255U, 0U},   {255U, 255U, 0U},
      {0U, 0U, 255U},     {255U, 0U, 255U}, {0U, 255U, 255U},
      {255U, 255U, 255U},
  };
  uint8_t best = 0U;
  int32_t bestDist = INT32_MAX;
  for (uint8_t i = 0U; i < 16U; ++i) {
    int32_t dr = (int32_t)r - (int32_t)palette[i][0];
    int32_t dg = (int32_t)g - (int32_t)palette[i][1];
    int32_t db = (int32_t)b - (int32_t)palette[i][2];
    int32_t dist = dr * dr + dg * dg + db * db;
    if (dist < bestDist) {
      bestDist = dist;
      best = i;
    }
  }
  return best;
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, WinLegacyApplyStyle)(
    MODULE_TYPE(Graphics, Terminal) *self,
    MODULE_TYPE(Text, Attribute, Cell) style) {
#if OS_WINDOWS
  if (!self->useCustomSink && self->capabilities.interactive) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    WORD attr = 0;
    if (style.flags & MODULE_NS(Text, Attribute, DEFAULT_FOREGROUND)) {
      attr |= FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    } else {
      uint8_t idx = MODULE_IFUNC(Graphics, Terminal, RgbToAnsi16)(
          MODULE_FUNC(Text, Attribute, Color, Red)(style.foreground),
          MODULE_FUNC(Text, Attribute, Color, Green)(style.foreground),
          MODULE_FUNC(Text, Attribute, Color, Blue)(style.foreground));
      if (idx & 1U) {
        attr |= FOREGROUND_RED;
      }
      if (idx & 2U) {
        attr |= FOREGROUND_GREEN;
      }
      if (idx & 4U) {
        attr |= FOREGROUND_BLUE;
      }
      if (idx & 8U) {
        attr |= FOREGROUND_INTENSITY;
      }
    }
    if (!(style.flags & MODULE_NS(Text, Attribute, DEFAULT_BACKGROUND))) {
      uint8_t idx = MODULE_IFUNC(Graphics, Terminal, RgbToAnsi16)(
          MODULE_FUNC(Text, Attribute, Color, Red)(style.background),
          MODULE_FUNC(Text, Attribute, Color, Green)(style.background),
          MODULE_FUNC(Text, Attribute, Color, Blue)(style.background));
      if (idx & 1U) {
        attr |= BACKGROUND_RED;
      }
      if (idx & 2U) {
        attr |= BACKGROUND_GREEN;
      }
      if (idx & 4U) {
        attr |= BACKGROUND_BLUE;
      }
      if (idx & 8U) {
        attr |= BACKGROUND_INTENSITY;
      }
    }
    if (style.flags & MODULE_NS(Text, Attribute, BOLD)) {
      attr |= FOREGROUND_INTENSITY;
    }
    (void)SetConsoleTextAttribute(h, attr);
  }
#else
  (void)self;
  (void)style;
#endif
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, ApplyStyle)(
    MODULE_TYPE(Graphics, Terminal) *self,
    MODULE_TYPE(Text, Attribute, Cell) style) {
  char buf[128];
  size_t pos = 0U;
  int n;
  if (!self) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  if (!self->capabilities.ansi) {
    return MODULE_IFUNC(Graphics, Terminal, WinLegacyApplyStyle)(self, style);
  }
  memcpy(buf, "\x1b[0", 3U);
  pos = 3U;

  if (style.flags & MODULE_NS(Text, Attribute, BOLD)) {
    memcpy(buf + pos, ";1", 2U);
    pos += 2U;
  }
  if (style.flags & MODULE_NS(Text, Attribute, FAINT)) {
    memcpy(buf + pos, ";2", 2U);
    pos += 2U;
  }
  if (style.flags & MODULE_NS(Text, Attribute, ITALIC)) {
    memcpy(buf + pos, ";3", 2U);
    pos += 2U;
  }
  if (style.flags & MODULE_NS(Text, Attribute, BLINK)) {
    memcpy(buf + pos, ";5", 2U);
    pos += 2U;
  }
  if (style.flags & MODULE_NS(Text, Attribute, INVERSE)) {
    memcpy(buf + pos, ";7", 2U);
    pos += 2U;
  }
  if (style.flags & MODULE_NS(Text, Attribute, HIDDEN)) {
    memcpy(buf + pos, ";8", 2U);
    pos += 2U;
  }
  if (style.flags & MODULE_NS(Text, Attribute, STRIKE)) {
    memcpy(buf + pos, ";9", 2U);
    pos += 2U;
  }
  if (style.flags & MODULE_NS(Text, Attribute, OVERLINE)) {
    memcpy(buf + pos, ";53", 3U);
    pos += 3U;
  }
  if (style.underline != MODULE_NS(Text, Attribute, Underline, NONE)) {
    memcpy(buf + pos, ";4", 2U);
    pos += 2U;
  }

  if (self->capabilities.colorDepth !=
          MODULE_CONST(Graphics, TerminalColorDepth, NONE) &&
      !(style.flags & MODULE_NS(Text, Attribute, DEFAULT_FOREGROUND))) {
    uint8_t r = MODULE_FUNC(Text, Attribute, Color, Red)(style.foreground);
    uint8_t g = MODULE_FUNC(Text, Attribute, Color, Green)(style.foreground);
    uint8_t b = MODULE_FUNC(Text, Attribute, Color, Blue)(style.foreground);
    if (self->capabilities.colorDepth ==
        MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR)) {
      n = snprintf(buf + pos, sizeof(buf) - pos, ";38;2;%u;%u;%u", (unsigned)r,
                   (unsigned)g, (unsigned)b);
    } else if (self->capabilities.colorDepth ==
               MODULE_CONST(Graphics, TerminalColorDepth, ANSI256)) {
      uint8_t idx = MODULE_IFUNC(Graphics, Terminal, RgbToAnsi256)(r, g, b);
      n = snprintf(buf + pos, sizeof(buf) - pos, ";38;5;%u", (unsigned)idx);
    } else {
      uint8_t idx = MODULE_IFUNC(Graphics, Terminal, RgbToAnsi16)(r, g, b);
      unsigned code = idx < 8U ? (30U + (unsigned)idx)
                               : (90U + (unsigned)(idx - 8U));
      n = snprintf(buf + pos, sizeof(buf) - pos, ";%u", code);
    }
    if (n > 0 && pos + (size_t)n < sizeof(buf)) {
      pos += (size_t)n;
    }
  }

  if (self->capabilities.colorDepth !=
          MODULE_CONST(Graphics, TerminalColorDepth, NONE) &&
      !(style.flags & MODULE_NS(Text, Attribute, DEFAULT_BACKGROUND))) {
    uint8_t r = MODULE_FUNC(Text, Attribute, Color, Red)(style.background);
    uint8_t g = MODULE_FUNC(Text, Attribute, Color, Green)(style.background);
    uint8_t b = MODULE_FUNC(Text, Attribute, Color, Blue)(style.background);
    if (self->capabilities.colorDepth ==
        MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR)) {
      n = snprintf(buf + pos, sizeof(buf) - pos, ";48;2;%u;%u;%u", (unsigned)r,
                   (unsigned)g, (unsigned)b);
    } else if (self->capabilities.colorDepth ==
               MODULE_CONST(Graphics, TerminalColorDepth, ANSI256)) {
      uint8_t idx = MODULE_IFUNC(Graphics, Terminal, RgbToAnsi256)(r, g, b);
      n = snprintf(buf + pos, sizeof(buf) - pos, ";48;5;%u", (unsigned)idx);
    } else {
      uint8_t idx = MODULE_IFUNC(Graphics, Terminal, RgbToAnsi16)(r, g, b);
      unsigned code = idx < 8U ? (40U + (unsigned)idx)
                               : (100U + (unsigned)(idx - 8U));
      n = snprintf(buf + pos, sizeof(buf) - pos, ";%u", code);
    }
    if (n > 0 && pos + (size_t)n < sizeof(buf)) {
      pos += (size_t)n;
    }
  }

  if (pos + 1U >= sizeof(buf)) {
    return STATUS_CONST(INSUFFICIENT_SPACE);
  }
  buf[pos++] = 'm';
  return MODULE_IFUNC(Graphics, Terminal, EmitBytes)(self, buf, pos);
}

static inline MODULE_TYPE(Text, Attribute, Cell)
MODULE_IFUNC(Graphics, Terminal, CurrentStyle)(
    const MODULE_TYPE(Graphics, Terminal) *self) {
  return (self && self->styleInitialized)
             ? self->style
             : MODULE_FUNC(Text, Attribute, Default)();
}

/* EOF */
