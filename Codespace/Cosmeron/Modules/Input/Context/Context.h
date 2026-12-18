#pragma once

#include "../Backend/Backend.h"

/* ========================================================================== */
/* Context Storage & Object Declaration: Input_TContext                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Input,
    ISTRUCT(ContextStorage,
        FIELDS(
            MODULE_TYPE(Input, EventQueue) events;
            MODULE_TYPE(Input, Keyboard) keyboard;
            MODULE_TYPE(Input, Mouse) mouse;
            MODULE_TYPE(Input, Controller)
                controllers[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)];
            MODULE_TYPE(Input, Gamepad)
                gamepads[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)];
            MODULE_ENUM(Input, CaptureMode) captureMode;
            uint32_t capabilities;
            bool updated;
            bool unfocused;
            uint64_t nextControllerId;
        )
    ),

    OBJECT(Context,
        FIELDS(
            MODULE_ITYPE(Input, ContextStorage) *storage;
            void *backend;
            bool initialized;
        ),

        OPERATION(Create, (MODULE_ENUM(Input, CaptureMode) mode)),
        PROCEDURE(Destroy, ()),
        OPERATION(Update, ()),
        OPERATION(Dispatch, ()),
        OPERATION(Submit, (const MODULE_TYPE(Input, Event) *event)),
        PREDICATE(Poll, (MODULE_TYPE(Input, Event) *outEvent)),
        OPERATION(SetCaptureMode, (MODULE_ENUM(Input, CaptureMode) mode)),
        CONST_FUNCTION(uint32_t, Capabilities, ()),
        CONST_FUNCTION(MODULE_ENUM(Input, CaptureMode), CaptureMode, ()),
        CONST_FUNCTION(MODULE_ENUM(Input, BackendKind), BackendKind, ()),
        CONST_PREDICATE(IsInitialized, ()),

        FUNCTION(MODULE_TYPE(Input, EventQueue) *, Events, ()),
        FUNCTION(MODULE_TYPE(Input, Keyboard) *, Keyboard, ()),
        FUNCTION(MODULE_TYPE(Input, Mouse) *, Mouse, ()),
        CONST_OPERATION(EnumerateControllers,
                        (uint64_t *outIds, size_t capacity, size_t *outCount)),
        FUNCTION(MODULE_TYPE(Input, Controller) *, FindController,
                 (uint64_t id)),
        FUNCTION(MODULE_TYPE(Input, Gamepad) *, FindGamepad, (uint64_t id)),
        OPERATION(Rumble,
                  (uint64_t controllerId, float lowFrequency,
                   float highFrequency, uint32_t durationMs)),
        OPERATION(StopRumble, (uint64_t controllerId))
    )
));

#include "Impl/Context.impl"

/* EOF */
