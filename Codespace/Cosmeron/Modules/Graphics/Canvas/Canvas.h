#pragma once

#include "../Impl/Common.inc"
#include "../Terminal/Terminal.h"
#include "../../Tuple/Quad.h"

/* ========================================================================== */
/* Object Declaration: Graphics_TCanvas                                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    OBJECT(Canvas,
        FIELDS(
            MODULE_TYPED(Text, Grid, Char32) grid;
            MODULE_TYPED(Text, Grid, Char32) *backing;
            const uint64_t *ownerGeneration;
            uint64_t generation;
            MODULE_TYPED(Tuple, Dual, UInt16) origin;
            MODULE_TYPED(Tuple, Dual, UInt16) size;
            MODULE_TYPED(Tuple, Dual, UInt16) cursor;
            MODULE_TYPE(Text, Attribute, Cell) style;
            bool owns;
        ),

        /* Lifecycle & Queries */
        OPERATION(Create, (MODULE_TYPED(Tuple, Dual, UInt16) size)),
        OPERATION(Destroy, ()),
        OPERATION(Resize, (MODULE_TYPED(Tuple, Dual, UInt16) size)),
        CONST_PREDICATE(IsValid, ()),
        CONST_PREDICATE(IsView, ()),
        CONST_OPERATION(GetSize, (MODULE_TYPED(Tuple, Dual, UInt16) *outSize)),

        /* Text & Formatting */
        OPERATION(Write, (const char *utf8Text, size_t byteLength)),
        OPERATION(WriteLine, (const char *text)),
        OPERATION(PutChar, (uint32_t codepoint)),
        FUNCTION(MODULE_TYPE(Text, Writer), AsWriter, ()),

        VARIANT(Print,
            OPERATION((const char *format, ...)),
            OPERATION(Ln, (const char *format, ...)),
            OPERATION(At,
                      (MODULE_TYPED(Tuple, Dual, UInt16) position,
                       const char *format, ...)),
            OPERATION(Styled,
                      (MODULE_TYPE(Text, Attribute, Cell) style,
                       const char *format, ...)),
            OPERATION(StyledLn,
                      (MODULE_TYPE(Text, Attribute, Cell) style,
                       const char *format, ...)),
            OPERATION(StyledAt,
                      (MODULE_TYPED(Tuple, Dual, UInt16) position,
                       MODULE_TYPE(Text, Attribute, Cell) style,
                       const char *format, ...))
        ),

        /* Cells & Regions */
        CONST_OPERATION(Get,
                        (MODULE_TYPED(Tuple, Dual, UInt16) position,
                         uint32_t *outCodepoint,
                         MODULE_TYPE(Text, Attribute, Cell) *outAttribute)),
        OPERATION(Set,
                  (MODULE_TYPED(Tuple, Dual, UInt16) position,
                   uint32_t codepoint,
                   MODULE_TYPE(Text, Attribute, Cell) attribute)),
        OPERATION(Clear, ()),
        OPERATION(Fill,
                  (uint32_t codepoint,
                   MODULE_TYPE(Text, Attribute, Cell) attribute)),
        OPERATION(FillRegion,
                  (MODULE_TYPED(Tuple, Quad, UInt16) region,
                   uint32_t codepoint,
                   MODULE_TYPE(Text, Attribute, Cell) attribute)),

        /* Composition & Views */
        CONST_OPERATION(Copy, (MODULE_TYPE(Graphics, Canvas) *outCanvas)),
        CONST_OPERATION(Crop,
                        (MODULE_TYPED(Tuple, Quad, UInt16) region,
                         MODULE_TYPE(Graphics, Canvas) *outCanvas)),
        OPERATION(View,
                  (MODULE_TYPED(Tuple, Quad, UInt16) region,
                   MODULE_TYPE(Graphics, Canvas) *outView)),
        OPERATION(Blit,
                  (MODULE_TYPED(Tuple, Dual, UInt16) position,
                   const MODULE_TYPE(Graphics, Canvas) *source)),
        OPERATION(BlitRegion,
                  (MODULE_TYPED(Tuple, Dual, UInt16) position,
                   const MODULE_TYPE(Graphics, Canvas) *source,
                   MODULE_TYPED(Tuple, Quad, UInt16) region)),

        /* Presentation (Unified with Graphics_Terminal) */
        CONST_OPERATION(Present, ()),
        CONST_OPERATION(PresentTo, (MODULE_TYPE(Graphics, Terminal) *terminal)),
        CONST_OPERATION(PresentAt,
                        (MODULE_TYPED(Tuple, Dual, UInt16) position)),
        CONST_OPERATION(PresentAtTo,
                        (MODULE_TYPE(Graphics, Terminal) *terminal,
                         MODULE_TYPED(Tuple, Dual, UInt16) position)),

        SPACE(Cursor,
            CONST_OPERATION(GetPosition,
                            (MODULE_TYPED(Tuple, Dual, UInt16) *outPosition)),
            OPERATION(SetPosition,
                      (MODULE_TYPED(Tuple, Dual, UInt16) position)),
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
