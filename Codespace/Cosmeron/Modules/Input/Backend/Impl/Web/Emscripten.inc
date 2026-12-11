#pragma once

#include <emscripten/html5.h>

/* ========================================================================== */
/* Emscripten Native HTML5 / Gamepad API Backend (Context-Owned)              */
/* ========================================================================== */

typedef struct MODULE_ITYPE(Input, EmscriptenBackend) {
  MODULE_ITYPE(Input, BackendSink) *sink;
  bool registered;
  bool gamepadConnected[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)];
} MODULE_ITYPE(Input, EmscriptenBackend);

static inline MODULE_ENUM(Input, Key) MODULE_IFUNC(Input, EmscriptenDomKey)(
    const char *domCode) {
  if (domCode == NULL || domCode[0] == '\0') {
    return MODULE_CONST(Input, Key, UNKNOWN);
  }
#define COSMERON_MACRO_INTERNAL_INPUT_DOM_EMIT(NAME, DOM_STR)                  \
  if ((DOM_STR)[0] != '\0' && strcmp(domCode, (DOM_STR)) == 0) {               \
    return MODULE_CONST(Input, Key, NAME);                                     \
  }
#define COSMERON_MACRO_INTERNAL_INPUT_DOM_CASE(ROW)                            \
  COSMERON_MACRO_INTERNAL_INPUT_DOM_EMIT(INPUT_PHYSICAL_KEY_GET(NAME, ROW),    \
                                         INPUT_PHYSICAL_KEY_GET(DOM, ROW))
  INPUT_PHYSICAL_KEY_TABLE(COSMERON_MACRO_INTERNAL_INPUT_DOM_CASE)
#undef COSMERON_MACRO_INTERNAL_INPUT_DOM_CASE
#undef COSMERON_MACRO_INTERNAL_INPUT_DOM_EMIT
  return MODULE_CONST(Input, Key, UNKNOWN);
}

static EM_BOOL MODULE_IFUNC(Input, EmscriptenKeyCallback)(
    int eventType, const EmscriptenKeyboardEvent *keyEvent, void *userData) {
  MODULE_ITYPE(Input, EmscriptenBackend) *s =
      (MODULE_ITYPE(Input, EmscriptenBackend) *)userData;
  if (s == NULL || s->sink == NULL || keyEvent == NULL) {
    return EM_FALSE;
  }
  MODULE_ENUM(Input, Key) key =
      MODULE_IFUNC(Input, EmscriptenDomKey)(keyEvent->code);
  bool down = (eventType == EMSCRIPTEN_EVENT_KEYDOWN);
  bool repeat = down && (keyEvent->repeat != 0);
  MODULE_FUNC(Input, Keyboard, SetSourceKey)(
      s->sink->keyboard, 0U, key, key, down, repeat, s->sink->unfocused,
      s->sink->events);
  *s->sink->capabilities |= MODULE_CONST(Input, Capability, KEYBOARD) |
                            MODULE_CONST(Input, Capability, PHYSICAL_KEYS) |
                            MODULE_CONST(Input, Capability, LOGICAL_KEYS);
  return EM_FALSE;
}

static EM_BOOL MODULE_IFUNC(Input, EmscriptenMouseCallback)(
    int eventType, const EmscriptenMouseEvent *mouseEvent, void *userData) {
  MODULE_ITYPE(Input, EmscriptenBackend) *s =
      (MODULE_ITYPE(Input, EmscriptenBackend) *)userData;
  if (s == NULL || s->sink == NULL || mouseEvent == NULL) {
    return EM_FALSE;
  }
  MODULE_FUNC(Input, Mouse, SetPosition)(
      s->sink->mouse, (float)mouseEvent->targetX, (float)mouseEvent->targetY);
  MODULE_FUNC(Input, Mouse, AddDelta)(
      s->sink->mouse, (float)mouseEvent->movementX, (float)mouseEvent->movementY,
      s->sink->events);
  *s->sink->capabilities |= MODULE_CONST(Input, Capability, POINTER_POSITION) |
                            MODULE_CONST(Input, Capability, RAW_MOTION) |
                            MODULE_CONST(Input, Capability, MOUSE_BUTTONS);
  if (eventType == EMSCRIPTEN_EVENT_MOUSEDOWN ||
      eventType == EMSCRIPTEN_EVENT_MOUSEUP) {
    bool down = (eventType == EMSCRIPTEN_EVENT_MOUSEDOWN);
    unsigned btn = (unsigned)mouseEvent->button;
    if (btn == 1U) {
      btn = MODULE_CONST(Input, MouseButton, MIDDLE);
    } else if (btn == 2U) {
      btn = MODULE_CONST(Input, MouseButton, RIGHT);
    }
    if (btn < MODULE_CONST(Input, MouseButton, COUNT)) {
      MODULE_FUNC(Input, Mouse, SetSourceButton)(
          s->sink->mouse, 0U, (MODULE_ENUM(Input, MouseButton))btn, down,
          s->sink->unfocused, s->sink->events);
    }
  }
  return EM_FALSE;
}

static EM_BOOL MODULE_IFUNC(Input, EmscriptenWheelCallback)(
    int eventType, const EmscriptenWheelEvent *wheelEvent, void *userData) {
  (void)eventType;
  MODULE_ITYPE(Input, EmscriptenBackend) *s =
      (MODULE_ITYPE(Input, EmscriptenBackend) *)userData;
  if (s == NULL || s->sink == NULL || wheelEvent == NULL) {
    return EM_FALSE;
  }
  MODULE_FUNC(Input, Mouse, AddScroll)(
      s->sink->mouse, (float)wheelEvent->deltaX, (float)-wheelEvent->deltaY,
      s->sink->events);
  *s->sink->capabilities |= MODULE_CONST(Input, Capability, SCROLL) |
                            MODULE_CONST(Input, Capability, PRECISE_SCROLL);
  return EM_FALSE;
}

static inline MODULE_ENUM(Input, BackendKind) MODULE_IFUNC(
    Input, Backend, Kind)(void) {
  return MODULE_CONST(Input, BackendKind, EMSCRIPTEN);
}

static inline void MODULE_IFUNC(Input, Backend, Destroy)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  (void)sink;
  if (backendState == NULL || *backendState == NULL) {
    return;
  }
  MODULE_ITYPE(Input, EmscriptenBackend) *s =
      (MODULE_ITYPE(Input, EmscriptenBackend) *)*backendState;
  if (s->registered) {
    (void)emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT,
                                          NULL, 0, NULL);
    (void)emscripten_set_keyup_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, NULL,
                                        0, NULL);
    (void)emscripten_set_mousedown_callback(EMSCRIPTEN_EVENT_TARGET_CANVAS,
                                            NULL, 0, NULL);
    (void)emscripten_set_mouseup_callback(EMSCRIPTEN_EVENT_TARGET_CANVAS, NULL,
                                          0, NULL);
    (void)emscripten_set_mousemove_callback(EMSCRIPTEN_EVENT_TARGET_CANVAS,
                                            NULL, 0, NULL);
    (void)emscripten_set_wheel_callback(EMSCRIPTEN_EVENT_TARGET_CANVAS, NULL, 0,
                                        NULL);
  }
  (void)MODULE_CALL(Memory, Alloc, Free, (backendState));
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Update)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  if (*backendState == NULL) {
    OPSTATUS allocStatus = MODULE_CALL(
        Memory, Alloc, ZeroBytes,
        (backendState, sizeof(MODULE_ITYPE(Input, EmscriptenBackend))));
    if (allocStatus != STATUS_CONST(SUCCESS)) {
      return allocStatus;
    }
  }
  MODULE_ITYPE(Input, EmscriptenBackend) *s =
      (MODULE_ITYPE(Input, EmscriptenBackend) *)*backendState;
  s->sink = sink;
  if (sink->captureMode == MODULE_CONST(Input, CaptureMode, NATIVE) &&
      !s->registered) {
    (void)emscripten_set_keydown_callback(
        EMSCRIPTEN_EVENT_TARGET_DOCUMENT, s, 1,
        MODULE_IFUNC(Input, EmscriptenKeyCallback));
    (void)emscripten_set_keyup_callback(
        EMSCRIPTEN_EVENT_TARGET_DOCUMENT, s, 1,
        MODULE_IFUNC(Input, EmscriptenKeyCallback));
    (void)emscripten_set_mousedown_callback(
        EMSCRIPTEN_EVENT_TARGET_CANVAS, s, 1,
        MODULE_IFUNC(Input, EmscriptenMouseCallback));
    (void)emscripten_set_mouseup_callback(
        EMSCRIPTEN_EVENT_TARGET_CANVAS, s, 1,
        MODULE_IFUNC(Input, EmscriptenMouseCallback));
    (void)emscripten_set_mousemove_callback(
        EMSCRIPTEN_EVENT_TARGET_CANVAS, s, 1,
        MODULE_IFUNC(Input, EmscriptenMouseCallback));
    (void)emscripten_set_wheel_callback(
        EMSCRIPTEN_EVENT_TARGET_CANVAS, s, 1,
        MODULE_IFUNC(Input, EmscriptenWheelCallback));
    s->registered = true;
  }

  if (emscripten_sample_gamepad_data() == EMSCRIPTEN_RESULT_SUCCESS) {
    int count = emscripten_get_num_gamepads();
    for (int i = 0; i < count && (size_t)i < sink->deviceCapacity; ++i) {
      EmscriptenGamepadEvent ge;
      if (emscripten_get_gamepad_status(i, &ge) != EMSCRIPTEN_RESULT_SUCCESS ||
          !ge.connected) {
        if (s->gamepadConnected[i]) {
          s->gamepadConnected[i] = false;
          MODULE_IFUNC(Input, SinkDisconnectController)(sink, (size_t)i);
        }
        continue;
      }
      MODULE_TYPE(Input, Controller) *ctrl = &sink->controllers[i];
      MODULE_TYPE(Input, Gamepad) *pad = &sink->gamepads[i];
      if (!s->gamepadConnected[i]) {
        s->gamepadConnected[i] = true;
        ctrl = MODULE_IFUNC(Input, SinkConnectController)(sink, (size_t)i,
                                                          ge.id);
        if (ctrl == NULL) {
          continue;
        }
        ctrl->buttonCount = (uint32_t)ge.numButtons;
        if (ctrl->buttonCount > MODULE_CONST(Input, Limit, MAX_BUTTONS)) {
          ctrl->buttonCount = MODULE_CONST(Input, Limit, MAX_BUTTONS);
        }
        ctrl->axisCount = (uint32_t)ge.numAxes;
        if (ctrl->axisCount > MODULE_CONST(Input, Limit, MAX_AXES)) {
          ctrl->axisCount = MODULE_CONST(Input, Limit, MAX_AXES);
        }
        pad->mapped = (strcmp(ge.mapping, "standard") == 0);
        if (pad->mapped) {
          pad->standardProvided = true;
        }
      }
      for (uint32_t b = 0U; b < ctrl->buttonCount; ++b) {
        MODULE_FUNC(Input, Controller, SetButton)(
            ctrl, b, ge.digitalButton[b] != 0, sink->unfocused, sink->events);
      }
      for (uint32_t a = 0U; a < ctrl->axisCount; ++a) {
        MODULE_FUNC(Input, Controller, SetAxis)(
            ctrl, a, (float)ge.axis[a], sink->unfocused, sink->events);
      }
      *sink->capabilities |= MODULE_CONST(Input, Capability, CONTROLLERS);
    }
  }
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Rumble)(
    MODULE_ITYPE(Input, BackendSink) *sink, void *backendState, size_t slot,
    float low, float high, uint32_t ms) {
  (void)sink;
  (void)backendState;
  (void)slot;
  (void)low;
  (void)high;
  (void)ms;
  return STATUS_CONST(NOT_SUPPORTED);
}

/* EOF */
