#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Compression_Codec                                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Compression,
    PACKAGE(Codec,
        OPERATION(Bound,
                  (MODULE_ENUM(Compression, Format) format, size_t size,
                   size_t *outBound)),
        OPERATION(Compress,
                  (MODULE_ENUM(Compression, Format) format, const void *source,
                   size_t size, void *destination, size_t capacity, int level,
                   size_t *outSize)),
        OPERATION(Decompress,
                  (MODULE_ENUM(Compression, Format) format, const void *source,
                   size_t size, void *destination, size_t capacity,
                   size_t *outSize)),
        OPERATION(CompressAlloc,
                  (MODULE_ENUM(Compression, Format) format, const void *source,
                   size_t size, int level,
                   MODULE_TYPE(Compression, Buffer) *outBuffer)),
        OPERATION(CompressAllocWithAllocator,
                  (MODULE_ENUM(Compression, Format) format, const void *source,
                   size_t size, int level,
                   const MODULE_TYPE(Memory, Allocator) *allocator,
                   MODULE_TYPE(Compression, Buffer) *outBuffer)),
        OPERATION(DecompressAlloc,
                  (MODULE_ENUM(Compression, Format) format, const void *source,
                   size_t size, size_t maxOutput,
                   MODULE_TYPE(Compression, Buffer) *outBuffer)),
        OPERATION(DecompressAllocWithAllocator,
                  (MODULE_ENUM(Compression, Format) format, const void *source,
                   size_t size, size_t maxOutput,
                   const MODULE_TYPE(Memory, Allocator) *allocator,
                   MODULE_TYPE(Compression, Buffer) *outBuffer))
    )
));

#include "Impl/Codec.impl"

/* EOF */
