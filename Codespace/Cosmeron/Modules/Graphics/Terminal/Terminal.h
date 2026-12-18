#pragma once

#include "../Impl/Common.inc"
#include "../Canvas/Canvas.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../Text/Format/Writer.h"
#include "../../Text/Grid/Grid.h"
#include "../../Text/Unicode/UTF8.h"
#include "../../Text/Unicode/Width.h"
#include "../../Tuple/Dual.h"

#include <stdarg.h>
#include <stdio.h>

/* ========================================================================== */
/* Terminal Enums (Row-Tuple Pattern)                                         */
/* ========================================================================== */

#define GRAPHICS_TERMINAL_STREAM_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_TERMINAL_STREAM_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_TERMINAL_STREAM_GET(FIELD, ROW)                               \
  PP_OP_CAT2(GRAPHICS_TERMINAL_STREAM_COL_, FIELD) ROW

#define GRAPHICS_TERMINAL_STREAM_TABLE(X)                                      \
  X((STDIN, 0))                                                                \
  X((STDOUT, 1))                                                               \
  X((STDERR, 2))

#define GRAPHICS_TERMINAL_INPUT_MODE_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_TERMINAL_INPUT_MODE_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_TERMINAL_INPUT_MODE_GET(FIELD, ROW)                           \
  PP_OP_CAT2(GRAPHICS_TERMINAL_INPUT_MODE_COL_, FIELD) ROW

#define GRAPHICS_TERMINAL_INPUT_MODE_TABLE(X)                                  \
  X((CANONICAL, 0))                                                            \
  X((CBREAK, 1))                                                               \
  X((RAW, 2))

#define GRAPHICS_TERMINAL_COLOR_DEPTH_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_TERMINAL_COLOR_DEPTH_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_TERMINAL_COLOR_DEPTH_GET(FIELD, ROW)                          \
  PP_OP_CAT2(GRAPHICS_TERMINAL_COLOR_DEPTH_COL_, FIELD) ROW

#define GRAPHICS_TERMINAL_COLOR_DEPTH_TABLE(X)                                 \
  X((NONE, 0))                                                                 \
  X((ANSI16, 1))                                                               \
  X((ANSI256, 2))                                                              \
  X((TRUECOLOR, 3))

#define GRAPHICS_TERMINAL_CURSOR_SHAPE_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_TERMINAL_CURSOR_SHAPE_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_TERMINAL_CURSOR_SHAPE_GET(FIELD, ROW)                         \
  PP_OP_CAT2(GRAPHICS_TERMINAL_CURSOR_SHAPE_COL_, FIELD) ROW

#define GRAPHICS_TERMINAL_CURSOR_SHAPE_TABLE(X)                                \
  X((DEFAULT, 0))                                                              \
  X((BLOCK_BLINK, 1))                                                          \
  X((BLOCK, 2))                                                                \
  X((UNDERLINE_BLINK, 3))                                                      \
  X((UNDERLINE, 4))                                                            \
  X((BAR_BLINK, 5))                                                            \
  X((BAR, 6))

#define GRAPHICS_TERMINAL_KEY_MOD_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_TERMINAL_KEY_MOD_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_TERMINAL_KEY_MOD_GET(FIELD, ROW)                              \
  PP_OP_CAT2(GRAPHICS_TERMINAL_KEY_MOD_COL_, FIELD) ROW

#define GRAPHICS_TERMINAL_KEY_MOD_TABLE(X)                                     \
  X((NONE, 0U))                                                                \
  X((SHIFT, 1U << 0U))                                                         \
  X((ALT, 1U << 1U))                                                           \
  X((CTRL, 1U << 2U))

#define GRAPHICS_TERMINAL_KEY_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_TERMINAL_KEY_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_TERMINAL_KEY_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(GRAPHICS_TERMINAL_KEY_COL_, FIELD) ROW

#define GRAPHICS_TERMINAL_KEY_TABLE(X)                                         \
  X((NONE, 0))                                                                 \
  X((TAB, 9))                                                                  \
  X((ENTER, 13))                                                               \
  X((ESCAPE, 27))                                                              \
  X((BACKSPACE, 127))                                                          \
  X((UP, 0x110000))                                                            \
  X((DOWN, 0x110001))                                                          \
  X((RIGHT, 0x110002))                                                         \
  X((LEFT, 0x110003))                                                          \
  X((HOME, 0x110004))                                                          \
  X((END, 0x110005))                                                           \
  X((INSERT, 0x110006))                                                        \
  X((DELETE, 0x110007))                                                        \
  X((PAGE_UP, 0x110008))                                                       \
  X((PAGE_DOWN, 0x110009))                                                     \
  X((F1, 0x110010))                                                            \
  X((F2, 0x110011))                                                            \
  X((F3, 0x110012))                                                            \
  X((F4, 0x110013))                                                            \
  X((F5, 0x110014))                                                            \
  X((F6, 0x110015))                                                            \
  X((F7, 0x110016))                                                            \
  X((F8, 0x110017))                                                            \
  X((F9, 0x110018))                                                            \
  X((F10, 0x110019))                                                           \
  X((F11, 0x11001A))                                                           \
  X((F12, 0x11001B))

#define GRAPHICS_TERMINAL_EVENT_KIND_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_TERMINAL_EVENT_KIND_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_TERMINAL_EVENT_KIND_GET(FIELD, ROW)                           \
  PP_OP_CAT2(GRAPHICS_TERMINAL_EVENT_KIND_COL_, FIELD) ROW

#define GRAPHICS_TERMINAL_EVENT_KIND_TABLE(X)                                  \
  X((NONE, 0))                                                                 \
  X((KEY, 1))                                                                  \
  X((POINTER_MOVE, 2))                                                         \
  X((POINTER_BUTTON, 3))                                                       \
  X((SCROLL, 4))                                                               \
  X((RESIZE, 5))                                                               \
  X((FOCUS_GAINED, 6))                                                         \
  X((FOCUS_LOST, 7))                                                           \
  X((PASTE_START, 8))                                                          \
  X((PASTE_END, 9))

/* ========================================================================== */
/* Module Declaration: Graphics_TTerminal & Graphics_Console                  */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    ENUM_EX(TerminalStream, GRAPHICS_TERMINAL_STREAM_TABLE, QUALIFIED),
    ENUM_EX(TerminalInputMode, GRAPHICS_TERMINAL_INPUT_MODE_TABLE, QUALIFIED),
    ENUM_EX(TerminalColorDepth, GRAPHICS_TERMINAL_COLOR_DEPTH_TABLE, QUALIFIED),
    ENUM_EX(TerminalCursorShape, GRAPHICS_TERMINAL_CURSOR_SHAPE_TABLE,
            QUALIFIED),
    ENUM_EX(TerminalKeyMod, GRAPHICS_TERMINAL_KEY_MOD_TABLE, QUALIFIED),
    ENUM_EX(TerminalKey, GRAPHICS_TERMINAL_KEY_TABLE, QUALIFIED),
    ENUM_EX(TerminalEventKind, GRAPHICS_TERMINAL_EVENT_KIND_TABLE, QUALIFIED),

    STRUCT(TerminalCapabilities,
        FIELDS(
            bool interactive;
            bool ansi;
            bool unicode;
            bool mouse;
            MODULE_ENUM(Graphics, TerminalColorDepth) colorDepth;
        )
    ),

    STRUCT(TerminalEvent,
        FIELDS(
            MODULE_ENUM(Graphics, TerminalEventKind) kind;
            uint32_t key;
            uint8_t modifiers;
            MODULE_TYPED(Tuple, Dual, UInt16) position;
            MODULE_TYPED(Tuple, Dual, UInt16) size;
            int32_t scroll;
            uint8_t button;
            bool pressed;
        )
    ),

    OBJECT(Terminal,
        FIELDS(
            FILE *input;
            FILE *output;
            FILE *error;
            MODULE_DELEGATE(Text, WriterSink) customSink;
            bool useCustomSink;
            MODULE_TYPE(Graphics, TerminalCapabilities) capabilities;
            MODULE_TYPE(Text, Attribute, Cell) style;
            bool styleInitialized;
            MODULE_ENUM(Graphics, TerminalInputMode) inputMode;
            MODULE_TYPED(Tuple, Dual, UInt16) cursorPos;
            MODULE_TYPED(Tuple, Dual, UInt16) lastKnownSize;
            bool sizeKnown;
            uint8_t *outBuf;
            size_t outLen;
            size_t outCap;
            uint32_t batchDepth;
            uint8_t inQueue[MODULE_CONST(Graphics, TerminalLimit,
                                           INPUT_QUEUE_CAPACITY)];
            size_t inHead;
            size_t inCount;
            MODULE_TYPE(Graphics, TerminalEvent)
                eventQueue[MODULE_CONST(Graphics, TerminalLimit,
                                        EVENT_QUEUE_CAPACITY)];
            size_t evHead;
            size_t evCount;
            MODULE_TYPED(Text, Grid, Char32) frontBuffer;
            bool frontDirty;
            bool isAlternate;
            bool cursorHidden;
            bool mouseEnabled;
            bool focusEnabled;
            bool pasteEnabled;
            bool resizeSignalEnabled;
            bool isStandard;
            bool isInitialized;
        ),

        /* Reactive Events */
        EVENT_PROCEDURE(OnEvent,
                        ((const MODULE_TYPE(Graphics, TerminalEvent) *, event))),
        EVENT_PROCEDURE(OnKey, ((uint32_t, key), (uint8_t, modifiers))),
        EVENT_PROCEDURE(OnResize, ((MODULE_TYPED(Tuple, Dual, UInt16), size))),

        /* Lifecycle */
        OPERATION(Create, ()),
        OPERATION(CreateFromStreams,
                  (FILE *input, FILE *output, FILE *error)),
        OPERATION(CreateWithSink,
                  (MODULE_DELEGATE(Text, WriterSink) sink,
                   MODULE_TYPE(Graphics, TerminalCapabilities) capabilities)),
        OPERATION(Destroy, ()),
        CONST_PREDICATE(IsInitialized, ()),

        /* Output & stdio formatting */
        OPERATION(Write, (const void *data, size_t size)),
        OPERATION(WriteErr, (const void *data, size_t size)),
        OPERATION(WriteLine, (const char *text)),
        OPERATION(WriteErrLine, (const char *text)),
        OPERATION(PutChar, (uint32_t codepoint)),
        OPERATION(Flush, ()),
        FUNCTION(MODULE_TYPE(Text, Writer), AsWriter, ()),
        OPERATION(PrintLink, (const char *url, const char *label)),

        VARIANT(Print,
            OPERATION((const char *format, ...)),
            OPERATION(Ln, (const char *format, ...)),
            OPERATION(Err, (const char *format, ...)),
            OPERATION(At,
                      (MODULE_TYPED(Tuple, Dual, UInt16) position,
                       const char *format, ...)),
            OPERATION(Styled,
                      (MODULE_TYPE(Text, Attribute, Cell) style,
                       const char *format, ...)),
            OPERATION(StyledLn,
                      (MODULE_TYPE(Text, Attribute, Cell) style,
                       const char *format, ...)),
            OPERATION(StyledAt,
                      (MODULE_TYPED(Tuple, Dual, UInt16) position,
                       MODULE_TYPE(Text, Attribute, Cell) style,
                       const char *format, ...))
        ),

        /* Input (stdio + conio) */
        OPERATION(Read, (void *buffer, size_t capacity, size_t *outRead)),
        OPERATION(ReadLine,
                  (char *buffer, size_t capacity, size_t *outLength)),
        OPERATION(Input,
                  (const char *prompt, char *buffer, size_t capacity,
                   size_t *outLength)),
        OPERATION(ReadPassword,
                  (const char *prompt, char maskChar, char *buffer,
                   size_t capacity, size_t *outLength)),
        OPERATION(Scan, (const char *format, ...)),
        OPERATION(GetChar, (uint32_t *outCodepoint)),

        /* Batching & Unified Grid Presentation */
        OPERATION(BeginBatch, ()),
        OPERATION(EndBatch, ()),
        PROCEDURE(Invalidate, ()),
        OPERATION(PresentGrid, (const MODULE_TYPED(Text, Grid, Char32) *grid)),
        OPERATION(PresentCanvas, (const MODULE_TYPE(Graphics, Canvas) *canvas)),
        OPERATION(PresentCanvasAt,
                  (const MODULE_TYPE(Graphics, Canvas) *canvas,
                   MODULE_TYPED(Tuple, Dual, UInt16) position)),

        /* Console Control */
        OPERATION(Clear, ()),
        OPERATION(ClearToEnd, ()),
        OPERATION(ClearLine, ()),
        OPERATION(ClearLineToEnd, ()),
        OPERATION(Scroll, (int32_t lines)),
        OPERATION(Bell, ()),
        OPERATION(GetSize, (MODULE_TYPED(Tuple, Dual, UInt16) *outSize)),
        OPERATION(SetTitle, (const char *title)),
        CONST_OPERATION(GetCapabilities,
                        (MODULE_TYPE(Graphics, TerminalCapabilities)
                             *outCapabilities)),
        OPERATION(SetColorDepth,
                  (MODULE_ENUM(Graphics, TerminalColorDepth) depth)),
        OPERATION(EnterAlternateScreen, ()),
        OPERATION(LeaveAlternateScreen, ()),
        OPERATION(EnterRawMode, ()),
        OPERATION(LeaveRawMode, ()),
        OPERATION(SaveState, ()),
        OPERATION(RestoreState, ()),

        SPACE(Cursor,
            OPERATION(GetPosition,
                      (MODULE_TYPED(Tuple, Dual, UInt16) *outPosition)),
            OPERATION(SetPosition,
                      (MODULE_TYPED(Tuple, Dual, UInt16) position)),
            OPERATION(Move, (int32_t deltaX, int32_t deltaY)),
            OPERATION(Show, ()),
            OPERATION(Hide, ()),
            OPERATION(SetShape,
                      (MODULE_ENUM(Graphics, TerminalCursorShape) shape))
        ),

        SPACE(Style,
            OPERATION(Set, (MODULE_TYPE(Text, Attribute, Cell) style)),
            CONST_OPERATION(Get, (MODULE_TYPE(Text, Attribute, Cell) *outStyle)),
            OPERATION(Reset, ()),
            OPERATION(SetColor, (uint32_t foreground, uint32_t background)),
            OPERATION(ResetColor, ()),
            OPERATION(SetAttributes, (uint16_t attributes)),
            OPERATION(AddAttributes, (uint16_t attributes)),
            OPERATION(RemoveAttributes, (uint16_t attributes)),
            OPERATION(ResetAttributes, ())
        ),

        SPACE(Key,
            OPERATION(Get, (uint32_t *outKey)),
            OPERATION(GetEcho, (uint32_t *outKey)),
            OPERATION(Hit, (bool *outAvailable))
        ),

        SPACE(InputMode,
            CONST_OPERATION(Get,
                            (MODULE_ENUM(Graphics, TerminalInputMode) *outMode)),
            OPERATION(Set, (MODULE_ENUM(Graphics, TerminalInputMode) mode))
        ),

        SPACE(Event,
            OPERATION(Feed, (const void *data, size_t size)),
            OPERATION(Poll,
                      (MODULE_TYPE(Graphics, TerminalEvent) *outEvent,
                       bool *outAvailable)),
            OPERATION(Dispatch, ()),
            OPERATION(EnableMouse, (bool enabled)),
            OPERATION(EnableFocus, (bool enabled)),
            OPERATION(EnableBracketedPaste, (bool enabled)),
            OPERATION(EnableResizeSignal, (bool enabled))
        )
    ),

    PACKAGE(Console,
        FUNCTION(MODULE_TYPE(Graphics, Terminal) *, Standard, ()),
        OPERATION(Restore, ())
    )
));

#include "Impl/Terminal.impl"

/* EOF */
