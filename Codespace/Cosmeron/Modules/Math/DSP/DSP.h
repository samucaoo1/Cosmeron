#pragma once

#include "../Impl/Common.inc"

#include <math.h>

/* ========================================================================== */
/* WindowKind X-Macro Table (Row-Tuple Pattern)                               */
/* ========================================================================== */

#define MATH_DSP_WINDOW_COL_NAME(NAME, VALUE) NAME
#define MATH_DSP_WINDOW_COL_VALUE(NAME, VALUE) VALUE
#define MATH_DSP_WINDOW_GET(FIELD, ROW)                                        \
  PP_OP_CAT2(MATH_DSP_WINDOW_COL_, FIELD) ROW

#define MATH_DSP_WINDOW_TABLE(X)                                               \
  X((RECTANGULAR, 0))                                                          \
  X((HANN, 1))                                                                 \
  X((HAMMING, 2))                                                              \
  X((BLACKMAN, 3))

/* ========================================================================== */
/* Declarative DSP Types & Package                                            */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Math,
    ENUM_EX(WindowKind, MATH_DSP_WINDOW_TABLE, QUALIFIED),

    STRUCT(Complex, FIELDS(float re; float im;)),

    STRUCT(BiquadState,
        FIELDS(
            float b0; float b1; float b2;
            float a1; float a2;
            float z1; float z2;
        )
    ),

    PACKAGE(DSP,
        PREDICATE(IsPowerOfTwo, (size_t n)),
        OPERATION(FFT, (MODULE_TYPE(Math, Complex) *buf, size_t n)),
        OPERATION(IFFT, (MODULE_TYPE(Math, Complex) *buf, size_t n)),
        OPERATION(RealFFT,
                  (const float *input, MODULE_TYPE(Math, Complex) *outSpectrum,
                   size_t n)),
        OPERATION(Magnitude,
                  (const MODULE_TYPE(Math, Complex) *spectrum, float *outMag,
                   size_t n)),
        OPERATION(ApplyWindow,
                  (float *samples, size_t n,
                   MODULE_ENUM(Math, WindowKind) kind)),
        OPERATION(Convolve,
                  (const float *a, size_t aLen, const float *b, size_t bLen,
                   float *out, size_t outCap)),
        FUNCTION(MODULE_TYPE(Math, BiquadState), BiquadLowPass,
                 (float sampleRate, float cutoffHz, float q)),
        FUNCTION(MODULE_TYPE(Math, BiquadState), BiquadHighPass,
                 (float sampleRate, float cutoffHz, float q)),
        FUNCTION(MODULE_TYPE(Math, BiquadState), BiquadBandPass,
                 (float sampleRate, float centerHz, float q)),
        FUNCTION(float, BiquadProcess,
                 (MODULE_TYPE(Math, BiquadState) *state, float sample))
    )
));

#include "Impl/DSP.impl"

/* EOF */
