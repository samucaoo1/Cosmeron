#pragma once

#include "../Event/Event.h"

/* ========================================================================== */
/* Object Declaration: Input_TMouse                                           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Input,
    OBJECT(Mouse,
        FIELDS(
            MODULE_ITYPE(Input, ButtonState)
                buttons[MODULE_CONST(Input, MouseButton, COUNT)];
            bool sourceButtons[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)]
                              [MODULE_CONST(Input, MouseButton, COUNT)];
            float x;
            float y;
            float dx;
            float dy;
            float sx;
            float sy;
            MODULE_ENUM(Input, MouseButton) lastPressed;
            bool hasLastPressed;
        ),

        EVENT_PROCEDURE(ButtonPressed,
                        ((MODULE_ENUM(Input, MouseButton), button))),
        EVENT_PROCEDURE(ButtonReleased,
                        ((MODULE_ENUM(Input, MouseButton), button))),
        EVENT_PROCEDURE(Moved, ((float, dx), (float, dy))),
        EVENT_PROCEDURE(Scrolled, ((float, sx), (float, sy))),

        PROCEDURE(Reset, ()),
        PROCEDURE(BeginFrame, ()),
        PROCEDURE(SetButton,
                  (MODULE_ENUM(Input, MouseButton) button, bool down,
                   MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(SetSourceButton,
                  (uint32_t source, MODULE_ENUM(Input, MouseButton) button,
                   bool down, bool unfocused,
                   MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(SetPosition, (float x, float y)),
        PROCEDURE(AddDelta,
                  (float dx, float dy,
                   MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(AddScroll,
                  (float sx, float sy,
                   MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(RemoveSource,
                  (uint32_t source, bool unfocused,
                   MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(ReleaseAll, (MODULE_TYPE(Input, EventQueue) *outEvents)),

        CONST_PREDICATE(IsDown, (MODULE_ENUM(Input, MouseButton) button)),
        CONST_PREDICATE(IsPressed, (MODULE_ENUM(Input, MouseButton) button)),
        CONST_PREDICATE(IsReleased, (MODULE_ENUM(Input, MouseButton) button)),
        CONST_PROCEDURE(Position, (float *outX, float *outY)),
        CONST_PROCEDURE(Delta, (float *outX, float *outY)),
        CONST_PROCEDURE(Scroll, (float *outX, float *outY)),
        CONST_PREDICATE(LastPressed,
                        (MODULE_ENUM(Input, MouseButton) *outButton))
    )
));

#include "Impl/Mouse.impl"

/* EOF */
