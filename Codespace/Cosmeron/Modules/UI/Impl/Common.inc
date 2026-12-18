#pragma once

#include "../../Graphics/Graphics.h"
#include "../../Graphics/Font/Fonts/VGA8x8.asf"
#include "../../Input/Event/Event.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* UI X-Macro Tables (Row-Tuple Pattern)                                      */
/* ========================================================================== */

#define UI_DIRECTION_COL_NAME(NAME, VALUE) NAME
#define UI_DIRECTION_COL_VALUE(NAME, VALUE) VALUE
#define UI_DIRECTION_GET(FIELD, ROW)                                           \
  PP_OP_CAT2(UI_DIRECTION_COL_, FIELD) ROW

#define UI_DIRECTION_TABLE(X)                                                  \
  X((VERTICAL, 0))                                                             \
  X((HORIZONTAL, 1))

#define UI_ALIGN_COL_NAME(NAME, VALUE) NAME
#define UI_ALIGN_COL_VALUE(NAME, VALUE) VALUE
#define UI_ALIGN_GET(FIELD, ROW) PP_OP_CAT2(UI_ALIGN_COL_, FIELD) ROW

#define UI_ALIGN_TABLE(X)                                                      \
  X((START, 0))                                                                \
  X((CENTER, 1))                                                               \
  X((END, 2))                                                                  \
  X((STRETCH, 3))

#define UI_LIMIT_COL_NAME(NAME, VALUE) NAME
#define UI_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define UI_LIMIT_GET(FIELD, ROW) PP_OP_CAT2(UI_LIMIT_COL_, FIELD) ROW

#define UI_LIMIT_TABLE(X)                                                      \
  X((LAYOUT_DEPTH, 16))                                                        \
  X((MAX_FOCUS, 64))

/* ========================================================================== */
/* Module Declaration: UI Enums, Theme, LayoutFrame                           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(
    DOMAIN(Modules), UI,
    ENUM_EX(Direction, UI_DIRECTION_TABLE, QUALIFIED),
    ENUM_EX(Align, UI_ALIGN_TABLE, QUALIFIED),
    ENUM_EX(Limit, UI_LIMIT_TABLE, QUALIFIED),

    STRUCT(Theme,
        FIELDS(
            uint32_t bg;
            uint32_t panelBg;
            uint32_t border;
            uint32_t borderFocused;
            uint32_t text;
            uint32_t textMuted;
            uint32_t accent;
            uint32_t accentText;
            uint32_t buttonBg;
            uint32_t buttonHover;
            uint32_t buttonActive;
            uint32_t inputBg;
            uint32_t selectionBg;
            MODULE_TYPE(Text, Attribute, Cell) cellPanel;
            MODULE_TYPE(Text, Attribute, Cell) cellBorder;
            MODULE_TYPE(Text, Attribute, Cell) cellBorderFocused;
            MODULE_TYPE(Text, Attribute, Cell) cellText;
            MODULE_TYPE(Text, Attribute, Cell) cellAccent;
            MODULE_TYPE(Text, Attribute, Cell) cellSelection;
            uint32_t padding;
            uint32_t gap;
        )
    ),

    STRUCT(LayoutFrame,
        FIELDS(
            MODULE_TYPED(Tuple, Quad, UInt32) bounds;
            MODULE_ENUM(UI, Direction) direction;
            uint32_t cursorX;
            uint32_t cursorY;
            uint32_t padding;
            uint32_t gap;
            bool hadPrevClip;
            MODULE_TYPED(Tuple, Quad, UInt32) prevClip;
        )
    ),

    PACKAGE(Theme,
        FUNCTION(MODULE_TYPE(UI, Theme), DefaultDark, ()),
        FUNCTION(MODULE_TYPE(UI, Theme), DefaultLight, ())
    )
));

/* ========================================================================== */
/* Internal & Theme Implementation                                            */
/* ========================================================================== */

static inline MODULE_TYPE(Text, Attribute, Cell)
MODULE_IFUNC(UI, Theme, MakeCell)(uint32_t fgRGB, uint32_t bgRGB,
                                  uint16_t flags) {
  MODULE_TYPE(Text, Attribute, Cell) c = {0};
  c.foreground = fgRGB & UINT32_C(0x00FFFFFF);
  c.background = bgRGB & UINT32_C(0x00FFFFFF);
  c.flags = flags;
  return c;
}

COSMERON_PROTECTED(MODULE_IMPLEMENT(
    DOMAIN(Modules), UI,
    PACKAGE(Theme,
        FUNCTION(MODULE_TYPE(UI, Theme), DefaultDark, (), {
          MODULE_TYPE(UI, Theme) t = {0};
          t.bg = UINT32_C(0xFF0D1321);
          t.panelBg = UINT32_C(0xFF1A2238);
          t.border = UINT32_C(0xFF3E4C6E);
          t.borderFocused = UINT32_C(0xFF4CC9F0);
          t.text = UINT32_C(0xFFF8F9FA);
          t.textMuted = UINT32_C(0xFF9DB2CE);
          t.accent = UINT32_C(0xFFFF6A3D);
          t.accentText = UINT32_C(0xFFFFFFFF);
          t.buttonBg = UINT32_C(0xFF283554);
          t.buttonHover = UINT32_C(0xFF33446B);
          t.buttonActive = UINT32_C(0xFF4CC9F0);
          t.inputBg = UINT32_C(0xFF111829);
          t.selectionBg = UINT32_C(0xFF2B4C7E);
          t.cellPanel = MODULE_IFUNC(UI, Theme, MakeCell)(
              UINT32_C(0xF8F9FA), UINT32_C(0x1A2238), 0U);
          t.cellBorder = MODULE_IFUNC(UI, Theme, MakeCell)(
              UINT32_C(0x6B7A99), UINT32_C(0x1A2238), 0U);
          t.cellBorderFocused = MODULE_IFUNC(UI, Theme, MakeCell)(
              UINT32_C(0x4CC9F0), UINT32_C(0x1A2238),
              MODULE_NS(Text, Attribute, BOLD));
          t.cellText = MODULE_IFUNC(UI, Theme, MakeCell)(
              UINT32_C(0xF8F9FA), UINT32_C(0x1A2238), 0U);
          t.cellAccent = MODULE_IFUNC(UI, Theme, MakeCell)(
              UINT32_C(0xFFFFFF), UINT32_C(0xFF6A3D),
              MODULE_NS(Text, Attribute, BOLD));
          t.cellSelection = MODULE_IFUNC(UI, Theme, MakeCell)(
              UINT32_C(0xFFFFFF), UINT32_C(0x2B4C7E),
              MODULE_NS(Text, Attribute, BOLD));
          t.padding = 4U;
          t.gap = 4U;
          return t;
        }),

        FUNCTION(MODULE_TYPE(UI, Theme), DefaultLight, (), {
          MODULE_TYPE(UI, Theme) t = {0};
          t.bg = UINT32_C(0xFFF1F3F5);
          t.panelBg = UINT32_C(0xFFFFFFFF);
          t.border = UINT32_C(0xFFADB5BD);
          t.borderFocused = UINT32_C(0xFF1C7ED6);
          t.text = UINT32_C(0xFF212529);
          t.textMuted = UINT32_C(0xFF495057);
          t.accent = UINT32_C(0xFF1C7ED6);
          t.accentText = UINT32_C(0xFFFFFFFF);
          t.buttonBg = UINT32_C(0xFFE9ECEF);
          t.buttonHover = UINT32_C(0xFFDEE2E6);
          t.buttonActive = UINT32_C(0xFF1C7ED6);
          t.inputBg = UINT32_C(0xFFF8F9FA);
          t.selectionBg = UINT32_C(0xFFD0EBFF);
          t.cellPanel = MODULE_IFUNC(UI, Theme, MakeCell)(
              UINT32_C(0x212529), UINT32_C(0xFFFFFF), 0U);
          t.cellBorder = MODULE_IFUNC(UI, Theme, MakeCell)(
              UINT32_C(0x868E96), UINT32_C(0xFFFFFF), 0U);
          t.cellBorderFocused = MODULE_IFUNC(UI, Theme, MakeCell)(
              UINT32_C(0x1C7ED6), UINT32_C(0xFFFFFF),
              MODULE_NS(Text, Attribute, BOLD));
          t.cellText = MODULE_IFUNC(UI, Theme, MakeCell)(
              UINT32_C(0x212529), UINT32_C(0xFFFFFF), 0U);
          t.cellAccent = MODULE_IFUNC(UI, Theme, MakeCell)(
              UINT32_C(0xFFFFFF), UINT32_C(0x1C7ED6),
              MODULE_NS(Text, Attribute, BOLD));
          t.cellSelection = MODULE_IFUNC(UI, Theme, MakeCell)(
              UINT32_C(0x1864AB), UINT32_C(0xD0EBFF),
              MODULE_NS(Text, Attribute, BOLD));
          t.padding = 4U;
          t.gap = 4U;
          return t;
        })
    )
));

/* EOF */
