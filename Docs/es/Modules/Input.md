# Input

El módulo **Input** proporciona un sistema de entrada en C11 sin dependencias externas ni singleton global, construido sobre el DSL declarativo de Cosmeron. Separa el estado puro en C11 de los dispositivos (`Keyboard`, `Mouse`, `Controller`, `Gamepad`), la cola de eventos FIFO/reactiva (`EventQueue`), el mapeo virtual de acciones/ejes (`ActionMap`) y los backends nativos por contexto (sin dependencia de SDL) para escritorio, web, móvil y plataformas experimentales.

## Encabezados

~~~c
#include "Cosmeron/Modules/Input/Input.h"
~~~

El encabezado paraguas incluye los 9 subcomponentes:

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

# Resumen

| Subcomponente | Entidades DSL | Responsabilidad |
| --- | --- | --- |
| `Key` | `ENUM_EX(Key)`, `ENUM_EX(Modifier)` | Identificadores de teclas lógicas y físicas, máscara de modificadores (`SHIFT`, `CONTROL`, `ALT`, `SUPER`) y tablas físicas ABI/DOM. |
| `Event` | `ENUM_EX(MouseButton)`, `ENUM_EX(Hat)`, `ENUM_EX(EventType)`, `STRUCT(Event)`, `OBJECT(EventQueue)` | Structs POD de eventos, buffer circular FIFO limitado (`Push`, `Poll`, `Clear`), `Submit` con validación UTF-8 y `Dispatch` reactivo (evento `Received`). |
| `Device/Keyboard` | `OBJECT(Keyboard)` | Estado lógico/físico por frame, seguimiento por fuente en bitset, `LastPressed` y eventos `KeyPressed` / `KeyReleased`. |
| `Device/Mouse` | `OBJECT(Mouse)` | Botones, seguimiento por fuente, posición/delta/scroll, `LastPressed` y eventos `ButtonPressed` / `ButtonReleased` / `Moved` / `Scrolled`. |
| `Device/Controller` | `OBJECT(Controller)` | Controlador genérico (hasta 128 botones, 64 ejes, 4 hats, VID/PID, vibración), `LastPressed` y eventos `ButtonPressed` / `ButtonReleased` / `AxisChanged` / `HatChanged`. |
| `Device/Gamepad` | `ENUM_EX(GamepadButton)`, `ENUM_EX(GamepadAxis)`, `OBJECT(Gamepad)` | Disposición estándar de gamepad, zona muerta configurable (`SetDeadzone`), remapeo (`MapButton`, `MapAxis`, `ClearMapping`), `LastPressed` y eventos `ButtonPressed` / `ButtonReleased` / `AxisChanged`. |
| `Action` | `ENUM_EX(BindingSource)`, `STRUCT(ActionBinding)`, `STRUCT(AxisBinding)`, `OBJECT(ActionMap)` | Enlaces digitales (`BindKey`, `BindMouseButton`, `BindGamepadButton`) y ejes virtuales (`BindAxisKeys`, `BindAxisGamepad`) sin asignación dinámica. |
| `Backend` | `ENUM_EX(BackendKind)`, `ENUM_EX(CaptureMode)`, `ENUM_EX(Capability)`, `ISTRUCT(BackendSink)` | Despacho de controlador nativo mediante `Detect.h` (sin globales y sin SDL). |
| `Context` | `OBJECT(Context)` | Ciclo de vida explícito (`Create`, `Destroy`, `Update`, `Dispatch`, `Submit`, `Poll`), modo de captura (`NATIVE` / `APPLICATION`), acceso a dispositivos y vibración. |

La emisión de `FunctionTable` puede desactivarse globalmente con `INPUT_DISABLE_FUNCTION_TABLE` o por objetivo con `INPUT_<OBJETIVO>_DISABLE_FUNCTION_TABLE`.

---

# Backends Nativos

| Plataforma (`Detect.h`) | `BackendKind` | Implementación Nativa |
| --- | --- | --- |
| `OS_LINUX \|\| OS_FREEBSD` | `LINUX_EVDEV` | `/dev/input/event*`, `FF_RUMBLE`, `libX11` dinámico opcional |
| `OS_WINDOWS` | `WINDOWS` | Zero-link `RawInput` + `XInput` + `WinMM` |
| `OS_MAC` | `MACOS` | Zero-link `CGEventTap` + `HIToolbox` + `IOKit IOHIDManager` |
| `OS_IOS` | `IOS` | Zero-link `GameController.framework` (`GCController` vía `libobjc`) |
| `OS_BSD` (Open/Net/DragonFly) | `BSD_USBHID` | Zero-link `libusbhid` + `libX11` dinámico opcional |
| `OS_EMSCRIPTEN` | `EMSCRIPTEN` | `<emscripten/html5.h>` teclado/ratón/rueda + Gamepad API |
| `OS_WASI` | `WASI` | Modo `APPLICATION` puro controlado por el host |
| `OS_ANDROID` | `ANDROID` | Decodificador `<android/input.h>` `AInputEvent` |
| `OS_OHOS` | `OPENHARMONY` | Controlador host/aplicación OpenHarmony |
| `OS_REDOX` | `REDOX` | Lector no bloqueante de `/scheme/input/events` |
| `INPUT_NO_NATIVE` / fallback | `STUB` | Stub C11 portable |

---

# Referencia Rápida

## `Context` y `ActionMap`

~~~c
MODULE_TYPE(Input, Context) ctx = {0};
MODULE_TYPE(Input, ActionMap) map = {0};

MODULE_CALL(Input, Context, Create,
            (&ctx, MODULE_CONST(Input, CaptureMode, APPLICATION)));
MODULE_CALL(Input, ActionMap, Reset, (&map));
MODULE_CALL(Input, ActionMap, BindKey,
            (&map, 0U, MODULE_CONST(Input, Key, SPACE)));

MODULE_CALL(Input, Context, Update, (&ctx));

MODULE_TYPE(Input, Keyboard) *kb = MODULE_CALL(Input, Context, Keyboard, (&ctx));
MODULE_TYPE(Input, Mouse) *mouse = MODULE_CALL(Input, Context, Mouse, (&ctx));
if (MODULE_CALL(Input, ActionMap, IsPressed, (&map, 0U, kb, mouse, NULL, NULL))) {
  /* Acción activada */
}

MODULE_CALL(Input, Context, Destroy, (&ctx));
~~~

## `LastPressed` y Eventos por Objeto

~~~c
static void OnKeyPressed(MODULE_ENUM(Input, Key) key,
                         MODULE_ENUM(Input, Key) physicalKey,
                         bool repeat, void *userData) {
  (void)physicalKey;
  (void)repeat;
  (void)userData;
  /* Procesar tecla */
}

MODULE_CALL(Input, Keyboard, KeyPressed_Subscribe,
            (kb, DELEGATE_FUNC(Input_Keyboard_KeyPressed_Bind)(OnKeyPressed, NULL)));
MODULE_ENUM(Input, Key) last = MODULE_CALL(Input, Keyboard, LastPressed, (kb));
~~~
