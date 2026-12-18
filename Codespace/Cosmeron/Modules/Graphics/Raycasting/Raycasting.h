#pragma once

#include "../Sprite/Sprite.h"

/* ========================================================================== */
/* RaycastSide Enum (Row-Tuple Pattern)                                       */
/* ========================================================================== */

#define GRAPHICS_RAYCAST_SIDE_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_RAYCAST_SIDE_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_RAYCAST_SIDE_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(GRAPHICS_RAYCAST_SIDE_COL_, FIELD) ROW

#define GRAPHICS_RAYCAST_SIDE_TABLE(FN)                                        \
  FN((NONE, 0))                                                                \
  FN((X, 1))                                                                   \
  FN((Y, 2))

/* ========================================================================== */
/* Module Declaration: Graphics_Raycast                                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    ENUM_EX(RaycastSide, GRAPHICS_RAYCAST_SIDE_TABLE, QUALIFIED),

    STRUCT(RaycastGridMap,
        FIELDS(
            const uint16_t *cells;
            MODULE_TYPED(Tuple, Dual, UInt32) size;
            size_t stride;
            size_t cellCount;
        )
    ),

    STRUCT(RaycastRay,
        FIELDS(
            MODULE_TYPED(Tuple, Dual, Float32) origin;
            MODULE_TYPED(Tuple, Dual, Float32) direction;
            float maxDistance;
        )
    ),

    STRUCT(RaycastHit,
        FIELDS(
            MODULE_TYPED(Tuple, Dual, Int32) cell;
            MODULE_TYPED(Tuple, Dual, Float32) position;
            MODULE_TYPED(Tuple, Dual, Float32) normal;
            float distance;
            float wallCoordinate;
            uint16_t material;
            MODULE_ENUM(Graphics, RaycastSide) side;
        )
    ),

    STRUCT(RaycastCamera,
        FIELDS(
            MODULE_TYPED(Tuple, Dual, Float32) position;
            MODULE_TYPED(Tuple, Dual, Float32) direction;
            MODULE_TYPED(Tuple, Dual, Float32) plane;
            float maxDistance;
            float wallHeight;
            float horizon;
        )
    ),

    STRUCT(RaycastScene,
        FIELDS(
            MODULE_TYPE(Graphics, RaycastGridMap) map;
            MODULE_TYPE(Graphics, Brush) wallBrush;
            MODULE_TYPE(Graphics, Brush) sideBrush;
            MODULE_TYPE(Graphics, Brush) ceilingBrush;
            MODULE_TYPE(Graphics, Brush) floorBrush;
            const MODULE_TYPE(Graphics, Canvas) *const *textures;
            size_t textureCount;
        )
    ),

    STRUCT(RaycastSprite,
        FIELDS(
            MODULE_TYPE(Graphics, SpriteLayer) image;
            MODULE_TYPED(Tuple, Dual, Float32) position;
            MODULE_TYPED(Tuple, Dual, Float32) size;
            float elevation;
        )
    ),

    PACKAGE(Raycast,
        OPERATION(GridCast,
                  (const MODULE_TYPE(Graphics, RaycastGridMap) *map,
                   const MODULE_TYPE(Graphics, RaycastRay) *ray,
                   MODULE_TYPE(Graphics, RaycastHit) *outHit)),
        OPERATION(CameraRay,
                  (const MODULE_TYPE(Graphics, RaycastCamera) *camera,
                   uint32_t column,
                   uint32_t columns,
                   MODULE_TYPE(Graphics, RaycastRay) *outRay)),
        OPERATION(RenderColumns,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   const MODULE_TYPE(Graphics, RaycastScene) *scene,
                   const MODULE_TYPE(Graphics, RaycastCamera) *camera)),
        OPERATION(RenderColumnsDepth,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   const MODULE_TYPE(Graphics, RaycastScene) *scene,
                   const MODULE_TYPE(Graphics, RaycastCamera) *camera,
                   float *outDepth,
                   size_t depthCount)),
        OPERATION(RenderSprites,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   const MODULE_TYPE(Graphics, RaycastCamera) *camera,
                   const MODULE_TYPE(Graphics, RaycastSprite) *sprites,
                   size_t count,
                   const float *columnDepth,
                   size_t depthCount))
    )
));

#include "Impl/Raycasting.impl"

/* EOF */
