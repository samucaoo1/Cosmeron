#pragma once

/* ========================================================================== */
/* Logical Key X-Macro Table (Row-Tuple Pattern)                              */
/* ========================================================================== */

#define INPUT_KEY_COL_NAME(NAME, LINUX_CODE, WINDOWS_CODE) NAME
#define INPUT_KEY_COL_LINUX(NAME, LINUX_CODE, WINDOWS_CODE) LINUX_CODE
#define INPUT_KEY_COL_WINDOWS(NAME, LINUX_CODE, WINDOWS_CODE) WINDOWS_CODE
#define INPUT_KEY_GET(FIELD, ROW) PP_OP_CAT2(INPUT_KEY_COL_, FIELD) ROW

#define INPUT_KEY_TABLE(FN)                                                    \
  FN((UNKNOWN, 0, 0))                                                          \
  FN((A, KEY_A, 'A'))                                                          \
  FN((B, KEY_B, 'B'))                                                          \
  FN((C, KEY_C, 'C'))                                                          \
  FN((D, KEY_D, 'D'))                                                          \
  FN((E, KEY_E, 'E'))                                                          \
  FN((F, KEY_F, 'F'))                                                          \
  FN((G, KEY_G, 'G'))                                                          \
  FN((H, KEY_H, 'H'))                                                          \
  FN((I, KEY_I, 'I'))                                                          \
  FN((J, KEY_J, 'J'))                                                          \
  FN((K, KEY_K, 'K'))                                                          \
  FN((L, KEY_L, 'L'))                                                          \
  FN((M, KEY_M, 'M'))                                                          \
  FN((N, KEY_N, 'N'))                                                          \
  FN((O, KEY_O, 'O'))                                                          \
  FN((P, KEY_P, 'P'))                                                          \
  FN((Q, KEY_Q, 'Q'))                                                          \
  FN((R, KEY_R, 'R'))                                                          \
  FN((S, KEY_S, 'S'))                                                          \
  FN((T, KEY_T, 'T'))                                                          \
  FN((U, KEY_U, 'U'))                                                          \
  FN((V, KEY_V, 'V'))                                                          \
  FN((W, KEY_W, 'W'))                                                          \
  FN((X, KEY_X, 'X'))                                                          \
  FN((Y, KEY_Y, 'Y'))                                                          \
  FN((Z, KEY_Z, 'Z'))                                                          \
  FN((DIGIT_0, KEY_0, '0'))                                                    \
  FN((DIGIT_1, KEY_1, '1'))                                                    \
  FN((DIGIT_2, KEY_2, '2'))                                                    \
  FN((DIGIT_3, KEY_3, '3'))                                                    \
  FN((DIGIT_4, KEY_4, '4'))                                                    \
  FN((DIGIT_5, KEY_5, '5'))                                                    \
  FN((DIGIT_6, KEY_6, '6'))                                                    \
  FN((DIGIT_7, KEY_7, '7'))                                                    \
  FN((DIGIT_8, KEY_8, '8'))                                                    \
  FN((DIGIT_9, KEY_9, '9'))                                                    \
  FN((ESCAPE, KEY_ESC, VK_ESCAPE))                                             \
  FN((SPACE, KEY_SPACE, VK_SPACE))                                             \
  FN((ENTER, KEY_ENTER, VK_RETURN))                                            \
  FN((TAB, KEY_TAB, VK_TAB))                                                   \
  FN((BACKSPACE, KEY_BACKSPACE, VK_BACK))                                      \
  FN((DELETE, KEY_DELETE, VK_DELETE))                                          \
  FN((INSERT, KEY_INSERT, VK_INSERT))                                          \
  FN((HOME, KEY_HOME, VK_HOME))                                                \
  FN((END, KEY_END, VK_END))                                                   \
  FN((PAGE_UP, KEY_PAGEUP, VK_PRIOR))                                          \
  FN((PAGE_DOWN, KEY_PAGEDOWN, VK_NEXT))                                       \
  FN((UP, KEY_UP, VK_UP))                                                      \
  FN((DOWN, KEY_DOWN, VK_DOWN))                                                \
  FN((LEFT, KEY_LEFT, VK_LEFT))                                                \
  FN((RIGHT, KEY_RIGHT, VK_RIGHT))                                             \
  FN((LEFT_SHIFT, KEY_LEFTSHIFT, VK_LSHIFT))                                   \
  FN((RIGHT_SHIFT, KEY_RIGHTSHIFT, VK_RSHIFT))                                 \
  FN((LEFT_CONTROL, KEY_LEFTCTRL, VK_LCONTROL))                                \
  FN((RIGHT_CONTROL, KEY_RIGHTCTRL, VK_RCONTROL))                              \
  FN((LEFT_ALT, KEY_LEFTALT, VK_LMENU))                                        \
  FN((RIGHT_ALT, KEY_RIGHTALT, VK_RMENU))                                      \
  FN((LEFT_SUPER, KEY_LEFTMETA, VK_LWIN))                                      \
  FN((RIGHT_SUPER, KEY_RIGHTMETA, VK_RWIN))                                    \
  FN((CAPS_LOCK, KEY_CAPSLOCK, VK_CAPITAL))                                    \
  FN((NUM_LOCK, KEY_NUMLOCK, VK_NUMLOCK))                                      \
  FN((SCROLL_LOCK, KEY_SCROLLLOCK, VK_SCROLL))                                 \
  FN((PAUSE, KEY_PAUSE, VK_PAUSE))                                             \
  FN((PRINT_SCREEN, KEY_SYSRQ, VK_SNAPSHOT))                                   \
  FN((MINUS, KEY_MINUS, VK_OEM_MINUS))                                         \
  FN((EQUAL, KEY_EQUAL, VK_OEM_PLUS))                                          \
  FN((LEFT_BRACKET, KEY_LEFTBRACE, VK_OEM_4))                                  \
  FN((RIGHT_BRACKET, KEY_RIGHTBRACE, VK_OEM_6))                                \
  FN((BACKSLASH, KEY_BACKSLASH, VK_OEM_5))                                     \
  FN((SEMICOLON, KEY_SEMICOLON, VK_OEM_1))                                     \
  FN((APOSTROPHE, KEY_APOSTROPHE, VK_OEM_7))                                   \
  FN((GRAVE, KEY_GRAVE, VK_OEM_3))                                             \
  FN((COMMA, KEY_COMMA, VK_OEM_COMMA))                                         \
  FN((PERIOD, KEY_DOT, VK_OEM_PERIOD))                                         \
  FN((SLASH, KEY_SLASH, VK_OEM_2))                                             \
  FN((F1, KEY_F1, VK_F1))                                                      \
  FN((F2, KEY_F2, VK_F2))                                                      \
  FN((F3, KEY_F3, VK_F3))                                                      \
  FN((F4, KEY_F4, VK_F4))                                                      \
  FN((F5, KEY_F5, VK_F5))                                                      \
  FN((F6, KEY_F6, VK_F6))                                                      \
  FN((F7, KEY_F7, VK_F7))                                                      \
  FN((F8, KEY_F8, VK_F8))                                                      \
  FN((F9, KEY_F9, VK_F9))                                                      \
  FN((F10, KEY_F10, VK_F10))                                                   \
  FN((F11, KEY_F11, VK_F11))                                                   \
  FN((F12, KEY_F12, VK_F12))                                                   \
  FN((KEYPAD_0, KEY_KP0, VK_NUMPAD0))                                          \
  FN((KEYPAD_1, KEY_KP1, VK_NUMPAD1))                                          \
  FN((KEYPAD_2, KEY_KP2, VK_NUMPAD2))                                          \
  FN((KEYPAD_3, KEY_KP3, VK_NUMPAD3))                                          \
  FN((KEYPAD_4, KEY_KP4, VK_NUMPAD4))                                          \
  FN((KEYPAD_5, KEY_KP5, VK_NUMPAD5))                                          \
  FN((KEYPAD_6, KEY_KP6, VK_NUMPAD6))                                          \
  FN((KEYPAD_7, KEY_KP7, VK_NUMPAD7))                                          \
  FN((KEYPAD_8, KEY_KP8, VK_NUMPAD8))                                          \
  FN((KEYPAD_9, KEY_KP9, VK_NUMPAD9))                                          \
  FN((KEYPAD_ENTER, KEY_KPENTER, (VK_RETURN | 0x100)))                         \
  FN((KEYPAD_ADD, KEY_KPPLUS, VK_ADD))                                         \
  FN((KEYPAD_SUBTRACT, KEY_KPMINUS, VK_SUBTRACT))                              \
  FN((KEYPAD_MULTIPLY, KEY_KPASTERISK, VK_MULTIPLY))                           \
  FN((KEYPAD_DIVIDE, KEY_KPSLASH, VK_DIVIDE))                                  \
  FN((KEYPAD_DECIMAL, KEY_KPDOT, VK_DECIMAL))                                  \
  FN((KEYPAD_EQUAL, KEY_KPEQUAL, 0))                                           \
  FN((MENU, KEY_COMPOSE, VK_APPS))                                             \
  FN((INTERNATIONAL_1, KEY_RO, 0))                                             \
  FN((INTERNATIONAL_2, KEY_KATAKANAHIRAGANA, 0))                               \
  FN((INTERNATIONAL_3, KEY_YEN, 0))                                            \
  FN((INTERNATIONAL_4, KEY_HENKAN, VK_CONVERT))                                \
  FN((INTERNATIONAL_5, KEY_MUHENKAN, VK_NONCONVERT))                           \
  FN((NON_US_BACKSLASH, KEY_102ND, VK_OEM_102))

#define INPUT_KEY_ENUM_TABLE(FN)                                               \
  INPUT_KEY_TABLE(FN)                                                          \
  FN((COUNT, 0, 0))

/* EOF */
