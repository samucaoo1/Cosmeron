#pragma once

#include "../../Condition/Status.h"
#include "../../Module/Module.h"
#include "../../Preprocessor/Detect/Detect.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(SIMD_DISABLE_FUNCTION_TABLE) && !defined(COSMERON_DISABLE_FT_SIMD)
#define COSMERON_DISABLE_FT_SIMD 1
#endif
#if defined(SIMD_F32X4_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_SIMD_F32x4)
#define COSMERON_DISABLE_FT_SIMD_F32x4 1
#endif
#if defined(SIMD_I32X4_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_SIMD_I32x4)
#define COSMERON_DISABLE_FT_SIMD_I32x4 1
#endif
#if defined(SIMD_U8X16_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_SIMD_U8x16)
#define COSMERON_DISABLE_FT_SIMD_U8x16 1
#endif
#if defined(SIMD_F32X8_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_SIMD_F32x8)
#define COSMERON_DISABLE_FT_SIMD_F32x8 1
#endif

/* ========================================================================== */
/* Backend Detection                                                          */
/* ========================================================================== */

#if !defined(COSMERON_SIMD_FORCE_SCALAR) && defined(__AVX2__)
#define COSMERON_SIMD_BACKEND_AVX2 1
#include <immintrin.h>
#elif !defined(COSMERON_SIMD_FORCE_SCALAR) &&                                  \
    (defined(__SSE2__) || defined(_M_X64) ||                                   \
     (defined(_M_IX86_FP) && _M_IX86_FP >= 2))
#define COSMERON_SIMD_BACKEND_SSE2 1
#include <emmintrin.h>
#elif !defined(COSMERON_SIMD_FORCE_SCALAR) &&                                  \
    (defined(__ARM_NEON) || defined(__aarch64__))
#define COSMERON_SIMD_BACKEND_NEON 1
#include <arm_neon.h>
#elif !defined(COSMERON_SIMD_FORCE_SCALAR) && defined(__wasm_simd128__)
#define COSMERON_SIMD_BACKEND_WASM128 1
#include <wasm_simd128.h>
#else
#define COSMERON_SIMD_BACKEND_SCALAR 1
#endif

/* ========================================================================== */
/* Backend Enum Table (Row-Tuple Pattern)                                     */
/* ========================================================================== */

#define SIMD_BACKEND_COL_NAME(NAME, VALUE) NAME
#define SIMD_BACKEND_COL_VALUE(NAME, VALUE) VALUE
#define SIMD_BACKEND_GET(FIELD, ROW)                                           \
  PP_OP_CAT2(SIMD_BACKEND_COL_, FIELD) ROW

#define SIMD_BACKEND_TABLE(X)                                                  \
  X((SCALAR, 0))                                                               \
  X((SSE2, 1))                                                                 \
  X((AVX2, 2))                                                                 \
  X((NEON, 3))                                                                 \
  X((WASM128, 4))

/* EOF */
