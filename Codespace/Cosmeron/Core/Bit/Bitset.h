#pragma once

#include "Impl/Common.inc"
#include "Impl/Limbs.inc"

#if defined(BITSET_DISABLE_FUNCTION_TABLE) &&                                  \
    !defined(COSMERON_DISABLE_FT_Bitset)
#define COSMERON_DISABLE_FT_Bitset 1
#endif

#include "Bitset.def"

/* Standard Width Instantiations */
TEMPLATE_INSTANTIATE_TABLE(Bitset, BITSET_WIDTH_TABLE);

/* EOF */
