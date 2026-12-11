#pragma once

#include "../Event/Event.h"

/* ========================================================================== */
/* Object Declaration: Input_TKeyboard                                        */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Input,
    OBJECT(Keyboard,
        FIELDS(
            MODULE_ITYPE(Input, ButtonState)
                keys[MODULE_CONST(Input, Key, COUNT)];
            MODULE_ITYPE(Input, ButtonState)
                physical[MODULE_CONST(Input, Key, COUNT)];
            uint8_t sourceKeys[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)]
                              [(MODULE_CONST(Input, Key, COUNT) + 7U) / 8U];
            uint8_t sourcePhysical[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)]
                                  [(MODULE_CONST(Input, Key, COUNT) + 7U) / 8U];
            MODULE_ENUM(Input, Key) lastPressed;
        ),

        EVENT_PROCEDURE(KeyPressed,
                        ((MODULE_ENUM(Input, Key), key),
                         (MODULE_ENUM(Input, Key), physicalKey),
                         (bool, repeat))),
        EVENT_PROCEDURE(KeyReleased,
                        ((MODULE_ENUM(Input, Key), key),
                         (MODULE_ENUM(Input, Key), physicalKey))),

        PROCEDURE(Reset, ()),
        PROCEDURE(BeginFrame, ()),
        PROCEDURE(SetKey,
                  (MODULE_ENUM(Input, Key) key, bool down, bool repeat,
                   uint32_t source, MODULE_ENUM(Input, Key) physicalKey,
                   MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(SetPhysical,
                  (MODULE_ENUM(Input, Key) key, bool down, bool repeat)),
        PROCEDURE(SetSourceKey,
                  (uint32_t source, MODULE_ENUM(Input, Key) key,
                   MODULE_ENUM(Input, Key) physicalKey, bool down, bool repeat,
                   bool unfocused, MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(RemoveSource,
                  (uint32_t source, bool unfocused,
                   MODULE_TYPE(Input, EventQueue) *outEvents)),
        PROCEDURE(ReleaseAll, (MODULE_TYPE(Input, EventQueue) *outEvents)),

        CONST_PREDICATE(IsDown, (MODULE_ENUM(Input, Key) key)),
        CONST_PREDICATE(IsPressed, (MODULE_ENUM(Input, Key) key)),
        CONST_PREDICATE(IsReleased, (MODULE_ENUM(Input, Key) key)),
        CONST_PREDICATE(IsRepeated, (MODULE_ENUM(Input, Key) key)),
        CONST_FUNCTION(uint32_t, Modifiers, ()),
        CONST_PREDICATE(IsPhysicalDown, (MODULE_ENUM(Input, Key) key)),
        CONST_PREDICATE(IsPhysicalPressed, (MODULE_ENUM(Input, Key) key)),
        CONST_PREDICATE(IsPhysicalReleased, (MODULE_ENUM(Input, Key) key)),
        CONST_FUNCTION(MODULE_ENUM(Input, Key), LastPressed, ())
    )
));

#include "Impl/Keyboard.impl"

/* EOF */
