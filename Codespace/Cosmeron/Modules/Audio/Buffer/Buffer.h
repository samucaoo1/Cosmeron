#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Object Declaration: Audio_TBuffer (Interleaved Float32 PCM Buffer)         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(
    DOMAIN(Modules), Audio,
    OBJECT(
        Buffer,
        FIELDS(
            float *samples;
            uint32_t sampleRate;
            uint32_t channels;
            size_t frameCount;
        ),

        OPERATION(Create, (uint32_t sampleRate, uint32_t channels,
                           size_t frameCount)),
        OPERATION(Destroy, ()),
        OPERATION(Clear, ()),
        CONST_PREDICATE(IsValid, ()),
        CONST_FUNCTION(size_t, FrameCount, ()),
        CONST_FUNCTION(float, DurationSeconds, ()),
        OPERATION(Gain, (float scale)),
        OPERATION(Normalize, ()),
        OPERATION(MixFrom, (const MODULE_TYPE(Audio, Buffer) *source,
                            size_t dstFrame, float gain))
    )
));

#include "Impl/Buffer.impl"

/* EOF */
