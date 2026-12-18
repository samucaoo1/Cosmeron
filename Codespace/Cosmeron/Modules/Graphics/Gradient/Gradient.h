#pragma once

#include "../Impl/Common.inc"
#include "../../../Core/Memory/Alloc.h"

/* ========================================================================== */
/* Object Declaration: Graphics_TGradient                                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    STRUCT(ColorStop,
        FIELDS(
            float position;
            uint32_t color;
        )
    ),

    OBJECT(Gradient,
        FIELDS(
            MODULE_TYPE(Graphics, ColorStop) *stops;
            size_t count;
            size_t capacity;
            bool owns;
        ),

        OPERATION(Create, (size_t capacity)),
        OPERATION(Destroy, ()),
        OPERATION(AddStop, (float position, uint32_t color)),
        OPERATION(Clear, ()),
        CONST_FUNCTION(uint32_t, Sample, (float t)),
        CONST_OPERATION(SampleRange, (uint32_t *outColors, size_t count)),
        CONST_FUNCTION(size_t, Count, ())
    )
));

#include "Impl/Gradient.impl"

/* EOF */
