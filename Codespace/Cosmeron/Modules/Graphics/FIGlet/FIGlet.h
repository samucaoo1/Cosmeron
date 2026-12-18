#pragma once

#include "../Rasterization/Rasterization.h"

/* ========================================================================== */
/* FIGletLimit Enum (Row-Tuple Pattern)                                       */
/* ========================================================================== */

#define GRAPHICS_FIGLET_LIMIT_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_FIGLET_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_FIGLET_LIMIT_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(GRAPHICS_FIGLET_LIMIT_COL_, FIELD) ROW

#define GRAPHICS_FIGLET_LIMIT_TABLE(X)                                         \
  X((MAX_HEIGHT, 32U))                                                         \
  X((GLYPH_COUNT, 95U))                                                        \
  X((MAX_COMMENTS, 10000U))

/* ========================================================================== */
/* Module Declaration: Graphics_FIGletGlyph, FIGletFont & Package FIGlet      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    ENUM_EX(FIGletLimit, GRAPHICS_FIGLET_LIMIT_TABLE, QUALIFIED),

    STRUCT(FIGletGlyph,
        FIELDS(
            size_t offset;
            uint16_t columns;
        )
    ),

    STRUCT(FIGletFont,
        FIELDS(
            const char *data;
            size_t length;
            uint16_t height;
            char hardblank;
            MODULE_TYPE(Graphics, FIGletGlyph) glyphs[95];
        )
    ),

    PACKAGE(FIGlet,
        OPERATION(Parse,
                  (const char *data, size_t size,
                   MODULE_TYPE(Graphics, FIGletFont) *outFont)),
        OPERATION(Measure,
                  (const MODULE_TYPE(Graphics, FIGletFont) *font,
                   const char *asciiText,
                   MODULE_TYPED(Tuple, Dual, UInt32) *outSize)),
        OPERATION(Draw,
                  (MODULE_TYPE(Graphics, Canvas) *canvas,
                   MODULE_TYPED(Tuple, Dual, UInt32) position,
                   const MODULE_TYPE(Graphics, FIGletFont) *font,
                   const char *asciiText,
                   MODULE_TYPE(Graphics, Brush) brush))
    )
));

#include "Impl/FIGlet.impl"

/* EOF */
