#pragma once

#include "../Impl/Common.inc"
#include "../../../Core/Memory/Alloc.h"
#include "../../Text/Format/Writer.h"
#include "../../Text/Grid/Grid.h"
#include "../../Text/Unicode/UTF8.h"
#include "../../Text/Unicode/Width.h"
#include "../../Tuple/Dual.h"
#include "../../Tuple/Quad.h"

#include <stdarg.h>
#include <stdio.h>

/* ========================================================================== */
/* Object Declaration: Graphics_TCanvas (Unified TEXT & PIXEL Base Matrix)    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    OBJECT(Canvas,
        FIELDS(
            MODULE_ENUM(Graphics, CanvasMode) mode;
            MODULE_TYPED(Text, Grid, Char32) grid;
            MODULE_TYPED(Text, Grid, Char32) *backing;
            uint32_t *pixels;
            size_t stride;
            size_t pixelCapacity;
            const uint64_t *ownerGeneration;
            uint64_t generation;
            MODULE_TYPED(Tuple, Dual, UInt32) origin;
            MODULE_TYPED(Tuple, Dual, UInt32) size;
            MODULE_TYPED(Tuple, Dual, UInt32) cursor;
            MODULE_TYPE(Text, Attribute, Cell) style;
            bool owns;
            bool hasClip;
            MODULE_TYPED(Tuple, Quad, UInt32) clip;
        ),

        /* Lifecycle & Queries */
        OPERATION(Create, (MODULE_TYPED(Tuple, Dual, UInt32) size)),
        OPERATION(CreatePixel, (MODULE_TYPED(Tuple, Dual, UInt32) size)),
        OPERATION(BorrowPixels,
                  (uint32_t *pixels, MODULE_TYPED(Tuple, Dual, UInt32) size,
                   size_t stride, size_t capacity)),
        OPERATION(Destroy, ()),
        OPERATION(Resize, (MODULE_TYPED(Tuple, Dual, UInt32) size)),
        CONST_PREDICATE(IsValid, ()),
        CONST_PREDICATE(IsView, ()),
        CONST_FUNCTION(MODULE_ENUM(Graphics, CanvasMode), Mode, ()),
        CONST_OPERATION(GetSize, (MODULE_TYPED(Tuple, Dual, UInt32) *outSize)),
        CONST_PREDICATE(Overlaps, (const MODULE_TYPE(Graphics, Canvas) *other)),

        /* Text & Formatting (TEXT mode) */
        OPERATION(Write, (const char *utf8Text, size_t byteLength)),
        OPERATION(WriteLine, (const char *text)),
        OPERATION(PutChar, (uint32_t codepoint)),
        FUNCTION(MODULE_TYPE(Text, Writer), AsWriter, ()),

        VARIANT(Print,
            OPERATION((const char *format, ...)),
            OPERATION(Ln, (const char *format, ...)),
            OPERATION(At,
                      (MODULE_TYPED(Tuple, Dual, UInt32) position,
                       const char *format, ...)),
            OPERATION(Styled,
                      (MODULE_TYPE(Text, Attribute, Cell) style,
                       const char *format, ...)),
            OPERATION(StyledLn,
                      (MODULE_TYPE(Text, Attribute, Cell) style,
                       const char *format, ...)),
            OPERATION(StyledAt,
                      (MODULE_TYPED(Tuple, Dual, UInt32) position,
                       MODULE_TYPE(Text, Attribute, Cell) style,
                       const char *format, ...))
        ),

        /* Cells & Regions (TEXT mode) */
        CONST_OPERATION(Get,
                        (MODULE_TYPED(Tuple, Dual, UInt32) position,
                         uint32_t *outCodepoint,
                         MODULE_TYPE(Text, Attribute, Cell) *outAttribute)),
        OPERATION(Set,
                  (MODULE_TYPED(Tuple, Dual, UInt32) position,
                   uint32_t codepoint,
                   MODULE_TYPE(Text, Attribute, Cell) attribute)),
        OPERATION(Fill,
                  (uint32_t codepoint,
                   MODULE_TYPE(Text, Attribute, Cell) attribute)),
        OPERATION(FillRegion,
                  (MODULE_TYPED(Tuple, Quad, UInt32) region,
                   uint32_t codepoint,
                   MODULE_TYPE(Text, Attribute, Cell) attribute)),

        /* Pixels & Regions (PIXEL mode) */
        CONST_OPERATION(GetPixel,
                        (MODULE_TYPED(Tuple, Dual, UInt32) position,
                         uint32_t *outColor)),
        OPERATION(SetPixel,
                  (MODULE_TYPED(Tuple, Dual, UInt32) position,
                   uint32_t color)),
        OPERATION(BlendPixel,
                  (MODULE_TYPED(Tuple, Dual, UInt32) position,
                   uint32_t color,
                   MODULE_ENUM(Graphics, BlendMode) blend)),
        OPERATION(FillPixel, (uint32_t color)),
        OPERATION(FillPixelRegion,
                  (MODULE_TYPED(Tuple, Quad, UInt32) region, uint32_t color)),

        /* Mode-Polymorphic Composition & Views */
        OPERATION(Clear, ()),
        CONST_OPERATION(Copy, (MODULE_TYPE(Graphics, Canvas) *outCanvas)),
        CONST_OPERATION(Crop,
                        (MODULE_TYPED(Tuple, Quad, UInt32) region,
                         MODULE_TYPE(Graphics, Canvas) *outCanvas)),
        OPERATION(View,
                  (MODULE_TYPED(Tuple, Quad, UInt32) region,
                   MODULE_TYPE(Graphics, Canvas) *outView)),
        OPERATION(Blit,
                  (MODULE_TYPED(Tuple, Dual, UInt32) position,
                   const MODULE_TYPE(Graphics, Canvas) *source)),
        OPERATION(BlitRegion,
                  (MODULE_TYPED(Tuple, Dual, UInt32) position,
                   const MODULE_TYPE(Graphics, Canvas) *source,
                   MODULE_TYPED(Tuple, Quad, UInt32) region)),
        OPERATION(BlitHalfBlocks,
                  (MODULE_TYPED(Tuple, Dual, UInt32) position,
                   const MODULE_TYPE(Graphics, Canvas) *pixelSource)),

        /* Clipping */
        OPERATION(SetClip, (MODULE_TYPED(Tuple, Quad, UInt32) region)),
        CONST_OPERATION(GetClip, (MODULE_TYPED(Tuple, Quad, UInt32) *outRegion)),
        OPERATION(ResetClip, ()),

        SPACE(Cursor,
            CONST_OPERATION(GetPosition,
                            (MODULE_TYPED(Tuple, Dual, UInt32) *outPosition)),
            OPERATION(SetPosition,
                      (MODULE_TYPED(Tuple, Dual, UInt32) position)),
            OPERATION(Move, (int32_t deltaX, int32_t deltaY))
        ),

        SPACE(Style,
            OPERATION(Set, (MODULE_TYPE(Text, Attribute, Cell) style)),
            CONST_OPERATION(Get, (MODULE_TYPE(Text, Attribute, Cell) *outStyle)),
            OPERATION(Reset, ()),
            OPERATION(SetAttributes, (uint16_t flags))
        )
    )
));

#include "Impl/Canvas.impl"

/* EOF */
