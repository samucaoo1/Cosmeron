# Input

O módulo **Input** oferece um sistema de entrada em C11 sem dependências externas e sem singleton global, construído sobre a DSL declarativa da Cosmeron. Ele separa o estado puro em C11 dos dispositivos (`Keyboard`, `Mouse`, `Controller`, `Gamepad`), a fila de eventos FIFO/reativa (`EventQueue`), o mapeamento virtual de ações/eixos (`ActionMap`) e os backends nativos por contexto (com zero dependência de SDL) para desktop, web, mobile e alvos experimentais.

## Cabeçalhos

~~~c
#include "Cosmeron/Modules/Input/Input.h"
~~~

O cabeçalho guarda-chuva inclui todos os 9 subcomponentes:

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

# Visão Geral

| Subcomponente | Entidades DSL | Responsabilidade |
| --- | --- | --- |
| `Key` | `ENUM_EX(Key)`, `ENUM_EX(Modifier)` | Identificadores de teclas lógicas e físicas, máscara de modificadores (`SHIFT`, `CONTROL`, `ALT`, `SUPER`) e tabelas físicas ABI/DOM. |
| `Event` | `ENUM_EX(MouseButton)`, `ENUM_EX(Hat)`, `ENUM_EX(EventType)`, `STRUCT(Event)`, `OBJECT(EventQueue)` | Structs POD de eventos, ring buffer FIFO limitado (`Push`, `Poll`, `Clear`), `Submit` com validação UTF-8 e `Dispatch` reativo (evento `Received`). |
| `Device/Keyboard` | `OBJECT(Keyboard)` | Estado lógico/físico por frame, rastreamento por fonte em bitset, `LastPressed` e eventos `KeyPressed` / `KeyReleased`. |
| `Device/Mouse` | `OBJECT(Mouse)` | Botões, rastreamento por fonte, posição/delta/scroll, `LastPressed` e eventos `ButtonPressed` / `ButtonReleased` / `Moved` / `Scrolled`. |
| `Device/Controller` | `OBJECT(Controller)` | Controle genérico (até 128 botões, 64 eixos, 4 hats, VID/PID, rumble), `LastPressed` e eventos `ButtonPressed` / `ButtonReleased` / `AxisChanged` / `HatChanged`. |
| `Device/Gamepad` | `ENUM_EX(GamepadButton)`, `ENUM_EX(GamepadAxis)`, `OBJECT(Gamepad)` | Layout padrão de gamepad, deadzone configurável (`SetDeadzone`), remapeamento (`MapButton`, `MapAxis`, `ClearMapping`), `LastPressed` e eventos `ButtonPressed` / `ButtonReleased` / `AxisChanged`. |
| `Action` | `ENUM_EX(BindingSource)`, `STRUCT(ActionBinding)`, `STRUCT(AxisBinding)`, `OBJECT(ActionMap)` | Bindings digitais (`BindKey`, `BindMouseButton`, `BindGamepadButton`) e eixos virtuais (`BindAxisKeys`, `BindAxisGamepad`) sem alocação dinâmica. |
| `Backend` | `ENUM_EX(BackendKind)`, `ENUM_EX(CaptureMode)`, `ENUM_EX(Capability)`, `ISTRUCT(BackendSink)` | Seleção de driver nativo via `Detect.h` (sem globais e sem SDL). |
| `Context` | `OBJECT(Context)` | Ciclo de vida explícito (`Create`, `Destroy`, `Update`, `Dispatch`, `Submit`, `Poll`), modo de captura (`NATIVE` / `APPLICATION`), acesso aos dispositivos e rumble. |

A emissão de `FunctionTable` pode ser desativada globalmente com `INPUT_DISABLE_FUNCTION_TABLE` ou por alvo com `INPUT_<ALVO>_DISABLE_FUNCTION_TABLE`.

---

# Backends Nativos

| Plataforma (`Detect.h`) | `BackendKind` | Implementação Nativa |
| --- | --- | --- |
| `OS_LINUX \|\| OS_FREEBSD` | `LINUX_EVDEV` | `/dev/input/event*`, `FF_RUMBLE`, `libX11` dinâmico opcional |
| `OS_WINDOWS` | `WINDOWS` | Zero-link `RawInput` + `XInput` + `WinMM` |
| `OS_MAC` | `MACOS` | Zero-link `CGEventTap` + `HIToolbox` + `IOKit IOHIDManager` |
| `OS_IOS` | `IOS` | Zero-link `GameController.framework` (`GCController` via `libobjc`) |
| `OS_BSD` (Open/Net/DragonFly) | `BSD_USBHID` | Zero-link `libusbhid` + `libX11` dinâmico opcional |
| `OS_EMSCRIPTEN` | `EMSCRIPTEN` | `<emscripten/html5.h>` teclado/mouse/wheel + Gamepad API |
| `OS_WASI` | `WASI` | Modo `APPLICATION` puro controlado pelo host |
| `OS_ANDROID` | `ANDROID` | Decodificador `<android/input.h>` `AInputEvent` |
| `OS_OHOS` | `OPENHARMONY` | Driver host/aplicação OpenHarmony |
| `OS_REDOX` | `REDOX` | Leitor não-bloqueante de `/scheme/input/events` |
| `INPUT_NO_NATIVE` / fallback | `STUB` | Stub C11 portátil |

---

# Referência Rápida

## `Context` e `ActionMap`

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
  /* Ação disparada */
}

MODULE_CALL(Input, Context, Destroy, (&ctx));
~~~

## `LastPressed` e Eventos por Objeto

~~~c
static void OnKeyPressed(MODULE_ENUM(Input, Key) key,
                         MODULE_ENUM(Input, Key) physicalKey,
                         bool repeat, void *userData) {
  (void)physicalKey;
  (void)repeat;
  (void)userData;
  /* Tratar tecla */
}

MODULE_CALL(Input, Keyboard, KeyPressed_Subscribe,
            (kb, DELEGATE_FUNC(Input_Keyboard_KeyPressed_Bind)(OnKeyPressed, NULL)));
MODULE_ENUM(Input, Key) last = MODULE_CALL(Input, Keyboard, LastPressed, (kb));
~~~
