#pragma once

#include "Controller.h"

/* ========================================================================== */
/* Gamepad X-Macro Tables (Row-Tuple Pattern)                                 */
/* ========================================================================== */

#define INPUT_GAMEPAD_BUTTON_TABLE(FN)                                         \
  FN((SOUTH))                                                                  \
  FN((EAST))                                                                   \
  FN((WEST))                                                                   \
  FN((NORTH))                                                                  \
  FN((LEFT_SHOULDER))                                                          \
  FN((RIGHT_SHOULDER))                                                         \
  FN((LEFT_STICK))                                                             \
  FN((RIGHT_STICK))                                                            \
  FN((BACK))                                                                   \
  FN((START))                                                                  \
  FN((GUIDE))                                                                  \
  FN((UP))                                                                     \
  FN((DOWN))                                                                   \
  FN((LEFT))                                                                   \
  FN((RIGHT))                                                                  \
  FN((COUNT))

#define INPUT_GAMEPAD_AXIS_TABLE(FN)                                           \
  FN((LEFT_X))                                                                 \
  FN((LEFT_Y))                                                                 \
  FN((RIGHT_X))                                                                \
  FN((RIGHT_Y))                                                                \
  FN((LEFT_TRIGGER))                                                           \
  FN((RIGHT_TRIGGER))                                                          \
  FN((COUNT))

/* ========================================================================== */
/* Enums & Object Declaration: Input_TGamepad                                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Input,
    ENUM_EX(GamepadButton, INPUT_GAMEPAD_BUTTON_TABLE, QUALIFIED_NAME),
    ENUM_EX(GamepadAxis, INPUT_GAMEPAD_AXIS_TABLE, QUALIFIED_NAME),

    OBJECT(Gamepad,
        FIELDS(
            bool mapped;
            bool customMapping;
            bool standardProvided;
            float deadzone;
            int32_t buttonMap[MODULE_CONST(Input, GamepadButton, COUNT)];
            int32_t axisMap[MODULE_CONST(Input, GamepadAxis, COUNT)];
            float axisScale[MODULE_CONST(Input, GamepadAxis, COUNT)];
            float axisOffset[MODULE_CONST(Input, GamepadAxis, COUNT)];
            bool customButtons[MODULE_CONST(Input, GamepadButton, COUNT)];
            bool customAxes[MODULE_CONST(Input, GamepadAxis, COUNT)];
            MODULE_ITYPE(Input, ButtonState)
                standardButtons[MODULE_CONST(Input, GamepadButton, COUNT)];
            float standardAxes[MODULE_CONST(Input, GamepadAxis, COUNT)];
            MODULE_ENUM(Input, GamepadButton) lastPressed;
            bool hasLastPressed;
        ),

        EVENT_PROCEDURE(ButtonPressed,
                        ((MODULE_ENUM(Input, GamepadButton), button))),
        EVENT_PROCEDURE(ButtonReleased,
                        ((MODULE_ENUM(Input, GamepadButton), button))),
        EVENT_PROCEDURE(AxisChanged,
                        ((MODULE_ENUM(Input, GamepadAxis), axis),
                         (float, value))),

        PROCEDURE(Reset, ()),
        PROCEDURE(BeginFrame, ()),
        OPERATION(SetDeadzone, (float deadzone)),
        CONST_FUNCTION(float, Deadzone, ()),
        CONST_PREDICATE(IsMapped, ()),
        CONST_PREDICATE(IsDown,
                        (const MODULE_TYPE(Input, Controller) *controller,
                         MODULE_ENUM(Input, GamepadButton) button,
                         bool unfocused)),
        CONST_PREDICATE(IsPressed,
                        (const MODULE_TYPE(Input, Controller) *controller,
                         MODULE_ENUM(Input, GamepadButton) button,
                         bool unfocused)),
        CONST_PREDICATE(IsReleased,
                        (const MODULE_TYPE(Input, Controller) *controller,
                         MODULE_ENUM(Input, GamepadButton) button,
                         bool unfocused)),
        CONST_FUNCTION(float, Axis,
                       (const MODULE_TYPE(Input, Controller) *controller,
                        MODULE_ENUM(Input, GamepadAxis) axis, bool unfocused)),
        OPERATION(MapButton,
                  (const MODULE_TYPE(Input, Controller) *controller,
                   MODULE_ENUM(Input, GamepadButton) button, int32_t index)),
        OPERATION(MapAxis,
                  (const MODULE_TYPE(Input, Controller) *controller,
                   MODULE_ENUM(Input, GamepadAxis) axis, int32_t index,
                   float scale, float offset)),
        PROCEDURE(ClearMapping, ()),
        PROCEDURE(SetStandardButton,
                  (MODULE_ENUM(Input, GamepadButton) button, bool down)),
        PROCEDURE(SetStandardAxis,
                  (MODULE_ENUM(Input, GamepadAxis) axis, float value)),
        PROCEDURE(Sync,
                  (const MODULE_TYPE(Input, Controller) *controller,
                   bool unfocused)),
        CONST_PREDICATE(LastPressed,
                        (MODULE_ENUM(Input, GamepadButton) *outButton))
    )
));

#include "Impl/Gamepad.impl"

/* EOF */
