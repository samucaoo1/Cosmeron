#pragma once

#include "../Impl/Common.inc"
#include "../../../Core/Memory/Stream.h"

/* ========================================================================== */
/* Package Declaration: Encoding_Wire                                         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Encoding,
    PACKAGE(Wire,
        FUNCTION(uint32_t, ZigZagEncode32, (int32_t value)),
        FUNCTION(int32_t, ZigZagDecode32, (uint32_t value)),
        FUNCTION(uint64_t, ZigZagEncode64, (int64_t value)),
        FUNCTION(int64_t, ZigZagDecode64, (uint64_t value)),
        FUNCTION(size_t, ULEB128Size, (uint64_t value)),
        FUNCTION(size_t, SLEB128Size, (int64_t value)),
        OPERATION(WriteULEB128,
                  (MODULE_TYPE(Memory, Stream) *stream, uint64_t value)),
        OPERATION(ReadULEB128,
                  (MODULE_TYPE(Memory, Stream) *stream, uint64_t *outValue)),
        OPERATION(WriteSLEB128,
                  (MODULE_TYPE(Memory, Stream) *stream, int64_t value)),
        OPERATION(ReadSLEB128,
                  (MODULE_TYPE(Memory, Stream) *stream, int64_t *outValue)),
        OPERATION(WriteVarint64,
                  (MODULE_TYPE(Memory, Stream) *stream, int64_t value)),
        OPERATION(ReadVarint64,
                  (MODULE_TYPE(Memory, Stream) *stream, int64_t *outValue)),
        OPERATION(WriteFloat32LE,
                  (MODULE_TYPE(Memory, Stream) *stream, float value)),
        OPERATION(WriteFloat32BE,
                  (MODULE_TYPE(Memory, Stream) *stream, float value)),
        OPERATION(ReadFloat32LE,
                  (MODULE_TYPE(Memory, Stream) *stream, float *outValue)),
        OPERATION(ReadFloat32BE,
                  (MODULE_TYPE(Memory, Stream) *stream, float *outValue)),
        OPERATION(WriteFloat64LE,
                  (MODULE_TYPE(Memory, Stream) *stream, double value)),
        OPERATION(WriteFloat64BE,
                  (MODULE_TYPE(Memory, Stream) *stream, double value)),
        OPERATION(ReadFloat64LE,
                  (MODULE_TYPE(Memory, Stream) *stream, double *outValue)),
        OPERATION(ReadFloat64BE,
                  (MODULE_TYPE(Memory, Stream) *stream, double *outValue)),
        OPERATION(WriteLengthPrefixed,
                  (MODULE_TYPE(Memory, Stream) *stream,
                   const void *data, size_t size)),
        OPERATION(ReadLengthPrefixed,
                  (MODULE_TYPE(Memory, Stream) *stream,
                   void *destination, size_t destinationCapacity,
                   size_t *outSize)),
        OPERATION(ReadLengthPrefixedSlice,
                  (MODULE_TYPE(Memory, Stream) *stream,
                   MODULE_TYPE(Memory, Stream) *outSlice))
    )
));

#include "Impl/Wire.impl"

/* EOF */
