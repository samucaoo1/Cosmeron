#pragma once

#include "../Rasterization/Rasterization.h"

/* ========================================================================== */
/* FontLimit Enum (Row-Tuple Pattern)                                         */
/* ========================================================================== */

#define GRAPHICS_FONT_LIMIT_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_FONT_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_FONT_LIMIT_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(GRAPHICS_FONT_LIMIT_COL_, FIELD) ROW

#define GRAPHICS_FONT_LIMIT_TABLE(X)                                           \
  X((MAX_HEIGHT, 32U))                                                         \
  X((GLYPH_COUNT, 95U))                                                        \
  X((ASCII_FIRST, 32U))                                                        \
  X((ASCII_LAST, 126U))

/* ========================================================================== */
/* Module Declaration: Graphics_FontGlyph, FontData & Package Font            */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    ENUM_EX(FontLimit, GRAPHICS_FONT_LIMIT_TABLE, QUALIFIED),

    STRUCT(FontGlyph,
        FIELDS(
            uint16_t columns;
            const char *art;
            uint32_t foreground;
            uint32_t foregroundRows;
            uint32_t background;
            uint32_t backgroundRows;
        )
    ),

    STRUCT(FontData,
        FIELDS(
            uint16_t height;
            const char *name;
            const char *author;
            const char *license;
            uint16_t letterSpacing;
            uint16_t lineSpacing;
            MODULE_TYPE(Graphics, FontGlyph) glyphs[95];
        )
    ),

    PACKAGE(Font,
        OPERATION(Measure,
                  (const MODULE_TYPE(Graphics, FontData) *font,
                   const char *asciiText,
                   MODULE_TYPED(Tuple, Dual, UInt32) *outSize)),
        OPERATION(Draw,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   MODULE_TYPED(Tuple, Dual, UInt32) position,
                   const MODULE_TYPE(Graphics, FontData) *font,
                   const char *asciiText,
                   MODULE_TYPE(Graphics, Brush) brush)),
        OPERATION(MeasureScaled,
                  (const MODULE_TYPE(Graphics, FontData) *font,
                   const char *asciiText,
                   uint32_t scale,
                   MODULE_TYPED(Tuple, Dual, UInt32) *outSize)),
        OPERATION(DrawScaled,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   MODULE_TYPED(Tuple, Dual, UInt32) position,
                   const MODULE_TYPE(Graphics, FontData) *font,
                   const char *asciiText,
                   uint32_t scale,
                   MODULE_TYPE(Graphics, Brush) brush))
    )
));

#include "Impl/Font.impl"

/* EOF */
