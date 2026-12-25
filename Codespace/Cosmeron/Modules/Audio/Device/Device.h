#pragma once

#include "../Mixer/Mixer.h"

/* ========================================================================== */
/* Struct & Object Declaration: Audio_TDeviceHost & Audio_TDevice             */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(
    DOMAIN(Modules), Audio,
    STRUCT(DeviceHost,
        FIELDS(
            OPSTATUS (*open)(void *user, MODULE_TYPE(Audio, Spec) spec);
            OPSTATUS (*writeInt16)(void *user, const int16_t *samples,
                                   size_t frameCount);
            void (*close)(void *user);
            void *user;
        )
    ),

    OBJECT(
        Device,
        FIELDS(
            MODULE_ENUM(Audio, Backend) backend;
            MODULE_TYPE(Audio, Spec) spec;
            bool open;
            void *native;
            MODULE_TYPE(Audio, DeviceHost) host;
            uint64_t framesWritten;
            float lastPeak;
        ),

        OPERATION(Open, (MODULE_TYPE(Audio, Spec) spec)),
        OPERATION(OpenBackend, (MODULE_TYPE(Audio, Spec) spec,
                                MODULE_ENUM(Audio, Backend) backend)),
        OPERATION(OpenWith, (MODULE_TYPE(Audio, Spec) spec,
                             MODULE_TYPE(Audio, DeviceHost) host)),
        OPERATION(WriteInt16, (const int16_t *samples, size_t frameCount)),
        OPERATION(WriteFloat, (const float *samples, size_t frameCount)),
        OPERATION(MixAndWrite, (MODULE_TYPE(Audio, Mixer) *mixer,
                                size_t frameCount)),
        OPERATION(Close, ()),
        CONST_PREDICATE(IsOpen, ()),
        CONST_FUNCTION(MODULE_ENUM(Audio, Backend), Backend, ()),
        CONST_FUNCTION(uint64_t, FramesWritten, ()),
        CONST_FUNCTION(float, LastPeak, ())
    )
));

#include "Impl/Device.impl"

/* EOF */
