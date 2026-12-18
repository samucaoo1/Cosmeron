#pragma once

#include "../Layout/Layout.h"

/* ========================================================================== */
/* Object Declaration: UI_TContext (Unified TUI + GUI Immediate Context)      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(
    DOMAIN(Modules), UI,
    OBJECT(
        Context,
        FIELDS(
            MODULE_TYPE(Graphics, Canvas) *canvas;
            const MODULE_TYPE(Graphics, FontData) *font;
            MODULE_TYPE(UI, Theme) theme;
            uint32_t charW;
            uint32_t charH;
            MODULE_TYPE(UI, LayoutFrame)
                stack[MODULE_CONST(UI, Limit, LAYOUT_DEPTH)];
            size_t stackDepth;
            uint32_t focusedId;
            uint32_t focusOrder[MODULE_CONST(UI, Limit, MAX_FOCUS)];
            size_t focusCount;
            uint32_t prevFocusOrder[MODULE_CONST(UI, Limit, MAX_FOCUS)];
            size_t prevFocusCount;
            uint32_t mouseX;
            uint32_t mouseY;
            bool mouseDown;
            bool mouseClicked;
            bool mouseReleased;
            bool keyTab;
            bool keyShiftTab;
            bool keyUp;
            bool keyDown;
            bool keyEnter;
            bool keySpace;
            bool keyBackspace;
            char textBuf[64];
            size_t textLen;
        ),

        /* Lifecycle & Frame */
        OPERATION(Create, (MODULE_TYPE(UI, Theme) theme)),
        OPERATION(SetFont, (const MODULE_TYPE(Graphics, FontData) *font)),
        OPERATION(BeginFrame, (MODULE_TYPE(Graphics, Canvas) *canvas,
                               MODULE_TYPE(Input, EventQueue) *input)),
        OPERATION(EndFrame, ()),

        /* Layout Stack */
        OPERATION(BeginStack, (MODULE_ENUM(UI, Direction) direction,
                               MODULE_TYPED(Tuple, Quad, UInt32) bounds,
                               uint32_t padding, uint32_t gap)),
        OPERATION(BeginRow, (uint32_t height, uint32_t gap)),
        OPERATION(BeginColumn, (uint32_t width, uint32_t gap)),
        OPERATION(EndStack, ()),
        OPERATION(NextRect, (uint32_t width, uint32_t height,
                             MODULE_TYPED(Tuple, Quad, UInt32) *outRect)),

        /* Focus */
        OPERATION(SetFocus, (uint32_t widgetId)),
        CONST_FUNCTION(uint32_t, GetFocus, ()),
        CONST_PREDICATE(IsFocused, (uint32_t widgetId)),

        /* Widgets */
        OPERATION(Panel, (const char *title,
                          MODULE_TYPED(Tuple, Quad, UInt32) bounds)),
        OPERATION(Label, (const char *text)),
        OPERATION(Button, (uint32_t id, const char *label, bool *outClicked)),
        OPERATION(List, (uint32_t id, const char *const *items,
                         size_t itemCount, size_t *selectedIndex,
                         bool *outActivated)),
        OPERATION(TextInput, (uint32_t id, char *buffer, size_t capacity,
                              size_t *length, bool *outChanged))
    )
));

#include "Impl/Context.impl"

/* EOF */
