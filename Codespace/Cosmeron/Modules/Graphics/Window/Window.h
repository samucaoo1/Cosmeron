#pragma once

#include "../Canvas/Canvas.h"
#include "../../Input/Event/Event.h"

#include <limits.h>

/* ========================================================================== */
/* Window Enums (Row-Tuple Pattern)                                           */
/* ========================================================================== */

#define GRAPHICS_WINDOW_LIMIT_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_WINDOW_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_WINDOW_LIMIT_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(GRAPHICS_WINDOW_LIMIT_COL_, FIELD) ROW

#define GRAPHICS_WINDOW_LIMIT_TABLE(X) X((EVENT_CAPACITY, 128U))

#define GRAPHICS_WINDOW_EVENT_TYPE_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_WINDOW_EVENT_TYPE_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_WINDOW_EVENT_TYPE_GET(FIELD, ROW)                             \
  PP_OP_CAT2(GRAPHICS_WINDOW_EVENT_TYPE_COL_, FIELD) ROW

#define GRAPHICS_WINDOW_EVENT_TYPE_TABLE(X)                                    \
  X((INPUT, 0))                                                                \
  X((RESIZE, 1))                                                               \
  X((CLOSE, 2))

#define GRAPHICS_WINDOW_BACKEND_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_WINDOW_BACKEND_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_WINDOW_BACKEND_GET(FIELD, ROW)                                \
  PP_OP_CAT2(GRAPHICS_WINDOW_BACKEND_COL_, FIELD) ROW

#define GRAPHICS_WINDOW_BACKEND_TABLE(X)                                       \
  X((AUTO, 0))                                                                 \
  X((ADAPTER, 1))                                                              \
  X((WINDOWS, 2))                                                              \
  X((WAYLAND, 3))                                                              \
  X((X11, 4))                                                                  \
  X((MACOS, 5))                                                                \
  X((WASM, 6))                                                                 \
  X((ANDROID, 7))                                                              \
  X((OHOS, 8))                                                                 \
  X((IOS, 9))                                                                  \
  X((HEADLESS, 10))

/* ========================================================================== */
/* Module Declaration: Graphics_Window (Events, Adapter & Object)             */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    ENUM_EX(WindowLimit, GRAPHICS_WINDOW_LIMIT_TABLE, QUALIFIED),
    ENUM_EX(WindowEventType, GRAPHICS_WINDOW_EVENT_TYPE_TABLE, QUALIFIED),
    ENUM_EX(WindowBackend, GRAPHICS_WINDOW_BACKEND_TABLE, QUALIFIED),

    STRUCT(WindowEvent,
        FIELDS(
            MODULE_ENUM(Graphics, WindowEventType) type;
            MODULE_TYPE(Input, Event) input;
            MODULE_TYPED(Tuple, Dual, UInt32) size;
        )
    ),

    STRUCT(WindowAdapter,
        FIELDS(
            void *user;
            OPSTATUS (*open)(void *user, const char *title,
                             MODULE_TYPED(Tuple, Dual, UInt32) size);
            OPSTATUS (*poll)(void *user,
                             MODULE_TYPE(Graphics, WindowEvent) *outEvent);
            OPSTATUS (*present)(void *user,
                                const MODULE_TYPE(Graphics, Canvas) *canvas);
            void (*close)(void *user);
        )
    ),

    OBJECT(Window,
        FIELDS(
            void *native;
            MODULE_TYPE(Graphics, WindowAdapter) adapter;
            MODULE_ENUM(Graphics, WindowBackend) backend;
            MODULE_TYPED(Tuple, Dual, UInt32) size;
            bool open;
        ),

        EVENT_PROCEDURE(OnEvent,
                        ((const MODULE_TYPE(Graphics, WindowEvent) *, event))),
        EVENT_PROCEDURE(OnResize, ((MODULE_TYPED(Tuple, Dual, UInt32), size))),
        EVENT_PROCEDURE(OnClose, ()),

        OPERATION(Open,
                  (const char *title, MODULE_TYPED(Tuple, Dual, UInt32) size)),
        OPERATION(OpenBackend,
                  (const char *title, MODULE_TYPED(Tuple, Dual, UInt32) size,
                   MODULE_ENUM(Graphics, WindowBackend) backend)),
        OPERATION(OpenWith,
                  (const char *title, MODULE_TYPED(Tuple, Dual, UInt32) size,
                   const MODULE_TYPE(Graphics, WindowAdapter) *adapter)),
        OPERATION(AttachNative,
                  (void *nativeHandle, MODULE_TYPED(Tuple, Dual, UInt32) size)),
        OPERATION(Poll, (MODULE_TYPE(Graphics, WindowEvent) *outEvent)),
        OPERATION(Dispatch, ()),
        OPERATION(DrainToInput,
                  (MODULE_TYPE(Input, EventQueue) *outQueue,
                   size_t *outForwarded)),
        OPERATION(PresentCanvas, (const MODULE_TYPE(Graphics, Canvas) *canvas)),
        OPERATION(Close, ()),
        CONST_PREDICATE(IsOpen, ()),
        CONST_FUNCTION(MODULE_ENUM(Graphics, WindowBackend), Backend, ()),
        CONST_OPERATION(GetSize, (MODULE_TYPED(Tuple, Dual, UInt32) *outSize))
    )
));

#include "Impl/Window.impl"

/* EOF */
