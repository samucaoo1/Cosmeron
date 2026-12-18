#pragma once

#if OS_WINDOWS

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <wchar.h>

#define COSMERON_MACRO_INTERNAL_WINDOW_WIN_FUNCTIONS(X)                       \
  X(HWND, CreateWindowExW,                                                     \
    (DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU,          \
     HINSTANCE, LPVOID))                                                       \
  X(ATOM, RegisterClassW, (const WNDCLASSW *))                                 \
  X(BOOL, UnregisterClassW, (LPCWSTR, HINSTANCE))                              \
  X(LRESULT, DefWindowProcW, (HWND, UINT, WPARAM, LPARAM))                     \
  X(BOOL, DestroyWindow, (HWND))                                               \
  X(LONG_PTR, SetWindowLongPtrW, (HWND, int, LONG_PTR))                        \
  X(LONG_PTR, GetWindowLongPtrW, (HWND, int))                                  \
  X(BOOL, PeekMessageW, (LPMSG, HWND, UINT, UINT, UINT))                       \
  X(BOOL, TranslateMessage, (const MSG *))                                     \
  X(LRESULT, DispatchMessageW, (const MSG *))                                  \
  X(BOOL, GetClientRect, (HWND, LPRECT))                                       \
  X(BOOL, AdjustWindowRect, (LPRECT, DWORD, BOOL))                             \
  X(HDC, GetDC, (HWND))                                                        \
  X(int, ReleaseDC, (HWND, HDC))                                               \
  X(SHORT, GetKeyState, (int))                                                 \
  X(HWND, SetCapture, (HWND))                                                  \
  X(BOOL, ReleaseCapture, (void))

typedef struct MODULE_ITYPE(Graphics, WinState) {
  HMODULE user;
  HMODULE gdi;
  HWND window;
  HINSTANCE instance;
  wchar_t className[64];
  MODULE_TYPE(Graphics, WindowEvent)
      events[MODULE_CONST(Graphics, WindowLimit, EVENT_CAPACITY)];
  size_t head;
  size_t count;
  bool overflow;
  uint16_t highSurrogate;
#define COSMERON_MACRO_INTERNAL_WINDOW_WIN_FIELD(RET, NAME, ARGS)              \
  RET(WINAPI *NAME) ARGS;
  COSMERON_MACRO_INTERNAL_WINDOW_WIN_FUNCTIONS(
      COSMERON_MACRO_INTERNAL_WINDOW_WIN_FIELD)
#undef COSMERON_MACRO_INTERNAL_WINDOW_WIN_FIELD
  int(WINAPI *StretchDIBits)(HDC, int, int, int, int, int, int, int, int,
                             const void *, const BITMAPINFO *, UINT, DWORD);
} MODULE_ITYPE(Graphics, WinState);

static inline uint32_t MODULE_IFUNC(Graphics, Window, WinModifiers)(
    MODULE_ITYPE(Graphics, WinState) *s) {
  uint32_t m = 0U;
  if (s->GetKeyState(VK_SHIFT) & 0x8000) {
    m |= MODULE_CONST(Input, Modifier, SHIFT);
  }
  if (s->GetKeyState(VK_CONTROL) & 0x8000) {
    m |= MODULE_CONST(Input, Modifier, CONTROL);
  }
  if (s->GetKeyState(VK_MENU) & 0x8000) {
    m |= MODULE_CONST(Input, Modifier, ALT);
  }
  if ((s->GetKeyState(VK_LWIN) | s->GetKeyState(VK_RWIN)) & 0x8000) {
    m |= MODULE_CONST(Input, Modifier, SUPER);
  }
  return m;
}

static inline MODULE_ENUM(Input, Key)
MODULE_IFUNC(Graphics, Window, WinKey)(WPARAM key) {
  if (key >= 'A' && key <= 'Z') {
    return (MODULE_ENUM(Input, Key))(MODULE_NS(Input, Key, A) + (key - 'A'));
  }
  if (key >= '0' && key <= '9') {
    return (MODULE_ENUM(Input, Key))(MODULE_NS(Input, Key, DIGIT_0) +
                                     (key - '0'));
  }
  if (key >= VK_F1 && key <= VK_F12) {
    return (MODULE_ENUM(Input, Key))(MODULE_NS(Input, Key, F1) +
                                     (key - VK_F1));
  }
  switch (key) {
    case VK_RETURN: return MODULE_NS(Input, Key, ENTER);
    case VK_TAB: return MODULE_NS(Input, Key, TAB);
    case VK_ESCAPE: return MODULE_NS(Input, Key, ESCAPE);
    case VK_SPACE: return MODULE_NS(Input, Key, SPACE);
    case VK_BACK: return MODULE_NS(Input, Key, BACKSPACE);
    case VK_DELETE: return MODULE_NS(Input, Key, DELETE);
    case VK_LEFT: return MODULE_NS(Input, Key, LEFT);
    case VK_RIGHT: return MODULE_NS(Input, Key, RIGHT);
    case VK_UP: return MODULE_NS(Input, Key, UP);
    case VK_DOWN: return MODULE_NS(Input, Key, DOWN);
    case VK_HOME: return MODULE_NS(Input, Key, HOME);
    case VK_END: return MODULE_NS(Input, Key, END);
    case VK_PRIOR: return MODULE_NS(Input, Key, PAGE_UP);
    case VK_NEXT: return MODULE_NS(Input, Key, PAGE_DOWN);
    default: return MODULE_NS(Input, Key, UNKNOWN);
  }
}

static inline void MODULE_IFUNC(Graphics, Window, WinPush)(
    MODULE_ITYPE(Graphics, WinState) *s,
    MODULE_TYPE(Graphics, WindowEvent) e) {
  size_t cap = (size_t)MODULE_CONST(Graphics, WindowLimit, EVENT_CAPACITY);
  if (s->count == cap) {
    s->overflow = true;
    return;
  }
  s->events[(s->head + s->count++) % cap] = e;
}

static LRESULT CALLBACK MODULE_IFUNC(Graphics, Window, WinProc)(
    HWND hwnd, UINT message, WPARAM wp, LPARAM lp) {
  MODULE_ITYPE(Graphics, WinState) *s = NULL;
  MODULE_TYPE(Graphics, WindowEvent) e = {0};
  LONG_PTR(WINAPI *get)(HWND, int) = NULL;
  LRESULT(WINAPI *def)(HWND, UINT, WPARAM, LPARAM) = NULL;
  FARPROC symbol = GetProcAddress(GetModuleHandleW(L"user32.dll"),
                                  PP_OP_STRING(GetWindowLongPtrW));
  memcpy(&get, &symbol, sizeof(get));
  if (get) {
    s = (MODULE_ITYPE(Graphics, WinState) *)(uintptr_t)get(hwnd, GWLP_USERDATA);
  }
  if (message == WM_NCCREATE) {
    s = (MODULE_ITYPE(Graphics, WinState) *)((CREATESTRUCTW *)lp)->lpCreateParams;
    s->SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)(uintptr_t)s);
    return TRUE;
  }
  if (!s) {
    symbol = GetProcAddress(GetModuleHandleW(L"user32.dll"), "DefWindowProcW");
    memcpy(&def, &symbol, sizeof(def));
    return def ? def(hwnd, message, wp, lp) : 0;
  }
  e.input.modifiers = MODULE_IFUNC(Graphics, Window, WinModifiers)(s);
  switch (message) {
    case WM_CLOSE:
      e.type = MODULE_CONST(Graphics, WindowEventType, CLOSE);
      MODULE_IFUNC(Graphics, Window, WinPush)(s, e);
      return 0;
    case WM_SIZE:
      if (LOWORD(lp) && HIWORD(lp)) {
        e.type = MODULE_CONST(Graphics, WindowEventType, RESIZE);
        e.size.x = LOWORD(lp);
        e.size.y = HIWORD(lp);
        MODULE_IFUNC(Graphics, Window, WinPush)(s, e);
      }
      return 0;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.type = (message == WM_SETFOCUS)
                         ? MODULE_NS(Input, EventType, FOCUS_GAINED)
                         : MODULE_NS(Input, EventType, FOCUS_LOST);
      if (message == WM_KILLFOCUS) {
        s->highSurrogate = 0U;
      }
      MODULE_IFUNC(Graphics, Window, WinPush)(s, e);
      return 0;
    case WM_MOUSEMOVE:
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.type = MODULE_NS(Input, EventType, MOUSE_POSITION);
      e.input.data.motion.x = (float)(short)LOWORD(lp);
      e.input.data.motion.y = (float)(short)HIWORD(lp);
      MODULE_IFUNC(Graphics, Window, WinPush)(s, e);
      return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.type = MODULE_NS(Input, EventType, MOUSE_POSITION);
      e.input.data.motion.x = (float)(short)LOWORD(lp);
      e.input.data.motion.y = (float)(short)HIWORD(lp);
      MODULE_IFUNC(Graphics, Window, WinPush)(s, e);
      memset(&e, 0, sizeof(e));
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.modifiers = MODULE_IFUNC(Graphics, Window, WinModifiers)(s);
      e.input.type =
          (message == WM_LBUTTONDOWN || message == WM_RBUTTONDOWN ||
           message == WM_MBUTTONDOWN)
              ? MODULE_NS(Input, EventType, MOUSE_BUTTON_PRESS)
              : MODULE_NS(Input, EventType, MOUSE_BUTTON_RELEASE);
      e.input.data.mouseButton =
          (message == WM_LBUTTONDOWN || message == WM_LBUTTONUP)
              ? MODULE_NS(Input, MouseButton, LEFT)
          : (message == WM_RBUTTONDOWN || message == WM_RBUTTONUP)
              ? MODULE_NS(Input, MouseButton, RIGHT)
              : MODULE_NS(Input, MouseButton, MIDDLE);
      if (message == WM_LBUTTONDOWN) {
        s->SetCapture(hwnd);
      }
      if (message == WM_LBUTTONUP) {
        s->ReleaseCapture();
      }
      MODULE_IFUNC(Graphics, Window, WinPush)(s, e);
      return 0;
    case WM_MOUSEWHEEL:
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.type = MODULE_NS(Input, EventType, MOUSE_SCROLL);
      e.input.data.motion.y = (float)(short)HIWORD(wp) / WHEEL_DELTA;
      MODULE_IFUNC(Graphics, Window, WinPush)(s, e);
      return 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYUP:
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.type = (message == WM_KEYUP || message == WM_SYSKEYUP)
                         ? MODULE_NS(Input, EventType, KEY_RELEASE)
                         : ((lp & ((LPARAM)1 << 30))
                                ? MODULE_NS(Input, EventType, KEY_REPEAT)
                                : MODULE_NS(Input, EventType, KEY_PRESS));
      e.input.data.key = MODULE_IFUNC(Graphics, Window, WinKey)(wp);
      MODULE_IFUNC(Graphics, Window, WinPush)(s, e);
      return (message == WM_SYSKEYDOWN || message == WM_SYSKEYUP)
                 ? s->DefWindowProcW(hwnd, message, wp, lp)
                 : 0;
    case WM_CHAR: {
      uint32_t cp = (uint32_t)wp;
      size_t bytes = 0U;
      if (cp >= 0xD800U && cp <= 0xDBFFU) {
        s->highSurrogate = (uint16_t)cp;
        return 0;
      }
      if (cp >= 0xDC00U && cp <= 0xDFFFU) {
        if (!s->highSurrogate) {
          return 0;
        }
        cp = 0x10000U + (((uint32_t)s->highSurrogate - 0xD800U) << 10U) +
             (cp - 0xDC00U);
      }
      s->highSurrogate = 0U;
      if (cp == '\r') {
        cp = '\n';
      }
      if (cp < 32U && cp != '\n') {
        return 0;
      }
      if ((e.input.modifiers & MODULE_CONST(Input, Modifier, CONTROL)) &&
          !(e.input.modifiers & MODULE_CONST(Input, Modifier, ALT))) {
        return 0;
      }
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.type = MODULE_NS(Input, EventType, TEXT_INPUT);
      if (MODULE_FUNC(Text, UTF8, Encode)(
              (MODULE_TYPE(Text, Char32))cp,
              (unsigned char *)e.input.data.text.utf8,
              sizeof(e.input.data.text.utf8) - 1U,
              &bytes) == STATUS_CONST(SUCCESS)) {
        e.input.data.text.length = bytes;
        e.input.data.text.utf8[bytes] = '\0';
        MODULE_IFUNC(Graphics, Window, WinPush)(s, e);
      }
      return 0;
    }
    default:
      return s->DefWindowProcW(hwnd, message, wp, lp);
  }
}

static inline void MODULE_IFUNC(Graphics, Window, WinRelease)(
    MODULE_ITYPE(Graphics, WinState) *s) {
  void *ptr;
  if (!s) {
    return;
  }
  if (s->window) {
    s->DestroyWindow(s->window);
  }
  if (s->className[0] && s->UnregisterClassW) {
    s->UnregisterClassW(s->className, s->instance);
  }
  if (s->gdi) {
    FreeLibrary(s->gdi);
  }
  if (s->user) {
    FreeLibrary(s->user);
  }
  ptr = (void *)s;
  MODULE_FUNC(Memory, Alloc, Free)(&ptr);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WinOpen)(
    MODULE_TYPE(Graphics, Window) *w, const char *title,
    MODULE_TYPED(Tuple, Dual, UInt32) size) {
  MODULE_ITYPE(Graphics, WinState) *s;
  void *memory = NULL;
  OPSTATUS status;
  WNDCLASSW cls = {0};
  RECT rect = {0};
  wchar_t *wide;
  int count;
  status = MODULE_FUNC(Memory, Alloc, Bytes)(&memory, sizeof(*s));
  if (status != STATUS_CONST(SUCCESS)) {
    return status;
  }
  s = (MODULE_ITYPE(Graphics, WinState) *)memory;
  memset(s, 0, sizeof(*s));
  s->user = LoadLibraryW(L"user32.dll");
  s->gdi = LoadLibraryW(L"gdi32.dll");
  if (!s->user || !s->gdi) {
    MODULE_IFUNC(Graphics, Window, WinRelease)(s);
    return STATUS_CONST(NOT_AVAILABLE);
  }
#define COSMERON_MACRO_INTERNAL_WINDOW_WIN_LOAD(RET, NAME, ARGS)               \
  do {                                                                         \
    FARPROC symbol = GetProcAddress(s->user, PP_OP_STRING(NAME));              \
    if (!symbol || sizeof(symbol) != sizeof(s->NAME)) {                        \
      MODULE_IFUNC(Graphics, Window, WinRelease)(s);                           \
      return STATUS_CONST(NOT_AVAILABLE);                                      \
    }                                                                          \
    memcpy(&s->NAME, &symbol, sizeof(symbol));                                 \
  } while (0);
  COSMERON_MACRO_INTERNAL_WINDOW_WIN_FUNCTIONS(
      COSMERON_MACRO_INTERNAL_WINDOW_WIN_LOAD)
#undef COSMERON_MACRO_INTERNAL_WINDOW_WIN_LOAD
  {
    FARPROC symbol = GetProcAddress(s->gdi, "StretchDIBits");
    memcpy(&s->StretchDIBits, &symbol, sizeof(symbol));
  }
  if (!s->StretchDIBits) {
    MODULE_IFUNC(Graphics, Window, WinRelease)(s);
    return STATUS_CONST(NOT_AVAILABLE);
  }
  s->instance = GetModuleHandleW(NULL);
  swprintf(s->className, 64, L"Cosmeron_%llx",
           (unsigned long long)(uintptr_t)s);
  cls.lpfnWndProc = MODULE_IFUNC(Graphics, Window, WinProc);
  cls.hInstance = s->instance;
  cls.lpszClassName = s->className;
  if (!s->RegisterClassW(&cls)) {
    MODULE_IFUNC(Graphics, Window, WinRelease)(s);
    return STATUS_CONST(GENERIC_ERROR);
  }
  count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, title, -1, NULL, 0);
  if (count <= 0) {
    MODULE_IFUNC(Graphics, Window, WinRelease)(s);
    return STATUS_CONST(INVALID_SEQUENCE);
  }
  memory = NULL;
  status = MODULE_FUNC(Memory, Alloc, Bytes)(
      &memory, (size_t)count * sizeof(wchar_t));
  if (status != STATUS_CONST(SUCCESS)) {
    MODULE_IFUNC(Graphics, Window, WinRelease)(s);
    return status;
  }
  wide = (wchar_t *)memory;
  MultiByteToWideChar(CP_UTF8, 0, title, -1, wide, count);
  rect.right = (LONG)size.x;
  rect.bottom = (LONG)size.y;
  s->AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
  s->window = s->CreateWindowExW(
      0, s->className, wide, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT,
      CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top, NULL, NULL,
      s->instance, s);
  MODULE_FUNC(Memory, Alloc, Free)(&memory);
  if (!s->window) {
    MODULE_IFUNC(Graphics, Window, WinRelease)(s);
    return STATUS_CONST(GENERIC_ERROR);
  }
  w->native = s;
  w->backend = MODULE_CONST(Graphics, WindowBackend, WINDOWS);
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WinPoll)(
    MODULE_TYPE(Graphics, Window) *w,
    MODULE_TYPE(Graphics, WindowEvent) *out) {
  MODULE_ITYPE(Graphics, WinState) *s =
      (MODULE_ITYPE(Graphics, WinState) *)w->native;
  size_t cap = (size_t)MODULE_CONST(Graphics, WindowLimit, EVENT_CAPACITY);
  MSG message;
  while (!s->count && s->PeekMessageW(&message, s->window, 0, 0, PM_REMOVE)) {
    s->TranslateMessage(&message);
    s->DispatchMessageW(&message);
  }
  if (s->overflow) {
    s->overflow = false;
    return STATUS_CONST(INSUFFICIENT_SPACE);
  }
  if (!s->count) {
    return STATUS_CONST(WOULD_BLOCK);
  }
  *out = s->events[s->head];
  s->head = (s->head + 1U) % cap;
  --s->count;
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WinPresent)(
    MODULE_TYPE(Graphics, Window) *w,
    const MODULE_TYPE(Graphics, Canvas) *canvas) {
  MODULE_ITYPE(Graphics, WinState) *s =
      (MODULE_ITYPE(Graphics, WinState) *)w->native;
  BITMAPINFO info = {0};
  HDC dc;
  void *memory = NULL;
  const uint32_t *pixels = canvas->pixels;
  OPSTATUS status;
  int result;
  if (canvas->stride != (size_t)canvas->size.x) {
    size_t count = (size_t)canvas->size.x * (size_t)canvas->size.y;
    status = MODULE_FUNC(Memory, Alloc, Bytes)(
        &memory, count * sizeof(uint32_t));
    if (status != STATUS_CONST(SUCCESS)) {
      return status;
    }
    for (uint32_t y = 0U; y < canvas->size.y; ++y) {
      memcpy((uint32_t *)memory + (size_t)y * (size_t)canvas->size.x,
             pixels + (size_t)y * canvas->stride,
             (size_t)canvas->size.x * sizeof(uint32_t));
    }
    pixels = (const uint32_t *)memory;
  }
  info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  info.bmiHeader.biWidth = (LONG)canvas->size.x;
  info.bmiHeader.biHeight = -(LONG)canvas->size.y;
  info.bmiHeader.biPlanes = 1;
  info.bmiHeader.biBitCount = 32;
  info.bmiHeader.biCompression = BI_RGB;
  dc = s->GetDC(s->window);
  if (!dc) {
    if (memory) {
      MODULE_FUNC(Memory, Alloc, Free)(&memory);
    }
    return STATUS_CONST(GENERIC_ERROR);
  }
  result = s->StretchDIBits(dc, 0, 0, (int)canvas->size.x, (int)canvas->size.y,
                            0, 0, (int)canvas->size.x, (int)canvas->size.y,
                            pixels, &info, DIB_RGB_COLORS, SRCCOPY);
  s->ReleaseDC(s->window, dc);
  if (memory) {
    MODULE_FUNC(Memory, Alloc, Free)(&memory);
  }
  return (result == 0 || result == (int)GDI_ERROR) ? STATUS_CONST(GENERIC_ERROR)
                                                   : STATUS_CONST(SUCCESS);
}

static inline void MODULE_IFUNC(Graphics, Window, WinClose)(
    MODULE_TYPE(Graphics, Window) *w) {
  MODULE_IFUNC(Graphics, Window, WinRelease)(
      (MODULE_ITYPE(Graphics, WinState) *)w->native);
}

#define COSMERON_MACRO_INTERNAL_WINDOW_HAS_WINDOWS 1

#endif /* OS_WINDOWS */
