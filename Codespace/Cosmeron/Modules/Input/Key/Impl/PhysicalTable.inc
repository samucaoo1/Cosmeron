#pragma once

/* ========================================================================== */
/* Physical Key ABI Table (Row-Tuple Pattern)                                 */
/* Columns: (NAME, WIN_SCAN, MAC_CODE, X11_KEYSYM, WEB_DOM_CODE)              */
/* ========================================================================== */

#define INPUT_PHYSICAL_KEY_COL_NAME(NAME, SCAN, MAC, XNAME, DOM) NAME
#define INPUT_PHYSICAL_KEY_COL_SCAN(NAME, SCAN, MAC, XNAME, DOM) SCAN
#define INPUT_PHYSICAL_KEY_COL_MAC(NAME, SCAN, MAC, XNAME, DOM) MAC
#define INPUT_PHYSICAL_KEY_COL_XNAME(NAME, SCAN, MAC, XNAME, DOM) XNAME
#define INPUT_PHYSICAL_KEY_COL_DOM(NAME, SCAN, MAC, XNAME, DOM) DOM
#define INPUT_PHYSICAL_KEY_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(INPUT_PHYSICAL_KEY_COL_, FIELD) ROW

#define INPUT_PHYSICAL_KEY_TABLE(FN)                                           \
  FN((UNKNOWN, 0, -1, "", ""))                                                 \
  FN((A, 30, 0, "a", "KeyA"))                                                  \
  FN((B, 48, 11, "b", "KeyB"))                                                 \
  FN((C, 46, 8, "c", "KeyC"))                                                  \
  FN((D, 32, 2, "d", "KeyD"))                                                  \
  FN((E, 18, 14, "e", "KeyE"))                                                 \
  FN((F, 33, 3, "f", "KeyF"))                                                  \
  FN((G, 34, 5, "g", "KeyG"))                                                  \
  FN((H, 35, 4, "h", "KeyH"))                                                  \
  FN((I, 23, 34, "i", "KeyI"))                                                 \
  FN((J, 36, 38, "j", "KeyJ"))                                                 \
  FN((K, 37, 40, "k", "KeyK"))                                                 \
  FN((L, 38, 37, "l", "KeyL"))                                                 \
  FN((M, 50, 46, "m", "KeyM"))                                                 \
  FN((N, 49, 45, "n", "KeyN"))                                                 \
  FN((O, 24, 31, "o", "KeyO"))                                                 \
  FN((P, 25, 35, "p", "KeyP"))                                                 \
  FN((Q, 16, 12, "q", "KeyQ"))                                                 \
  FN((R, 19, 15, "r", "KeyR"))                                                 \
  FN((S, 31, 1, "s", "KeyS"))                                                  \
  FN((T, 20, 17, "t", "KeyT"))                                                 \
  FN((U, 22, 32, "u", "KeyU"))                                                 \
  FN((V, 47, 9, "v", "KeyV"))                                                  \
  FN((W, 17, 13, "w", "KeyW"))                                                 \
  FN((X, 45, 7, "x", "KeyX"))                                                  \
  FN((Y, 21, 16, "y", "KeyY"))                                                 \
  FN((Z, 44, 6, "z", "KeyZ"))                                                  \
  FN((DIGIT_0, 11, 29, "0", "Digit0"))                                         \
  FN((DIGIT_1, 2, 18, "1", "Digit1"))                                          \
  FN((DIGIT_2, 3, 19, "2", "Digit2"))                                          \
  FN((DIGIT_3, 4, 20, "3", "Digit3"))                                          \
  FN((DIGIT_4, 5, 21, "4", "Digit4"))                                          \
  FN((DIGIT_5, 6, 23, "5", "Digit5"))                                          \
  FN((DIGIT_6, 7, 22, "6", "Digit6"))                                          \
  FN((DIGIT_7, 8, 26, "7", "Digit7"))                                          \
  FN((DIGIT_8, 9, 28, "8", "Digit8"))                                          \
  FN((DIGIT_9, 10, 25, "9", "Digit9"))                                         \
  FN((ESCAPE, 1, 53, "Escape", "Escape"))                                      \
  FN((SPACE, 57, 49, "space", "Space"))                                        \
  FN((ENTER, 28, 36, "Return", "Enter"))                                       \
  FN((TAB, 15, 48, "Tab", "Tab"))                                              \
  FN((BACKSPACE, 14, 51, "BackSpace", "Backspace"))                            \
  FN((DELETE, 339, 117, "Delete", "Delete"))                                   \
  FN((INSERT, 338, 114, "Insert", "Insert"))                                   \
  FN((HOME, 327, 115, "Home", "Home"))                                         \
  FN((END, 335, 119, "End", "End"))                                            \
  FN((PAGE_UP, 329, 116, "Prior", "PageUp"))                                   \
  FN((PAGE_DOWN, 337, 121, "Next", "PageDown"))                                \
  FN((UP, 328, 126, "Up", "ArrowUp"))                                          \
  FN((DOWN, 336, 125, "Down", "ArrowDown"))                                    \
  FN((LEFT, 331, 123, "Left", "ArrowLeft"))                                    \
  FN((RIGHT, 333, 124, "Right", "ArrowRight"))                                 \
  FN((LEFT_SHIFT, 42, 56, "Shift_L", "ShiftLeft"))                             \
  FN((RIGHT_SHIFT, 54, 60, "Shift_R", "ShiftRight"))                           \
  FN((LEFT_CONTROL, 29, 59, "Control_L", "ControlLeft"))                       \
  FN((RIGHT_CONTROL, 285, 62, "Control_R", "ControlRight"))                    \
  FN((LEFT_ALT, 56, 58, "Alt_L", "AltLeft"))                                   \
  FN((RIGHT_ALT, 312, 61, "Alt_R", "AltRight"))                                \
  FN((LEFT_SUPER, 347, 55, "Super_L", "MetaLeft"))                             \
  FN((RIGHT_SUPER, 348, 54, "Super_R", "MetaRight"))                           \
  FN((CAPS_LOCK, 58, 57, "Caps_Lock", "CapsLock"))                             \
  FN((NUM_LOCK, 69, 71, "Num_Lock", "NumLock"))                                \
  FN((SCROLL_LOCK, 70, -1, "Scroll_Lock", "ScrollLock"))                       \
  FN((PAUSE, 581, -1, "Pause", "Pause"))                                       \
  FN((PRINT_SCREEN, 311, -1, "Print", "PrintScreen"))                          \
  FN((MINUS, 12, 27, "minus", "Minus"))                                        \
  FN((EQUAL, 13, 24, "equal", "Equal"))                                        \
  FN((LEFT_BRACKET, 26, 33, "bracketleft", "BracketLeft"))                     \
  FN((RIGHT_BRACKET, 27, 30, "bracketright", "BracketRight"))                  \
  FN((BACKSLASH, 43, 42, "backslash", "Backslash"))                            \
  FN((SEMICOLON, 39, 41, "semicolon", "Semicolon"))                            \
  FN((APOSTROPHE, 40, 39, "apostrophe", "Quote"))                              \
  FN((GRAVE, 41, 50, "grave", "Backquote"))                                    \
  FN((COMMA, 51, 43, "comma", "Comma"))                                        \
  FN((PERIOD, 52, 47, "period", "Period"))                                     \
  FN((SLASH, 53, 44, "slash", "Slash"))                                        \
  FN((F1, 59, 122, "F1", "F1"))                                                \
  FN((F2, 60, 120, "F2", "F2"))                                                \
  FN((F3, 61, 99, "F3", "F3"))                                                 \
  FN((F4, 62, 118, "F4", "F4"))                                                \
  FN((F5, 63, 96, "F5", "F5"))                                                 \
  FN((F6, 64, 97, "F6", "F6"))                                                 \
  FN((F7, 65, 98, "F7", "F7"))                                                 \
  FN((F8, 66, 100, "F8", "F8"))                                                \
  FN((F9, 67, 101, "F9", "F9"))                                                \
  FN((F10, 68, 109, "F10", "F10"))                                             \
  FN((F11, 87, 103, "F11", "F11"))                                             \
  FN((F12, 88, 111, "F12", "F12"))                                             \
  FN((KEYPAD_0, 82, 82, "KP_0", "Numpad0"))                                    \
  FN((KEYPAD_1, 79, 83, "KP_1", "Numpad1"))                                    \
  FN((KEYPAD_2, 80, 84, "KP_2", "Numpad2"))                                    \
  FN((KEYPAD_3, 81, 85, "KP_3", "Numpad3"))                                    \
  FN((KEYPAD_4, 75, 86, "KP_4", "Numpad4"))                                    \
  FN((KEYPAD_5, 76, 87, "KP_5", "Numpad5"))                                    \
  FN((KEYPAD_6, 77, 88, "KP_6", "Numpad6"))                                    \
  FN((KEYPAD_7, 71, 89, "KP_7", "Numpad7"))                                    \
  FN((KEYPAD_8, 72, 91, "KP_8", "Numpad8"))                                    \
  FN((KEYPAD_9, 73, 92, "KP_9", "Numpad9"))                                    \
  FN((KEYPAD_ENTER, 284, 76, "KP_Enter", "NumpadEnter"))                       \
  FN((KEYPAD_ADD, 78, 69, "KP_Add", "NumpadAdd"))                              \
  FN((KEYPAD_SUBTRACT, 74, 78, "KP_Subtract", "NumpadSubtract"))               \
  FN((KEYPAD_MULTIPLY, 55, 67, "KP_Multiply", "NumpadMultiply"))               \
  FN((KEYPAD_DIVIDE, 309, 75, "KP_Divide", "NumpadDivide"))                    \
  FN((KEYPAD_DECIMAL, 83, 65, "KP_Decimal", "NumpadDecimal"))                  \
  FN((KEYPAD_EQUAL, 0, 81, "KP_Equal", "NumpadEqual"))                         \
  FN((MENU, 349, 110, "Menu", "ContextMenu"))                                  \
  FN((INTERNATIONAL_1, 115, 94, "", "IntlRo"))                                 \
  FN((INTERNATIONAL_2, 112, 104, "", "KanaMode"))                              \
  FN((INTERNATIONAL_3, 125, 93, "", "IntlYen"))                                \
  FN((INTERNATIONAL_4, 121, -1, "", "Convert"))                                \
  FN((INTERNATIONAL_5, 123, -1, "", "NonConvert"))                             \
  FN((NON_US_BACKSLASH, 86, 10, "", "IntlBackslash"))

/* EOF */
