#pragma once

#include "../Impl/Common.inc"
#include "../../Tuple/Dual.h"

#include <float.h>

/* ========================================================================== */
/* Module Declaration: Graphics Geometry (POD Structs & Package)              */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    STRUCT(Line2D,
        FIELDS(
            MODULE_TYPED(Tuple, Dual, Float32) start;
            MODULE_TYPED(Tuple, Dual, Float32) end;
        )
    ),

    STRUCT(Rect2D,
        FIELDS(
            MODULE_TYPED(Tuple, Dual, Float32) origin;
            MODULE_TYPED(Tuple, Dual, Float32) size;
        )
    ),

    STRUCT(Circle2D,
        FIELDS(
            MODULE_TYPED(Tuple, Dual, Float32) center;
            float radius;
        )
    ),

    STRUCT(Triangle2D,
        FIELDS(
            MODULE_TYPED(Tuple, Dual, Float32) a;
            MODULE_TYPED(Tuple, Dual, Float32) b;
            MODULE_TYPED(Tuple, Dual, Float32) c;
        )
    ),

    STRUCT(Bounds2D,
        FIELDS(
            MODULE_TYPED(Tuple, Dual, Float32) min;
            MODULE_TYPED(Tuple, Dual, Float32) max;
        )
    ),

    STRUCT(Ray2D,
        FIELDS(
            MODULE_TYPED(Tuple, Dual, Float32) origin;
            MODULE_TYPED(Tuple, Dual, Float32) direction;
        )
    ),

    STRUCT(Hit2D,
        FIELDS(
            bool hit;
            float distance;
            MODULE_TYPED(Tuple, Dual, Float32) point;
            MODULE_TYPED(Tuple, Dual, Float32) normal;
        )
    ),

    PACKAGE(Geometry,
        FUNCTION(float, Distance,
                 (MODULE_TYPED(Tuple, Dual, Float32) a,
                  MODULE_TYPED(Tuple, Dual, Float32) b)),
        FUNCTION(float, DistanceSquared,
                 (MODULE_TYPED(Tuple, Dual, Float32) a,
                  MODULE_TYPED(Tuple, Dual, Float32) b)),
        PREDICATE(PointInRect,
                  (MODULE_TYPED(Tuple, Dual, Float32) point,
                   const MODULE_TYPE(Graphics, Rect2D) *rect)),
        PREDICATE(PointInCircle,
                  (MODULE_TYPED(Tuple, Dual, Float32) point,
                   const MODULE_TYPE(Graphics, Circle2D) *circle)),
        PREDICATE(PointInTriangle,
                  (MODULE_TYPED(Tuple, Dual, Float32) point,
                   const MODULE_TYPE(Graphics, Triangle2D) *tri)),
        PREDICATE(PointInPolygon,
                  (MODULE_TYPED(Tuple, Dual, Float32) point,
                   const MODULE_TYPED(Tuple, Dual, Float32) *vertices,
                   size_t count)),
        PREDICATE(RectIntersectsRect,
                  (const MODULE_TYPE(Graphics, Rect2D) *a,
                   const MODULE_TYPE(Graphics, Rect2D) *b)),
        PREDICATE(RectIntersection,
                  (const MODULE_TYPE(Graphics, Rect2D) *a,
                   const MODULE_TYPE(Graphics, Rect2D) *b,
                   MODULE_TYPE(Graphics, Rect2D) *outRect)),
        PREDICATE(CircleIntersectsCircle,
                  (const MODULE_TYPE(Graphics, Circle2D) *a,
                   const MODULE_TYPE(Graphics, Circle2D) *b)),
        PREDICATE(LineIntersectsLine,
                  (const MODULE_TYPE(Graphics, Line2D) *a,
                   const MODULE_TYPE(Graphics, Line2D) *b,
                   MODULE_TYPED(Tuple, Dual, Float32) *outIntersection)),
        PREDICATE(RayIntersectsCircle,
                  (const MODULE_TYPE(Graphics, Ray2D) *ray,
                   const MODULE_TYPE(Graphics, Circle2D) *circle,
                   MODULE_TYPE(Graphics, Hit2D) *outHit)),
        PREDICATE(RayIntersectsRect,
                  (const MODULE_TYPE(Graphics, Ray2D) *ray,
                   const MODULE_TYPE(Graphics, Rect2D) *rect,
                   MODULE_TYPE(Graphics, Hit2D) *outHit)),
        FUNCTION(float, TriangleArea,
                 (const MODULE_TYPE(Graphics, Triangle2D) *tri)),
        FUNCTION(float, PolygonArea,
                 (const MODULE_TYPED(Tuple, Dual, Float32) *vertices,
                  size_t count)),
        OPERATION(PolygonCentroid,
                  (const MODULE_TYPED(Tuple, Dual, Float32) *vertices,
                   size_t count,
                   MODULE_TYPED(Tuple, Dual, Float32) *outCentroid)),
        OPERATION(BoundingBox,
                  (const MODULE_TYPED(Tuple, Dual, Float32) *vertices,
                   size_t count,
                   MODULE_TYPE(Graphics, Bounds2D) *outBox))
    )
));

#include "Impl/Geometry.impl"

/* EOF */
