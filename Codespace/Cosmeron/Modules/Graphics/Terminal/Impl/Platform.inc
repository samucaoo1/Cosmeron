#pragma once

/* ========================================================================== */
/* Platform-Specific Console Helpers: Graphics_Terminal                       */
/* ========================================================================== */

static inline bool MODULE_IFUNC(Graphics, Terminal, IsTTY)(FILE *stream) {
  if (!stream) {
    return false;
  }
#if OS_WINDOWS
  DWORD mode = 0;
  intptr_t fd = _get_osfhandle(_fileno(stream));
  return fd != -1 && GetConsoleMode((HANDLE)fd, &mode) != 0;
#elif OS_POSIX
  return isatty(fileno(stream)) != 0;
#else
  return false;
#endif
}

#if OS_WINDOWS
static inline DWORD *
MODULE_IFUNC(Graphics, Terminal, SavedWinInMode)(void) {
  static DWORD value = 0;
  return &value;
}
static inline DWORD *
MODULE_IFUNC(Graphics, Terminal, SavedWinOutMode)(void) {
  static DWORD value = 0;
  return &value;
}
static inline UINT *
MODULE_IFUNC(Graphics, Terminal, SavedWinOutCP)(void) {
  static UINT value = 0;
  return &value;
}
static inline UINT *
MODULE_IFUNC(Graphics, Terminal, SavedWinInCP)(void) {
  static UINT value = 0;
  return &value;
}
static inline WCHAR *
MODULE_IFUNC(Graphics, Terminal, WinHighSurrogate)(void) {
  static WCHAR value = 0;
  return &value;
}
#elif OS_POSIX
static inline struct termios *
MODULE_IFUNC(Graphics, Terminal, SavedTermios)(void) {
  static struct termios value;
  return &value;
}
#endif

static inline bool *MODULE_IFUNC(Graphics, Terminal, OriginalSaved)(void) {
  static bool saved = false;
  return &saved;
}

static inline void MODULE_IFUNC(Graphics, Terminal, SaveOriginalConsole)(void) {
  if (*MODULE_IFUNC(Graphics, Terminal, OriginalSaved)()) {
    return;
  }
#if OS_WINDOWS
  (void)GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),
                       MODULE_IFUNC(Graphics, Terminal, SavedWinInMode)());
  (void)GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE),
                       MODULE_IFUNC(Graphics, Terminal, SavedWinOutMode)());
  *MODULE_IFUNC(Graphics, Terminal, SavedWinOutCP)() = GetConsoleOutputCP();
  *MODULE_IFUNC(Graphics, Terminal, SavedWinInCP)() = GetConsoleCP();
  *MODULE_IFUNC(Graphics, Terminal, OriginalSaved)() = true;
#elif OS_POSIX
  if (isatty(fileno(stdin)) &&
      tcgetattr(fileno(stdin),
                MODULE_IFUNC(Graphics, Terminal, SavedTermios)()) == 0) {
    *MODULE_IFUNC(Graphics, Terminal, OriginalSaved)() = true;
  }
#endif
}

static inline void
MODULE_IFUNC(Graphics, Terminal, RestoreOriginalConsole)(void) {
  if (!*MODULE_IFUNC(Graphics, Terminal, OriginalSaved)()) {
    return;
  }
#if OS_WINDOWS
  (void)SetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),
                       *MODULE_IFUNC(Graphics, Terminal, SavedWinInMode)());
  (void)SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE),
                       *MODULE_IFUNC(Graphics, Terminal, SavedWinOutMode)());
  (void)SetConsoleOutputCP(*MODULE_IFUNC(Graphics, Terminal, SavedWinOutCP)());
  (void)SetConsoleCP(*MODULE_IFUNC(Graphics, Terminal, SavedWinInCP)());
#elif OS_POSIX
  (void)tcsetattr(fileno(stdin), TCSANOW,
                  MODULE_IFUNC(Graphics, Terminal, SavedTermios)());
#endif
}

static inline void MODULE_IFUNC(Graphics, Terminal, ProbeCapabilities)(
    MODULE_TYPE(Graphics, Terminal) *self) {
  MODULE_TYPE(Graphics, TerminalCapabilities) cap = {0};
  const char *noColor = getenv("NO_COLOR");
  const char *forceColor = getenv("CLICOLOR_FORCE");
  bool hasNoColor = (noColor != NULL && noColor[0] != '\0');
  bool hasForceColor =
      (forceColor != NULL && forceColor[0] != '\0' && strcmp(forceColor, "0") != 0);

  if (self->useCustomSink) {
    return;
  }
  cap.interactive = MODULE_IFUNC(Graphics, Terminal, IsTTY)(self->output);
  if (!cap.interactive && !hasForceColor) {
    self->capabilities = cap;
    return;
  }

#if OS_WINDOWS
  if (cap.interactive) {
    HANDLE outH = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD outMode = 0;
    MODULE_IFUNC(Graphics, Terminal, SaveOriginalConsole)();
    (void)SetConsoleOutputCP(CP_UTF8);
    (void)SetConsoleCP(CP_UTF8);
    if (GetConsoleMode(outH, &outMode)) {
      (void)SetConsoleMode(outH, outMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
      (void)GetConsoleMode(outH, &outMode);
      cap.ansi = (outMode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
    }
    cap.unicode = GetConsoleOutputCP() == CP_UTF8;
    cap.mouse = MODULE_IFUNC(Graphics, Terminal, IsTTY)(self->input);
    cap.colorDepth =
        hasNoColor
            ? MODULE_CONST(Graphics, TerminalColorDepth, NONE)
            : (cap.ansi ? MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR)
                        : MODULE_CONST(Graphics, TerminalColorDepth, ANSI16));
  }
#elif OS_POSIX
  {
    const char *term = getenv("TERM");
    const char *colorterm = getenv("COLORTERM");
    const char *locale = getenv("LC_ALL");
    if (!locale || !*locale) {
      locale = getenv("LC_CTYPE");
    }
    if (!locale || !*locale) {
      locale = getenv("LANG");
    }
    cap.ansi = (term && strcmp(term, "dumb") != 0) || hasForceColor;
    cap.unicode = locale &&
                  (strstr(locale, "UTF-8") || strstr(locale, "utf8") ||
                   strstr(locale, "utf-8") || strstr(locale, "UTF8"));
    cap.mouse = cap.ansi && MODULE_IFUNC(Graphics, Terminal, IsTTY)(self->input);
    if (!cap.ansi || hasNoColor) {
      cap.colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, NONE);
    } else if (colorterm &&
               (strstr(colorterm, "truecolor") || strstr(colorterm, "24bit"))) {
      cap.colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR);
    } else if (term && strstr(term, "256color")) {
      cap.colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, ANSI256);
    } else {
      cap.colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, ANSI16);
    }
  }
#else
  if (hasForceColor && !hasNoColor) {
    cap.ansi = true;
    cap.unicode = true;
    cap.colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR);
  }
#endif
  self->capabilities = cap;
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, PlatformInputModeSet)(
    MODULE_TYPE(Graphics, Terminal) *self,
    MODULE_ENUM(Graphics, TerminalInputMode) mode) {
  if (self->useCustomSink) {
    self->inputMode = mode;
    return STATUS_CONST(SUCCESS);
  }
  if (!MODULE_IFUNC(Graphics, Terminal, IsTTY)(self->input)) {
    self->inputMode = mode;
    return STATUS_CONST(SUCCESS);
  }
  MODULE_IFUNC(Graphics, Terminal, SaveOriginalConsole)();
#if OS_WINDOWS
  {
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD flags = *MODULE_IFUNC(Graphics, Terminal, SavedWinInMode)();
    if (mode != MODULE_CONST(Graphics, TerminalInputMode, CANONICAL)) {
      flags &= (DWORD)~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT);
      if (mode == MODULE_CONST(Graphics, TerminalInputMode, RAW)) {
        flags &= (DWORD)~ENABLE_PROCESSED_INPUT;
      }
    }
    if (!SetConsoleMode(h, flags)) {
      return STATUS_CONST(GENERIC_ERROR);
    }
  }
#elif OS_POSIX
  {
    struct termios updated = *MODULE_IFUNC(Graphics, Terminal, SavedTermios)();
    if (mode != MODULE_CONST(Graphics, TerminalInputMode, CANONICAL)) {
      updated.c_lflag &= (tcflag_t)~(ICANON | ECHO);
      updated.c_cc[VMIN] = 1;
      updated.c_cc[VTIME] = 0;
      if (mode == MODULE_CONST(Graphics, TerminalInputMode, RAW)) {
        updated.c_lflag &= (tcflag_t)~(ISIG | IEXTEN);
        updated.c_iflag &= (tcflag_t)~(IXON | ICRNL | BRKINT | INPCK | ISTRIP);
        updated.c_oflag &= (tcflag_t)~OPOST;
        updated.c_cflag |= CS8;
      }
    }
    if (tcsetattr(fileno(self->input), TCSANOW, &updated) < 0) {
      return STATUS_CONST(GENERIC_ERROR);
    }
  }
#endif
  self->inputMode = mode;
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, PlatformGetSize)(
    MODULE_TYPE(Graphics, Terminal) *self,
    MODULE_TYPED(Tuple, Dual, UInt16) *outSize) {
#if OS_WINDOWS
  if (!self->useCustomSink && self->capabilities.interactive) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
      outSize->col = (uint16_t)(info.srWindow.Right - info.srWindow.Left + 1);
      outSize->row = (uint16_t)(info.srWindow.Bottom - info.srWindow.Top + 1);
      self->lastKnownSize = *outSize;
      self->sizeKnown = true;
      return STATUS_CONST(SUCCESS);
    }
  }
#elif OS_POSIX && defined(TIOCGWINSZ)
  if (!self->useCustomSink && self->output &&
      MODULE_IFUNC(Graphics, Terminal, IsTTY)(self->output)) {
    struct winsize sz;
    if (ioctl(fileno(self->output), TIOCGWINSZ, &sz) == 0 && sz.ws_col > 0U &&
        sz.ws_row > 0U) {
      outSize->col = sz.ws_col;
      outSize->row = sz.ws_row;
      self->lastKnownSize = *outSize;
      self->sizeKnown = true;
      return STATUS_CONST(SUCCESS);
    }
  }
#endif
  if (self->sizeKnown) {
    *outSize = self->lastKnownSize;
  } else {
    outSize->col = (uint16_t)MODULE_CONST(Graphics, TerminalLimit, DEFAULT_COLS);
    outSize->row = (uint16_t)MODULE_CONST(Graphics, TerminalLimit, DEFAULT_ROWS);
  }
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS
MODULE_IFUNC(Graphics, Terminal, PlatformCursorGetPosition)(
    MODULE_TYPE(Graphics, Terminal) *self,
    MODULE_TYPED(Tuple, Dual, UInt16) *outPosition) {
#if OS_WINDOWS
  if (!self->useCustomSink && self->capabilities.interactive) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
      outPosition->x = (uint16_t)info.dwCursorPosition.X;
      outPosition->y = (uint16_t)info.dwCursorPosition.Y;
      self->cursorPos = *outPosition;
      return STATUS_CONST(SUCCESS);
    }
  }
#elif OS_POSIX
  if (!self->useCustomSink && self->capabilities.ansi && self->input &&
      self->output && MODULE_IFUNC(Graphics, Terminal, IsTTY)(self->input) &&
      MODULE_IFUNC(Graphics, Terminal, IsTTY)(self->output)) {
    MODULE_ENUM(Graphics, TerminalInputMode) prior = self->inputMode;
    bool changed =
        (prior == MODULE_CONST(Graphics, TerminalInputMode, CANONICAL));
    char dsr[32];
    size_t dsrLen = 0U;
    bool inEscape = false;
    bool inCsi = false;
    bool found = false;
    int inFd = fileno(self->input);
    if (changed) {
      (void)MODULE_IFUNC(Graphics, Terminal, PlatformInputModeSet)(
          self, MODULE_CONST(Graphics, TerminalInputMode, CBREAK));
    }
    (void)MODULE_IFUNC(Graphics, Terminal, EmitCStr)(self, "\x1b[6n");
    (void)MODULE_IFUNC(Graphics, Terminal, FlushOutput)(self);
    for (size_t tries = 0U; tries < 32U && !found; ++tries) {
      fd_set set;
      struct timeval tv = {
          0, (long)MODULE_CONST(Graphics, TerminalLimit, DSR_TIMEOUT_US)};
      unsigned char ch = 0U;
      FD_ZERO(&set);
      FD_SET(inFd, &set);
      if (select(inFd + 1, &set, NULL, NULL, &tv) <= 0) {
        break;
      }
      if (read(inFd, &ch, 1) != 1) {
        break;
      }
      if (!inEscape) {
        if (ch == 0x1BU) {
          inEscape = true;
          inCsi = false;
          dsrLen = 0U;
        } else {
          (void)MODULE_IFUNC(Graphics, Terminal, InPush)(self, ch);
        }
      } else if (!inCsi) {
        if (ch == '[') {
          inCsi = true;
        } else {
          (void)MODULE_IFUNC(Graphics, Terminal, InPush)(self, 0x1BU);
          (void)MODULE_IFUNC(Graphics, Terminal, InPush)(self, ch);
          inEscape = false;
        }
      } else {
        if (ch == 'R') {
          size_t p = 0U;
          uint32_t r = 0U;
          uint32_t c = 0U;
          dsr[dsrLen] = '\0';
          if (MODULE_IFUNC(Graphics, Terminal, ParseUInt)(dsr, dsrLen, &p,
                                                          &r) &&
              p < dsrLen && dsr[p++] == ';' &&
              MODULE_IFUNC(Graphics, Terminal, ParseUInt)(dsr, dsrLen, &p,
                                                          &c) &&
              p == dsrLen && r > 0U && c > 0U) {
            self->cursorPos.x = (uint16_t)(c - 1U);
            self->cursorPos.y = (uint16_t)(r - 1U);
            found = true;
          }
          inEscape = false;
          inCsi = false;
        } else if (dsrLen < sizeof(dsr) - 1U &&
                   ((ch >= '0' && ch <= '9') || ch == ';')) {
          dsr[dsrLen++] = (char)ch;
        } else {
          (void)MODULE_IFUNC(Graphics, Terminal, InPush)(self, 0x1BU);
          (void)MODULE_IFUNC(Graphics, Terminal, InPush)(self, '[');
          for (size_t k = 0U; k < dsrLen; ++k) {
            (void)MODULE_IFUNC(Graphics, Terminal, InPush)(self,
                                                           (uint8_t)dsr[k]);
          }
          (void)MODULE_IFUNC(Graphics, Terminal, InPush)(self, ch);
          inEscape = false;
          inCsi = false;
        }
      }
    }
    if (changed) {
      (void)MODULE_IFUNC(Graphics, Terminal, PlatformInputModeSet)(self, prior);
    }
    if (found) {
      *outPosition = self->cursorPos;
      return STATUS_CONST(SUCCESS);
    }
  }
#endif
  *outPosition = self->cursorPos;
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS
MODULE_IFUNC(Graphics, Terminal, PlatformCursorSetPosition)(
    MODULE_TYPE(Graphics, Terminal) *self,
    MODULE_TYPED(Tuple, Dual, UInt16) position) {
  self->cursorPos = position;
  if (self->capabilities.ansi) {
    return MODULE_IFUNC(Graphics, Terminal, EmitFormat)(
        self, "\x1b[%u;%uH", (unsigned)position.y + 1U,
        (unsigned)position.x + 1U);
  }
#if OS_WINDOWS
  if (!self->useCustomSink && self->capabilities.interactive) {
    COORD coord;
    coord.X = (SHORT)position.x;
    coord.Y = (SHORT)position.y;
    return SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord)
               ? STATUS_CONST(SUCCESS)
               : STATUS_CONST(GENERIC_ERROR);
  }
#endif
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, PlatformCursorMove)(
    MODULE_TYPE(Graphics, Terminal) *self, int32_t deltaX, int32_t deltaY) {
  int64_t nx = (int64_t)self->cursorPos.x + deltaX;
  int64_t ny = (int64_t)self->cursorPos.y + deltaY;
  self->cursorPos.x =
      (uint16_t)(nx < 0 ? 0 : (nx > UINT16_MAX ? UINT16_MAX : nx));
  self->cursorPos.y =
      (uint16_t)(ny < 0 ? 0 : (ny > UINT16_MAX ? UINT16_MAX : ny));
  if (self->capabilities.ansi) {
    OPSTATUS st = STATUS_CONST(SUCCESS);
    if (deltaY < 0) {
      st = MODULE_IFUNC(Graphics, Terminal, EmitFormat)(
          self, "\x1b[%lluA", (unsigned long long)(-(int64_t)deltaY));
    } else if (deltaY > 0) {
      st = MODULE_IFUNC(Graphics, Terminal, EmitFormat)(self, "\x1b[%uB",
                                                        (unsigned)deltaY);
    }
    if (st != STATUS_CONST(SUCCESS)) {
      return st;
    }
    if (deltaX > 0) {
      st = MODULE_IFUNC(Graphics, Terminal, EmitFormat)(self, "\x1b[%uC",
                                                        (unsigned)deltaX);
    } else if (deltaX < 0) {
      st = MODULE_IFUNC(Graphics, Terminal, EmitFormat)(
          self, "\x1b[%lluD", (unsigned long long)(-(int64_t)deltaX));
    }
    return st;
  }
#if OS_WINDOWS
  if (!self->useCustomSink && self->capabilities.interactive) {
    return MODULE_IFUNC(Graphics, Terminal, PlatformCursorSetPosition)(
        self, self->cursorPos);
  }
#endif
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS
MODULE_IFUNC(Graphics, Terminal, PlatformCursorSetVisible)(
    MODULE_TYPE(Graphics, Terminal) *self, bool visible) {
  self->cursorHidden = !visible;
  if (self->capabilities.ansi) {
    return MODULE_IFUNC(Graphics, Terminal, EmitCStr)(
        self, visible ? "\x1b[?25h" : "\x1b[?25l");
  }
#if OS_WINDOWS
  if (!self->useCustomSink && self->capabilities.interactive) {
    CONSOLE_CURSOR_INFO info;
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (GetConsoleCursorInfo(h, &info)) {
      info.bVisible = visible ? TRUE : FALSE;
      (void)SetConsoleCursorInfo(h, &info);
    }
  }
#endif
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, PlatformClear)(
    MODULE_TYPE(Graphics, Terminal) *self) {
  self->cursorPos = (MODULE_TYPED(Tuple, Dual, UInt16)){.x = 0U, .y = 0U};
  self->frontDirty = true;
  if (self->capabilities.ansi) {
    return MODULE_IFUNC(Graphics, Terminal, EmitCStr)(self, "\x1b[2J\x1b[H");
  }
#if OS_WINDOWS
  if (!self->useCustomSink && self->capabilities.interactive) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD written;
    COORD origin = {0, 0};
    if (GetConsoleScreenBufferInfo(h, &info)) {
      DWORD count = (DWORD)info.dwSize.X * (DWORD)info.dwSize.Y;
      (void)FillConsoleOutputCharacterA(h, ' ', count, origin, &written);
      (void)FillConsoleOutputAttribute(h, info.wAttributes, count, origin,
                                       &written);
      (void)SetConsoleCursorPosition(h, origin);
    }
  }
#endif
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, PlatformClearLine)(
    MODULE_TYPE(Graphics, Terminal) *self) {
  self->cursorPos.x = 0U;
  self->frontDirty = true;
  if (self->capabilities.ansi) {
    return MODULE_IFUNC(Graphics, Terminal, EmitCStr)(self, "\x1b[2K\r");
  }
#if OS_WINDOWS
  if (!self->useCustomSink && self->capabilities.interactive) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD written;
    if (GetConsoleScreenBufferInfo(h, &info)) {
      COORD start = {0, info.dwCursorPosition.Y};
      (void)FillConsoleOutputCharacterA(h, ' ', (DWORD)info.dwSize.X, start,
                                        &written);
      (void)SetConsoleCursorPosition(h, start);
    }
  }
#endif
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, PlatformSetTitle)(
    MODULE_TYPE(Graphics, Terminal) *self, const char *title) {
  if (strchr(title, '\x1b') || strchr(title, '\a') || strchr(title, '\r') ||
      strchr(title, '\n')) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  if (self->capabilities.ansi) {
    return MODULE_IFUNC(Graphics, Terminal, EmitFormat)(self, "\x1b]0;%s\a",
                                                        title);
  }
#if OS_WINDOWS
  if (!self->useCustomSink && self->capabilities.interactive) {
    return SetConsoleTitleA(title) ? STATUS_CONST(SUCCESS)
                                   : STATUS_CONST(GENERIC_ERROR);
  }
#endif
  return STATUS_CONST(SUCCESS);
}

#if OS_POSIX && defined(SIGWINCH)
static inline volatile sig_atomic_t *
MODULE_IFUNC(Graphics, Terminal, SigwinchFlag)(void) {
  static volatile sig_atomic_t flag = 0;
  return &flag;
}
static inline struct sigaction *
MODULE_IFUNC(Graphics, Terminal, PrevSigwinch)(void) {
  static struct sigaction prev;
  return &prev;
}
static inline bool *
MODULE_IFUNC(Graphics, Terminal, SigwinchInstalled)(void) {
  static bool installed = false;
  return &installed;
}
static inline void MODULE_IFUNC(Graphics, Terminal, SigwinchHandler)(int sig) {
  (void)sig;
  *MODULE_IFUNC(Graphics, Terminal, SigwinchFlag)() = 1;
}
#endif

static inline OPSTATUS
MODULE_IFUNC(Graphics, Terminal, PlatformEnableResizeSignal)(
    MODULE_TYPE(Graphics, Terminal) *self, bool enabled) {
  if (enabled == self->resizeSignalEnabled) {
    return STATUS_CONST(SUCCESS);
  }
#if OS_POSIX && defined(SIGWINCH)
  if (enabled) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = MODULE_IFUNC(Graphics, Terminal, SigwinchHandler);
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGWINCH, &sa,
                  MODULE_IFUNC(Graphics, Terminal, PrevSigwinch)()) != 0) {
      return STATUS_CONST(GENERIC_ERROR);
    }
    *MODULE_IFUNC(Graphics, Terminal, SigwinchInstalled)() = true;
  } else if (*MODULE_IFUNC(Graphics, Terminal, SigwinchInstalled)()) {
    (void)sigaction(SIGWINCH,
                    MODULE_IFUNC(Graphics, Terminal, PrevSigwinch)(), NULL);
    *MODULE_IFUNC(Graphics, Terminal, SigwinchInstalled)() = false;
    *MODULE_IFUNC(Graphics, Terminal, SigwinchFlag)() = 0;
  }
#endif
  self->resizeSignalEnabled = enabled;
  return STATUS_CONST(SUCCESS);
}

static inline void MODULE_IFUNC(Graphics, Terminal, PlatformReadAvailable)(
    MODULE_TYPE(Graphics, Terminal) *self) {
  if (self->useCustomSink || !self->input ||
      !MODULE_IFUNC(Graphics, Terminal, IsTTY)(self->input)) {
    return;
  }
#if OS_WINDOWS
  {
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD available = 0;
    while (PeekConsoleInputW(input, &(INPUT_RECORD){0}, 1, &available) &&
           available > 0) {
      INPUT_RECORD record;
      DWORD readCount = 0;
      MODULE_TYPE(Graphics, TerminalEvent) ev = {0};
      if (!ReadConsoleInputW(input, &record, 1, &readCount) || !readCount) {
        break;
      }
      if (record.EventType == WINDOW_BUFFER_SIZE_EVENT) {
        COORD sz = record.Event.WindowBufferSizeEvent.dwSize;
        ev.kind = MODULE_CONST(Graphics, TerminalEventKind, RESIZE);
        ev.size = (MODULE_TYPED(Tuple, Dual, UInt16)){.col = (uint16_t)sz.X,
                                                      .row = (uint16_t)sz.Y};
        self->lastKnownSize = ev.size;
        self->sizeKnown = true;
        (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
      } else if (record.EventType == FOCUS_EVENT) {
        ev.kind = record.Event.FocusEvent.bSetFocus
                      ? MODULE_CONST(Graphics, TerminalEventKind, FOCUS_GAINED)
                      : MODULE_CONST(Graphics, TerminalEventKind, FOCUS_LOST);
        (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
      } else if (record.EventType == MOUSE_EVENT) {
        MOUSE_EVENT_RECORD m = record.Event.MouseEvent;
        static bool down = false;
        bool now = (m.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) != 0;
        ev.position = (MODULE_TYPED(Tuple, Dual, UInt16)){
            .x = (uint16_t)m.dwMousePosition.X,
            .y = (uint16_t)m.dwMousePosition.Y};
        if (m.dwEventFlags & MOUSE_WHEELED) {
          ev.kind = MODULE_CONST(Graphics, TerminalEventKind, SCROLL);
          ev.scroll = (SHORT)HIWORD(m.dwButtonState) > 0 ? 1 : -1;
          (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
        } else if (down != now) {
          down = now;
          ev.kind = MODULE_CONST(Graphics, TerminalEventKind, POINTER_BUTTON);
          ev.pressed = now;
          (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
        } else if (m.dwEventFlags == MOUSE_MOVED) {
          ev.kind = MODULE_CONST(Graphics, TerminalEventKind, POINTER_MOVE);
          (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
        }
      } else if (record.EventType == KEY_EVENT &&
                 record.Event.KeyEvent.bKeyDown) {
        KEY_EVENT_RECORD k = record.Event.KeyEvent;
        WCHAR code = k.uChar.UnicodeChar;
        DWORD mods = k.dwControlKeyState;
        ev.kind = MODULE_CONST(Graphics, TerminalEventKind, KEY);
        if (mods & SHIFT_PRESSED) {
          ev.modifiers |= MODULE_CONST(Graphics, TerminalKeyMod, SHIFT);
        }
        if (mods & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED)) {
          ev.modifiers |= MODULE_CONST(Graphics, TerminalKeyMod, ALT);
        }
        if (mods & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) {
          ev.modifiers |= MODULE_CONST(Graphics, TerminalKeyMod, CTRL);
        }
        switch (k.wVirtualKeyCode) {
        case VK_UP:
          ev.key = MODULE_CONST(Graphics, TerminalKey, UP);
          break;
        case VK_DOWN:
          ev.key = MODULE_CONST(Graphics, TerminalKey, DOWN);
          break;
        case VK_LEFT:
          ev.key = MODULE_CONST(Graphics, TerminalKey, LEFT);
          break;
        case VK_RIGHT:
          ev.key = MODULE_CONST(Graphics, TerminalKey, RIGHT);
          break;
        case VK_HOME:
          ev.key = MODULE_CONST(Graphics, TerminalKey, HOME);
          break;
        case VK_END:
          ev.key = MODULE_CONST(Graphics, TerminalKey, END);
          break;
        case VK_INSERT:
          ev.key = MODULE_CONST(Graphics, TerminalKey, INSERT);
          break;
        case VK_DELETE:
          ev.key = MODULE_CONST(Graphics, TerminalKey, DELETE);
          break;
        case VK_PRIOR:
          ev.key = MODULE_CONST(Graphics, TerminalKey, PAGE_UP);
          break;
        case VK_NEXT:
          ev.key = MODULE_CONST(Graphics, TerminalKey, PAGE_DOWN);
          break;
        case VK_RETURN:
          ev.key = MODULE_CONST(Graphics, TerminalKey, ENTER);
          break;
        case VK_BACK:
          ev.key = MODULE_CONST(Graphics, TerminalKey, BACKSPACE);
          break;
        case VK_TAB:
          ev.key = MODULE_CONST(Graphics, TerminalKey, TAB);
          break;
        case VK_ESCAPE:
          ev.key = MODULE_CONST(Graphics, TerminalKey, ESCAPE);
          break;
        default:
          if (k.wVirtualKeyCode >= VK_F1 && k.wVirtualKeyCode <= VK_F12) {
            ev.key = (uint32_t)(MODULE_CONST(Graphics, TerminalKey, F1) +
                                (k.wVirtualKeyCode - VK_F1));
          } else if (code >= 0xD800 && code <= 0xDBFF) {
            *MODULE_IFUNC(Graphics, Terminal, WinHighSurrogate)() = code;
            continue;
          } else if (code >= 0xDC00 && code <= 0xDFFF &&
                     *MODULE_IFUNC(Graphics, Terminal, WinHighSurrogate)()) {
            ev.key = (uint32_t)(0x10000U +
                                (((uint32_t)*MODULE_IFUNC(
                                      Graphics, Terminal, WinHighSurrogate)() -
                                  0xD800U)
                                 << 10) +
                                (uint32_t)code - 0xDC00U);
            *MODULE_IFUNC(Graphics, Terminal, WinHighSurrogate)() = 0;
          } else {
            *MODULE_IFUNC(Graphics, Terminal, WinHighSurrogate)() = 0;
            if (!code) {
              continue;
            }
            ev.key = (uint32_t)code;
          }
          break;
        }
        (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
      }
    }
  }
#elif OS_POSIX
  {
    int fd = fileno(self->input);
    MODULE_ENUM(Graphics, TerminalInputMode) prior = self->inputMode;
    bool changed =
        (prior == MODULE_CONST(Graphics, TerminalInputMode, CANONICAL));
    if (changed) {
      (void)MODULE_IFUNC(Graphics, Terminal, PlatformInputModeSet)(
          self, MODULE_CONST(Graphics, TerminalInputMode, CBREAK));
    }
#if defined(TIOCGWINSZ)
    {
      struct winsize sz;
#if defined(SIGWINCH)
      if (*MODULE_IFUNC(Graphics, Terminal, SigwinchFlag)()) {
        *MODULE_IFUNC(Graphics, Terminal, SigwinchFlag)() = 0;
      }
#endif
      if (ioctl(fd, TIOCGWINSZ, &sz) == 0 && sz.ws_col > 0U && sz.ws_row > 0U) {
        if (self->sizeKnown && (sz.ws_col != self->lastKnownSize.col ||
                                sz.ws_row != self->lastKnownSize.row)) {
          MODULE_TYPE(Graphics, TerminalEvent) rEv = {0};
          rEv.kind = MODULE_CONST(Graphics, TerminalEventKind, RESIZE);
          rEv.size = (MODULE_TYPED(Tuple, Dual, UInt16)){.col = sz.ws_col,
                                                         .row = sz.ws_row};
          (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, rEv);
        }
        self->lastKnownSize = (MODULE_TYPED(Tuple, Dual, UInt16)){
            .col = sz.ws_col, .row = sz.ws_row};
        self->sizeKnown = true;
      }
    }
#endif
    for (;;) {
      fd_set set;
      struct timeval tv = {0, 0};
      uint8_t buf[64];
      ssize_t n;
      FD_ZERO(&set);
      FD_SET(fd, &set);
      if (select(fd + 1, &set, NULL, NULL, &tv) <= 0) {
        break;
      }
      n = read(fd, buf, sizeof(buf));
      if (n <= 0) {
        break;
      }
      for (ssize_t i = 0; i < n; ++i) {
        (void)MODULE_IFUNC(Graphics, Terminal, InPush)(self, buf[i]);
      }
    }
    if (changed) {
      (void)MODULE_IFUNC(Graphics, Terminal, PlatformInputModeSet)(self, prior);
    }
  }
#endif
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Terminal, PlatformWaitEvent)(
    MODULE_TYPE(Graphics, Terminal) *self) {
  MODULE_IFUNC(Graphics, Terminal, DecodeInput)(self);
  if (self->evCount > 0U) {
    return STATUS_CONST(SUCCESS);
  }
  MODULE_IFUNC(Graphics, Terminal, PlatformReadAvailable)(self);
  MODULE_IFUNC(Graphics, Terminal, DecodeInput)(self);
  if (self->evCount > 0U) {
    return STATUS_CONST(SUCCESS);
  }
  if (self->useCustomSink || !self->input) {
    return STATUS_CONST(NOT_FOUND);
  }
  if (!MODULE_IFUNC(Graphics, Terminal, IsTTY)(self->input)) {
    int ch = fgetc(self->input);
    if (ch == EOF) {
      return STATUS_CONST(NOT_FOUND);
    }
    (void)MODULE_IFUNC(Graphics, Terminal, InPush)(self, (uint8_t)ch);
    MODULE_IFUNC(Graphics, Terminal, DecodeInput)(self);
    return self->evCount > 0U ? STATUS_CONST(SUCCESS)
                              : STATUS_CONST(NOT_FOUND);
  }
#if OS_WINDOWS
  {
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    while (self->evCount == 0U) {
      if (WaitForSingleObject(h, INFINITE) != WAIT_OBJECT_0) {
        return STATUS_CONST(GENERIC_ERROR);
      }
      MODULE_IFUNC(Graphics, Terminal, PlatformReadAvailable)(self);
    }
    return STATUS_CONST(SUCCESS);
  }
#elif OS_POSIX
  {
    int fd = fileno(self->input);
    MODULE_ENUM(Graphics, TerminalInputMode) prior = self->inputMode;
    bool changed =
        (prior == MODULE_CONST(Graphics, TerminalInputMode, CANONICAL));
    uint8_t b = 0U;
    ssize_t n;
    if (changed) {
      (void)MODULE_IFUNC(Graphics, Terminal, PlatformInputModeSet)(
          self, MODULE_CONST(Graphics, TerminalInputMode, CBREAK));
    }
    n = read(fd, &b, 1);
    if (n == 1) {
      (void)MODULE_IFUNC(Graphics, Terminal, InPush)(self, b);
      /* Grab any trailing escape sequence bytes immediately available */
      if (b == 0x1BU) {
        fd_set set;
        struct timeval tv = {
            0, (long)MODULE_CONST(Graphics, TerminalLimit, ESCAPE_TIMEOUT_US)};
        uint8_t extra[32];
        FD_ZERO(&set);
        FD_SET(fd, &set);
        if (select(fd + 1, &set, NULL, NULL, &tv) > 0) {
          ssize_t en = read(fd, extra, sizeof(extra));
          for (ssize_t i = 0; i < en; ++i) {
            (void)MODULE_IFUNC(Graphics, Terminal, InPush)(self, extra[i]);
          }
        }
      }
      MODULE_IFUNC(Graphics, Terminal, DecodeInput)(self);
    }
    if (changed) {
      (void)MODULE_IFUNC(Graphics, Terminal, PlatformInputModeSet)(self, prior);
    }
    return self->evCount > 0U ? STATUS_CONST(SUCCESS)
                              : STATUS_CONST(NOT_FOUND);
  }
#else
  return STATUS_CONST(NOT_FOUND);
#endif
}

/* EOF */
