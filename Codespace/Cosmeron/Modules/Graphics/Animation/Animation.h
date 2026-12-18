#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* EasingKind Enum (Row-Tuple Pattern)                                        */
/* ========================================================================== */

#define GRAPHICS_EASING_KIND_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_EASING_KIND_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_EASING_KIND_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(GRAPHICS_EASING_KIND_COL_, FIELD) ROW

#define GRAPHICS_EASING_KIND_TABLE(X)                                          \
  X((LINEAR, 0))                                                               \
  X((IN_QUAD, 1))                                                              \
  X((OUT_QUAD, 2))                                                             \
  X((IN_OUT_QUAD, 3))                                                          \
  X((IN_CUBIC, 4))                                                             \
  X((OUT_CUBIC, 5))                                                            \
  X((IN_OUT_CUBIC, 6))                                                         \
  X((IN_SINE, 7))                                                              \
  X((OUT_SINE, 8))                                                             \
  X((IN_OUT_SINE, 9))                                                          \
  X((IN_BOUNCE, 10))                                                           \
  X((OUT_BOUNCE, 11))                                                          \
  X((IN_OUT_BOUNCE, 12))                                                       \
  X((IN_ELASTIC, 13))                                                          \
  X((OUT_ELASTIC, 14))                                                         \
  X((IN_OUT_ELASTIC, 15))

/* ========================================================================== */
/* Module Declaration: Graphics_Easing & Graphics_TAnimation                  */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    ENUM_EX(EasingKind, GRAPHICS_EASING_KIND_TABLE, QUALIFIED),

    PACKAGE(Easing,
        FUNCTION(float, Evaluate,
                 (float t, MODULE_ENUM(Graphics, EasingKind) easing))
    ),

    OBJECT(Animation,
        FIELDS(
            float startValue;
            float endValue;
            float duration;
            float elapsed;
            MODULE_ENUM(Graphics, EasingKind) easing;
            bool loop;
            bool reverse;
            bool running;
            bool forward;
        ),

        OPERATION(Configure,
                  (float startValue, float endValue, float duration,
                   MODULE_ENUM(Graphics, EasingKind) easing)),
        OPERATION(Update, (float deltaSeconds)),
        CONST_FUNCTION(float, Value, ()),
        CONST_FUNCTION(float, Progress, ()),
        CONST_PREDICATE(IsFinished, ()),
        OPERATION(Reset, ()),
        OPERATION(SetLoop, (bool loop)),
        OPERATION(SetReverse, (bool reverse)),
        OPERATION(Play, ()),
        OPERATION(Pause, ())
    )
));

#include "Impl/Animation.impl"

/* EOF */
