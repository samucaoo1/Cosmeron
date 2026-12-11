#pragma once

#include "../Device/Keyboard.h"
#include "../Device/Mouse.h"
#include "../Device/Gamepad.h"

/* ========================================================================== */
/* Action X-Macro Tables (Row-Tuple Pattern)                                  */
/* ========================================================================== */

#define INPUT_BINDING_SOURCE_TABLE(FN)                                         \
  FN((NONE))                                                                   \
  FN((KEY))                                                                    \
  FN((MOUSE_BUTTON))                                                           \
  FN((GAMEPAD_BUTTON))                                                         \
  FN((GAMEPAD_AXIS))

/* ========================================================================== */
/* Enums, POD Structs & ActionMap Object                                      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Input,
    ENUM_EX(BindingSource, INPUT_BINDING_SOURCE_TABLE, QUALIFIED_NAME),

    STRUCT(ActionBinding,
        FIELDS(
            MODULE_ENUM(Input, BindingSource) source;
            union {
                MODULE_ENUM(Input, Key) key;
                MODULE_ENUM(Input, MouseButton) mouseButton;
                MODULE_ENUM(Input, GamepadButton) gamepadButton;
            } target;
        )
    ),

    STRUCT(AxisBinding,
        FIELDS(
            MODULE_ENUM(Input, BindingSource) source;
            MODULE_ENUM(Input, Key) negativeKey;
            MODULE_ENUM(Input, Key) positiveKey;
            MODULE_ENUM(Input, GamepadAxis) gamepadAxis;
            float scale;
        )
    ),

    ISTRUCT(ActionSlot,
        FIELDS(
            MODULE_TYPE(Input, ActionBinding)
                bindings[MODULE_CONST(Input, Limit, ACTION_BINDINGS)];
            size_t count;
        )
    ),

    ISTRUCT(AxisSlot,
        FIELDS(
            MODULE_TYPE(Input, AxisBinding)
                bindings[MODULE_CONST(Input, Limit, ACTION_BINDINGS)];
            size_t count;
        )
    ),

    OBJECT(ActionMap,
        FIELDS(
            MODULE_ITYPE(Input, ActionSlot)
                actions[MODULE_CONST(Input, Limit, ACTION_CAPACITY)];
            MODULE_ITYPE(Input, AxisSlot)
                axes[MODULE_CONST(Input, Limit, ACTION_CAPACITY)];
        ),

        PROCEDURE(Reset, ()),
        OPERATION(BindKey, (uint32_t actionId, MODULE_ENUM(Input, Key) key)),
        OPERATION(BindMouseButton,
                  (uint32_t actionId, MODULE_ENUM(Input, MouseButton) button)),
        OPERATION(BindGamepadButton,
                  (uint32_t actionId,
                   MODULE_ENUM(Input, GamepadButton) button)),
        OPERATION(ClearAction, (uint32_t actionId)),
        OPERATION(BindAxisKeys,
                  (uint32_t axisId, MODULE_ENUM(Input, Key) negativeKey,
                   MODULE_ENUM(Input, Key) positiveKey, float scale)),
        OPERATION(BindAxisGamepad,
                  (uint32_t axisId, MODULE_ENUM(Input, GamepadAxis) axis,
                   float scale)),
        OPERATION(ClearAxis, (uint32_t axisId)),

        CONST_PREDICATE(IsDown,
                        (uint32_t actionId,
                         const MODULE_TYPE(Input, Keyboard) *keyboard,
                         const MODULE_TYPE(Input, Mouse) *mouse,
                         const MODULE_TYPE(Input, Controller) *controller,
                         const MODULE_TYPE(Input, Gamepad) *gamepad)),
        CONST_PREDICATE(IsPressed,
                        (uint32_t actionId,
                         const MODULE_TYPE(Input, Keyboard) *keyboard,
                         const MODULE_TYPE(Input, Mouse) *mouse,
                         const MODULE_TYPE(Input, Controller) *controller,
                         const MODULE_TYPE(Input, Gamepad) *gamepad)),
        CONST_PREDICATE(IsReleased,
                        (uint32_t actionId,
                         const MODULE_TYPE(Input, Keyboard) *keyboard,
                         const MODULE_TYPE(Input, Mouse) *mouse,
                         const MODULE_TYPE(Input, Controller) *controller,
                         const MODULE_TYPE(Input, Gamepad) *gamepad)),
        CONST_FUNCTION(float, Axis,
                       (uint32_t axisId,
                        const MODULE_TYPE(Input, Keyboard) *keyboard,
                        const MODULE_TYPE(Input, Controller) *controller,
                        const MODULE_TYPE(Input, Gamepad) *gamepad))
    )
));

#include "Impl/Action.impl"

/* EOF */
