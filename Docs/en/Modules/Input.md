# Input

The **Input** module provides a zero-dependency, zero-singleton C11 input system built around Cosmeron's declarative DSL. It separates pure-C11 device state (`Keyboard`, `Mouse`, `Controller`, `Gamepad`), FIFO/reactive event queues (`EventQueue`), virtual action/axis mapping (`ActionMap`), and context-owned native backends (with zero SDL dependency) for desktop, web, mobile, and experimental platforms.

## Headers

~~~c
#include "Cosmeron/Modules/Input/Input.h"
~~~

The umbrella header includes all 9 subcomponents:

- `Modules/Input/Key/Key.h`
- `Modules/Input/Event/Event.h`
- `Modules/Input/Device/Keyboard.h`
- `Modules/Input/Device/Mouse.h`
- `Modules/Input/Device/Controller.h`
- `Modules/Input/Device/Gamepad.h`
- `Modules/Input/Action/Action.h`
- `Modules/Input/Backend/Backend.h`
- `Modules/Input/Context/Context.h`

---

# Overview

| Subcomponent | DSL Entities | Responsibility |
| --- | --- | --- |
| `Key` | `ENUM_EX(Key)`, `ENUM_EX(Modifier)` | Logical & physical key identifiers, modifier bitmask (`SHIFT`, `CONTROL`, `ALT`, `SUPER`), and ABI/DOM physical key tables. |
| `Event` | `ENUM_EX(MouseButton)`, `ENUM_EX(Hat)`, `ENUM_EX(EventType)`, `STRUCT(Event)`, `OBJECT(EventQueue)` | Pure POD event structs, bounded FIFO ring buffer (`Push`, `Poll`, `Clear`), UTF-8 validated host `Submit`, and reactive `Dispatch` (`Received` event). |
| `Device/Keyboard` | `OBJECT(Keyboard)` | Logical/physical key states, bitset-packed per-source tracking, `LastPressed`, and `KeyPressed` / `KeyReleased` events. |
| `Device/Mouse` | `OBJECT(Mouse)` | Button states, per-source tracking, position/delta/scroll, `LastPressed`, and `ButtonPressed` / `ButtonReleased` / `Moved` / `Scrolled` events. |
| `Device/Controller` | `OBJECT(Controller)` | Generic controller state (up to 128 buttons, 64 axes, 4 hats, vendor/product, rumble support), `LastPressed`, and `ButtonPressed` / `ButtonReleased` / `AxisChanged` / `HatChanged` events. |
| `Device/Gamepad` | `ENUM_EX(GamepadButton)`, `ENUM_EX(GamepadAxis)`, `OBJECT(Gamepad)` | Standardized gamepad layout, configurable deadzone (`SetDeadzone`), custom remapping (`MapButton`, `MapAxis`, `ClearMapping`), `LastPressed`, and `ButtonPressed` / `ButtonReleased` / `AxisChanged` events. |
| `Action` | `ENUM_EX(BindingSource)`, `STRUCT(ActionBinding)`, `STRUCT(AxisBinding)`, `OBJECT(ActionMap)` | Fixed-capacity digital action bindings (`BindKey`, `BindMouseButton`, `BindGamepadButton`) and virtual axes (`BindAxisKeys`, `BindAxisGamepad`). |
| `Backend` | `ENUM_EX(BackendKind)`, `ENUM_EX(CaptureMode)`, `ENUM_EX(Capability)`, `ISTRUCT(BackendSink)` | Context-owned native driver dispatch via `Detect.h` (zero globals, zero SDL). |
| `Context` | `OBJECT(Context)` | Explicit lifecycle (`Create`, `Destroy`, `Update`, `Dispatch`, `Submit`, `Poll`), capture mode (`NATIVE` / `APPLICATION`), device accessors, and controller rumble. |

`FunctionTable` emission can be disabled globally via `INPUT_DISABLE_FUNCTION_TABLE` or per target via `INPUT_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Native Backends

| Platform (`Detect.h`) | `BackendKind` | Native Implementation |
| --- | --- | --- |
| `OS_LINUX \|\| OS_FREEBSD` | `LINUX_EVDEV` | `/dev/input/event*`, `FF_RUMBLE`, optional runtime `libX11` |
| `OS_WINDOWS` | `WINDOWS` | Zero-link `RawInput` + `XInput` + `WinMM` |
| `OS_MAC` | `MACOS` | Zero-link `CGEventTap` + `HIToolbox` + `IOKit IOHIDManager` |
| `OS_IOS` | `IOS` | Zero-link `GameController.framework` (`GCController` via `libobjc`) |
| `OS_BSD` (Open/Net/DragonFly) | `BSD_USBHID` | Zero-link `libusbhid` + optional runtime `libX11` |
| `OS_EMSCRIPTEN` | `EMSCRIPTEN` | `<emscripten/html5.h>` keyboard/mouse/wheel + HTML5 Gamepad API |
| `OS_WASI` | `WASI` | Pure host-driven `APPLICATION` mode |
| `OS_ANDROID` | `ANDROID` | `<android/input.h>` `AInputEvent` decoder |
| `OS_OHOS` | `OPENHARMONY` | OpenHarmony host/application driver |
| `OS_REDOX` | `REDOX` | Non-blocking `/scheme/input/events` reader |
| `INPUT_NO_NATIVE` / fallback | `STUB` | Portable pure-C11 stub |

---

# Quick Reference

## `Context` & `ActionMap`

~~~c
MODULE_TYPE(Input, Context) ctx = {0};
MODULE_TYPE(Input, ActionMap) map = {0};

MODULE_CALL(Input, Context, Create,
            (&ctx, MODULE_CONST(Input, CaptureMode, APPLICATION)));
MODULE_CALL(Input, ActionMap, Reset, (&map));
MODULE_CALL(Input, ActionMap, BindKey,
            (&map, 0U, MODULE_CONST(Input, Key, SPACE)));

/* Submit host events or poll native devices */
MODULE_CALL(Input, Context, Update, (&ctx));

MODULE_TYPE(Input, Keyboard) *kb = MODULE_CALL(Input, Context, Keyboard, (&ctx));
MODULE_TYPE(Input, Mouse) *mouse = MODULE_CALL(Input, Context, Mouse, (&ctx));
if (MODULE_CALL(Input, ActionMap, IsPressed, (&map, 0U, kb, mouse, NULL, NULL))) {
  /* Action triggered */
}

MODULE_CALL(Input, Context, Destroy, (&ctx));
~~~

## `LastPressed` & Per-Object Events

~~~c
static void OnKeyPressed(MODULE_ENUM(Input, Key) key,
                         MODULE_ENUM(Input, Key) physicalKey,
                         bool repeat, void *userData) {
  (void)physicalKey;
  (void)repeat;
  (void)userData;
  /* Handle key */
}

MODULE_CALL(Input, Keyboard, KeyPressed_Subscribe,
            (kb, DELEGATE_FUNC(Input_Keyboard_KeyPressed_Bind)(OnKeyPressed, NULL)));
MODULE_ENUM(Input, Key) last = MODULE_CALL(Input, Keyboard, LastPressed, (kb));
~~~
