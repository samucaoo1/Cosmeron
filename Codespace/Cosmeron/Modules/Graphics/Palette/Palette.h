#pragma once

#include "../Impl/Common.inc"
#include "../../../Core/Memory/Alloc.h"

/* ========================================================================== */
/* Object Declaration: Graphics_TPalette                                      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    OBJECT(Palette,
        FIELDS(
            uint32_t *colors;
            size_t count;
            size_t capacity;
            bool owns;
        ),

        OPERATION(Create, (size_t capacity)),
        OPERATION(Destroy, ()),
        OPERATION(SetColor, (size_t index, uint32_t color)),
        CONST_OPERATION(GetColor, (size_t index, uint32_t *outColor)),
        OPERATION(AddColor, (uint32_t color, size_t *outIndex)),
        CONST_OPERATION(FindNearest, (uint32_t color, size_t *outIndex)),
        OPERATION(LoadANSI16, ()),
        OPERATION(LoadXTerm256, ()),
        CONST_FUNCTION(size_t, Count, ())
    )
));

#include "Impl/Palette.impl"

/* EOF */
