#pragma once

#include "../Event/Event.h"

/* ========================================================================== */
/* Object Declaration: Input_TController                                      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Input,
    OBJECT(Controller,
        FIELDS(
            uint64_t id;
            bool connected;
            bool rumble;
            char name[MODULE_CONST(Input, Limit, NAME_CAPACITY)];
            uint32_t buttonCount;
            uint32_t axisCount;
            uint32_t hatCount;
            MODULE_ITYPE(Input, ButtonState)
                buttons[MODULE_CONST(Input, Limit, MAX_BUTTONS)];
            float axes[MODULE_CONST(Input, Limit, MAX_AXES)];
            MODULE_ENUM(Input, Hat)
                hats[MODULE_CONST(Input, Limit, MAX_HATS)];
            uint16_t vendor;
            uint16_t product;
            uint32_t lastPressed;
            bool hasLastPressed;
        ),

        EVENT_PROCEDURE(ButtonPressed, ((uint32_t, button))),
        EVENT_PROCEDURE(ButtonReleased, ((uint32_t, button))),
        EVENT_PROCEDURE(AxisChanged, ((uint32_t, axis), (float, value))),
        EVENT_PROCEDURE(HatChanged,
                        ((uint32_t, hat), (MODULE_ENUM(Input, Hat), value))),

        PROCEDURE(Reset, ()),
        PROCEDURE(BeginFrame, ()),
        OPERATION(Connect,
                  (uint64_t id, const char *name,
                   MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(Disconnect, (MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(SetButton,
                  (uint32_t index, bool down, bool unfocused,
                   MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(SetAxis,
                  (uint32_t index, float value, bool unfocused,
                   MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(SetHat,
                  (uint32_t index, MODULE_ENUM(Input, Hat) value,
                   bool unfocused, MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(ReleaseAll, (MODULE_TYPE(Input, EventQueue) *outEvents)),

        CONST_PREDICATE(IsConnected, ()),
        CONST_PREDICATE(HasRumble, ()),
        CONST_FUNCTION(uint64_t, Id, ()),
        CONST_OPERATION(Name,
                        (char *outBuffer, size_t capacity, size_t *outRequired)),
        CONST_FUNCTION(uint32_t, ButtonCount, ()),
        CONST_FUNCTION(uint32_t, AxisCount, ()),
        CONST_FUNCTION(uint32_t, HatCount, ()),
        CONST_PREDICATE(IsDown, (uint32_t button)),
        CONST_PREDICATE(IsPressed, (uint32_t button)),
        CONST_PREDICATE(IsReleased, (uint32_t button)),
        CONST_FUNCTION(float, Axis, (uint32_t axis)),
        CONST_FUNCTION(MODULE_ENUM(Input, Hat), Hat, (uint32_t hat)),
        CONST_FUNCTION(uint16_t, Vendor, ()),
        CONST_FUNCTION(uint16_t, Product, ()),
        CONST_PREDICATE(LastPressed, (uint32_t *outButton))
    )
));

#include "Impl/Controller.impl"

/* EOF */
