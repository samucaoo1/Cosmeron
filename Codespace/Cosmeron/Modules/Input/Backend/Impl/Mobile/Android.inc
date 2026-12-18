#pragma once

#include <android/input.h>
#include <android/keycodes.h>

/* ========================================================================== */
/* Android NDK Native AInputEvent Backend                                     */
/* ========================================================================== */

static inline MODULE_ENUM(Input, Key) MODULE_IFUNC(Input, AndroidKey)(
    int32_t keyCode) {
  if (keyCode >= AKEYCODE_A && keyCode <= AKEYCODE_Z) {
    return (MODULE_ENUM(Input, Key))(MODULE_CONST(Input, Key, A) +
                                     (keyCode - AKEYCODE_A));
  }
  if (keyCode >= AKEYCODE_0 && keyCode <= AKEYCODE_9) {
    return (MODULE_ENUM(Input, Key))(MODULE_CONST(Input, Key, DIGIT_0) +
                                     (keyCode - AKEYCODE_0));
  }
  switch (keyCode) {
  case AKEYCODE_SPACE:
    return MODULE_CONST(Input, Key, SPACE);
  case AKEYCODE_ENTER:
    return MODULE_CONST(Input, Key, ENTER);
  case AKEYCODE_ESCAPE:
    return MODULE_CONST(Input, Key, ESCAPE);
  case AKEYCODE_TAB:
    return MODULE_CONST(Input, Key, TAB);
  case AKEYCODE_DEL:
    return MODULE_CONST(Input, Key, BACKSPACE);
  case AKEYCODE_FORWARD_DEL:
    return MODULE_CONST(Input, Key, DELETE);
  case AKEYCODE_DPAD_UP:
    return MODULE_CONST(Input, Key, UP);
  case AKEYCODE_DPAD_DOWN:
    return MODULE_CONST(Input, Key, DOWN);
  case AKEYCODE_DPAD_LEFT:
    return MODULE_CONST(Input, Key, LEFT);
  case AKEYCODE_DPAD_RIGHT:
    return MODULE_CONST(Input, Key, RIGHT);
  case AKEYCODE_SHIFT_LEFT:
    return MODULE_CONST(Input, Key, LEFT_SHIFT);
  case AKEYCODE_SHIFT_RIGHT:
    return MODULE_CONST(Input, Key, RIGHT_SHIFT);
  case AKEYCODE_CTRL_LEFT:
    return MODULE_CONST(Input, Key, LEFT_CONTROL);
  case AKEYCODE_CTRL_RIGHT:
    return MODULE_CONST(Input, Key, RIGHT_CONTROL);
  case AKEYCODE_ALT_LEFT:
    return MODULE_CONST(Input, Key, LEFT_ALT);
  case AKEYCODE_ALT_RIGHT:
    return MODULE_CONST(Input, Key, RIGHT_ALT);
  default:
    return MODULE_CONST(Input, Key, UNKNOWN);
  }
}

static inline int32_t MODULE_IFUNC(Input, Android, FeedEvent)(
    MODULE_ITYPE(Input, BackendSink) *sink, const AInputEvent *event) {
  if (sink == NULL || event == NULL) {
    return 0;
  }
  int32_t type = AInputEvent_getType(event);
  if (type == AINPUT_EVENT_TYPE_KEY) {
    int32_t action = AKeyEvent_getAction(event);
    int32_t code = AKeyEvent_getKeyCode(event);
    int32_t repeat = AKeyEvent_getRepeatCount(event);
    MODULE_ENUM(Input, Key) key = MODULE_IFUNC(Input, AndroidKey)(code);
    bool down = (action == AKEY_EVENT_ACTION_DOWN);
    if (action == AKEY_EVENT_ACTION_DOWN || action == AKEY_EVENT_ACTION_UP) {
      MODULE_FUNC(Input, Keyboard, SetSourceKey)(
          sink->keyboard, 0U, key, key, down, down && repeat > 0,
          sink->unfocused, sink->events);
      *sink->capabilities |= MODULE_CONST(Input, Capability, KEYBOARD) |
                             MODULE_CONST(Input, Capability, LOGICAL_KEYS);
      return 1;
    }
  } else if (type == AINPUT_EVENT_TYPE_MOTION) {
    int32_t action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
    float x = AMotionEvent_getX(event, 0U);
    float y = AMotionEvent_getY(event, 0U);
    MODULE_FUNC(Input, Mouse, SetPosition)(sink->mouse, x, y);
    *sink->capabilities |= MODULE_CONST(Input, Capability, POINTER_POSITION);
    if (action == AMOTION_EVENT_ACTION_DOWN ||
        action == AMOTION_EVENT_ACTION_UP) {
      MODULE_FUNC(Input, Mouse, SetSourceButton)(
          sink->mouse, 0U, MODULE_CONST(Input, MouseButton, LEFT),
          action == AMOTION_EVENT_ACTION_DOWN, sink->unfocused, sink->events);
      *sink->capabilities |= MODULE_CONST(Input, Capability, MOUSE_BUTTONS);
    }
    return 1;
  }
  return 0;
}

static inline MODULE_ENUM(Input, BackendKind) MODULE_IFUNC(
    Input, Backend, Kind)(void) {
  return MODULE_CONST(Input, BackendKind, ANDROID);
}

static inline void MODULE_IFUNC(Input, Backend, Destroy)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  (void)sink;
  (void)backendState;
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Update)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  (void)sink;
  (void)backendState;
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
