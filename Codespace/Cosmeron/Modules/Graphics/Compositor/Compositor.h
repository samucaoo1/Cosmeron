#pragma once

#include "../Canvas/Canvas.h"

/* ========================================================================== */
/* Module Declaration: Graphics_Layer & Graphics_TCompositor                  */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    STRUCT(Layer,
        FIELDS(
            const MODULE_TYPE(Graphics, Canvas) *canvas;
            MODULE_TYPED(Tuple, Dual, Int32) offset;
            int32_t zOrder;
            float opacity;
            bool visible;
            bool useColorKey;
            uint32_t colorKey;
        )
    ),

    OBJECT(Compositor,
        FIELDS(
            MODULE_TYPE(Graphics, Layer) *layers;
            size_t layerCount;
            size_t capacity;
            bool owns;
        ),

        OPERATION(Create, (size_t capacity)),
        OPERATION(Destroy, ()),
        OPERATION(AddLayer,
                  (const MODULE_TYPE(Graphics, Canvas) *canvas,
                   int32_t zOrder,
                   MODULE_TYPED(Tuple, Dual, Int32) offset,
                   float opacity,
                   size_t *outIndex)),
        OPERATION(SetLayerZ, (size_t index, int32_t zOrder)),
        OPERATION(SetLayerOffset,
                  (size_t index, MODULE_TYPED(Tuple, Dual, Int32) offset)),
        OPERATION(SetLayerOpacity, (size_t index, float opacity)),
        OPERATION(SetLayerVisible, (size_t index, bool visible)),
        OPERATION(SetLayerColorKey,
                  (size_t index, bool useColorKey, uint32_t colorKey)),
        CONST_OPERATION(Compose, (MODULE_TYPE(Graphics, Canvas) *destination)),
        OPERATION(Clear, ()),
        CONST_FUNCTION(size_t, LayerCount, ())
    )
));

#include "Impl/Compositor.impl"

/* EOF */
