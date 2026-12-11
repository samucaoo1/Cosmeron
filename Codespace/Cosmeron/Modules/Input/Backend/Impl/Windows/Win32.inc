#pragma once

#include <windows.h>
#include <mmsystem.h>
#include <xinput.h>
#ifdef DELETE
#undef DELETE
#endif

/* ========================================================================== */
/* Windows RawInput / XInput / WinMM Backend (Context-Owned, Zero Globals)    */
/* ========================================================================== */

typedef struct MODULE_ITYPE(Input, WindowsBackend)
    MODULE_ITYPE(Input, WindowsBackend);

typedef struct MODULE_ITYPE(Input, WindowsTimerCtx) {
  MODULE_ITYPE(Input, WindowsBackend) *backend;
  DWORD slot;
} MODULE_ITYPE(Input, WindowsTimerCtx);

struct MODULE_ITYPE(Input, WindowsBackend) {
  HMODULE user;
  HMODULE xinput;
  HMODULE winmm;
  HWND window;
  bool started;
  SHORT(WINAPI *key)(int);
  BOOL(WINAPI *cursor)(LPPOINT);
  HWND(WINAPI *create)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND,
                       HMENU, HINSTANCE, LPVOID);
  BOOL(WINAPI *destroy)(HWND);
  BOOL(WINAPI *registerRaw)(PCRAWINPUTDEVICE, UINT, UINT);
  UINT(WINAPI *registered)(PRAWINPUTDEVICE, PUINT, UINT);
  BOOL(WINAPI *peek)(LPMSG, HWND, UINT, UINT, UINT);
  UINT(WINAPI *raw)(HRAWINPUT, UINT, LPVOID, PUINT, UINT);
  LRESULT(WINAPI *defproc)(HWND, UINT, WPARAM, LPARAM);
  DWORD(WINAPI *get)(DWORD, XINPUT_STATE *);
  DWORD(WINAPI *set)(DWORD, XINPUT_VIBRATION *);
  HANDLE timers[XUSER_MAX_COUNT];
  MODULE_ITYPE(Input, WindowsTimerCtx) timerCtx[XUSER_MAX_COUNT];
  HANDLE sources[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)];
  bool sourceUsed[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)];
  UINT(WINAPI *joyCount)(void);
  MMRESULT(WINAPI *joyCaps)(UINT_PTR, LPJOYCAPSA, UINT);
  MMRESULT(WINAPI *joyState)(UINT, LPJOYINFOEX);
  JOYCAPSA joystickCaps[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)];
};

static inline void MODULE_IFUNC(Input, WindowsCancelTimer)(
    MODULE_ITYPE(Input, WindowsBackend) *s, DWORD slot) {
  HANDLE timer = s->timers[slot];
  if (timer != NULL) {
    (void)DeleteTimerQueueTimer(NULL, timer, INVALID_HANDLE_VALUE);
    s->timers[slot] = NULL;
  }
}

static VOID CALLBACK MODULE_IFUNC(Input, WindowsStopTimer)(PVOID context,
                                                           BOOLEAN fired) {
  MODULE_ITYPE(Input, WindowsTimerCtx) *ctx =
      (MODULE_ITYPE(Input, WindowsTimerCtx) *)context;
  XINPUT_VIBRATION vibration = {0};
  (void)fired;
  if (ctx != NULL && ctx->backend != NULL && ctx->backend->set != NULL) {
    (void)ctx->backend->set(ctx->slot, &vibration);
  }
}

static inline void MODULE_IFUNC(Input, WindowsCleanup)(
    MODULE_ITYPE(Input, WindowsBackend) *s) {
  if (s->set != NULL) {
    XINPUT_VIBRATION v = {0};
    for (DWORD i = 0U; i < XUSER_MAX_COUNT; ++i) {
      MODULE_IFUNC(Input, WindowsCancelTimer)(s, i);
      (void)s->set(i, &v);
    }
  }
  if (s->window != NULL && s->destroy != NULL) {
    (void)s->destroy(s->window);
  }
  if (s->xinput != NULL) {
    (void)FreeLibrary(s->xinput);
  }
  if (s->user != NULL) {
    (void)FreeLibrary(s->user);
  }
  if (s->winmm != NULL) {
    (void)FreeLibrary(s->winmm);
  }
  memset(s, 0, sizeof(*s));
}

#define COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(MODULE, FIELD, NAME)            \
  do {                                                                         \
    FARPROC cosmeronWinAddr_ = GetProcAddress((MODULE), (NAME));               \
    _Static_assert(sizeof(cosmeronWinAddr_) == sizeof(s->FIELD),               \
                   "Windows function pointer size");                           \
    memcpy(&s->FIELD, &cosmeronWinAddr_, sizeof(cosmeronWinAddr_));            \
  } while (0)

static inline OPSTATUS MODULE_IFUNC(Input, WindowsStart)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    MODULE_ITYPE(Input, WindowsBackend) *s) {
  RAWINPUTDEVICE devices[2];
  if (s->started) {
    return STATUS_CONST(SUCCESS);
  }
  s->user = LoadLibraryA("user32.dll");
  if (s->user == NULL) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->user, key, "GetAsyncKeyState");
  COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->user, cursor, "GetCursorPos");
  COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->user, create, "CreateWindowExA");
  COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->user, destroy, "DestroyWindow");
  COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->user, registerRaw,
                                         "RegisterRawInputDevices");
  COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->user, registered,
                                         "GetRegisteredRawInputDevices");
  COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->user, peek, "PeekMessageA");
  COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->user, raw, "GetRawInputData");
  COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->user, defproc, "DefWindowProcA");
  if (!s->key || !s->cursor || !s->create || !s->destroy || !s->registerRaw ||
      !s->registered || !s->peek || !s->raw || !s->defproc) {
    (void)FreeLibrary(s->user);
    s->user = NULL;
    return STATUS_CONST(NOT_AVAILABLE);
  }
  if (sink->captureMode == MODULE_CONST(Input, CaptureMode, NATIVE)) {
    {
      RAWINPUTDEVICE existing[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)];
      UINT count = MODULE_CONST(Input, Limit, DEVICE_CAPACITY);
      UINT result = s->registered(existing, &count, (UINT)sizeof(existing[0]));
      if (result == (UINT)-1) {
        (void)FreeLibrary(s->user);
        s->user = NULL;
        return STATUS_CONST(BUSY);
      }
      for (UINT i = 0U; i < result; ++i) {
        if (existing[i].usUsagePage == 0x01U &&
            (existing[i].usUsage == 0x02U || existing[i].usUsage == 0x06U)) {
          (void)FreeLibrary(s->user);
          s->user = NULL;
          return STATUS_CONST(BUSY);
        }
      }
    }
    s->window = s->create(0, "STATIC", "Cosmeron Input", 0, 0, 0, 0, 0,
                          HWND_MESSAGE, NULL, GetModuleHandleA(NULL), NULL);
    if (s->window == NULL) {
      (void)FreeLibrary(s->user);
      s->user = NULL;
      return STATUS_CONST(NOT_AVAILABLE);
    }
    memset(devices, 0, sizeof(devices));
    devices[0].usUsagePage = 0x01U;
    devices[0].usUsage = 0x02U;
    devices[1].usUsagePage = 0x01U;
    devices[1].usUsage = 0x06U;
    devices[0].dwFlags = devices[1].dwFlags = RIDEV_INPUTSINK | RIDEV_DEVNOTIFY;
    devices[0].hwndTarget = devices[1].hwndTarget = s->window;
    if (!s->registerRaw(devices, 2U, (UINT)sizeof(devices[0]))) {
      (void)s->destroy(s->window);
      s->window = NULL;
      (void)FreeLibrary(s->user);
      s->user = NULL;
      return STATUS_CONST(NOT_AVAILABLE);
    }
  }
  s->xinput = LoadLibraryA("xinput1_4.dll");
  if (s->xinput == NULL) {
    s->xinput = LoadLibraryA("xinput1_3.dll");
  }
  if (s->xinput == NULL) {
    s->xinput = LoadLibraryA("xinput9_1_0.dll");
  }
  if (s->xinput != NULL) {
    COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->xinput, get, "XInputGetState");
    COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->xinput, set, "XInputSetState");
  }
  s->winmm = LoadLibraryA("winmm.dll");
  if (s->winmm != NULL) {
    COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->winmm, joyCount, "joyGetNumDevs");
    COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->winmm, joyCaps, "joyGetDevCapsA");
    COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD(s->winmm, joyState, "joyGetPosEx");
  }
  for (DWORD i = 0U; i < XUSER_MAX_COUNT; ++i) {
    s->timerCtx[i].backend = s;
    s->timerCtx[i].slot = i;
  }
  s->started = true;
  return STATUS_CONST(SUCCESS);
}

#undef COSMERON_MACRO_INTERNAL_INPUT_WIN_LOAD

static inline MODULE_ENUM(Input, Key) MODULE_IFUNC(Input, WindowsKey)(
    unsigned code) {
#define COSMERON_MACRO_INTERNAL_INPUT_WIN_KEY_EMIT(NAME, WIN_CODE)             \
  if ((WIN_CODE) != 0 && code == (unsigned)(WIN_CODE)) {                       \
    return MODULE_CONST(Input, Key, NAME);                                     \
  }
#define COSMERON_MACRO_INTERNAL_INPUT_WIN_KEY_CASE(ROW)                        \
  COSMERON_MACRO_INTERNAL_INPUT_WIN_KEY_EMIT(INPUT_KEY_GET(NAME, ROW),         \
                                             INPUT_KEY_GET(WINDOWS, ROW))
  INPUT_KEY_TABLE(COSMERON_MACRO_INTERNAL_INPUT_WIN_KEY_CASE)
#undef COSMERON_MACRO_INTERNAL_INPUT_WIN_KEY_CASE
#undef COSMERON_MACRO_INTERNAL_INPUT_WIN_KEY_EMIT
  return MODULE_CONST(Input, Key, UNKNOWN);
}

static inline MODULE_ENUM(Input, Key) MODULE_IFUNC(Input, WindowsPhysical)(
    unsigned scan) {
#define COSMERON_MACRO_INTERNAL_INPUT_WIN_PHYS_EMIT(NAME, SCAN_CODE)           \
  if ((SCAN_CODE) != 0U && scan == (unsigned)(SCAN_CODE)) {                    \
    return MODULE_CONST(Input, Key, NAME);                                     \
  }
#define COSMERON_MACRO_INTERNAL_INPUT_WIN_PHYS_CASE(ROW)                       \
  COSMERON_MACRO_INTERNAL_INPUT_WIN_PHYS_EMIT(                                 \
      INPUT_PHYSICAL_KEY_GET(NAME, ROW), INPUT_PHYSICAL_KEY_GET(SCAN, ROW))
  INPUT_PHYSICAL_KEY_TABLE(COSMERON_MACRO_INTERNAL_INPUT_WIN_PHYS_CASE)
#undef COSMERON_MACRO_INTERNAL_INPUT_WIN_PHYS_CASE
#undef COSMERON_MACRO_INTERNAL_INPUT_WIN_PHYS_EMIT
  return MODULE_CONST(Input, Key, UNKNOWN);
}

static inline uint32_t MODULE_IFUNC(Input, WindowsSource)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    MODULE_ITYPE(Input, WindowsBackend) *s, HANDLE device) {
  for (uint32_t i = 0U; i < sink->deviceCapacity; ++i) {
    if (s->sourceUsed[i] && s->sources[i] == device) {
      return i;
    }
  }
  for (uint32_t i = 0U; i < sink->deviceCapacity; ++i) {
    if (!s->sourceUsed[i]) {
      s->sourceUsed[i] = true;
      s->sources[i] = device;
      return i;
    }
  }
  if (sink->events != NULL) {
    ++sink->events->dropped;
  }
  return (uint32_t)sink->deviceCapacity;
}

static inline void MODULE_IFUNC(Input, WindowsGenericControllers)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    MODULE_ITYPE(Input, WindowsBackend) *s) {
  UINT count;
  if (!s->joyCount || !s->joyCaps || !s->joyState) {
    return;
  }
  count = s->joyCount();
  for (UINT i = 0U; i < count && i + XUSER_MAX_COUNT < sink->deviceCapacity;
       ++i) {
    size_t slot = i + XUSER_MAX_COUNT;
    MODULE_TYPE(Input, Controller) *ctrl = &sink->controllers[slot];
    JOYCAPSA *c = &s->joystickCaps[slot];
    JOYINFOEX j = {0};
    j.dwSize = (DWORD)sizeof(j);
    j.dwFlags = JOY_RETURNALL;
    if (s->joyState(i, &j) != JOYERR_NOERROR) {
      MODULE_IFUNC(Input, SinkDisconnectController)(sink, slot);
      continue;
    }
    if (!ctrl->connected) {
      if (s->joyCaps(i, c, (UINT)sizeof(*c)) != JOYERR_NOERROR) {
        continue;
      }
      ctrl = MODULE_IFUNC(Input, SinkConnectController)(sink, slot, c->szPname);
      if (ctrl == NULL) {
        continue;
      }
      ctrl->buttonCount = c->wNumButtons > 32U ? 32U : c->wNumButtons;
      ctrl->axisCount = 6U;
      ctrl->hatCount = (c->wCaps & JOYCAPS_HASPOV) != 0U ? 1U : 0U;
    }
    for (uint32_t b = 0U; b < ctrl->buttonCount; ++b) {
      MODULE_FUNC(Input, Controller, SetButton)(
          ctrl, b, (j.dwButtons & (1UL << b)) != 0UL, sink->unfocused,
          sink->events);
    }
    {
      DWORD values[6] = {j.dwXpos, j.dwYpos, j.dwZpos,
                         j.dwRpos, j.dwUpos, j.dwVpos};
      UINT minima[6] = {c->wXmin, c->wYmin, c->wZmin,
                        c->wRmin, c->wUmin, c->wVmin};
      UINT maxima[6] = {c->wXmax, c->wYmax, c->wZmax,
                        c->wRmax, c->wUmax, c->wVmax};
      unsigned flags[6] = {0U,           0U,           JOYCAPS_HASZ,
                           JOYCAPS_HASR, JOYCAPS_HASU, JOYCAPS_HASV};
      for (uint32_t b = 0U; b < ctrl->axisCount; ++b) {
        double span = (double)maxima[b] - minima[b];
        float v = (span > 0.0 && (flags[b] == 0U || (c->wCaps & flags[b]) != 0U))
                      ? (float)(2.0 * ((double)values[b] - minima[b]) / span -
                                1.0)
                      : 0.0f;
        MODULE_FUNC(Input, Controller, SetAxis)(
            ctrl, b, v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v), sink->unfocused,
            sink->events);
      }
    }
    if (ctrl->hatCount > 0U) {
      unsigned mask = 0U;
      if (j.dwPOV != JOY_POVCENTERED && j.dwPOV < 36000U) {
        unsigned sector = ((j.dwPOV + 2250U) / 4500U) % 8U;
        if (sector == 7U || sector <= 1U) {
          mask |= MODULE_CONST(Input, Hat, UP);
        }
        if (sector >= 1U && sector <= 3U) {
          mask |= MODULE_CONST(Input, Hat, RIGHT);
        }
        if (sector >= 3U && sector <= 5U) {
          mask |= MODULE_CONST(Input, Hat, DOWN);
        }
        if (sector >= 5U && sector <= 7U) {
          mask |= MODULE_CONST(Input, Hat, LEFT);
        }
      }
      MODULE_FUNC(Input, Controller, SetHat)(
          ctrl, 0U, (MODULE_ENUM(Input, Hat))mask, sink->unfocused,
          sink->events);
    }
    *sink->capabilities |= MODULE_CONST(Input, Capability, CONTROLLERS);
  }
}

static inline MODULE_ENUM(Input, BackendKind) MODULE_IFUNC(
    Input, Backend, Kind)(void) {
  return MODULE_CONST(Input, BackendKind, WINDOWS);
}

static inline void MODULE_IFUNC(Input, Backend, Destroy)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  (void)sink;
  if (backendState == NULL || *backendState == NULL) {
    return;
  }
  MODULE_ITYPE(Input, WindowsBackend) *s =
      (MODULE_ITYPE(Input, WindowsBackend) *)*backendState;
  MODULE_IFUNC(Input, WindowsCleanup)(s);
  (void)MODULE_CALL(Memory, Alloc, Free, (backendState));
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Update)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  if (*backendState == NULL) {
    OPSTATUS allocStatus = MODULE_CALL(
        Memory, Alloc, ZeroBytes,
        (backendState, sizeof(MODULE_ITYPE(Input, WindowsBackend))));
    if (allocStatus != STATUS_CONST(SUCCESS)) {
      return allocStatus;
    }
  }
  MODULE_ITYPE(Input, WindowsBackend) *s =
      (MODULE_ITYPE(Input, WindowsBackend) *)*backendState;
  POINT point;
  MSG msg;
  unsigned budget = 4096U;
  bool readFailed = false;
  OPSTATUS startStatus = MODULE_IFUNC(Input, WindowsStart)(sink, s);
  if (startStatus != STATUS_CONST(SUCCESS)) {
    return startStatus;
  }
  while (s->window != NULL && budget-- > 0U &&
         s->peek(&msg, s->window, 0U, 0U, PM_REMOVE)) {
    if (msg.message == WM_INPUT_DEVICE_CHANGE && msg.wParam == GIDC_REMOVAL) {
      for (uint32_t source = 0U; source < sink->deviceCapacity; ++source) {
        if (s->sourceUsed[source] && s->sources[source] == (HANDLE)msg.lParam) {
          MODULE_FUNC(Input, Keyboard, RemoveSource)(
              sink->keyboard, source, sink->unfocused, sink->events);
          MODULE_FUNC(Input, Mouse, RemoveSource)(
              sink->mouse, source, sink->unfocused, sink->events);
          s->sourceUsed[source] = false;
        }
      }
    }
    if (msg.message != WM_INPUT) {
      (void)s->defproc(msg.hwnd, msg.message, msg.wParam, msg.lParam);
      continue;
    }
    RAWINPUT r;
    UINT size = (UINT)sizeof(r);
    if (s->raw((HRAWINPUT)msg.lParam, RID_INPUT, &r, &size,
               (UINT)sizeof(RAWINPUTHEADER)) != (UINT)-1) {
      uint32_t source = MODULE_IFUNC(Input, WindowsSource)(sink, s,
                                                           r.header.hDevice);
      if (source >= sink->deviceCapacity) {
        (void)s->defproc(msg.hwnd, msg.message, msg.wParam, msg.lParam);
        continue;
      }
      if (r.header.dwType == RIM_TYPEKEYBOARD) {
        unsigned vk = r.data.keyboard.VKey;
        bool down = (r.data.keyboard.Flags & RI_KEY_BREAK) == 0;
        MODULE_ENUM(Input, Key) key;
        if (vk == VK_SHIFT) {
          vk = r.data.keyboard.MakeCode == 0x36U ? VK_RSHIFT : VK_LSHIFT;
        }
        if (vk == VK_CONTROL) {
          vk = (r.data.keyboard.Flags & RI_KEY_E0) != 0 ? VK_RCONTROL
                                                        : VK_LCONTROL;
        }
        if (vk == VK_MENU) {
          vk = (r.data.keyboard.Flags & RI_KEY_E0) != 0 ? VK_RMENU : VK_LMENU;
        }
        if (vk == VK_RETURN && (r.data.keyboard.Flags & RI_KEY_E0) != 0) {
          vk |= 0x100U;
        }
        key = MODULE_IFUNC(Input, WindowsKey)(vk);
        {
          unsigned scan =
              r.data.keyboard.MakeCode |
              ((r.data.keyboard.Flags & RI_KEY_E0) != 0 ? 0x100U : 0U) |
              ((r.data.keyboard.Flags & RI_KEY_E1) != 0 ? 0x200U : 0U);
          bool repeat =
              down && MODULE_IFUNC(Input, BitGet)(
                          sink->keyboard->sourceKeys[source], (size_t)key);
          MODULE_FUNC(Input, Keyboard, SetSourceKey)(
              sink->keyboard, source, key,
              MODULE_IFUNC(Input, WindowsPhysical)(scan), down, repeat,
              sink->unfocused, sink->events);
        }
      } else if (r.header.dwType == RIM_TYPEMOUSE) {
        USHORT f = r.data.mouse.usButtonFlags;
        const USHORT presses[5] = {
            RI_MOUSE_LEFT_BUTTON_DOWN, RI_MOUSE_RIGHT_BUTTON_DOWN,
            RI_MOUSE_MIDDLE_BUTTON_DOWN, RI_MOUSE_BUTTON_4_DOWN,
            RI_MOUSE_BUTTON_5_DOWN};
        const USHORT releases[5] = {
            RI_MOUSE_LEFT_BUTTON_UP, RI_MOUSE_RIGHT_BUTTON_UP,
            RI_MOUSE_MIDDLE_BUTTON_UP, RI_MOUSE_BUTTON_4_UP,
            RI_MOUSE_BUTTON_5_UP};
        for (unsigned b = 0U; b < MODULE_CONST(Input, MouseButton, COUNT);
             ++b) {
          if ((f & presses[b]) != 0U) {
            MODULE_FUNC(Input, Mouse, SetSourceButton)(
                sink->mouse, source, (MODULE_ENUM(Input, MouseButton))b, true,
                sink->unfocused, sink->events);
          }
          if ((f & releases[b]) != 0U) {
            MODULE_FUNC(Input, Mouse, SetSourceButton)(
                sink->mouse, source, (MODULE_ENUM(Input, MouseButton))b, false,
                sink->unfocused, sink->events);
          }
        }
        if ((r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0U) {
          MODULE_FUNC(Input, Mouse, AddDelta)(
              sink->mouse, (float)r.data.mouse.lLastX,
              (float)r.data.mouse.lLastY, sink->events);
        }
        if ((f & RI_MOUSE_WHEEL) != 0U) {
          MODULE_FUNC(Input, Mouse, AddScroll)(
              sink->mouse, 0.0f,
              (float)(SHORT)r.data.mouse.usButtonData / WHEEL_DELTA,
              sink->events);
        }
        if ((f & RI_MOUSE_HWHEEL) != 0U) {
          MODULE_FUNC(Input, Mouse, AddScroll)(
              sink->mouse,
              (float)(SHORT)r.data.mouse.usButtonData / WHEEL_DELTA, 0.0f,
              sink->events);
        }
      }
    } else {
      readFailed = true;
      if (sink->events != NULL) {
        ++sink->events->dropped;
      }
    }
    (void)s->defproc(msg.hwnd, msg.message, msg.wParam, msg.lParam);
  }
  if (s->window != NULL) {
    *sink->capabilities |= MODULE_CONST(Input, Capability, KEYBOARD) |
                           MODULE_CONST(Input, Capability, PHYSICAL_KEYS) |
                           MODULE_CONST(Input, Capability, LOGICAL_KEYS) |
                           MODULE_CONST(Input, Capability, MOUSE_BUTTONS) |
                           MODULE_CONST(Input, Capability, RAW_MOTION) |
                           MODULE_CONST(Input, Capability, SCROLL) |
                           MODULE_CONST(Input, Capability, PRECISE_SCROLL);
    if (s->cursor(&point)) {
      MODULE_FUNC(Input, Mouse, SetPosition)(sink->mouse, (float)point.x,
                                             (float)point.y);
      *sink->capabilities |= MODULE_CONST(Input, Capability, POINTER_POSITION);
    } else {
      readFailed = true;
    }
  }
  for (DWORD i = 0U; i < XUSER_MAX_COUNT && i < sink->deviceCapacity; ++i) {
    XINPUT_STATE native;
    MODULE_TYPE(Input, Controller) *ctrl = &sink->controllers[i];
    MODULE_TYPE(Input, Gamepad) *pad = &sink->gamepads[i];
    const WORD masks[MODULE_CONST(Input, GamepadButton, COUNT)] = {
        XINPUT_GAMEPAD_A,
        XINPUT_GAMEPAD_B,
        XINPUT_GAMEPAD_X,
        XINPUT_GAMEPAD_Y,
        XINPUT_GAMEPAD_LEFT_SHOULDER,
        XINPUT_GAMEPAD_RIGHT_SHOULDER,
        XINPUT_GAMEPAD_LEFT_THUMB,
        XINPUT_GAMEPAD_RIGHT_THUMB,
        XINPUT_GAMEPAD_BACK,
        XINPUT_GAMEPAD_START,
        0U,
        XINPUT_GAMEPAD_DPAD_UP,
        XINPUT_GAMEPAD_DPAD_DOWN,
        XINPUT_GAMEPAD_DPAD_LEFT,
        XINPUT_GAMEPAD_DPAD_RIGHT};
    if (!s->get || s->get(i, &native) != ERROR_SUCCESS) {
      MODULE_IFUNC(Input, WindowsCancelTimer)(s, i);
      MODULE_IFUNC(Input, SinkDisconnectController)(sink, i);
      continue;
    }
    *sink->capabilities |= MODULE_CONST(Input, Capability, CONTROLLERS);
    if (!ctrl->connected) {
      ctrl = MODULE_IFUNC(Input, SinkConnectController)(sink, i,
                                                        "XInput controller");
      if (ctrl == NULL) {
        return STATUS_CONST(OUT_OF_RANGE);
      }
      ctrl->buttonCount = MODULE_CONST(Input, GamepadButton, COUNT);
      ctrl->axisCount = MODULE_CONST(Input, GamepadAxis, COUNT);
      ctrl->hatCount = 1U;
      ctrl->rumble = s->set != NULL;
      pad->mapped = true;
      for (uint32_t b = 0U; b < ctrl->buttonCount; ++b) {
        pad->buttonMap[b] = (int32_t)b;
      }
      for (uint32_t b = 0U; b < ctrl->axisCount; ++b) {
        pad->axisMap[b] = (int32_t)b;
      }
    }
    for (uint32_t b = 0U; b < ctrl->buttonCount; ++b) {
      MODULE_FUNC(Input, Controller, SetButton)(
          ctrl, b, (native.Gamepad.wButtons & masks[b]) != 0U, sink->unfocused,
          sink->events);
    }
    {
      SHORT sticks[4] = {native.Gamepad.sThumbLX, native.Gamepad.sThumbLY,
                         native.Gamepad.sThumbRX, native.Gamepad.sThumbRY};
      for (uint32_t b = 0U; b < 4U; ++b) {
        MODULE_FUNC(Input, Controller, SetAxis)(
            ctrl, b, sticks[b] / (sticks[b] < 0 ? 32768.0f : 32767.0f),
            sink->unfocused, sink->events);
      }
      MODULE_FUNC(Input, Controller, SetAxis)(
          ctrl, MODULE_CONST(Input, GamepadAxis, LEFT_TRIGGER),
          native.Gamepad.bLeftTrigger / 255.0f * 2.0f - 1.0f, sink->unfocused,
          sink->events);
      MODULE_FUNC(Input, Controller, SetAxis)(
          ctrl, MODULE_CONST(Input, GamepadAxis, RIGHT_TRIGGER),
          native.Gamepad.bRightTrigger / 255.0f * 2.0f - 1.0f, sink->unfocused,
          sink->events);
    }
    {
      unsigned hat = 0U;
      if ((native.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_UP) != 0U) {
        hat |= MODULE_CONST(Input, Hat, UP);
      }
      if ((native.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN) != 0U) {
        hat |= MODULE_CONST(Input, Hat, DOWN);
      }
      if ((native.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT) != 0U) {
        hat |= MODULE_CONST(Input, Hat, LEFT);
      }
      if ((native.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) != 0U) {
        hat |= MODULE_CONST(Input, Hat, RIGHT);
      }
      MODULE_FUNC(Input, Controller, SetHat)(
          ctrl, 0U, (MODULE_ENUM(Input, Hat))hat, sink->unfocused,
          sink->events);
    }
  }
  MODULE_IFUNC(Input, WindowsGenericControllers)(sink, s);
  return readFailed ? STATUS_CONST(NOT_AVAILABLE) : STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Rumble)(
    MODULE_ITYPE(Input, BackendSink) *sink, void *backendState, size_t slot,
    float low, float high, uint32_t ms) {
  MODULE_ITYPE(Input, WindowsBackend) *s =
      (MODULE_ITYPE(Input, WindowsBackend) *)backendState;
  if (s == NULL || slot >= sink->deviceCapacity ||
      slot >= XUSER_MAX_COUNT || !s->set || !sink->controllers[slot].rumble) {
    return STATUS_CONST(NOT_SUPPORTED);
  }
  DWORD xslot = (DWORD)slot;
  XINPUT_VIBRATION v;
  MODULE_IFUNC(Input, WindowsCancelTimer)(s, xslot);
  v.wLeftMotorSpeed = ms > 0U ? (WORD)(low * UINT16_MAX) : 0U;
  v.wRightMotorSpeed = ms > 0U ? (WORD)(high * UINT16_MAX) : 0U;
  if (s->set(xslot, &v) != ERROR_SUCCESS) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  if (ms > 0U && (low > 0.0f || high > 0.0f) &&
      !CreateTimerQueueTimer(&s->timers[xslot], NULL,
                             MODULE_IFUNC(Input, WindowsStopTimer),
                             &s->timerCtx[xslot], ms, 0U, WT_EXECUTEONLYONCE)) {
    v.wLeftMotorSpeed = 0U;
    v.wRightMotorSpeed = 0U;
    (void)s->set(xslot, &v);
    return STATUS_CONST(GENERIC_ERROR);
  }
  return STATUS_CONST(SUCCESS);
}

/* EOF */
