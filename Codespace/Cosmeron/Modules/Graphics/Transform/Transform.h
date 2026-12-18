#pragma once

#include "../Geometry/Geometry.h"

/* ========================================================================== */
/* Module Declaration: Graphics Transform (POD Struct & Package)              */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    STRUCT(Transform2D,
        FIELDS(
            float a;
            float b;
            float c;
            float d;
            float tx;
            float ty;
        )
    ),

    PACKAGE(Transform,
        FUNCTION(MODULE_TYPE(Graphics, Transform2D), Identity, ()),
        OPERATION(Translate,
                  (MODULE_TYPE(Graphics, Transform2D) *transform,
                   float tx, float ty)),
        OPERATION(Scale,
                  (MODULE_TYPE(Graphics, Transform2D) *transform,
                   float sx, float sy)),
        OPERATION(Rotate,
                  (MODULE_TYPE(Graphics, Transform2D) *transform,
                   float radians)),
        OPERATION(Shear,
                  (MODULE_TYPE(Graphics, Transform2D) *transform,
                   float shx, float shy)),
        OPERATION(Multiply,
                  (MODULE_TYPE(Graphics, Transform2D) *transform,
                   const MODULE_TYPE(Graphics, Transform2D) *other)),
        FUNCTION(float, Determinant,
                 (const MODULE_TYPE(Graphics, Transform2D) *transform)),
        OPERATION(Invert,
                  (const MODULE_TYPE(Graphics, Transform2D) *transform,
                   MODULE_TYPE(Graphics, Transform2D) *outInverse)),
        OPERATION(ApplyPoint,
                  (const MODULE_TYPE(Graphics, Transform2D) *transform,
                   MODULE_TYPED(Tuple, Dual, Float32) point,
                   MODULE_TYPED(Tuple, Dual, Float32) *outPoint)),
        OPERATION(ApplyVector,
                  (const MODULE_TYPE(Graphics, Transform2D) *transform,
                   MODULE_TYPED(Tuple, Dual, Float32) vector,
                   MODULE_TYPED(Tuple, Dual, Float32) *outVector)),
        OPERATION(ApplyRect,
                  (const MODULE_TYPE(Graphics, Transform2D) *transform,
                   const MODULE_TYPE(Graphics, Rect2D) *rect,
                   MODULE_TYPE(Graphics, Rect2D) *outBounds))
    )
));

#include "Impl/Transform.impl"

/* EOF */
