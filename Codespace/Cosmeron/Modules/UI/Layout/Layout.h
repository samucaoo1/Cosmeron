#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: UI_Layout                                             */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(
    DOMAIN(Modules), UI,
    PACKAGE(
        Layout,
        OPERATION(SplitHorizontal,
                  (MODULE_TYPED(Tuple, Quad, UInt32) bounds, uint32_t leftWidth,
                   uint32_t gap, MODULE_TYPED(Tuple, Quad, UInt32) * outLeft,
                   MODULE_TYPED(Tuple, Quad, UInt32) * outRight)),
        OPERATION(SplitVertical,
                  (MODULE_TYPED(Tuple, Quad, UInt32) bounds,
                   uint32_t topHeight, uint32_t gap,
                   MODULE_TYPED(Tuple, Quad, UInt32) * outTop,
                   MODULE_TYPED(Tuple, Quad, UInt32) * outBottom)),
        OPERATION(Inset, (MODULE_TYPED(Tuple, Quad, UInt32) bounds,
                          uint32_t padding,
                          MODULE_TYPED(Tuple, Quad, UInt32) * outInner)),
        OPERATION(GridCell,
                  (MODULE_TYPED(Tuple, Quad, UInt32) bounds, uint32_t cols,
                   uint32_t rows, uint32_t col, uint32_t row, uint32_t gap,
                   MODULE_TYPED(Tuple, Quad, UInt32) * outCell)),
        PREDICATE(Contains, (MODULE_TYPED(Tuple, Quad, UInt32) bounds,
                             uint32_t x, uint32_t y)))));

#include "Impl/Layout.impl"

/* EOF */
