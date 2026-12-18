#pragma once

#include "../Canvas/Canvas.h"
#include "../../Compression/Codec/Codec.h"

/* ========================================================================== */
/* ImageFormat Enum (Row-Tuple Pattern)                                       */
/* ========================================================================== */

#define GRAPHICS_IMAGE_FORMAT_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_IMAGE_FORMAT_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_IMAGE_FORMAT_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(GRAPHICS_IMAGE_FORMAT_COL_, FIELD) ROW

#define GRAPHICS_IMAGE_FORMAT_TABLE(X)                                         \
  X((PPM, 0))                                                                  \
  X((BMP, 1))                                                                  \
  X((QOI, 2))                                                                  \
  X((PNG, 3))

/* ========================================================================== */
/* Module Declaration: Graphics_Image (Zero-Link PPM, BMP, QOI Codec)         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(
    DOMAIN(Modules), Graphics,
    ENUM_EX(ImageFormat, GRAPHICS_IMAGE_FORMAT_TABLE, QUALIFIED),

    PACKAGE(
        Image,
        OPERATION(EncodePPM, (const MODULE_TYPE(Graphics, Canvas) * canvas,
                              uint8_t * *outData, size_t * outSize)),
        OPERATION(DecodePPM, (const uint8_t * data, size_t size,
                              MODULE_TYPE(Graphics, Canvas) * outCanvas)),
        OPERATION(EncodeBMP, (const MODULE_TYPE(Graphics, Canvas) * canvas,
                              uint8_t * *outData, size_t * outSize)),
        OPERATION(DecodeBMP, (const uint8_t * data, size_t size,
                              MODULE_TYPE(Graphics, Canvas) * outCanvas)),
        OPERATION(EncodeQOI, (const MODULE_TYPE(Graphics, Canvas) * canvas,
                              uint8_t * *outData, size_t * outSize)),
        OPERATION(DecodeQOI, (const uint8_t * data, size_t size,
                              MODULE_TYPE(Graphics, Canvas) * outCanvas)),
        OPERATION(EncodePNG, (const MODULE_TYPE(Graphics, Canvas) * canvas,
                              uint8_t * *outData, size_t * outSize)),
        OPERATION(DecodePNG, (const uint8_t * data, size_t size,
                              MODULE_TYPE(Graphics, Canvas) * outCanvas)),
        OPERATION(DecodeAuto, (const uint8_t * data, size_t size,
                               MODULE_TYPE(Graphics, Canvas) * outCanvas)),
        OPERATION(SaveFile, (const MODULE_TYPE(Graphics, Canvas) * canvas,
                             const char * path,
                             MODULE_ENUM(Graphics, ImageFormat) format)),
        OPERATION(LoadFile, (const char * path,
                             MODULE_TYPE(Graphics, Canvas) * outCanvas)),
        PROCEDURE(FreeBuffer, (uint8_t * *data)))));

#include "Impl/Image.impl"

/* EOF */
