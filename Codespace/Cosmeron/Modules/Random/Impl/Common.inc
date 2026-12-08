#pragma once

#include "../../../Core/Algorithm/Swap.h"
#include "../../../Core/Condition/Panic.h"
#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(RANDOM_DISABLE_FUNCTION_TABLE) &&                                  \
    !defined(COSMERON_DISABLE_FT_Random)
#define COSMERON_DISABLE_FT_Random 1
#endif
#if defined(RANDOM_MIXER_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Random_Mixer)
#define COSMERON_DISABLE_FT_Random_Mixer 1
#endif
#if defined(RANDOM_ENTROPY_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Random_Entropy)
#define COSMERON_DISABLE_FT_Random_Entropy 1
#endif
#if defined(RANDOM_ENTROPYPOOL_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Random_EntropyPool)
#define COSMERON_DISABLE_FT_Random_EntropyPool 1
#endif
#if defined(RANDOM_LCG_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_Random_Lcg)
#define COSMERON_DISABLE_FT_Random_Lcg 1
#endif
#if defined(RANDOM_PCG_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_Random_Pcg)
#define COSMERON_DISABLE_FT_Random_Pcg 1
#endif
#if defined(RANDOM_ROMU_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_Random_Romu)
#define COSMERON_DISABLE_FT_Random_Romu 1
#endif
#if defined(RANDOM_SFC_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_Random_Sfc)
#define COSMERON_DISABLE_FT_Random_Sfc 1
#endif
#if defined(RANDOM_SPLITMIX_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Random_Splitmix)
#define COSMERON_DISABLE_FT_Random_Splitmix 1
#endif
#if defined(RANDOM_WYRAND_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Random_WyRand)
#define COSMERON_DISABLE_FT_Random_WyRand 1
#endif
#if defined(RANDOM_XOROSHIRO_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Random_Xoroshiro)
#define COSMERON_DISABLE_FT_Random_Xoroshiro 1
#endif
#if defined(RANDOM_XOSHIRO_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Random_Xoshiro)
#define COSMERON_DISABLE_FT_Random_Xoshiro 1
#endif
#if defined(RANDOM_SOURCE_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Random_Source)
#define COSMERON_DISABLE_FT_Random_Source 1
#endif
#if defined(RANDOM_DISTRIBUTION_DISABLE_FUNCTION_TABLE) &&                     \
    !defined(COSMERON_DISABLE_FT_Random_Distribution)
#define COSMERON_DISABLE_FT_Random_Distribution 1
#endif
#if defined(RANDOM_SHUFFLE_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Random_Shuffle)
#define COSMERON_DISABLE_FT_Random_Shuffle 1
#endif
#if defined(RANDOM_QUICK_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Random_Quick)
#define COSMERON_DISABLE_FT_Random_Quick 1
#endif

/* ========================================================================== */
/* First-Class Callables                                                      */
/* ========================================================================== */

COSMERON_PROTECTED(CALLABLE_FUNCTION(uint64_t, RandomMixer, (uint64_t value)));
COSMERON_PROTECTED(CALLABLE_FUNCTION(uint64_t, RandomEngineNext, (void *state)));
COSMERON_PROTECTED(
    CALLABLE_PROCEDURE(RandomEngineSeed, (void *state, uint64_t seed)));

/* ========================================================================== */
/* Shared Structs & Internal Infrastructure                                   */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Random,
    STRUCT(EngineDescriptor,
        FIELDS(
            size_t stateSize;
            size_t stateAlignment;
            TCALLABLE(RandomEngineNext) nextU64;
            TCALLABLE(RandomEngineSeed) seed;
        )
    ),

    STRUCT(EntropyPool,
        FIELDS(
            uint64_t state;
            uint64_t count;
        )
    ),

    STRUCT(Source,
        FIELDS(
            const MODULE_TYPE(Random, EngineDescriptor) *engine;
            TCALLABLE(RandomMixer) mixer;
            void *state;
            size_t stateSize;
            bool ownsState;
        )
    ),

    INTERNAL(
        FUNCTION(uint64_t, SplitmixStep, (uint64_t *state), {
          uint64_t z = (*state += UINT64_C(0x9e3779b97f4a7c15));
          z = (z ^ (z >> 30U)) * UINT64_C(0xbf58476d1ce4e5b9);
          z = (z ^ (z >> 27U)) * UINT64_C(0x94d049bb133111eb);
          return z ^ (z >> 31U);
        }),

        FUNCTION(uint64_t, RotateLeft64, (uint64_t value, unsigned shift), {
          return (value << shift) | (value >> (64U - shift));
        }),

        FUNCTION(uint64_t, MultiplyMix64, (uint64_t a, uint64_t b), {
          uint64_t a0 = (uint32_t)a;
          uint64_t a1 = a >> 32U;
          uint64_t b0 = (uint32_t)b;
          uint64_t b1 = b >> 32U;
          uint64_t p0 = a0 * b0;
          uint64_t p1 = a0 * b1;
          uint64_t p2 = a1 * b0;
          uint64_t p3 = a1 * b1;
          uint64_t middle = (p0 >> 32U) + (uint32_t)p1 + (uint32_t)p2;
          uint64_t low = (p0 & UINT64_C(0xffffffff)) | (middle << 32U);
          uint64_t high = p3 + (p1 >> 32U) + (p2 >> 32U) + (middle >> 32U);
          return low ^ high;
        }),

        PREDICATE(EngineDescriptorValid,
                  (const MODULE_TYPE(Random, EngineDescriptor) *engine), {
          return engine != NULL && CALLABLE_IS_VALID(engine->nextU64) &&
                 CALLABLE_IS_VALID(engine->seed) && engine->stateSize != 0U &&
                 engine->stateAlignment != 0U;
        }),

        PREDICATE(SourceValid, (const MODULE_TYPE(Random, Source) *source), {
          return source != NULL &&
                 MODULE_IFUNC(Random, EngineDescriptorValid)(source->engine) &&
                 source->state != NULL &&
                 source->stateSize >= source->engine->stateSize;
        }),

        FUNCTION(uint64_t, SourceNextU64Unchecked,
                 (MODULE_TYPE(Random, Source) *source), {
          uint64_t value = CALLABLE_CALL(source->engine->nextU64, source->state);
          return CALLABLE_IS_VALID(source->mixer)
                     ? CALLABLE_CALL(source->mixer, value)
                     : value;
        }),

        FUNCTION(uint64_t, DistributionU64Unchecked,
                 (MODULE_TYPE(Random, Source) *source, uint64_t minimum,
                  uint64_t maximum), {
          uint64_t span;
          uint64_t threshold;
          uint64_t value;
          if (minimum > maximum) {
            uint64_t temporary = minimum;
            minimum = maximum;
            maximum = temporary;
          }
          span = maximum - minimum + UINT64_C(1);
          if (span == 0U) {
            return MODULE_IFUNC(Random, SourceNextU64Unchecked)(source);
          }
          threshold = (UINT64_C(0) - span) % span;
          do {
            value = MODULE_IFUNC(Random, SourceNextU64Unchecked)(source);
          } while (value < threshold);
          return minimum + (value % span);
        }),

        FUNCTION(int64_t, DistributionI64Unchecked,
                 (MODULE_TYPE(Random, Source) *source, int64_t minimum,
                  int64_t maximum), {
          const uint64_t sign = UINT64_C(1) << 63U;
          uint64_t biasedMinimum;
          uint64_t biasedMaximum;
          uint64_t raw;
          if (minimum > maximum) {
            int64_t temporary = minimum;
            minimum = maximum;
            maximum = temporary;
          }
          biasedMinimum = ((uint64_t)minimum) ^ sign;
          biasedMaximum = ((uint64_t)maximum) ^ sign;
          raw = MODULE_IFUNC(Random, DistributionU64Unchecked)(
                    source, biasedMinimum, biasedMaximum) ^
                sign;
          if (raw <= (uint64_t)INT64_MAX) {
            return (int64_t)raw;
          }
          return INT64_MIN + (int64_t)(raw - sign);
        })
    )
));

/* EOF */
