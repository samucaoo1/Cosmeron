#pragma once

#include "Impl/Common.inc"

/* ========================================================================== */
/* Pure POD Vector Types (Backed by Native Register Types When Available)     */
/* ========================================================================== */

#if defined(COSMERON_SIMD_BACKEND_AVX2)
typedef struct MODULE_TYPE(SIMD, F32x4) {
  __m128 raw;
} MODULE_TYPE(SIMD, F32x4);

typedef struct MODULE_TYPE(SIMD, I32x4) {
  __m128i raw;
} MODULE_TYPE(SIMD, I32x4);

typedef struct MODULE_TYPE(SIMD, U8x16) {
  __m128i raw;
} MODULE_TYPE(SIMD, U8x16);

typedef struct MODULE_TYPE(SIMD, F32x8) {
  __m256 raw;
} MODULE_TYPE(SIMD, F32x8);
#elif defined(COSMERON_SIMD_BACKEND_SSE2)
typedef struct MODULE_TYPE(SIMD, F32x4) {
  __m128 raw;
} MODULE_TYPE(SIMD, F32x4);

typedef struct MODULE_TYPE(SIMD, I32x4) {
  __m128i raw;
} MODULE_TYPE(SIMD, I32x4);

typedef struct MODULE_TYPE(SIMD, U8x16) {
  __m128i raw;
} MODULE_TYPE(SIMD, U8x16);

typedef struct MODULE_TYPE(SIMD, F32x8) {
  __m128 lo;
  __m128 hi;
} MODULE_TYPE(SIMD, F32x8);
#elif defined(COSMERON_SIMD_BACKEND_NEON)
typedef struct MODULE_TYPE(SIMD, F32x4) {
  float32x4_t raw;
} MODULE_TYPE(SIMD, F32x4);

typedef struct MODULE_TYPE(SIMD, I32x4) {
  int32x4_t raw;
} MODULE_TYPE(SIMD, I32x4);

typedef struct MODULE_TYPE(SIMD, U8x16) {
  uint8x16_t raw;
} MODULE_TYPE(SIMD, U8x16);

typedef struct MODULE_TYPE(SIMD, F32x8) {
  float32x4_t lo;
  float32x4_t hi;
} MODULE_TYPE(SIMD, F32x8);
#elif defined(COSMERON_SIMD_BACKEND_WASM128)
typedef struct MODULE_TYPE(SIMD, F32x4) {
  v128_t raw;
} MODULE_TYPE(SIMD, F32x4);

typedef struct MODULE_TYPE(SIMD, I32x4) {
  v128_t raw;
} MODULE_TYPE(SIMD, I32x4);

typedef struct MODULE_TYPE(SIMD, U8x16) {
  v128_t raw;
} MODULE_TYPE(SIMD, U8x16);

typedef struct MODULE_TYPE(SIMD, F32x8) {
  v128_t lo;
  v128_t hi;
} MODULE_TYPE(SIMD, F32x8);
#else
typedef struct MODULE_TYPE(SIMD, F32x4) {
  float v[4];
} MODULE_TYPE(SIMD, F32x4);

typedef struct MODULE_TYPE(SIMD, I32x4) {
  int32_t v[4];
} MODULE_TYPE(SIMD, I32x4);

typedef struct MODULE_TYPE(SIMD, U8x16) {
  uint8_t v[16];
} MODULE_TYPE(SIMD, U8x16);

typedef struct MODULE_TYPE(SIMD, F32x8) {
  float v[8];
} MODULE_TYPE(SIMD, F32x8);
#endif

/* ========================================================================== */
/* Declarative SIMD Packages                                                  */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Core), SIMD,
    ENUM_EX(Backend, SIMD_BACKEND_TABLE, QUALIFIED),

    PACKAGE(SIMD,
        FUNCTION(MODULE_ENUM(SIMD, Backend), ActiveBackend, ()),
        PREDICATE(HasSSE2, ()),
        PREDICATE(HasAVX2, ()),
        PREDICATE(HasNEON, ()),
        PREDICATE(HasWasm128, ())
    ),

    PACKAGE(F32x4,
        FUNCTION(MODULE_TYPE(SIMD, F32x4), Splat, (float x)),
        FUNCTION(MODULE_TYPE(SIMD, F32x4), Set,
                 (float x, float y, float z, float w)),
        FUNCTION(MODULE_TYPE(SIMD, F32x4), Load, (const float src[4])),
        PROCEDURE(Store, (float dst[4], MODULE_TYPE(SIMD, F32x4) a)),
        FUNCTION(MODULE_TYPE(SIMD, F32x4), Add,
                 (MODULE_TYPE(SIMD, F32x4) a, MODULE_TYPE(SIMD, F32x4) b)),
        FUNCTION(MODULE_TYPE(SIMD, F32x4), Sub,
                 (MODULE_TYPE(SIMD, F32x4) a, MODULE_TYPE(SIMD, F32x4) b)),
        FUNCTION(MODULE_TYPE(SIMD, F32x4), Mul,
                 (MODULE_TYPE(SIMD, F32x4) a, MODULE_TYPE(SIMD, F32x4) b)),
        FUNCTION(MODULE_TYPE(SIMD, F32x4), Div,
                 (MODULE_TYPE(SIMD, F32x4) a, MODULE_TYPE(SIMD, F32x4) b)),
        FUNCTION(MODULE_TYPE(SIMD, F32x4), Fma,
                 (MODULE_TYPE(SIMD, F32x4) a, MODULE_TYPE(SIMD, F32x4) b,
                  MODULE_TYPE(SIMD, F32x4) c)),
        FUNCTION(MODULE_TYPE(SIMD, F32x4), Min,
                 (MODULE_TYPE(SIMD, F32x4) a, MODULE_TYPE(SIMD, F32x4) b)),
        FUNCTION(MODULE_TYPE(SIMD, F32x4), Max,
                 (MODULE_TYPE(SIMD, F32x4) a, MODULE_TYPE(SIMD, F32x4) b)),
        FUNCTION(MODULE_TYPE(SIMD, F32x4), Sqrt, (MODULE_TYPE(SIMD, F32x4) a)),
        FUNCTION(MODULE_TYPE(SIMD, F32x4), Abs, (MODULE_TYPE(SIMD, F32x4) a)),
        FUNCTION(float, HorizontalSum, (MODULE_TYPE(SIMD, F32x4) a)),
        FUNCTION(float, Dot,
                 (MODULE_TYPE(SIMD, F32x4) a, MODULE_TYPE(SIMD, F32x4) b))
    ),

    PACKAGE(I32x4,
        FUNCTION(MODULE_TYPE(SIMD, I32x4), Splat, (int32_t x)),
        FUNCTION(MODULE_TYPE(SIMD, I32x4), Set,
                 (int32_t x, int32_t y, int32_t z, int32_t w)),
        FUNCTION(MODULE_TYPE(SIMD, I32x4), Load, (const int32_t src[4])),
        PROCEDURE(Store, (int32_t dst[4], MODULE_TYPE(SIMD, I32x4) a)),
        FUNCTION(MODULE_TYPE(SIMD, I32x4), Add,
                 (MODULE_TYPE(SIMD, I32x4) a, MODULE_TYPE(SIMD, I32x4) b)),
        FUNCTION(MODULE_TYPE(SIMD, I32x4), Sub,
                 (MODULE_TYPE(SIMD, I32x4) a, MODULE_TYPE(SIMD, I32x4) b)),
        FUNCTION(MODULE_TYPE(SIMD, I32x4), And,
                 (MODULE_TYPE(SIMD, I32x4) a, MODULE_TYPE(SIMD, I32x4) b)),
        FUNCTION(MODULE_TYPE(SIMD, I32x4), Or,
                 (MODULE_TYPE(SIMD, I32x4) a, MODULE_TYPE(SIMD, I32x4) b)),
        FUNCTION(MODULE_TYPE(SIMD, I32x4), Xor,
                 (MODULE_TYPE(SIMD, I32x4) a, MODULE_TYPE(SIMD, I32x4) b)),
        FUNCTION(MODULE_TYPE(SIMD, I32x4), Min,
                 (MODULE_TYPE(SIMD, I32x4) a, MODULE_TYPE(SIMD, I32x4) b)),
        FUNCTION(MODULE_TYPE(SIMD, I32x4), Max,
                 (MODULE_TYPE(SIMD, I32x4) a, MODULE_TYPE(SIMD, I32x4) b))
    ),

    PACKAGE(U8x16,
        FUNCTION(MODULE_TYPE(SIMD, U8x16), Splat, (uint8_t x)),
        FUNCTION(MODULE_TYPE(SIMD, U8x16), Load, (const uint8_t src[16])),
        PROCEDURE(Store, (uint8_t dst[16], MODULE_TYPE(SIMD, U8x16) a)),
        FUNCTION(MODULE_TYPE(SIMD, U8x16), Add,
                 (MODULE_TYPE(SIMD, U8x16) a, MODULE_TYPE(SIMD, U8x16) b)),
        FUNCTION(MODULE_TYPE(SIMD, U8x16), AddSat,
                 (MODULE_TYPE(SIMD, U8x16) a, MODULE_TYPE(SIMD, U8x16) b)),
        FUNCTION(MODULE_TYPE(SIMD, U8x16), SubSat,
                 (MODULE_TYPE(SIMD, U8x16) a, MODULE_TYPE(SIMD, U8x16) b)),
        FUNCTION(MODULE_TYPE(SIMD, U8x16), And,
                 (MODULE_TYPE(SIMD, U8x16) a, MODULE_TYPE(SIMD, U8x16) b)),
        FUNCTION(MODULE_TYPE(SIMD, U8x16), Or,
                 (MODULE_TYPE(SIMD, U8x16) a, MODULE_TYPE(SIMD, U8x16) b)),
        FUNCTION(MODULE_TYPE(SIMD, U8x16), Xor,
                 (MODULE_TYPE(SIMD, U8x16) a, MODULE_TYPE(SIMD, U8x16) b)),
        FUNCTION(MODULE_TYPE(SIMD, U8x16), CmpEq,
                 (MODULE_TYPE(SIMD, U8x16) a, MODULE_TYPE(SIMD, U8x16) b)),
        FUNCTION(uint32_t, MoveMask, (MODULE_TYPE(SIMD, U8x16) a)),
        FUNCTION(int, FindByte,
                 (const uint8_t *data, size_t size, uint8_t needle))
    ),

    PACKAGE(F32x8,
        FUNCTION(MODULE_TYPE(SIMD, F32x8), Splat, (float x)),
        FUNCTION(MODULE_TYPE(SIMD, F32x8), Load, (const float src[8])),
        PROCEDURE(Store, (float dst[8], MODULE_TYPE(SIMD, F32x8) a)),
        FUNCTION(MODULE_TYPE(SIMD, F32x8), Add,
                 (MODULE_TYPE(SIMD, F32x8) a, MODULE_TYPE(SIMD, F32x8) b)),
        FUNCTION(MODULE_TYPE(SIMD, F32x8), Sub,
                 (MODULE_TYPE(SIMD, F32x8) a, MODULE_TYPE(SIMD, F32x8) b)),
        FUNCTION(MODULE_TYPE(SIMD, F32x8), Mul,
                 (MODULE_TYPE(SIMD, F32x8) a, MODULE_TYPE(SIMD, F32x8) b)),
        FUNCTION(MODULE_TYPE(SIMD, F32x8), Fma,
                 (MODULE_TYPE(SIMD, F32x8) a, MODULE_TYPE(SIMD, F32x8) b,
                  MODULE_TYPE(SIMD, F32x8) c)),
        FUNCTION(float, HorizontalSum, (MODULE_TYPE(SIMD, F32x8) a))
    )
));

#include "Impl/SIMD.impl"

/* EOF */
