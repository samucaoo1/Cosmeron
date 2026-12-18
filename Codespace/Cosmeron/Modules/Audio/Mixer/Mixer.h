#pragma once

#include "../Buffer/Buffer.h"

/* ========================================================================== */
/* Struct & Object Declaration: Audio_TVoice & Audio_TMixer                   */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(
    DOMAIN(Modules), Audio,
    STRUCT(Voice,
        FIELDS(
            const MODULE_TYPE(Audio, Buffer) *buffer;
            double cursor;
            float gain;
            float pan;
            float pitch;
            bool loop;
            bool active;
            bool paused;
            uint32_t handle;
        )
    ),

    OBJECT(
        Mixer,
        FIELDS(
            uint32_t sampleRate;
            uint32_t channels;
            float masterGain;
            uint32_t nextHandle;
            MODULE_TYPE(Audio, Voice)
                voices[MODULE_CONST(Audio, Limit, MAX_VOICES)];
        ),

        OPERATION(Create, (uint32_t sampleRate, uint32_t channels)),
        OPERATION(Play, (const MODULE_TYPE(Audio, Buffer) *buffer, float gain,
                         float pan, bool loop, uint32_t *outHandle)),
        OPERATION(Stop, (uint32_t handle)),
        OPERATION(StopAll, ()),
        OPERATION(SetPaused, (uint32_t handle, bool paused)),
        OPERATION(SetGain, (uint32_t handle, float gain)),
        OPERATION(SetPan, (uint32_t handle, float pan)),
        OPERATION(SetPitch, (uint32_t handle, float pitch)),
        OPERATION(SetMasterGain, (float gain)),
        CONST_FUNCTION(size_t, ActiveVoices, ()),
        OPERATION(RenderFloat, (float *outInterleaved, size_t frameCount)),
        OPERATION(RenderInt16, (int16_t *outInterleaved, size_t frameCount))
    )
));

#include "Impl/Mixer.impl"

/* EOF */
