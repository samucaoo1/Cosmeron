#pragma once

#include "../Rasterization/Rasterization.h"

#include <float.h>

/* ========================================================================== */
/* Module Declaration: Graphics_Sprite (Layers, Frames, Animation & Package)  */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    STRUCT(SpriteLayer,
        FIELDS(
            const MODULE_TYPE(Graphics, Canvas) *source;
            MODULE_TYPED(Tuple, Quad, UInt32) region;
            MODULE_TYPED(Tuple, Dual, Int32) position;
            MODULE_TYPED(Tuple, Dual, UInt32) size;
            bool flipX;
            bool flipY;
            bool useColorKey;
            uint32_t colorKey;
            MODULE_ENUM(Graphics, BlendMode) blend;
        )
    ),

    STRUCT(SpriteFrame,
        FIELDS(
            const MODULE_TYPE(Graphics, Canvas) *source;
            MODULE_TYPED(Tuple, Quad, UInt32) region;
            uint64_t duration;
        )
    ),

    STRUCT(SpriteAnimation,
        FIELDS(
            const MODULE_TYPE(Graphics, SpriteFrame) *frames;
            size_t count;
            bool loop;
        )
    ),

    PACKAGE(Sprite,
        FUNCTION(MODULE_TYPE(Graphics, SpriteLayer), Layer,
                 (const MODULE_TYPE(Graphics, Canvas) *source)),
        OPERATION(Draw,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   const MODULE_TYPE(Graphics, Canvas) *source,
                   MODULE_TYPED(Tuple, Dual, Int32) position)),
        OPERATION(DrawWith,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   const MODULE_TYPE(Graphics, SpriteLayer) *layer)),
        OPERATION(Compose,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   const MODULE_TYPE(Graphics, SpriteLayer) *layers,
                   size_t count,
                   MODULE_TYPED(Tuple, Dual, Int32) camera)),
        OPERATION(FrameAt,
                  (const MODULE_TYPE(Graphics, SpriteAnimation) *animation,
                   uint64_t elapsed,
                   size_t *outIndex)),
        OPERATION(DrawFrame,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   const MODULE_TYPE(Graphics, SpriteAnimation) *animation,
                   uint64_t elapsed,
                   const MODULE_TYPE(Graphics, SpriteLayer) *placement))
    )
));

#include "Impl/Sprite.impl"

/* EOF */
