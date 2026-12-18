#pragma once

/* ========================================================================== */
/* Internal Input Ring Buffer & ANSI/CSI/SGR/UTF-8 Parser: Graphics_Terminal  */
/* ========================================================================== */

static inline bool MODULE_IFUNC(Graphics, Terminal, InPush)(
    MODULE_TYPE(Graphics, Terminal) *self, uint8_t byte) {
  size_t cap = sizeof(self->inQueue);
  if (self->inCount >= cap) {
    return false;
  }
  self->inQueue[(self->inHead + self->inCount) % cap] = byte;
  ++self->inCount;
  return true;
}

static inline int MODULE_IFUNC(Graphics, Terminal, InPeek)(
    const MODULE_TYPE(Graphics, Terminal) *self, size_t offset) {
  if (offset >= self->inCount) {
    return -1;
  }
  return (int)self->inQueue[(self->inHead + offset) % sizeof(self->inQueue)];
}

static inline int MODULE_IFUNC(Graphics, Terminal, InPop)(
    MODULE_TYPE(Graphics, Terminal) *self) {
  uint8_t val;
  if (self->inCount == 0U) {
    return -1;
  }
  val = self->inQueue[self->inHead];
  self->inHead = (self->inHead + 1U) % sizeof(self->inQueue);
  --self->inCount;
  return (int)val;
}

static inline void MODULE_IFUNC(Graphics, Terminal, InDrop)(
    MODULE_TYPE(Graphics, Terminal) *self, size_t count) {
  if (count >= self->inCount) {
    self->inHead = 0U;
    self->inCount = 0U;
    return;
  }
  self->inHead = (self->inHead + count) % sizeof(self->inQueue);
  self->inCount -= count;
}

static inline bool MODULE_IFUNC(Graphics, Terminal, EvPush)(
    MODULE_TYPE(Graphics, Terminal) *self,
    MODULE_TYPE(Graphics, TerminalEvent) event) {
  size_t cap = sizeof(self->eventQueue) / sizeof(self->eventQueue[0]);
  if (self->evCount >= cap) {
    return false;
  }
  self->eventQueue[(self->evHead + self->evCount) % cap] = event;
  ++self->evCount;
  return true;
}

static inline bool MODULE_IFUNC(Graphics, Terminal, EvPop)(
    MODULE_TYPE(Graphics, Terminal) *self,
    MODULE_TYPE(Graphics, TerminalEvent) *outEvent) {
  size_t cap = sizeof(self->eventQueue) / sizeof(self->eventQueue[0]);
  if (self->evCount == 0U) {
    return false;
  }
  *outEvent = self->eventQueue[self->evHead];
  self->evHead = (self->evHead + 1U) % cap;
  --self->evCount;
  return true;
}

static inline bool MODULE_IFUNC(Graphics, Terminal, ParseUInt)(
    const char *buf, size_t len, size_t *ioPos, uint32_t *outVal) {
  uint32_t n = 0U;
  size_t p = *ioPos;
  if (p >= len || buf[p] < '0' || buf[p] > '9') {
    return false;
  }
  while (p < len && buf[p] >= '0' && buf[p] <= '9') {
    uint32_t d = (uint32_t)(buf[p] - '0');
    if (n > (UINT32_MAX - d) / 10U) {
      return false;
    }
    n = n * 10U + d;
    ++p;
  }
  *ioPos = p;
  *outVal = n;
  return true;
}

static inline uint32_t MODULE_IFUNC(Graphics, Terminal, TildeCodeToKey)(
    uint32_t code) {
  switch (code) {
  case 1U:
  case 7U:
    return MODULE_CONST(Graphics, TerminalKey, HOME);
  case 2U:
    return MODULE_CONST(Graphics, TerminalKey, INSERT);
  case 3U:
    return MODULE_CONST(Graphics, TerminalKey, DELETE);
  case 4U:
  case 8U:
    return MODULE_CONST(Graphics, TerminalKey, END);
  case 5U:
    return MODULE_CONST(Graphics, TerminalKey, PAGE_UP);
  case 6U:
    return MODULE_CONST(Graphics, TerminalKey, PAGE_DOWN);
  case 15U:
    return MODULE_CONST(Graphics, TerminalKey, F5);
  case 17U:
    return MODULE_CONST(Graphics, TerminalKey, F6);
  case 18U:
    return MODULE_CONST(Graphics, TerminalKey, F7);
  case 19U:
    return MODULE_CONST(Graphics, TerminalKey, F8);
  case 20U:
    return MODULE_CONST(Graphics, TerminalKey, F9);
  case 21U:
    return MODULE_CONST(Graphics, TerminalKey, F10);
  case 23U:
    return MODULE_CONST(Graphics, TerminalKey, F11);
  case 24U:
    return MODULE_CONST(Graphics, TerminalKey, F12);
  default:
    return MODULE_CONST(Graphics, TerminalKey, NONE);
  }
}

static inline uint32_t MODULE_IFUNC(Graphics, Terminal, FinalLetterToKey)(
    char ch) {
  switch (ch) {
  case 'A':
    return MODULE_CONST(Graphics, TerminalKey, UP);
  case 'B':
    return MODULE_CONST(Graphics, TerminalKey, DOWN);
  case 'C':
    return MODULE_CONST(Graphics, TerminalKey, RIGHT);
  case 'D':
    return MODULE_CONST(Graphics, TerminalKey, LEFT);
  case 'H':
    return MODULE_CONST(Graphics, TerminalKey, HOME);
  case 'F':
    return MODULE_CONST(Graphics, TerminalKey, END);
  case 'P':
    return MODULE_CONST(Graphics, TerminalKey, F1);
  case 'Q':
    return MODULE_CONST(Graphics, TerminalKey, F2);
  case 'R':
    return MODULE_CONST(Graphics, TerminalKey, F3);
  case 'S':
    return MODULE_CONST(Graphics, TerminalKey, F4);
  default:
    return MODULE_CONST(Graphics, TerminalKey, NONE);
  }
}

static inline bool MODULE_IFUNC(Graphics, Terminal, ParseMouseSGR)(
    const char *body, size_t len, char finalChar,
    MODULE_TYPE(Graphics, TerminalEvent) *out) {
  size_t p = 0U;
  uint32_t button = 0U;
  uint32_t x = 0U;
  uint32_t y = 0U;
  if (!MODULE_IFUNC(Graphics, Terminal, ParseUInt)(body, len, &p, &button) ||
      p >= len || body[p++] != ';') {
    return false;
  }
  if (!MODULE_IFUNC(Graphics, Terminal, ParseUInt)(body, len, &p, &x) ||
      p >= len || body[p++] != ';') {
    return false;
  }
  if (!MODULE_IFUNC(Graphics, Terminal, ParseUInt)(body, len, &p, &y) ||
      p != len) {
    return false;
  }
  if (x == 0U || y == 0U || x - 1U > UINT16_MAX || y - 1U > UINT16_MAX) {
    return false;
  }
  out->position = (MODULE_TYPED(Tuple, Dual, UInt16)){
      .x = (uint16_t)(x - 1U), .y = (uint16_t)(y - 1U)};
  out->modifiers =
      (uint8_t)(((button & 4U) ? MODULE_CONST(Graphics, TerminalKeyMod, SHIFT)
                               : 0U) |
                ((button & 8U) ? MODULE_CONST(Graphics, TerminalKeyMod, ALT)
                               : 0U) |
                ((button & 16U) ? MODULE_CONST(Graphics, TerminalKeyMod, CTRL)
                                : 0U));
  if (button & 64U) {
    out->kind = MODULE_CONST(Graphics, TerminalEventKind, SCROLL);
    out->scroll = (button & 1U) ? -1 : 1;
  } else if ((button & 32U) != 0U ||
             (((button & 3U) == 3U) && finalChar == 'M')) {
    out->kind = MODULE_CONST(Graphics, TerminalEventKind, POINTER_MOVE);
  } else {
    out->kind = MODULE_CONST(Graphics, TerminalEventKind, POINTER_BUTTON);
    out->button = (uint8_t)(button & 3U);
    out->pressed = (finalChar == 'M');
  }
  return true;
}

static inline void MODULE_IFUNC(Graphics, Terminal, DecodeInput)(
    MODULE_TYPE(Graphics, Terminal) *self) {
  size_t evCap = sizeof(self->eventQueue) / sizeof(self->eventQueue[0]);
  while (self->inCount > 0U && self->evCount < evCap) {
    int first = MODULE_IFUNC(Graphics, Terminal, InPeek)(self, 0U);
    MODULE_TYPE(Graphics, TerminalEvent) ev = {0};

    if (first == (int)MODULE_CONST(Graphics, TerminalKey, ESCAPE)) {
      if (self->inCount == 1U) {
        (void)MODULE_IFUNC(Graphics, Terminal, InPop)(self);
        ev.kind = MODULE_CONST(Graphics, TerminalEventKind, KEY);
        ev.key = MODULE_CONST(Graphics, TerminalKey, ESCAPE);
        (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
        continue;
      }
      int second = MODULE_IFUNC(Graphics, Terminal, InPeek)(self, 1U);
      if (second == 'O') {
        if (self->inCount < 3U) {
          break;
        }
        int third = MODULE_IFUNC(Graphics, Terminal, InPeek)(self, 2U);
        uint32_t mapped =
            MODULE_IFUNC(Graphics, Terminal, FinalLetterToKey)((char)third);
        MODULE_IFUNC(Graphics, Terminal, InDrop)(self, 3U);
        if (mapped != MODULE_CONST(Graphics, TerminalKey, NONE)) {
          ev.kind = MODULE_CONST(Graphics, TerminalEventKind, KEY);
          ev.key = mapped;
          (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
        }
        continue;
      }
      if (second == '[') {
        char csi[48];
        size_t csiLen = 0U;
        size_t totalLen = 2U;
        char finalChar = '\0';
        while (totalLen < self->inCount && csiLen < sizeof(csi) - 1U) {
          int ch = MODULE_IFUNC(Graphics, Terminal, InPeek)(self, totalLen);
          ++totalLen;
          if (ch >= 0x40 && ch <= 0x7E) {
            finalChar = (char)ch;
            break;
          }
          csi[csiLen++] = (char)ch;
        }
        if (finalChar == '\0') {
          if (csiLen == sizeof(csi) - 1U) {
            MODULE_IFUNC(Graphics, Terminal, InDrop)(self, totalLen);
          }
          break;
        }
        MODULE_IFUNC(Graphics, Terminal, InDrop)(self, totalLen);
        csi[csiLen] = '\0';

        if (csiLen > 0U && csi[0] == '<' &&
            (finalChar == 'M' || finalChar == 'm')) {
          if (MODULE_IFUNC(Graphics, Terminal, ParseMouseSGR)(
                  csi + 1, csiLen - 1U, finalChar, &ev)) {
            (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
          }
          continue;
        }
        if (csiLen == 0U && finalChar == 'I') {
          ev.kind = MODULE_CONST(Graphics, TerminalEventKind, FOCUS_GAINED);
          (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
          continue;
        }
        if (csiLen == 0U && finalChar == 'O') {
          ev.kind = MODULE_CONST(Graphics, TerminalEventKind, FOCUS_LOST);
          (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
          continue;
        }
        if (finalChar == '~') {
          size_t p = 0U;
          uint32_t code = 0U;
          uint32_t mod = 1U;
          if (MODULE_IFUNC(Graphics, Terminal, ParseUInt)(csi, csiLen, &p,
                                                          &code)) {
            if (p < csiLen && csi[p] == ';') {
              ++p;
              (void)MODULE_IFUNC(Graphics, Terminal, ParseUInt)(csi, csiLen, &p,
                                                                &mod);
            }
            if (code == 200U) {
              ev.kind = MODULE_CONST(Graphics, TerminalEventKind, PASTE_START);
              (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
            } else if (code == 201U) {
              ev.kind = MODULE_CONST(Graphics, TerminalEventKind, PASTE_END);
              (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
            } else {
              uint32_t mapped =
                  MODULE_IFUNC(Graphics, Terminal, TildeCodeToKey)(code);
              if (mapped != MODULE_CONST(Graphics, TerminalKey, NONE)) {
                ev.kind = MODULE_CONST(Graphics, TerminalEventKind, KEY);
                ev.key = mapped;
                if (mod >= 2U) {
                  ev.modifiers = (uint8_t)((mod - 1U) & 7U);
                }
                (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
              }
            }
          }
          continue;
        }
        {
          uint32_t mapped =
              MODULE_IFUNC(Graphics, Terminal, FinalLetterToKey)(finalChar);
          uint8_t mods = 0U;
          if (finalChar == 'Z') {
            mapped = MODULE_CONST(Graphics, TerminalKey, TAB);
            mods = MODULE_CONST(Graphics, TerminalKeyMod, SHIFT);
          }
          if (csiLen > 0U) {
            size_t p = 0U;
            uint32_t firstNum = 0U;
            uint32_t mod = 1U;
            (void)MODULE_IFUNC(Graphics, Terminal, ParseUInt)(csi, csiLen, &p,
                                                              &firstNum);
            if (p < csiLen && csi[p] == ';') {
              ++p;
              if (MODULE_IFUNC(Graphics, Terminal, ParseUInt)(csi, csiLen, &p,
                                                                &mod) &&
                  mod >= 2U) {
                mods |= (uint8_t)((mod - 1U) & 7U);
              }
            }
          }
          if (mapped != MODULE_CONST(Graphics, TerminalKey, NONE)) {
            ev.kind = MODULE_CONST(Graphics, TerminalEventKind, KEY);
            ev.key = mapped;
            ev.modifiers = mods;
            (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
          }
          continue;
        }
      }

      /* ESC + byte => Alt+Key */
      MODULE_IFUNC(Graphics, Terminal, InDrop)(self, 2U);
      ev.kind = MODULE_CONST(Graphics, TerminalEventKind, KEY);
      ev.key = (uint32_t)(unsigned char)second;
      ev.modifiers = MODULE_CONST(Graphics, TerminalKeyMod, ALT);
      (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
      continue;
    }

    if (first >= 0xC2 && first <= 0xF4) {
      size_t needed = first < 0xE0 ? 2U : (first < 0xF0 ? 3U : 4U);
      unsigned char utf8[4] = {0};
      MODULE_TYPE(Text, Char32) cp = 0U;
      size_t used = 0U;
      if (self->inCount < needed) {
        break;
      }
      for (size_t i = 0U; i < needed; ++i) {
        utf8[i] =
            (unsigned char)MODULE_IFUNC(Graphics, Terminal, InPeek)(self, i);
      }
      if (MODULE_FUNC(Text, UTF8, Decode)(utf8, needed, &cp, &used) ==
              STATUS_CONST(SUCCESS) &&
          used > 0U) {
        MODULE_IFUNC(Graphics, Terminal, InDrop)(self, used);
        ev.kind = MODULE_CONST(Graphics, TerminalEventKind, KEY);
        ev.key = (uint32_t)cp;
        (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
        continue;
      }
    }

    (void)MODULE_IFUNC(Graphics, Terminal, InPop)(self);
    ev.kind = MODULE_CONST(Graphics, TerminalEventKind, KEY);
    if (first == '\n' || first == '\r') {
      ev.key = MODULE_CONST(Graphics, TerminalKey, ENTER);
    } else if (first == 8 || first == 127) {
      ev.key = MODULE_CONST(Graphics, TerminalKey, BACKSPACE);
    } else if (first == '\t') {
      ev.key = MODULE_CONST(Graphics, TerminalKey, TAB);
    } else if (first >= 1 && first <= 26) {
      ev.key = (uint32_t)('a' + (first - 1));
      ev.modifiers = MODULE_CONST(Graphics, TerminalKeyMod, CTRL);
    } else {
      ev.key = (uint32_t)(unsigned char)first;
    }
    (void)MODULE_IFUNC(Graphics, Terminal, EvPush)(self, ev);
  }
}

/* EOF */
