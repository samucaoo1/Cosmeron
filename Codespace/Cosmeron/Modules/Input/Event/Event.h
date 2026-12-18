#pragma once

#include "../Key/Key.h"
#include "../../Text/Unicode/UTF8.h"

/* ========================================================================== */
/* Event X-Macro Tables (Row-Tuple Pattern)                                   */
/* ========================================================================== */

#define INPUT_MOUSE_BUTTON_TABLE(FN)                                           \
  FN((LEFT))                                                                   \
  FN((RIGHT))                                                                  \
  FN((MIDDLE))                                                                 \
  FN((SIDE))                                                                   \
  FN((EXTRA))                                                                  \
  FN((COUNT))

#define INPUT_HAT_COL_NAME(NAME, VALUE) NAME
#define INPUT_HAT_COL_VALUE(NAME, VALUE) VALUE
#define INPUT_HAT_GET(FIELD, ROW) PP_OP_CAT2(INPUT_HAT_COL_, FIELD) ROW

#define INPUT_HAT_TABLE(FN)                                                    \
  FN((CENTERED, 0U))                                                           \
  FN((UP, (1U << 0)))                                                          \
  FN((DOWN, (1U << 1)))                                                        \
  FN((LEFT, (1U << 2)))                                                        \
  FN((RIGHT, (1U << 3)))

#define INPUT_EVENT_TYPE_TABLE(FN)                                             \
  FN((KEY_PRESS))                                                              \
  FN((KEY_RELEASE))                                                            \
  FN((KEY_REPEAT))                                                             \
  FN((MOUSE_BUTTON_PRESS))                                                     \
  FN((MOUSE_BUTTON_RELEASE))                                                   \
  FN((MOUSE_MOVE))                                                             \
  FN((MOUSE_SCROLL))                                                           \
  FN((CONTROLLER_BUTTON_PRESS))                                                \
  FN((CONTROLLER_BUTTON_RELEASE))                                              \
  FN((CONTROLLER_AXIS))                                                        \
  FN((CONTROLLER_HAT))                                                         \
  FN((DEVICE_CONNECTED))                                                       \
  FN((DEVICE_DISCONNECTED))                                                    \
  FN((DEVICE_RESET))                                                           \
  FN((MOUSE_POSITION))                                                         \
  FN((FOCUS_GAINED))                                                           \
  FN((FOCUS_LOST))                                                             \
  FN((SOURCE_REMOVED))                                                         \
  FN((TEXT_INPUT))                                                             \
  FN((TEXT_COMPOSITION))

/* ========================================================================== */
/* Enums, Pure POD Structs & EventQueue Object                                */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Input,
    ENUM_EX(MouseButton, INPUT_MOUSE_BUTTON_TABLE, QUALIFIED_NAME),
    ENUM_EX(Hat, INPUT_HAT_TABLE, QUALIFIED),
    ENUM_EX(EventType, INPUT_EVENT_TYPE_TABLE, QUALIFIED_NAME),

    STRUCT(Vector2,
        FIELDS(
            float x;
            float y;
        )
    ),

    STRUCT(TextPayload,
        FIELDS(
            char utf8[MODULE_CONST(Input, Limit, TEXT_CAPACITY)];
            size_t length;
            size_t caret;
            size_t selection;
        )
    ),

    STRUCT(AxisPayload,
        FIELDS(
            uint32_t index;
            float value;
        )
    ),

    STRUCT(HatPayload,
        FIELDS(
            uint32_t index;
            MODULE_ENUM(Input, Hat) value;
        )
    ),

    STRUCT(Event,
        FIELDS(
            MODULE_ENUM(Input, EventType) type;
            uint64_t controller;
            uint64_t sequence;
            uint32_t source;
            uint32_t modifiers;
            MODULE_ENUM(Input, Key) physicalKey;
            union {
                MODULE_TYPE(Input, TextPayload) text;
                MODULE_ENUM(Input, Key) key;
                MODULE_ENUM(Input, MouseButton) mouseButton;
                MODULE_TYPE(Input, Vector2) motion;
                uint32_t button;
                MODULE_TYPE(Input, AxisPayload) axis;
                MODULE_TYPE(Input, HatPayload) hat;
            } data;
        )
    ),

    OBJECT(EventQueue,
        FIELDS(
            MODULE_TYPE(Input, Event)
                events[MODULE_CONST(Input, Limit, EVENT_CAPACITY)];
            MODULE_TYPE(Input, Event)
                pending[MODULE_CONST(Input, Limit, EVENT_CAPACITY)];
            size_t head;
            size_t count;
            size_t pendingCount;
            uint64_t sequence;
            uint64_t dropped;
        ),

        EVENT_PROCEDURE(Received,
                        ((const MODULE_TYPE(Input, Event) *, event))),

        PROCEDURE(Reset, ()),
        PROCEDURE(Push, (MODULE_TYPE(Input, Event) event)),
        PREDICATE(Poll, (MODULE_TYPE(Input, Event) *outEvent)),
        PROCEDURE(Clear, ()),
        OPERATION(Dispatch, ()),
        OPERATION(Submit, (const MODULE_TYPE(Input, Event) *event)),
        CONST_FUNCTION(size_t, Count, ()),
        CONST_FUNCTION(size_t, PendingCount, ()),
        CONST_FUNCTION(uint64_t, DroppedCount, ())
    )
));

#include "Impl/Event.impl"

/* EOF */
