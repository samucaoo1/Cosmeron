#pragma once

#include "../Canvas/Canvas.h"

/* ========================================================================== */
/* LineStyle Enum (Row-Tuple Pattern)                                         */
/* ========================================================================== */

#define GRAPHICS_LINE_STYLE_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_LINE_STYLE_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_LINE_STYLE_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(GRAPHICS_LINE_STYLE_COL_, FIELD) ROW

#define GRAPHICS_LINE_STYLE_TABLE(X)                                           \
  X((SOLID, 0))                                                                \
  X((DASHED, 1))                                                               \
  X((DOTTED, 2))                                                               \
  X((DASH_DOT, 3))

/* ========================================================================== */
/* Module Declaration: Graphics_Brush & Graphics_Raster                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(
    DOMAIN(Modules), Graphics,
    ENUM_EX(LineStyle, GRAPHICS_LINE_STYLE_TABLE, QUALIFIED),

    STRUCT(Brush, FIELDS(uint32_t color; uint32_t codepoint;
                         MODULE_TYPE(Text, Attribute, Cell) style;
                         MODULE_ENUM(Graphics, BlendMode) blend;)),

    PACKAGE(
        Raster,
        FUNCTION(MODULE_TYPE(Graphics, Brush), BrushColor, (uint32_t argb)),
        FUNCTION(MODULE_TYPE(Graphics, Brush), BrushColorBlended,
                 (uint32_t argb, MODULE_ENUM(Graphics, BlendMode) blend)),
        FUNCTION(MODULE_TYPE(Graphics, Brush), BrushCell,
                 (uint32_t codepoint,
                  MODULE_TYPE(Text, Attribute, Cell) style)),

        OPERATION(Point, (MODULE_TYPE(Graphics, Canvas) * canvas,
                          MODULE_TYPED(Tuple, Dual, Int32) at,
                          MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(Line, (MODULE_TYPE(Graphics, Canvas) * canvas,
                         MODULE_TYPED(Tuple, Dual, Int32) from,
                         MODULE_TYPED(Tuple, Dual, Int32) to,
                         MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(LineThick, (MODULE_TYPE(Graphics, Canvas) * canvas,
                              MODULE_TYPED(Tuple, Dual, Int32) from,
                              MODULE_TYPED(Tuple, Dual, Int32) to,
                              uint32_t thickness,
                              MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(LineAA, (MODULE_TYPE(Graphics, Canvas) * canvas,
                           MODULE_TYPED(Tuple, Dual, Int32) from,
                           MODULE_TYPED(Tuple, Dual, Int32) to,
                           MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(LineStyled, (MODULE_TYPE(Graphics, Canvas) * canvas,
                               MODULE_TYPED(Tuple, Dual, Int32) from,
                               MODULE_TYPED(Tuple, Dual, Int32) to,
                               MODULE_ENUM(Graphics, LineStyle) lineStyle,
                               MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(LinePattern,
                  (MODULE_TYPE(Graphics, Canvas) * canvas,
                   MODULE_TYPED(Tuple, Dual, Int32) from,
                   MODULE_TYPED(Tuple, Dual, Int32) to, uint16_t pattern,
                   MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(FloodFill, (MODULE_TYPE(Graphics, Canvas) * canvas,
                              MODULE_TYPED(Tuple, Dual, Int32) start,
                              MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(Rectangle, (MODULE_TYPE(Graphics, Canvas) * canvas,
                              MODULE_TYPED(Tuple, Quad, UInt32) bounds,
                              MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(FillRectangle, (MODULE_TYPE(Graphics, Canvas) * canvas,
                                  MODULE_TYPED(Tuple, Quad, UInt32) bounds,
                                  MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(RoundedRectangle,
                  (MODULE_TYPE(Graphics, Canvas) * canvas,
                   MODULE_TYPED(Tuple, Quad, UInt32) bounds, uint32_t radius,
                   MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(FillRoundedRectangle,
                  (MODULE_TYPE(Graphics, Canvas) * canvas,
                   MODULE_TYPED(Tuple, Quad, UInt32) bounds, uint32_t radius,
                   MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(Circle,
                  (MODULE_TYPE(Graphics, Canvas) * canvas,
                   MODULE_TYPED(Tuple, Dual, Int32) center, uint32_t radius,
                   MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(CircleAA,
                  (MODULE_TYPE(Graphics, Canvas) * canvas,
                   MODULE_TYPED(Tuple, Dual, Int32) center, uint32_t radius,
                   MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(FillCircle,
                  (MODULE_TYPE(Graphics, Canvas) * canvas,
                   MODULE_TYPED(Tuple, Dual, Int32) center, uint32_t radius,
                   MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(Ellipse, (MODULE_TYPE(Graphics, Canvas) * canvas,
                            MODULE_TYPED(Tuple, Dual, Int32) center,
                            MODULE_TYPED(Tuple, Dual, UInt32) radii,
                            MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(FillEllipse, (MODULE_TYPE(Graphics, Canvas) * canvas,
                                MODULE_TYPED(Tuple, Dual, Int32) center,
                                MODULE_TYPED(Tuple, Dual, UInt32) radii,
                                MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(Triangle, (MODULE_TYPE(Graphics, Canvas) * canvas,
                             MODULE_TYPED(Tuple, Dual, Int32) a,
                             MODULE_TYPED(Tuple, Dual, Int32) b,
                             MODULE_TYPED(Tuple, Dual, Int32) c,
                             MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(FillTriangle, (MODULE_TYPE(Graphics, Canvas) * canvas,
                                 MODULE_TYPED(Tuple, Dual, Int32) a,
                                 MODULE_TYPED(Tuple, Dual, Int32) b,
                                 MODULE_TYPED(Tuple, Dual, Int32) c,
                                 MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(Polyline, (MODULE_TYPE(Graphics, Canvas) * canvas,
                             const MODULE_TYPED(Tuple, Dual, Int32) * points,
                             size_t count, MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(Polygon, (MODULE_TYPE(Graphics, Canvas) * canvas,
                            const MODULE_TYPED(Tuple, Dual, Int32) * points,
                            size_t count, MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(FillPolygon,
                  (MODULE_TYPE(Graphics, Canvas) * canvas,
                   const MODULE_TYPED(Tuple, Dual, Int32) * points,
                   size_t count, MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(Arc, (MODULE_TYPE(Graphics, Canvas) * canvas,
                        MODULE_TYPED(Tuple, Dual, Int32) center,
                        MODULE_TYPED(Tuple, Dual, UInt32) radii,
                        MODULE_TYPED(Tuple, Dual, Int32) from,
                        MODULE_TYPED(Tuple, Dual, Int32) to, bool clockwise,
                        MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(BezierQuadratic, (MODULE_TYPE(Graphics, Canvas) * canvas,
                                    MODULE_TYPED(Tuple, Dual, Int32) from,
                                    MODULE_TYPED(Tuple, Dual, Int32) control,
                                    MODULE_TYPED(Tuple, Dual, Int32) to,
                                    MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(BezierCubic, (MODULE_TYPE(Graphics, Canvas) * canvas,
                                MODULE_TYPED(Tuple, Dual, Int32) from,
                                MODULE_TYPED(Tuple, Dual, Int32) control1,
                                MODULE_TYPED(Tuple, Dual, Int32) control2,
                                MODULE_TYPED(Tuple, Dual, Int32) to,
                                MODULE_TYPE(Graphics, Brush) brush)))));

#include "Impl/Rasterization.impl"

/* EOF */
