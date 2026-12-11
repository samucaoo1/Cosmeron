#pragma once

#include "../Device/Keyboard.h"
#include "../Device/Mouse.h"
#include "../Device/Gamepad.h"

/* ========================================================================== */
/* Backend X-Macro Tables (Row-Tuple Pattern)                                 */
/* ========================================================================== */

#define INPUT_BACKEND_KIND_TABLE(FN)                                           \
  FN((NONE))                                                                   \
  FN((LINUX_EVDEV))                                                            \
  FN((WIN32))                                                                  \
  FN((MACOS))                                                                  \
  FN((IOS))                                                                    \
  FN((BSD_USBHID))                                                             \
  FN((EMSCRIPTEN))                                                             \
  FN((WASI))                                                                   \
  FN((ANDROID))                                                                \
  FN((OPENHARMONY))                                                            \
  FN((REDOX))                                                                  \
  FN((STUB))

#define INPUT_CAPTURE_MODE_COL_NAME(NAME, VALUE) NAME
#define INPUT_CAPTURE_MODE_COL_VALUE(NAME, VALUE) VALUE
#define INPUT_CAPTURE_MODE_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(INPUT_CAPTURE_MODE_COL_, FIELD) ROW

#define INPUT_CAPTURE_MODE_TABLE(FN)                                           \
  FN((NATIVE, 0))                                                              \
  FN((APPLICATION, 1))

#define INPUT_CAPABILITY_COL_NAME(NAME, VALUE) NAME
#define INPUT_CAPABILITY_COL_VALUE(NAME, VALUE) VALUE
#define INPUT_CAPABILITY_GET(FIELD, ROW)                                       \
  PP_OP_CAT2(INPUT_CAPABILITY_COL_, FIELD) ROW

#define INPUT_CAPABILITY_TABLE(FN)                                             \
  FN((NONE, 0U))                                                               \
  FN((KEYBOARD, (1U << 0)))                                                    \
  FN((PHYSICAL_KEYS, (1U << 1)))                                               \
  FN((LOGICAL_KEYS, (1U << 2)))                                                \
  FN((MOUSE_BUTTONS, (1U << 3)))                                               \
  FN((POINTER_POSITION, (1U << 4)))                                            \
  FN((RAW_MOTION, (1U << 5)))                                                  \
  FN((SCROLL, (1U << 6)))                                                      \
  FN((PRECISE_SCROLL, (1U << 7)))                                              \
  FN((CONTROLLERS, (1U << 8)))                                                 \
  FN((APPLICATION_EVENTS, (1U << 9)))

/* ========================================================================== */
/* Backend Enums & Driver Sink                                                */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Input,
    ENUM_EX(BackendKind, INPUT_BACKEND_KIND_TABLE, QUALIFIED_NAME),
    ENUM_EX(CaptureMode, INPUT_CAPTURE_MODE_TABLE, QUALIFIED),
    ENUM_EX(Capability, INPUT_CAPABILITY_TABLE, QUALIFIED),

    ISTRUCT(BackendSink,
        FIELDS(
            MODULE_TYPE(Input, EventQueue) *events;
            MODULE_TYPE(Input, Keyboard) *keyboard;
            MODULE_TYPE(Input, Mouse) *mouse;
            MODULE_TYPE(Input, Controller) *controllers;
            MODULE_TYPE(Input, Gamepad) *gamepads;
            size_t deviceCapacity;
            MODULE_ENUM(Input, CaptureMode) captureMode;
            uint32_t *capabilities;
            bool unfocused;
            uint64_t *nextControllerId;
        )
    )
));

/* ========================================================================== */
/* Shared Sink Helpers                                                        */
/* ========================================================================== */

static inline MODULE_TYPE(Input, Controller) *MODULE_IFUNC(
    Input, SinkConnectController)(MODULE_ITYPE(Input, BackendSink) *sink,
                                  size_t slot, const char *name) {
  if (sink == NULL || slot >= sink->deviceCapacity ||
      sink->nextControllerId == NULL || *sink->nextControllerId == UINT64_MAX) {
    return NULL;
  }
  uint64_t id = ++(*sink->nextControllerId);
  MODULE_TYPE(Input, Controller) *ctrl = &sink->controllers[slot];
  if (MODULE_FUNC(Input, Controller, Connect)(ctrl, id, name, sink->events) !=
      STATUS_CONST(SUCCESS)) {
    return NULL;
  }
  MODULE_FUNC(Input, Gamepad, Reset)(&sink->gamepads[slot]);
  return ctrl;
}

static inline void MODULE_IFUNC(Input, SinkDisconnectController)(
    MODULE_ITYPE(Input, BackendSink) *sink, size_t slot) {
  if (sink == NULL || slot >= sink->deviceCapacity) {
    return;
  }
  MODULE_FUNC(Input, Controller, Disconnect)(&sink->controllers[slot],
                                             sink->events);
  MODULE_FUNC(Input, Gamepad, Reset)(&sink->gamepads[slot]);
}

#include "Impl/Dispatch.inc"

/* EOF */
