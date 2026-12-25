#pragma once

#include "../Buffer/Buffer.h"

/* ========================================================================== */
/* Package Declaration: Audio_WAV (Zero-Link RIFF/WAVE Codec)                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(
    DOMAIN(Modules), Audio,
    PACKAGE(
        WAV,
        OPERATION(Encode, (const MODULE_TYPE(Audio, Buffer) *buffer,
                           uint8_t **outData, size_t *outSize)),
        OPERATION(EncodeFloat32, (const MODULE_TYPE(Audio, Buffer) *buffer,
                                  uint8_t **outData, size_t *outSize)),
        OPERATION(Decode, (const uint8_t *data, size_t size,
                           MODULE_TYPE(Audio, Buffer) *outBuffer)),
        OPERATION(SaveFile, (const MODULE_TYPE(Audio, Buffer) *buffer,
                             const char *path)),
        OPERATION(LoadFile, (const char *path,
                             MODULE_TYPE(Audio, Buffer) *outBuffer)),
        PROCEDURE(FreeBuffer, (uint8_t **data))
    )
));

#include "Impl/WAV.impl"

/* EOF */
