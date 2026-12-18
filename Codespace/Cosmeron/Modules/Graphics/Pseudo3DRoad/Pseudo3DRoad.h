#pragma once

#include "../Sprite/Sprite.h"
#include "../../Tuple/Triple.h"

/* ========================================================================== */
/* Module Declaration: Graphics_Road (Pseudo-3D Road & Package)               */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    STRUCT(RoadNode,
        FIELDS(
            MODULE_TYPED(Tuple, Triple, Float32) position;
            float halfWidth;
        )
    ),

    STRUCT(RoadTrack,
        FIELDS(
            const MODULE_TYPE(Graphics, RoadNode) *nodes;
            size_t count;
        )
    ),

    STRUCT(RoadCamera,
        FIELDS(
            MODULE_TYPED(Tuple, Triple, Float32) position;
            float focalLength;
            float nearClip;
            float drawDistance;
            float horizon;
        )
    ),

    STRUCT(RoadProjection,
        FIELDS(
            MODULE_TYPED(Tuple, Dual, Float32) center;
            float halfWidth;
            float depth;
            float scale;
        )
    ),

    STRUCT(RoadStyle,
        FIELDS(
            MODULE_TYPE(Graphics, Brush) sky;
            MODULE_TYPE(Graphics, Brush) grass[2];
            MODULE_TYPE(Graphics, Brush) road[2];
            MODULE_TYPE(Graphics, Brush) edge[2];
            MODULE_TYPE(Graphics, Brush) lane;
            uint16_t lanes;
            float edgeFraction;
            float laneFraction;
            size_t stripeSegments;
        )
    ),

    STRUCT(RoadObject,
        FIELDS(
            MODULE_TYPE(Graphics, SpriteLayer) image;
            MODULE_TYPED(Tuple, Triple, Float32) position;
            MODULE_TYPED(Tuple, Dual, Float32) size;
        )
    ),

    PACKAGE(Road,
        OPERATION(TrackValidate, (const MODULE_TYPE(Graphics, RoadTrack) *track)),
        OPERATION(TrackSample,
                  (const MODULE_TYPE(Graphics, RoadTrack) *track,
                   float z,
                   MODULE_TYPE(Graphics, RoadNode) *outNode)),
        OPERATION(Project,
                  (const MODULE_TYPE(Graphics, RoadCamera) *camera,
                   MODULE_TYPED(Tuple, Dual, UInt32) viewport,
                   const MODULE_TYPE(Graphics, RoadNode) *node,
                   MODULE_TYPE(Graphics, RoadProjection) *outProjection)),
        FUNCTION(MODULE_TYPE(Graphics, RoadStyle), StyleDefault, ()),
        OPERATION(Render,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   const MODULE_TYPE(Graphics, RoadTrack) *track,
                   const MODULE_TYPE(Graphics, RoadCamera) *camera,
                   const MODULE_TYPE(Graphics, RoadStyle) *style)),
        OPERATION(RenderDepth,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   const MODULE_TYPE(Graphics, RoadTrack) *track,
                   const MODULE_TYPE(Graphics, RoadCamera) *camera,
                   const MODULE_TYPE(Graphics, RoadStyle) *style,
                   float *outRowDepth,
                   size_t depthCount)),
        OPERATION(RenderObjects,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   const MODULE_TYPE(Graphics, RoadCamera) *camera,
                   const MODULE_TYPE(Graphics, RoadObject) *objects,
                   size_t count,
                   const float *rowDepth,
                   size_t depthCount))
    )
));

#include "Impl/Pseudo3DRoad.impl"

/* EOF */
