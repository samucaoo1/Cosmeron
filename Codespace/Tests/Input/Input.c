#include "../../Cosmeron/Modules/Input/Input.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static float TestQuietNaN(void) {
  uint32_t bits = 0x7FC00000U;
  float value = 0.0f;
  memcpy(&value, &bits, sizeof(value));
  return value;
}

static void TestStandaloneDevicesAndActionMap(void) {
  MODULE_TYPE(Input, EventQueue) queue = {0};
  MODULE_TYPE(Input, Keyboard) kb = {0};
  MODULE_TYPE(Input, Mouse) mouse = {0};
  MODULE_TYPE(Input, Controller) ctrl = {0};
  MODULE_TYPE(Input, Gamepad) pad = {0};
  MODULE_TYPE(Input, ActionMap) map = {0};

  MODULE_CALL(Input, EventQueue, Reset, (&queue));
  MODULE_CALL(Input, Keyboard, Reset, (&kb));
  MODULE_CALL(Input, Mouse, Reset, (&mouse));
  MODULE_CALL(Input, Controller, Reset, (&ctrl));
  MODULE_CALL(Input, Gamepad, Reset, (&pad));
  MODULE_CALL(Input, ActionMap, Reset, (&map));

  enum { ACTION_JUMP = 0, ACTION_FIRE = 1, AXIS_MOVE_X = 0 };

  assert(MODULE_CALL(Input, ActionMap, BindKey,
                     (&map, ACTION_JUMP, MODULE_CONST(Input, Key, SPACE))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, ActionMap, BindGamepadButton,
                     (&map, ACTION_JUMP,
                      MODULE_CONST(Input, GamepadButton, SOUTH))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, ActionMap, BindMouseButton,
                     (&map, ACTION_FIRE,
                      MODULE_CONST(Input, MouseButton, LEFT))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, ActionMap, BindAxisKeys,
                     (&map, AXIS_MOVE_X, MODULE_CONST(Input, Key, A),
                      MODULE_CONST(Input, Key, D), 1.0f)) ==
         STATUS_CONST(SUCCESS));

  /* Frame 1: Space pressed, D held, Left mouse pressed */
  MODULE_CALL(Input, Keyboard, SetSourceKey,
              (&kb, 0U, MODULE_CONST(Input, Key, SPACE),
               MODULE_CONST(Input, Key, SPACE), true, false, false, &queue));
  MODULE_CALL(Input, Keyboard, SetSourceKey,
              (&kb, 0U, MODULE_CONST(Input, Key, D),
               MODULE_CONST(Input, Key, D), true, false, false, &queue));
  MODULE_CALL(Input, Mouse, SetSourceButton,
              (&mouse, 0U, MODULE_CONST(Input, MouseButton, LEFT), true, false,
               &queue));

  assert(MODULE_CALL(Input, ActionMap, IsDown,
                     (&map, ACTION_JUMP, &kb, &mouse, &ctrl, &pad)));
  assert(MODULE_CALL(Input, ActionMap, IsPressed,
                     (&map, ACTION_JUMP, &kb, &mouse, &ctrl, &pad)));
  assert(MODULE_CALL(Input, ActionMap, IsDown,
                     (&map, ACTION_FIRE, &kb, &mouse, &ctrl, &pad)));
  assert(MODULE_CALL(Input, ActionMap, Axis,
                     (&map, AXIS_MOVE_X, &kb, &ctrl, &pad)) == 1.0f);

  /* Frame 2: BeginFrame clears transient pressed flags, D + A cancel out */
  MODULE_CALL(Input, Keyboard, BeginFrame, (&kb));
  MODULE_CALL(Input, Mouse, BeginFrame, (&mouse));
  assert(!MODULE_CALL(Input, ActionMap, IsPressed,
                      (&map, ACTION_JUMP, &kb, &mouse, &ctrl, &pad)));
  assert(MODULE_CALL(Input, ActionMap, IsDown,
                     (&map, ACTION_JUMP, &kb, &mouse, &ctrl, &pad)));

  MODULE_CALL(Input, Keyboard, SetSourceKey,
              (&kb, 0U, MODULE_CONST(Input, Key, A),
               MODULE_CONST(Input, Key, A), true, false, false, &queue));
  assert(MODULE_CALL(Input, ActionMap, Axis,
                     (&map, AXIS_MOVE_X, &kb, &ctrl, &pad)) == 0.0f);

  /* Gamepad deadzone + mapping */
  assert(MODULE_CALL(Input, Controller, Connect,
                     (&ctrl, 1U, "VirtualPad", &queue)) ==
         STATUS_CONST(SUCCESS));
  ctrl.buttonCount = 2U;
  ctrl.axisCount = 1U;
  assert(MODULE_CALL(Input, Gamepad, MapButton,
                     (&pad, &ctrl, MODULE_CONST(Input, GamepadButton, SOUTH),
                      0)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Gamepad, MapAxis,
                     (&pad, &ctrl, MODULE_CONST(Input, GamepadAxis, LEFT_X), 0,
                      1.0f, 0.0f)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Gamepad, SetDeadzone, (&pad, 0.2f)) ==
         STATUS_CONST(SUCCESS));
  MODULE_CALL(Input, Controller, SetAxis, (&ctrl, 0U, 0.15f, false, &queue));
  assert(MODULE_CALL(Input, Gamepad, Axis,
                     (&pad, &ctrl, MODULE_CONST(Input, GamepadAxis, LEFT_X),
                      false)) == 0.0f);
  MODULE_CALL(Input, Controller, SetAxis, (&ctrl, 0U, 0.6f, false, &queue));
  assert(MODULE_CALL(Input, Gamepad, Axis,
                     (&pad, &ctrl, MODULE_CONST(Input, GamepadAxis, LEFT_X),
                      false)) > 0.45f);
}

static void TestContextLifecycleAndIsolation(void) {
  MODULE_TYPE(Input, Context) ctxA = {0};
  MODULE_TYPE(Input, Context) ctxB = {0};

  assert(!MODULE_CALL(Input, Context, IsInitialized, (&ctxA)));
  assert(MODULE_CALL(Input, Context, Create,
                     (&ctxA, (MODULE_ENUM(Input, CaptureMode))99)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Input, Context, Create,
                     (&ctxA, MODULE_CONST(Input, CaptureMode, APPLICATION))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, Create,
                     (&ctxB, MODULE_CONST(Input, CaptureMode, APPLICATION))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, IsInitialized, (&ctxA)));
  assert(MODULE_CALL(Input, Context, BackendKind, (&ctxA)) !=
         MODULE_CONST(Input, BackendKind, NONE));

  /* Mode switch allowed before Update, forbidden after Update */
  assert(MODULE_CALL(Input, Context, SetCaptureMode,
                     (&ctxA, MODULE_CONST(Input, CaptureMode, NATIVE))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, SetCaptureMode,
                     (&ctxA, MODULE_CONST(Input, CaptureMode, APPLICATION))) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Input, Event) evA = {0};
  evA.type = MODULE_CONST(Input, EventType, KEY_PRESS);
  evA.data.key = MODULE_CONST(Input, Key, A);
  evA.physicalKey = MODULE_CONST(Input, Key, A);

  MODULE_TYPE(Input, Event) evB = {0};
  evB.type = MODULE_CONST(Input, EventType, KEY_PRESS);
  evB.data.key = MODULE_CONST(Input, Key, Z);
  evB.physicalKey = MODULE_CONST(Input, Key, Z);

  assert(MODULE_CALL(Input, Context, Submit, (&ctxA, &evA)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, Submit, (&ctxB, &evB)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, Update, (&ctxA)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, Update, (&ctxB)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Input, Context, SetCaptureMode,
                     (&ctxA, MODULE_CONST(Input, CaptureMode, NATIVE))) ==
         STATUS_CONST(BUSY));

  const MODULE_TYPE(Input, Keyboard) *kbA =
      MODULE_CALL(Input, Context, Keyboard, (&ctxA));
  const MODULE_TYPE(Input, Keyboard) *kbB =
      MODULE_CALL(Input, Context, Keyboard, (&ctxB));
  assert(MODULE_CALL(Input, Keyboard, IsDown,
                     (kbA, MODULE_CONST(Input, Key, A))));
  assert(!MODULE_CALL(Input, Keyboard, IsDown,
                      (kbA, MODULE_CONST(Input, Key, Z))));
  assert(MODULE_CALL(Input, Keyboard, IsDown,
                     (kbB, MODULE_CONST(Input, Key, Z))));
  assert(!MODULE_CALL(Input, Keyboard, IsDown,
                      (kbB, MODULE_CONST(Input, Key, A))));

  MODULE_CALL(Input, Context, Destroy, (&ctxA));
  MODULE_CALL(Input, Context, Destroy, (&ctxB));
  assert(!MODULE_CALL(Input, Context, IsInitialized, (&ctxA)));
}

static void TestMouseFocusAndUtf8Validation(void) {
  MODULE_TYPE(Input, Context) ctx = {0};
  assert(MODULE_CALL(Input, Context, Create,
                     (&ctx, MODULE_CONST(Input, CaptureMode, APPLICATION))) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Input, Event) btnDown = {0};
  btnDown.type = MODULE_CONST(Input, EventType, MOUSE_BUTTON_PRESS);
  btnDown.data.mouseButton = MODULE_CONST(Input, MouseButton, LEFT);

  MODULE_TYPE(Input, Event) pos = {0};
  pos.type = MODULE_CONST(Input, EventType, MOUSE_POSITION);
  pos.data.motion.x = 120.5f;
  pos.data.motion.y = 240.25f;

  MODULE_TYPE(Input, Event) move = {0};
  move.type = MODULE_CONST(Input, EventType, MOUSE_MOVE);
  move.data.motion.x = 5.0f;
  move.data.motion.y = -3.0f;

  MODULE_TYPE(Input, Event) scroll = {0};
  scroll.type = MODULE_CONST(Input, EventType, MOUSE_SCROLL);
  scroll.data.motion.x = 0.0f;
  scroll.data.motion.y = 1.5f;

  assert(MODULE_CALL(Input, Context, Submit, (&ctx, &btnDown)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, Submit, (&ctx, &pos)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, Submit, (&ctx, &move)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, Submit, (&ctx, &scroll)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, Update, (&ctx)) == STATUS_CONST(SUCCESS));

  const MODULE_TYPE(Input, Mouse) *mouse =
      MODULE_CALL(Input, Context, Mouse, (&ctx));
  assert(MODULE_CALL(Input, Mouse, IsDown,
                     (mouse, MODULE_CONST(Input, MouseButton, LEFT))));
  float x = 0.0f, y = 0.0f;
  MODULE_CALL(Input, Mouse, Position, (mouse, &x, &y));
  assert(x == 120.5f && y == 240.25f);
  MODULE_CALL(Input, Mouse, Delta, (mouse, &x, &y));
  assert(x == 5.0f && y == -3.0f);
  MODULE_CALL(Input, Mouse, Scroll, (mouse, &x, &y));
  assert(x == 0.0f && y == 1.5f);

  /* NaN rejected */
  MODULE_TYPE(Input, Event) nanMove = move;
  nanMove.data.motion.x = TestQuietNaN();
  assert(MODULE_CALL(Input, Context, Submit, (&ctx, &nanMove)) ==
         STATUS_CONST(INVALID_ARGUMENT));

  /* Valid multi-byte UTF-8 vs invalid mid-codepoint caret / bad UTF-8 */
  MODULE_TYPE(Input, Event) validText = {0};
  validText.type = MODULE_CONST(Input, EventType, TEXT_INPUT);
  memcpy(validText.data.text.utf8, "a\xC3\xA9", 4U);
  validText.data.text.length = 3U;
  validText.data.text.caret = 1U;
  validText.data.text.selection = 2U;
  assert(MODULE_CALL(Input, Context, Submit, (&ctx, &validText)) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Input, Event) midCaret = validText;
  midCaret.data.text.caret = 2U;
  midCaret.data.text.selection = 1U;
  assert(MODULE_CALL(Input, Context, Submit, (&ctx, &midCaret)) ==
         STATUS_CONST(INVALID_ARGUMENT));

  MODULE_TYPE(Input, Event) badUtf8 = {0};
  badUtf8.type = MODULE_CONST(Input, EventType, TEXT_INPUT);
  badUtf8.data.text.utf8[0] = (char)0xFF;
  badUtf8.data.text.utf8[1] = '\0';
  badUtf8.data.text.length = 1U;
  assert(MODULE_CALL(Input, Context, Submit, (&ctx, &badUtf8)) !=
         STATUS_CONST(SUCCESS));

  /* Focus lost clears mouse button */
  MODULE_TYPE(Input, Event) focusLost = {0};
  focusLost.type = MODULE_CONST(Input, EventType, FOCUS_LOST);
  assert(MODULE_CALL(Input, Context, Submit, (&ctx, &focusLost)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, Update, (&ctx)) == STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Input, Mouse, IsDown,
                      (mouse, MODULE_CONST(Input, MouseButton, LEFT))));
  assert(MODULE_CALL(Input, Mouse, IsReleased,
                     (mouse, MODULE_CONST(Input, MouseButton, LEFT))));

  MODULE_CALL(Input, Context, Destroy, (&ctx));
}

typedef struct TestReactiveCounter {
  size_t keyPressCount;
} TestReactiveCounter;

static void OnInputEvent(const MODULE_TYPE(Input, Event) *event,
                         void *userData) {
  TestReactiveCounter *counter = (TestReactiveCounter *)userData;
  if (event->type == MODULE_CONST(Input, EventType, KEY_PRESS)) {
    ++counter->keyPressCount;
  }
}

static void TestReactiveDispatchAndControllers(void) {
  MODULE_TYPE(Input, Context) ctx = {0};
  assert(MODULE_CALL(Input, Context, Create,
                     (&ctx, MODULE_CONST(Input, CaptureMode, APPLICATION))) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Input, EventQueue) *events =
      MODULE_CALL(Input, Context, Events, (&ctx));
  TestReactiveCounter counter = {0};
  TDELEGATE(Input_EventQueue_Received) cb =
      DELEGATE_FUNC(Input_EventQueue_Received_Bind)(OnInputEvent, &counter);
  assert(MODULE_CALL(Input, EventQueue, Received_Subscribe, (events, cb)) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Input, Event) ev = {0};
  ev.type = MODULE_CONST(Input, EventType, KEY_PRESS);
  ev.data.key = MODULE_CONST(Input, Key, SPACE);
  assert(MODULE_CALL(Input, Context, Submit, (&ctx, &ev)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, Update, (&ctx)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Context, Dispatch, (&ctx)) ==
         STATUS_CONST(SUCCESS));
  assert(counter.keyPressCount == 1U);

  MODULE_TYPE(Input, Event) polled = {0};
  assert(!MODULE_CALL(Input, Context, Poll, (&ctx, &polled)));
  assert(MODULE_CALL(Input, EventQueue, Received_Unsubscribe, (events, cb)) ==
         STATUS_CONST(SUCCESS));

  /* Synthetic controller slot via SinkConnectController */
  MODULE_ITYPE(Input, BackendSink) sink =
      MODULE_IFUNC(Input, ContextMakeSink)(ctx.storage);
  size_t freeSlot = 0U;
  while (freeSlot < MODULE_CONST(Input, Limit, DEVICE_CAPACITY) &&
         ctx.storage->controllers[freeSlot].connected) {
    ++freeSlot;
  }
  assert(freeSlot < MODULE_CONST(Input, Limit, DEVICE_CAPACITY));
  MODULE_TYPE(Input, Controller) *ctrl =
      MODULE_IFUNC(Input, SinkConnectController)(&sink, freeSlot, "TestPad");
  assert(ctrl != NULL);
  uint64_t id = MODULE_CALL(Input, Controller, Id, (ctrl));
  assert(MODULE_CALL(Input, Context, FindController, (&ctx, id)) == ctrl);
  assert(MODULE_CALL(Input, Context, FindGamepad, (&ctx, id)) ==
         &ctx.storage->gamepads[freeSlot]);

  assert(MODULE_CALL(Input, Context, Rumble, (&ctx, id, 2.0f, 0.0f, 100U)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Input, Context, Rumble,
                     (&ctx, 999999U, 0.5f, 0.5f, 100U)) ==
         STATUS_CONST(NOT_FOUND));

  MODULE_CALL(Input, Context, Destroy, (&ctx));
}

typedef struct TestDeviceEventsLog {
  size_t kbPressed;
  size_t kbReleased;
  MODULE_ENUM(Input, Key) lastKbKey;
  size_t mousePressed;
  size_t mouseMoved;
  size_t mouseScrolled;
  MODULE_ENUM(Input, MouseButton) lastMouseBtn;
  size_t ctrlPressed;
  size_t ctrlAxis;
  uint32_t lastCtrlBtn;
  size_t padPressed;
  size_t padReleased;
  MODULE_ENUM(Input, GamepadButton) lastPadBtn;
} TestDeviceEventsLog;

static void OnKbPressed(MODULE_ENUM(Input, Key) key,
                        MODULE_ENUM(Input, Key) physicalKey, bool repeat,
                        void *userData) {
  (void)physicalKey;
  (void)repeat;
  TestDeviceEventsLog *log = (TestDeviceEventsLog *)userData;
  ++log->kbPressed;
  log->lastKbKey = key;
}

static void OnKbReleased(MODULE_ENUM(Input, Key) key,
                         MODULE_ENUM(Input, Key) physicalKey, void *userData) {
  (void)key;
  (void)physicalKey;
  TestDeviceEventsLog *log = (TestDeviceEventsLog *)userData;
  ++log->kbReleased;
}

static void OnMouseBtnPressed(MODULE_ENUM(Input, MouseButton) button,
                              void *userData) {
  TestDeviceEventsLog *log = (TestDeviceEventsLog *)userData;
  ++log->mousePressed;
  log->lastMouseBtn = button;
}

static void OnMouseMoved(float dx, float dy, void *userData) {
  (void)dx;
  (void)dy;
  TestDeviceEventsLog *log = (TestDeviceEventsLog *)userData;
  ++log->mouseMoved;
}

static void OnMouseScrolled(float sx, float sy, void *userData) {
  (void)sx;
  (void)sy;
  TestDeviceEventsLog *log = (TestDeviceEventsLog *)userData;
  ++log->mouseScrolled;
}

static void OnCtrlBtnPressed(uint32_t button, void *userData) {
  TestDeviceEventsLog *log = (TestDeviceEventsLog *)userData;
  ++log->ctrlPressed;
  log->lastCtrlBtn = button;
}

static void OnCtrlAxis(uint32_t axis, float value, void *userData) {
  (void)axis;
  (void)value;
  TestDeviceEventsLog *log = (TestDeviceEventsLog *)userData;
  ++log->ctrlAxis;
}

static void OnPadBtnPressed(MODULE_ENUM(Input, GamepadButton) button,
                            void *userData) {
  TestDeviceEventsLog *log = (TestDeviceEventsLog *)userData;
  ++log->padPressed;
  log->lastPadBtn = button;
}

static void OnPadBtnReleased(MODULE_ENUM(Input, GamepadButton) button,
                             void *userData) {
  (void)button;
  TestDeviceEventsLog *log = (TestDeviceEventsLog *)userData;
  ++log->padReleased;
}

static void TestPerObjectEventsAndLastPressed(void) {
  MODULE_TYPE(Input, Keyboard) kb = {0};
  MODULE_TYPE(Input, Mouse) mouse = {0};
  MODULE_TYPE(Input, Controller) ctrl = {0};
  MODULE_TYPE(Input, Gamepad) pad = {0};
  TestDeviceEventsLog log = {0};

  MODULE_CALL(Input, Keyboard, Reset, (&kb));
  MODULE_CALL(Input, Mouse, Reset, (&mouse));
  MODULE_CALL(Input, Controller, Reset, (&ctrl));
  MODULE_CALL(Input, Gamepad, Reset, (&pad));

  assert(MODULE_CALL(Input, Keyboard, LastPressed, (&kb)) ==
         MODULE_CONST(Input, Key, UNKNOWN));
  MODULE_ENUM(Input, MouseButton) lastMouse = MODULE_CONST(Input, MouseButton, LEFT);
  assert(!MODULE_CALL(Input, Mouse, LastPressed, (&mouse, &lastMouse)));
  uint32_t lastCtrl = 0U;
  assert(!MODULE_CALL(Input, Controller, LastPressed, (&ctrl, &lastCtrl)));
  MODULE_ENUM(Input, GamepadButton) lastPad = MODULE_CONST(Input, GamepadButton, SOUTH);
  assert(!MODULE_CALL(Input, Gamepad, LastPressed, (&pad, &lastPad)));

  assert(MODULE_CALL(Input, Keyboard, KeyPressed_Subscribe,
                     (&kb, DELEGATE_FUNC(Input_Keyboard_KeyPressed_Bind)(
                               OnKbPressed, &log))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Keyboard, KeyReleased_Subscribe,
                     (&kb, DELEGATE_FUNC(Input_Keyboard_KeyReleased_Bind)(
                               OnKbReleased, &log))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Mouse, ButtonPressed_Subscribe,
                     (&mouse, DELEGATE_FUNC(Input_Mouse_ButtonPressed_Bind)(
                                  OnMouseBtnPressed, &log))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Mouse, Moved_Subscribe,
                     (&mouse, DELEGATE_FUNC(Input_Mouse_Moved_Bind)(
                                  OnMouseMoved, &log))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Mouse, Scrolled_Subscribe,
                     (&mouse, DELEGATE_FUNC(Input_Mouse_Scrolled_Bind)(
                                  OnMouseScrolled, &log))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Gamepad, ButtonPressed_Subscribe,
                     (&pad, DELEGATE_FUNC(Input_Gamepad_ButtonPressed_Bind)(
                                OnPadBtnPressed, &log))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Gamepad, ButtonReleased_Subscribe,
                     (&pad, DELEGATE_FUNC(Input_Gamepad_ButtonReleased_Bind)(
                                OnPadBtnReleased, &log))) ==
         STATUS_CONST(SUCCESS));

  MODULE_CALL(Input, Keyboard, SetSourceKey,
              (&kb, 0U, MODULE_CONST(Input, Key, W),
               MODULE_CONST(Input, Key, W), true, false, false, NULL));
  MODULE_CALL(Input, Keyboard, SetSourceKey,
              (&kb, 0U, MODULE_CONST(Input, Key, W),
               MODULE_CONST(Input, Key, W), false, false, false, NULL));
  assert(log.kbPressed == 1U && log.kbReleased == 1U);
  assert(log.lastKbKey == MODULE_CONST(Input, Key, W));
  assert(MODULE_CALL(Input, Keyboard, LastPressed, (&kb)) ==
         MODULE_CONST(Input, Key, W));

  MODULE_CALL(Input, Mouse, SetSourceButton,
              (&mouse, 0U, MODULE_CONST(Input, MouseButton, RIGHT), true, false,
               NULL));
  MODULE_CALL(Input, Mouse, AddDelta, (&mouse, 3.0f, 4.0f, NULL));
  MODULE_CALL(Input, Mouse, AddScroll, (&mouse, 0.0f, 1.0f, NULL));
  assert(log.mousePressed == 1U && log.mouseMoved == 1U &&
         log.mouseScrolled == 1U);
  assert(MODULE_CALL(Input, Mouse, LastPressed, (&mouse, &lastMouse)) &&
         lastMouse == MODULE_CONST(Input, MouseButton, RIGHT));

  assert(MODULE_CALL(Input, Controller, Connect, (&ctrl, 1U, "Pad", NULL)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(
             Input, Controller, ButtonPressed_Subscribe,
             (&ctrl, DELEGATE_FUNC(Input_Controller_ButtonPressed_Bind)(
                         OnCtrlBtnPressed, &log))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Input, Controller, AxisChanged_Subscribe,
                     (&ctrl, DELEGATE_FUNC(Input_Controller_AxisChanged_Bind)(
                                 OnCtrlAxis, &log))) == STATUS_CONST(SUCCESS));
  ctrl.buttonCount = 4U;
  ctrl.axisCount = 2U;
  assert(MODULE_CALL(Input, Gamepad, MapButton,
                     (&pad, &ctrl, MODULE_CONST(Input, GamepadButton, NORTH),
                      2)) == STATUS_CONST(SUCCESS));
  MODULE_CALL(Input, Controller, SetButton, (&ctrl, 2U, true, false, NULL));
  MODULE_CALL(Input, Controller, SetAxis, (&ctrl, 0U, 0.75f, false, NULL));
  MODULE_CALL(Input, Gamepad, Sync, (&pad, &ctrl, false));
  assert(log.ctrlPressed == 1U && log.ctrlAxis == 1U && log.lastCtrlBtn == 2U);
  assert(MODULE_CALL(Input, Controller, LastPressed, (&ctrl, &lastCtrl)) &&
         lastCtrl == 2U);
  assert(log.padPressed == 1U &&
         log.lastPadBtn == MODULE_CONST(Input, GamepadButton, NORTH));
  assert(MODULE_CALL(Input, Gamepad, LastPressed, (&pad, &lastPad)) &&
         lastPad == MODULE_CONST(Input, GamepadButton, NORTH));

  MODULE_CALL(Input, Controller, BeginFrame, (&ctrl));
  MODULE_CALL(Input, Controller, SetButton, (&ctrl, 2U, false, false, NULL));
  MODULE_CALL(Input, Gamepad, Sync, (&pad, &ctrl, false));
  assert(log.padReleased == 1U);
}

int main(void) {
  TestStandaloneDevicesAndActionMap();
  TestPerObjectEventsAndLastPressed();
  TestContextLifecycleAndIsolation();
  TestMouseFocusAndUtf8Validation();
  TestReactiveDispatchAndControllers();
  puts("Input tests passed.");
  return 0;
}
