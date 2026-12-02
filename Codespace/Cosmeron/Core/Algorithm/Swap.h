#pragma once

#include "../Module/Module.h"
#include "../Condition/Status.h"
#include "../Preprocessor/Compiling.inc"
#include "../Preprocessor/Operations.h"
#include "Impl/Common.inc"

#include <stddef.h>

/* ========================================================================== */
/* 1. Package Declaration: Algorithm_Swap                                     */
/* ========================================================================== */

#if defined(ALGORITHM_SWAP_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Algorithm_Swap)
#define COSMERON_DISABLE_FT_Algorithm_Swap 1
#endif

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Algorithm,
       PACKAGE(Swap,
               OPERATION(Bytes, (void *left, void *right, size_t size)),
               OPERATION(Array, (void *left, void *right, size_t count,
                                 size_t elementSize)))));

#include "Impl/Swap.impl"
#include "Swap.def"

/* EOF */
