#pragma once

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"

#if OS_WINDOWS && defined(DELETE)
#undef DELETE
#endif

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(INPUT_DISABLE_FUNCTION_TABLE) &&                                   \
    !defined(COSMERON_DISABLE_FT_Input)
#define COSMERON_DISABLE_FT_Input 1
#endif

#if defined(INPUT_EVENT_QUEUE_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Input_EventQueue)
#define COSMERON_DISABLE_FT_Input_EventQueue 1
#endif
#if defined(INPUT_KEYBOARD_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Input_Keyboard)
#define COSMERON_DISABLE_FT_Input_Keyboard 1
#endif
#if defined(INPUT_MOUSE_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_Input_Mouse)
#define COSMERON_DISABLE_FT_Input_Mouse 1
#endif
#if defined(INPUT_CONTROLLER_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Input_Controller)
#define COSMERON_DISABLE_FT_Input_Controller 1
#endif
#if defined(INPUT_GAMEPAD_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Input_Gamepad)
#define COSMERON_DISABLE_FT_Input_Gamepad 1
#endif
#if defined(INPUT_ACTION_MAP_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Input_ActionMap)
#define COSMERON_DISABLE_FT_Input_ActionMap 1
#endif
#if defined(INPUT_CONTEXT_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Input_Context)
#define COSMERON_DISABLE_FT_Input_Context 1
#endif

/* ========================================================================== */
/* Configurable Capacities                                                    */
/* ========================================================================== */

#ifndef INPUT_EVENT_CAPACITY
#define INPUT_EVENT_CAPACITY 256U
#endif
#ifndef INPUT_DEVICE_CAPACITY
#define INPUT_DEVICE_CAPACITY 32U
#endif
#ifndef INPUT_ACTION_CAPACITY
#define INPUT_ACTION_CAPACITY 64U
#endif
#ifndef INPUT_ACTION_BINDINGS_PER_SLOT
#define INPUT_ACTION_BINDINGS_PER_SLOT 4U
#endif

_Static_assert(INPUT_EVENT_CAPACITY > 0U,
               "INPUT_EVENT_CAPACITY must be positive");
_Static_assert(INPUT_DEVICE_CAPACITY > 0U,
               "INPUT_DEVICE_CAPACITY must be positive");
_Static_assert(INPUT_ACTION_CAPACITY > 0U,
               "INPUT_ACTION_CAPACITY must be positive");
_Static_assert(INPUT_ACTION_BINDINGS_PER_SLOT > 0U,
               "INPUT_ACTION_BINDINGS_PER_SLOT must be positive");

/* ========================================================================== */
/* Shared Limits & Internal Primitives                                        */
/* ========================================================================== */

#define INPUT_LIMIT_COL_NAME(NAME, VALUE) NAME
#define INPUT_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define INPUT_LIMIT_GET(FIELD, ROW) PP_OP_CAT2(INPUT_LIMIT_COL_, FIELD) ROW

#define INPUT_LIMIT_TABLE(FN)                                                  \
  FN((EVENT_CAPACITY, INPUT_EVENT_CAPACITY))                                   \
  FN((DEVICE_CAPACITY, INPUT_DEVICE_CAPACITY))                                 \
  FN((MAX_BUTTONS, 128U))                                                      \
  FN((MAX_AXES, 64U))                                                          \
  FN((MAX_HATS, 4U))                                                           \
  FN((NAME_CAPACITY, 128U))                                                    \
  FN((TEXT_CAPACITY, 64U))                                                     \
  FN((ACTION_CAPACITY, INPUT_ACTION_CAPACITY))                                 \
  FN((ACTION_BINDINGS, INPUT_ACTION_BINDINGS_PER_SLOT))

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Input,
    ENUM_EX(Limit, INPUT_LIMIT_TABLE, QUALIFIED),

    ISTRUCT(ButtonState,
        FIELDS(
            bool down;
            bool pressed;
            bool released;
            bool repeated;
        )
    )
));

static inline bool MODULE_IFUNC(Input, BitGet)(const uint8_t *bits,
                                               size_t index) {
  return (bits[index / 8U] & (uint8_t)(1U << (index % 8U))) != 0U;
}

static inline void MODULE_IFUNC(Input, BitSet)(uint8_t *bits, size_t index,
                                               bool value) {
  uint8_t mask = (uint8_t)(1U << (index % 8U));
  if (value) {
    bits[index / 8U] |= mask;
  } else {
    bits[index / 8U] &= (uint8_t)~mask;
  }
}

static inline void MODULE_IFUNC(Input, ButtonTransition)(
    MODULE_ITYPE(Input, ButtonState) *button, bool down) {
  if (button->down == down) {
    return;
  }
  button->down = down;
  if (down) {
    button->pressed = true;
  } else {
    button->released = true;
  }
}

static inline void MODULE_IFUNC(Input, ButtonClearFrame)(
    MODULE_ITYPE(Input, ButtonState) *button) {
  button->pressed = false;
  button->released = false;
  button->repeated = false;
}

/* EOF */
