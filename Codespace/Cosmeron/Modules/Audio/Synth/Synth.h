#pragma once

#include "../Buffer/Buffer.h"

/* ========================================================================== */
/* Struct & Package Declaration: Audio_TADSR & Audio_Synth                    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(
    DOMAIN(Modules), Audio,
    STRUCT(ADSR,
        FIELDS(
            float attackSec;
            float decaySec;
            float sustainLevel;
            float releaseSec;
        )
    ),

    PACKAGE(
        Synth,
        FUNCTION(float, WaveSample, (MODULE_ENUM(Audio, WaveType) type,
                                     float phase, uint32_t *rngState)),
        FUNCTION(float, NoteFrequency, (int32_t midiNote)),
        OPERATION(GenerateTone, (MODULE_TYPE(Audio, Buffer) *outBuffer,
                                 uint32_t sampleRate, uint32_t channels,
                                 MODULE_ENUM(Audio, WaveType) type,
                                 float frequencyHz, float durationSec,
                                 float amplitude)),
        OPERATION(ApplyADSR, (MODULE_TYPE(Audio, Buffer) *buffer,
                              MODULE_TYPE(Audio, ADSR) env))
    )
));

#include "Impl/Synth.impl"

/* EOF */
